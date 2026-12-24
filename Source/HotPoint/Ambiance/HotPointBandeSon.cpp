#include "Ambiance/HotPointBandeSon.h"
#include "Components/AudioComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Misc/AutomationTest.h"
#include "UI/HotPointEcranLobby.h"
#include "UI/HotPointLanceur.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointBandeSon
{
	static TAutoConsoleVariable<float> Volume(TEXT("HotPoint.Musique"), 1.f, TEXT("Musique du salon et de conduite, de 0 à 1."));
	using ESon = EHotPointSon;
	constexpr const TCHAR* Noms[] = { TEXT("Survol"), TEXT("Clic"), TEXT("Valider"), TEXT("Retour"), TEXT("Lancer"),
		TEXT("Salon"), TEXT("Route"), TEXT("Nitro"), TEXT("Contact"), TEXT("Carrosserie") };
	static_assert(UE_ARRAY_COUNT(Noms) == int32(ESon::Aucun));

	USoundWave* Charger(const TCHAR* Nom)
	{
		return LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/HotPoint/Audio/HP_%s.HP_%s"), Nom, Nom));
	}
}

void UHotPointBandeSon::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (IsRunningDedicatedServer() || IsRunningCommandlet()) return;
	// Les sons courts sont retenus en mémoire. Les deux morceaux sont lus en flux.
	for (const TCHAR* Nom : HotPointBandeSon::Noms) Sons.Add(HotPointBandeSon::Charger(Nom));
	Tictac = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UHotPointBandeSon::Tic), 0.04f);
}

void UHotPointBandeSon::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(Tictac);
	if (IsValid(Musique)) Musique->Stop();
	Musique = nullptr;
	Super::Deinitialize();
}

void UHotPointBandeSon::Jouer(EHotPointSon Son, float Gain, float Hauteur)
{
	if (Sons.IsValidIndex(int32(Son)) && Sons[int32(Son)] && GetWorld())
	{
		UGameplayStatics::PlaySound2D(GetWorld(), Sons[int32(Son)], Gain, Hauteur);
	}
}

void UHotPointBandeSon::Interface(EHotPointSon Son)
{
	const double Maintenant = FPlatformTime::Seconds();
	if (Son == EHotPointSon::Survol && Maintenant - SurvolDepuis < 0.085) return;
	SurvolDepuis = Maintenant;
	const float Gain = Son == EHotPointSon::Survol ? 0.115f : (Son == EHotPointSon::Lancer ? 0.22f : 0.31f);
	Jouer(Son, Gain);
}

void UHotPointBandeSon::Impact(float Force01)
{
	const double Maintenant = FPlatformTime::Seconds();
	// Ne pas répéter le claquement intérieur à chaque contact avec une glissière.
	// Un frottement léger ne doit cependant pas masquer le choc principal.
	const float F = FMath::Clamp(Force01, 0.f, 1.f);
	if (Maintenant - ChocDepuis < 0.28 && (F < 0.45f || F < DernierChoc + 0.35f)) return;
	ChocDepuis = Maintenant;
	DernierChoc = F;
	Jouer(F < 0.45f ? EHotPointSon::Contact : EHotPointSon::Carrosserie,
		FMath::Lerp(0.13f, 0.63f, F), FMath::Lerp(1.09f, 0.87f, F));
}

void UHotPointBandeSon::Fond(EHotPointSon Piste, float Gain)
{
	Gain *= FMath::Clamp(HotPointBandeSon::Volume.GetValueOnGameThread(), 0.f, 1.f);
	if (Gain <= 0.f || !GetWorld()) Piste = EHotPointSon::Aucun;
	if (Piste == EHotPointSon::Aucun && !Musique) return;
	if (EnCours != Piste || !IsValid(Musique) || Musique->GetWorld() != GetWorld())
	{
		if (IsValid(Musique)) Musique->FadeOut(0.48f, 0.f);
		Musique = nullptr;
		EnCours = EHotPointSon::Aucun;
		if (Piste == EHotPointSon::Aucun || !Sons[int32(Piste)]) return;
		Musique = UGameplayStatics::CreateSound2D(GetWorld(), Sons[int32(Piste)]);
		if (!Musique) return;
		Musique->FadeIn(0.75f, Gain);
		EnCours = Piste;
		DernierGain = Gain;
		UE_LOG(LogHotPoint, Display, TEXT("Musique : %s"), *Sons[int32(Piste)]->GetName());
	}
	else if (FMath::Abs(DernierGain - Gain) > 0.004f)
	{
		Musique->AdjustVolume(Gain < DernierGain ? 0.09f : 0.48f, Gain);
		DernierGain = Gain;
	}
}

bool UHotPointBandeSon::Tic(float Dt)
{
	ULocalPlayer* Local = GetLocalPlayer();
	UWorld* Monde = Local->GetWorld();
	APlayerController* PC = Monde ? Local->GetPlayerController(Monde) : nullptr;
	const auto* Titre = Local->GetSubsystem<UHotPointLanceur>();
	const auto* Salon = Local->GetSubsystem<UHotPointEcranLobby>();
	const bool bMenu = PC && ((Titre && Titre->EstALEcran()) || (Salon && Salon->GetVue() == EHotPointVueLobby::Lobby));
	const auto* V = PC && !bMenu ? Cast<AHotPointVoiture>(PC->GetPawn()) : nullptr;
	const bool bTurbo = V && V->GetTableau().bTurbo;
	const double Maintenant = FPlatformTime::Seconds();
	if (bTurbo && !bTurboAvant && Maintenant - NitroDepuis > 0.48)
	{
		NitroDepuis = Maintenant;
		Jouer(EHotPointSon::Nitro, 0.32f);
	}
	bTurboAvant = bTurbo;
	if (V)
	{
		// Réserver de la place aux sons utiles, y compris au crissement des pneus.
		const bool bPriorite = bTurbo || Maintenant - ChocDepuis < 0.55 || V->GetTableau().Crissement > 100;
		const float Allure = FMath::Clamp(FMath::Abs(V->GetVitesseKmh()) / 105.f, 0.f, 1.f);
		Fond(EHotPointSon::Route, FMath::Lerp(0.085f, 0.155f, Allure) * (bPriorite ? 0.42f : 1.f));
	}
	else
	{
		Fond(bMenu ? EHotPointSon::Salon : EHotPointSon::Aucun, 0.235f);
	}
	return true;
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointBandeSonTest, "HotPoint.Audio.Conduite", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointBandeSonTest::RunTest(const FString& Parameters)
{
	for (const TCHAR* Nom : HotPointBandeSon::Noms)
	{
		const auto* Son = HotPointBandeSon::Charger(Nom);
		if (!TestNotNull(Nom, Son)) continue;
		const bool bFond = FCString::Strcmp(Nom, TEXT("Salon")) == 0 || FCString::Strcmp(Nom, TEXT("Route")) == 0;
		TestTrue(Nom, Son->bLooping == bFond && Son->Duration > (bFond ? 40.f : 0.05f));
	}
	return true;
}
#endif
