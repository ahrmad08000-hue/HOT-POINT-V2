#include "UI/HotPointAgrandissement.h"

#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "RHIGlobals.h"
#include "RHIStats.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace HotPointAgrandissement
{
namespace
{
	// BaseScalability.ini 5.9, plus Ultra performance (1/3 par axe).
	constexpr float TSR[] = {100.f, 66.662f, 58.328f, 50.f, 100.f / 3.f};
	constexpr int32 CiblesIPS[] = {0, 60, 90, 120, 144, 165, 240};
	constexpr int32 Plafonds[] = {30, 60, 90, 120, 144, 165, 240, 0};
	constexpr uint64 Mio = 1024 * 1024;
	constexpr const TCHAR* Section = TEXT("HotPoint.Agrandissement");

	struct FEtat
	{
		bool bInitialise = false;
		int32 Mode = INDEX_NONE;
		int32 Cible = 0;
		float Duree = 0.f;
		bool bDepasse = false;
		FString Memoire;
	};

	FEtat& Etat()
	{
		static FEtat E;
		return E;
	}

	IConsoleVariable* Variable(const TCHAR* Nom)
	{
		return IConsoleManager::Get().FindConsoleVariable(Nom);
	}

	template<typename T>
	bool Fixer(const TCHAR* Nom, T Valeur)
	{
		auto* V = Variable(Nom);
		if (!V || V->TestFlags(ECVF_ReadOnly)) return false;
		V->Set(Valeur, ECVF_SetByGameSetting, FName(TEXT("HotPointDA7")));
		return FMath::IsNearlyEqual(V->GetFloat(), static_cast<float>(Valeur), .001f);
	}

	int32 ModeTSR(float Echelle)
	{
		for (int32 I = 0; I < UE_ARRAY_COUNT(TSR); ++I)
			if (FMath::IsNearlyEqual(Echelle, TSR[I], .02f)) return I;
		return INDEX_NONE;
	}

	int32 Conseiller(uint64 VideoMo, uint64 RamMo, FIntPoint Ecran, const FString& Carte)
	{
		// Hypothèses DA7. Le mode Cinéma reste un choix explicite, même sur 16 Go.
		if (VideoMo < 7500 || RamMo < 12000) return 0;
		const bool bGrand = int64(Ecran.X) * Ecran.Y > 2560 * 1440;
		if (VideoMo >= 11500) return (!bGrand || VideoMo >= 15500) ? 3 : 2;
		const bool bRecente = Carte.Contains(TEXT("RTX 40")) || Carte.Contains(TEXT("RTX 50"))
			|| Carte.Contains(TEXT("RX 7")) || Carte.Contains(TEXT("RX 9"));
		return bRecente && !bGrand ? 2 : 1;
	}

	int32 ReserveMo(uint64 VideoMo)
	{
		return VideoMo < 7500 ? 768 : VideoMo < 11500 ? 1280 : VideoMo < 15500 ? 2000 : 3000;
	}

	void DesactiverDynamique(UGameUserSettings& Jeu)
	{
		if (Etat().Cible || Jeu.IsDynamicResolutionEnabled())
		{
			Jeu.SetDynamicResolutionEnabled(false);
			Etat().Cible = 0;
		}
	}

	// Un nouvel adaptateur devra confirmer sa disponibilité avant de remplacer le chemin TSR.
	// Le projet emploie TSR (r.AntiAliasingMethod=4). Seule la vue 3D est agrandie.
	bool ChoisirMode(UGameUserSettings& Jeu, int32 Mode)
	{
		if (Mode < 0 || Mode >= UE_ARRAY_COUNT(TSR)) return false;
		DesactiverDynamique(Jeu);
		Jeu.SetResolutionScaleValueEx(TSR[Mode]);
		Etat().Mode = Mode;
		return true;
	}

	void Sauver()
	{
		if (HorsEcran() || GIsEditor || !GConfig || GGameUserSettingsIni.IsEmpty()) return;
		GConfig->SetInt(Section, TEXT("Cible"), Etat().Cible, GGameUserSettingsIni);
	}

	bool Appliquer(UGameUserSettings& Jeu, FName Cle, int32 Valeur)
	{
		if (Cle == TEXT("ModeTSR")) return ChoisirMode(Jeu, Valeur);
		if (Cle != TEXT("ResolutionDynamique") || Valeur < 0 || Valeur >= UE_ARRAY_COUNT(CiblesIPS)) return false;
		if (Valeur && (!Disponible(Cle) || !Fixer(TEXT("r.DynamicRes.OperationMode"), 1) ||
			!Fixer(TEXT("r.DynamicRes.FrameTimeBudget"), 1000.f / CiblesIPS[Valeur]))) return false;
		Etat().Cible = Valeur;
		Jeu.SetDynamicResolutionEnabled(Valeur > 0);
		return true;
	}

	void Demarrer(UGameUserSettings& Jeu)
	{
		FEtat& E = Etat();
		E.bInitialise = true;
		E.Mode = ModeTSR(Jeu.ScalabilityQuality.ResolutionQuality);
		ActualiserBudget(Jeu);
		if (HorsEcran()) return;
		const uint64 Video = GRHIGlobals.GpuInfo.DedicatedVideoMemory / Mio;
		const uint64 Ram = FPlatformMemory::GetConstants().TotalPhysical / Mio;
		const FIntPoint Ecran = Jeu.GetDesktopResolution();
		const int32 Niveau = Conseiller(Video, Ram, Ecran, GRHIAdapterName);
		UE_LOG(LogTemp, Display, TEXT("DA7 GPU %s, vidéo %llu Mio, RAM %llu Mio, écran %dx%d, niveau conseillé %d"),
			*GRHIAdapterName, Video, Ram, Ecran.X, Ecran.Y, Niveau);
		int32 Cible = 0;
		const bool bProfil = GConfig->GetInt(Section, TEXT("Cible"), Cible, GGameUserSettingsIni);
		int32 Ancien = 0;
		if (!bProfil && !GConfig->GetInt(TEXT("ScalabilityGroups"), TEXT("sg.TextureQuality"), Ancien, GGameUserSettingsIni)
			&& !GConfig->GetInt(TEXT("HotPoint.ImageEtConfort"), TEXT("Confort"), Ancien, GGameUserSettingsIni))
		{
			ChoisirQualite(Jeu, Niveau);
			ActualiserBudget(Jeu);
			if (Niveau <= 1 || Ecran.X > 2560) ChoisirMode(Jeu, 1);
		}
		if (Cible > 0 && !Appliquer(Jeu, TEXT("ResolutionDynamique"), Cible)) DesactiverDynamique(Jeu);
		if (!bProfil || Cible > 0)
		{
			Jeu.ApplyNonResolutionSettings();
			if (!bProfil || !E.Cible)
			{
				Sauver();
				Jeu.SaveSettings();
			}
		}
	}
}

bool HorsEcran()
{
	static const bool bSansProfil = FParse::Param(FCommandLine::Get(), TEXT("RenderOffScreen"))
		|| FParse::Param(FCommandLine::Get(), TEXT("NullRHI")) || FParse::Param(FCommandLine::Get(), TEXT("unattended"));
	return bSansProfil;
}

TArray<FString> Niveaux() { return { TEXT("Bas"), TEXT("Moyen"), TEXT("Élevé"), TEXT("Épique"), TEXT("Cinéma") }; }
TArray<FString> Modes() { return { TEXT("Natif"), TEXT("Qualité"), TEXT("Équil."), TEXT("Perf."), TEXT("Ultra") }; }
TArray<FString> Cibles()
{
	TArray<FString> Choix;
	for (const int32 I : CiblesIPS) Choix.Add(I ? FString::FromInt(I) : FString(TEXT("Non")));
	return Choix;
}
TArray<FString> Limites()
{
	TArray<FString> Choix;
	for (const int32 I : Plafonds) Choix.Add(I ? FString::FromInt(I) : FString(TEXT("Sans")));
	return Choix;
}
int32 IndiceLimite(float Images)
{
	for (int32 I = 0; I < UE_ARRAY_COUNT(Plafonds); ++I)
		if (FMath::IsNearlyEqual(Images, float(Plafonds[I]), .01f)) return I;
	return INDEX_NONE;
}
float ImagesLimite(int32 Indice) { return Plafonds[FMath::Clamp(Indice, 0, int32(UE_ARRAY_COUNT(Plafonds)) - 1)]; }

bool Disponible(FName Cle)
{
	if (Cle == TEXT("ModeTSR")) return true;
	if (Cle == TEXT("ResolutionDynamique") && GEngine && !GIsEditor)
	{
		FDynamicResolutionStateInfos Infos;
		GEngine->GetDynamicResolutionCurrentStateInfos(Infos);
		return Infos.Status != EDynamicResolutionStatus::Unsupported && Infos.Status != EDynamicResolutionStatus::DebugForceEnabled;
	}
	return false;
}

int32 Lire(FName Cle)
{
	if (Cle == TEXT("ModeTSR")) return Etat().Cible ? INDEX_NONE : Etat().Mode;
	if (Cle == TEXT("ResolutionDynamique")) return Etat().Cible;
	return 0;
}

bool Regler(UGameUserSettings& Jeu, FName Cle, int32 Valeur)
{
	if (GIsEditor || IsRunningDedicatedServer() || !Appliquer(Jeu, Cle, Valeur)) return false;
	Jeu.ApplyNonResolutionSettings();
	Sauver();
	if (!HorsEcran()) Jeu.SaveSettings();
	return true;
}

void EchelleManuelle(UGameUserSettings& Jeu, float Pourcentage)
{
	DesactiverDynamique(Jeu);
	Jeu.SetResolutionScaleValueEx(Pourcentage);
	Etat().Mode = ModeTSR(Pourcentage);
	Sauver();
}

void ChoisirQualite(UGameUserSettings& Jeu, int32 Niveau)
{
	Jeu.SetOverallScalabilityLevel(Niveau);
	Etat().Mode = ModeTSR(Jeu.ScalabilityQuality.ResolutionQuality);
	Sauver();
}

void ActualiserBudget(const UGameUserSettings& Jeu)
{
	const int32 ParQualite[] = {768, 1280, 1600, 2000, 3000};
	const int32 Video = ReserveMo(GRHIGlobals.GpuInfo.DedicatedVideoMemory / Mio);
	Fixer(TEXT("r.Streaming.PoolSize"), FMath::Min(Video, ParQualite[FMath::Clamp(Jeu.GetTextureQuality(), 0, 4)]));
}

FString Memoire() { return Etat().Memoire; }

void Suivre(UGameUserSettings& Jeu, float DeltaTime)
{
	if (!GDynamicRHI || GIsEditor || IsRunningDedicatedServer() || !GConfig || GGameUserSettingsIni.IsEmpty()) return;
	auto& E = Etat();
	if (!E.bInitialise) Demarrer(Jeu);
	E.Duree += DeltaTime;
	if (E.Duree < 2.f) return;
	E.Duree = 0.f;
	FRHIMemoryStats Stats;
	RHIGetMemoryStats(Stats);
	const bool bDepasse = Stats.DemotedLocal > 0 || (Stats.BudgetLocal && Stats.UsedLocal > Stats.BudgetLocal);
	E.Memoire = Stats.BudgetLocal ? FString::Printf(TEXT("%s%.1f / %.1f Go"), bDepasse ? TEXT("DÉPASSEMENT ") : TEXT("VRAM "),
		double(Stats.UsedLocal) / (1024 * Mio), double(Stats.BudgetLocal) / (1024 * Mio)) : TEXT("VRAM indisponible");
	if (bDepasse && !E.bDepasse) UE_LOG(LogTemp, Warning, TEXT("DA7 Budget vidéo dépassé, %s"), *E.Memoire);
	E.bDepasse = bDepasse;
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointDA7Image, "HotPoint.DA7.Image",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointDA7Image::RunTest(const FString& Parameters)
{
	for (int32 I = 0; I < Limites().Num(); ++I) TestEqual(TEXT("Aller-retour de la limite"), IndiceLimite(ImagesLimite(I)), I);
	for (int32 I = 0; I < UE_ARRAY_COUNT(TSR); ++I) TestEqual(TEXT("Mode de reconstruction"), ModeTSR(TSR[I]), I);
	TestEqual(TEXT("Échelle personnalisée"), ModeTSR(77.f), INDEX_NONE);
	TestEqual(TEXT("Pas de fausse limite"), IndiceLimite(75.f), INDEX_NONE);
	const FIntPoint HD(1920,1080);
	TestEqual(TEXT("6 Go"), Conseiller(6144, 16384, HD, TEXT("GPU")), 0);
	TestEqual(TEXT("8 Go"), Conseiller(8192, 16384, HD, TEXT("RTX 3060 Ti")), 1);
	TestEqual(TEXT("8 Go récent"), Conseiller(8192, 16384, HD, TEXT("RTX 4060")), 2);
	TestEqual(TEXT("Pas de cinéma automatique"), Conseiller(16384, 32768, HD, TEXT("RTX 4080")), 3);
	TestTrue(TEXT("Quatre réserves croissantes"), ReserveMo(6144) < ReserveMo(8192)
		&& ReserveMo(8192) < ReserveMo(12288) && ReserveMo(12288) < ReserveMo(16384));
	return true;
}
#endif
}
