// Essais reproductibles des entrées au niveau de la fenêtre du jeu.
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Vehicles/Voiture/HotPointCameraVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Player/HotPointJoueurFPS.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "VilleNeuve/CasseVitres.h"
#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/IConsoleManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointRetourSouris, "HotPoint.TJ8.Camera", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointRetourSouris::RunTest(const FString& Parametres)
{
	const auto R = HotPointCameraVoitureCalcul::ReglagesSouris();
	for (const int32 Hz : { 30, 60, 120, 144 })
	{
		const float Dt = 1.f / Hz;
		FHotPointOrbiteVoiture Orbite;
		TestEqual(TEXT("Distance initiale libre"), Orbite.ReculDisponible(Dt, 700.f, 700.f), 700.f);
		TestEqual(TEXT("Le zoom libre ne subit aucun second retard"), Orbite.ReculDisponible(Dt, 780.f, 780.f), 780.f);
		TestEqual(TEXT("Mur proche, rentrée immédiate"), Orbite.ReculDisponible(Dt, 700.f, 150.f), 150.f);
		float Recul = 150.f;
		for (int32 I = 0; I < Hz / 2; ++I)
		{
			const float Suivant = Orbite.ReculDisponible(Dt, 700.f, 700.f);
			TestTrue(TEXT("Après le mur, retour progressif sans dépassement"), Suivant > Recul && Suivant < 700.f);
			Recul = Suivant;
		}
		TestTrue(TEXT("Même distance après 500 ms"), FMath::IsNearlyEqual(Recul, 700.f - 550.f * FMath::Exp(-5.f), .01f));
		TestEqual(TEXT("Nouvel obstacle prioritaire"), Orbite.ReculDisponible(Dt, 700.f, 90.f), 90.f);
		TestEqual(TEXT("Sonde déjà dans un obstacle"), Orbite.ReculDisponible(Dt, 700.f, 0.f), 0.f);
		Orbite.Actualiser(Dt, 30.f, 450.f / R.SensibiliteDeg, -100.f, 50.f, false, R);
		float Cap = 0.f;
		for (int32 I = 0; I < 10 * Hz; ++I)
		{
			Cap = Orbite.Actualiser(Dt, -90.f, 0, 0, 0, false, R);
		}
		TestTrue(TEXT("tour complet et cap libre malgré dix secondes et un virage"), FMath::IsNearlyEqual(Cap, 120.f, .01f));
		TestTrue(TEXT("vue plongeante et zoom limité"), Orbite.Regard.GetTangageDeg() == 82.f && Orbite.ReculViseCm == 180.f);
		for (int32 I = 0; I < 2 * Hz; ++I)
		{
			Cap = Orbite.Actualiser(Dt, -90.f, 0, 0, 0, I == 0, R);
		}
		TestTrue(TEXT("recentrage explicite"), FMath::IsNearlyEqual(Cap, -90.f, .01f) && FMath::IsNearlyEqual(Orbite.ReculCm, 525.f, .01f));
		FHotPointCameraLibre Camera;
		Camera.MettreAJour(Dt, 90.f / R.SensibiliteDeg, -18.f, true, R);
		const float Haut = Camera.GetTangageDeg();
		TestTrue(TEXT("axe vertical actif"), Haut > 10.f);
		auto Avancer = [&](int32 N) { while (N-- > 0) Camera.MettreAJour(Dt, 0, 0, true, R); };
		Avancer(3 * Hz);
		Camera.MettreAJour(Dt, 15.f / R.SensibiliteDeg, 0, true, R);
		Avancer(7 * Hz / 2);
		TestTrue(TEXT("3,5 s depuis le dernier mouvement"), FMath::IsNearlyEqual(Camera.GetLacetDeg(),105.f,.01f));
		Avancer(Hz / 2);
		TestTrue(TEXT("retour progressif"), Camera.GetLacetDeg() > 0.f && Camera.GetLacetDeg() < 25.f);
		Avancer(2 * Hz);
		TestTrue(TEXT("centrée sur les deux axes"), Camera.GetLacetDeg() == 0.f && Camera.GetTangageDeg() == 0.f);
	}
	return true;
}

namespace HotPointSondeTJ8
{
	// Une seule fenêtre locale de test, aucune partie réseau.
	FAutoConsoleCommandWithWorldAndArgs Sonde(TEXT("HotPoint.TJ8.Souris"), TEXT("Test local : X Y ou gauche/droite 0/1, sans argument pour lire la caméra"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		if (!W || W->GetNetMode() != NM_Standalone) return;
		APlayerController* PC = W->GetFirstPlayerController();
		UGameViewportClient* Fenetre = W->GetGameViewport();
		if (!Fenetre || !PC || !PC->PlayerCameraManager) return;
		if (A.Num()==1 && A[0]==TEXT("tronc"))
		{
			for (TActorIterator<AHotPointCasseTroncs> It(W); It; ++It)
			{
				TInlineComponentArray<UBoxComponent*> Boites(*It);
				for (UBoxComponent* B : Boites)
				{
					if (!B->IsCollisionEnabled() || B->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block) continue;
					const FVector Centre=B->GetComponentLocation();
					const FVector Ecart(140,0,0);
					FHitResult Hit;
					if (!W->LineTraceSingleByChannel(Hit,Centre-Ecart,Centre+Ecart,ECC_Visibility) || Hit.GetComponent()!=B) continue;
					int32 N=0;
					while (B->IsCollisionEnabled() && N<11)
					{
						It->RecevoirBalle(1.f,PC->GetPawn(),Hit);
						++N;
					}
					const bool Libre=!W->LineTraceSingleByChannel(Hit,Centre-Ecart,Centre+Ecart,ECC_Visibility) || Hit.GetComponent()!=B;
					UE_LOG(LogTemp,Display,TEXT("TJ8 tronc impacts=%d libre=%d"),N,Libre);
					return;
				}
			}
			UE_LOG(LogTemp,Warning,TEXT("TJ8 tronc absent"));
			return;
		}
		if (A.Num() == 2)
		{
			auto Envoyer = [&](FKey T, EInputEvent E, float Valeur) {
				const auto Id = Cast<AHotPointVoiture>(PC->GetPawn()) ? IPlatformInputDeviceMapper::Get().GetDefaultInputDevice() : INPUTDEVICEID_NONE;
				auto Args = FInputKeyEventArgs::CreateSimulated(T,E,Valeur,1,Id,false,Fenetre->Viewport);
				Fenetre->InputKey(Args);
			};
			if (A[0] == TEXT("gauche") || A[0] == TEXT("droite"))
			{
				const bool Presse = A[1] == TEXT("1");
				Envoyer(A[0] == TEXT("gauche") ? EKeys::LeftMouseButton : EKeys::RightMouseButton, Presse ? IE_Pressed : IE_Released, Presse ? 1.f : 0.f);
			}
			else
			{
				Envoyer(EKeys::MouseX, IE_Axis, FCString::Atof(*A[0]));
				Envoyer(EKeys::MouseY, IE_Axis, FCString::Atof(*A[1]));
			}
			return;
		}
		auto* P = Cast<AHotPointJoueurFPS>(PC->GetPawn());
		auto* V = Cast<AHotPointVoiture>(PC->GetPawn());
		int32 N=-1, Max=0, Reserve=0;
		float Recharge=0;
		if (P) P->LireBallesFPS(N,Max,Reserve,Recharge);
		const FRotator Vue = PC->PlayerCameraManager->GetCameraRotation();
		UE_LOG(LogTemp, Display, TEXT("TJ8 etat %s %.2f %.2f %d %d %.2f"), V ? TEXT("auto") : P ? TEXT("pied") : TEXT("autre"),
			FRotator::NormalizeAxis(Vue.Yaw - (V ? V->GetActorRotation().Yaw : 0.)), Vue.Pitch, P && P->ViseFPS(), N, PC->PlayerCameraManager->GetFOVAngle());
	}));
}
#endif
