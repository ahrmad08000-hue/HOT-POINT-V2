// TC4 : conduite en PIE sur sol plat avec le vrai corps Chaos et ses sondes, d'après T02p.Plat.
#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Player/HotPointJeuGameMode.h"
#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointFoule.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointTC4Chaos
{
	struct FVoie
	{
		TWeakObjectPtr<AHotPointVoiture> Auto;
		int32 Pivots = 0, Sorties = 0, Parasites = 0;
		double Cap = 0., Dernier = 0., PicGlisse = 0., RoulisMax = 0.;
		bool bEngage = false;
	};

	class FCircuit : public IAutomationLatentCommand
	{
	public:
		FCircuit(FAutomationTestBase* T, int32 Images) : Test(T), Hz(Images) {}
		virtual bool Update() override
		{
			if (FPlatformTime::Seconds() - DebutReel > 300.)
			{
				Test->AddError(TEXT("Délai dépassé sur le banc TC4"));
				return true;
			}
			UWorld* Monde = AutomationCommon::GetAnyGameWorld();
			if (!Monde || !Monde->HasBegunPlay() || ++ImagesAttente < 30) return false;
			const double Maintenant = Monde->GetTimeSeconds();
			if (Depart < 0.)
			{
				if (UHotPointFoule* Foule = UHotPointFoule::Get(Monde))
				{
					Foule->DefinirAuto(false);
					for (AHotPointCivil* Civil : Foule->Civils()) Foule->Retirer(Civil);
				}
				const TCHAR* Modeles[] = { TEXT("car_041"), TEXT("car_002"), TEXT("car_039"), TEXT("car_057") };
				for (int32 I = 0; I < 4; ++I)
				{
					const FTransform Lieu = Place(I);
					AHotPointVoiture* V = Monde->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Lieu,
						nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
					if (!Test->TestNotNull(TEXT("Véhicule TC4"), V)) return true;
					V->bGaree = false;
					V->bModeleDeRue = I == 0 || I == 3;
					if (I == 2) V->TypeVoiture = TEXT("POLICE");
					V->PreparerModele(FName(Modeles[I]));
					V->FinishSpawning(Lieu);
					Voies[I].Auto = V;
				}
				Depart = Maintenant;
				return false;
			}
			if (Manche < 0 && Maintenant - Depart < 1.) return false;
			const bool bGlisse = Manche >= 10 && Manche < 20;
			const bool bFrein = Manche >= 20;
			const double Temps = Maintenant - Depart;
			const double Duree = bGlisse ? 1.6 : bFrein ? 1.5 : 2.;
			const bool bFin = Temps + 0.0001 >= Duree;
			for (int32 I = 0; I < 4; ++I)
			{
				auto& Voie = Voies[I];
				AHotPointVoiture* V = Voie.Auto.Get();
				if (!Test->TestNotNull(TEXT("Voiture présente"), V)) return true;
				const FString Nom = V->GetInfoVoiture().Nom;
				if (Manche < 0)
				{
					if (!Test->TestTrue(FString::Printf(TEXT("Profil pilote chargé sur %s"), *Nom),
						V->GetConduitePoursuite().GetReglages().bTC4)) return true;
					continue;
				}
				const auto& M = V->GetConduitePoursuite().Mesures();
				const auto Rotation = V->GetActorRotation();
				Voie.Cap += FMath::FindDeltaAngleDegrees(Voie.Dernier, Rotation.Yaw);
				Voie.Dernier = Rotation.Yaw;
				Voie.bEngage |= M.bPivot;
				Voie.PicGlisse = FMath::Max(Voie.PicGlisse, FMath::Abs(double(M.GlisseDeg)));
				Voie.RoulisMax = FMath::Max(Voie.RoulisMax, FMath::Abs(Rotation.Roll));
				if (!bFin)
				{
					if (Temps + 0.0001 >= (bGlisse ? 0.6 : 0.4)) V->DefinirEntrees(Commande(false));
					continue;
				}
				const double Sens = Manche % 2 == 0 ? 1. : -1.;
				const double Cap = Sens * Voie.Cap;
				const bool bRepart = M.VitesseAvantKmh > 0.f && M.RouesAuSol >= 3;
				if (bFrein) Voie.Parasites += Voie.bEngage || FMath::Abs(Cap) > 150.;
				else if (bGlisse) Voie.Sorties += bRepart && Voie.PicGlisse >= 10. && FMath::Abs(M.GlisseDeg) < 5.f;
				else Voie.Pivots += bRepart && Voie.bEngage && Cap >= 165. && Cap <= 195. && FMath::Abs(M.LacetDegS) < 10.f;
				Test->AddInfo(FString::Printf(TEXT("TC4 PIE %s %d i/s essai %d cap %.1f° vitesse %.1f km/h dérive pic %.1f° finale %.1f° appuis %d roulis max %.1f°"),
					*Nom, Hz, Manche, Cap, M.VitesseAvantKmh, Voie.PicGlisse, M.GlisseDeg, M.RouesAuSol, Voie.RoulisMax));
				if (Manche == 39)
				{
					const FString Bilan = FString::Printf(TEXT("TC4 CHAOS %s %d i/s pivots %d/10 sorties %d/10 parasites %d/20"),
						*Nom, Hz, Voie.Pivots, Voie.Sorties, Voie.Parasites);
					Test->AddInfo(Bilan);
					Test->TestTrue(Bilan, Voie.Pivots >= 8 && Voie.Sorties >= 8 && Voie.Parasites == 0);
				}
			}
			if (Manche >= 0 && !bFin) return false;
			if (++Manche == 40) return true;
			Depart = Maintenant;
			const float Kmh = Manche >= 10 && Manche < 20 ? 72.f + ((Manche - 10) / 2) * 5.f : 26.f + ((Manche % 10) / 2) * 9.5f;
			for (int32 I = 0; I < 4; ++I)
			{
				auto& Voie = Voies[I];
				Voie.Cap = Voie.Dernier = Voie.PicGlisse = Voie.RoulisMax = 0.;
				Voie.bEngage = false;
				Voie.Auto->Teleporter(Place(I), Kmh / 0.036f);
				Voie.Auto->DefinirEntrees(Commande(true));
			}
			return false;
		}

	private:
		static FTransform Place(int32 I)
		{
			return FTransform(FRotator::ZeroRotator, FVector(10000., -30000. + I * 20000., 55.));
		}
		FHotPointEntreesVoiture Commande(bool bDebut) const
		{
			const bool bFrein = Manche >= 20;
			const bool bGlisse = Manche >= 10 && !bFrein;
			FHotPointEntreesVoiture T;
			T.Volant = bDebut ? (Manche % 2 == 0 ? 1.f : -1.f) * (bFrein ? (Manche >= 30 ? 0.35f : 0.f) : bGlisse ? 0.75f : 1.f) : 0.f;
			T.Frein = bFrein ? 1.f : 0.f;
			T.Gaz = bFrein ? 0.6f : bGlisse ? 0.8f : bDebut ? 0.f : 1.f;
			T.bFreinMain = bDebut && !bFrein;
			return T;
		}
		FAutomationTestBase* Test;
		int32 Hz, ImagesAttente = 0, Manche = -1;
		FVoie Voies[4];
		double DebutReel = FPlatformTime::Seconds(), Depart = -1.;
	};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointTC4RestaurerTemps, bool, bFixe, double, Delta);
bool FHotPointTC4RestaurerTemps::Update()
{
	FApp::SetFixedDeltaTime(Delta);
	FApp::SetUseFixedTimeStep(bFixe);
	return true;
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FHotPointTC4Chaos, "HotPoint.TC4.Chaos", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
void FHotPointTC4Chaos::GetTests(TArray<FString>& Noms, TArray<FString>& Commandes) const
{
	for (const TCHAR* Hz : { TEXT("30"), TEXT("60"), TEXT("120") })
	{
		Noms.Add(Hz);
		Commandes.Add(Hz);
	}
}

bool FHotPointTC4Chaos::RunTest(const FString& Parameters)
{
	UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
	if (!TestNotNull(TEXT("Carte temporaire"), Monde)) return false;
	Monde->GetWorldSettings()->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!TestNotNull(TEXT("Cube Unreal"), Cube)) return false;
	AStaticMeshActor* Sol = Monde->SpawnActor<AStaticMeshActor>(FVector(0, 0, -50), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Sol"), Sol)) return false;
	Sol->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	Sol->GetStaticMeshComponent()->SetStaticMesh(Cube);
	Sol->SetActorScale3D(FVector(2000., 2000., 1.));
	Sol->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
	Monde->SpawnActor<APlayerStart>(FVector(0., 0., 100.), FRotator::ZeroRotator);
	AHotPointVoiture::ForcerModePourEssai(false);
	const bool bFixe = FApp::UseFixedTimeStep();
	const double Delta = FApp::GetFixedDeltaTime();
	const int32 Hz = FCString::Atoi(*Parameters);
	FApp::SetUseFixedTimeStep(true);
	FApp::SetFixedDeltaTime(1. / Hz);
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(HotPointTC4Chaos::FCircuit(this, Hz));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTC4RestaurerTemps(bFixe, Delta));
	return true;
}
#endif
