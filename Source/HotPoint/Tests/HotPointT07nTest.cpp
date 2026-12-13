// Test automatique de la tâche T07n : le volume de navigation posé sur L_Quartier_Proto donne un maillage
// de navigation praticable (rues, trottoirs, dalle du quartier) pour les policiers IA de T07a.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"

namespace HotPointT07n
{
	static const TCHAR* QuartierProtoMap = TEXT("/Game/Maps/L_Quartier_Proto");

	/** Points (cm) qui doivent être praticables : début de la rue, trottoir nord, trottoir sud, fin de la dalle */
	static const FVector PointsPraticables[] = {
		FVector(5000.0, 0.0, 0.0), FVector(25000.0, 650.0, 0.0), FVector(25000.0, -650.0, 0.0), FVector(48000.0, -4000.0, 0.0),
		FVector(25000.0, 5000.0, 0.0) };
	/** Points hors de la dalle (Y au-delà de 70 m) : aucun maillage */
	static const FVector PointHorsQuartier(25000.0, 9500.0, 0.0);
	static const FVector Extension(200.0, 200.0, 300.0);
}

/** Attend la fin de la construction de la navigation (60 s au plus), puis vérifie les points */
class FHotPointT07nVerifierCommand : public IAutomationLatentCommand
{
public:
	explicit FHotPointT07nVerifierCommand(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		UNavigationSystemV1* Nav = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
		ANavigationData* Donnees = Nav ? Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;
		if (Donnees && !bReconstruit)
		{
			bReconstruit = true;
			Nav->Build(); // construction complète et immédiate de toutes les tuiles
		}
		const bool bFini = Donnees && !Nav->IsNavigationBuildInProgress();

		// Le maillage se construit par tuiles : on attend que tous les points répondent (60 s au plus)
		bool bTout = bFini;
		if (bFini)
		{
			for (const FVector& Point : HotPointT07n::PointsPraticables)
			{
				FNavLocation Loc;
				bTout = bTout && Nav->ProjectPointToNavigation(Point, Loc, HotPointT07n::Extension);
			}
		}
		if (!bTout && Ecoule() < Delai)
		{
			return false;
		}

		// Relevé du maillage sur toute la dalle (X de 0 à 500 m, Y de -60 à +60 m) : # = praticable, . = rien
		if (Nav && Donnees)
		{
			for (int32 Y = 6000; Y >= -6000; Y -= 1500)
			{
				FString Ligne;
				for (int32 X = 0; X <= 50000; X += 2500)
				{
					FNavLocation Loc;
					Ligne += Nav->ProjectPointToNavigation(FVector(X, Y, 0.0), Loc, HotPointT07n::Extension) ? TEXT("#") : TEXT(".");
				}
				UE_LOG(LogTemp, Display, TEXT("T07n releve Y=%6d %s"), Y, *Ligne);
			}
		}
		if (!bFini)
		{
			Test->AddError(TEXT("Délai dépassé : le système de navigation n'a pas fini de se construire"));
			return true;
		}

		int32 Volumes = 0;
		for (TActorIterator<ANavMeshBoundsVolume> It(World); It; ++It)
		{
			++Volumes;
		}
		Test->TestTrue(FString::Printf(TEXT("Un volume de navigation au moins (trouvés : %d)"), Volumes), Volumes >= 1);

		for (const FVector& Point : HotPointT07n::PointsPraticables)
		{
			FNavLocation Loc;
			const bool bOk = Nav->ProjectPointToNavigation(Point, Loc, HotPointT07n::Extension);
			Test->TestTrue(FString::Printf(TEXT("Point praticable %s"), *Point.ToString()), bOk);
			if (bOk)
			{
				Test->TestTrue(FString::Printf(TEXT("Le maillage est au sol (z = %.0f)"), Loc.Location.Z), FMath::Abs(Loc.Location.Z) < 100.0);
			}
		}

		FNavLocation Dehors;
		Test->TestFalse(TEXT("Hors du quartier : pas de maillage"),
			Nav->ProjectPointToNavigation(HotPointT07n::PointHorsQuartier, Dehors, HotPointT07n::Extension));

		// Un policier peut aller d'un bout à l'autre du quartier (≈ 430 m)
		FNavLocation Depart1, Fin;
		if (Nav->ProjectPointToNavigation(HotPointT07n::PointsPraticables[0], Depart1, HotPointT07n::Extension)
			&& Nav->ProjectPointToNavigation(HotPointT07n::PointsPraticables[3], Fin, HotPointT07n::Extension))
		{
			FPathFindingQuery Requete(nullptr, *Donnees, Depart1.Location, Fin.Location);
			const FPathFindingResult Chemin = Nav->FindPathSync(Requete);
			Test->TestTrue(TEXT("Chemin complet d'un bout à l'autre du quartier"), Chemin.IsSuccessful() && !Chemin.IsPartial());
		}
		else
		{
			Test->AddError(TEXT("Début ou fin du quartier hors maillage"));
		}
		UE_LOG(LogTemp, Display, TEXT("T07n navigation : maillage complet après %.1f s"), Ecoule());
		return true;
	}

private:
	double Ecoule() const { return FPlatformTime::Seconds() - Depart; }

	FAutomationTestBase* Test;
	bool bReconstruit = false;
	const double Depart = FPlatformTime::Seconds();
	const double Delai = 60.0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07nNavigationTest, "HotPoint.T07n.Navigation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT07nNavigationTest::RunTest(const FString& Parameters)
{
	if (!TestTrue(TEXT("Ouverture de la carte"), AutomationOpenMap(HotPointT07n::QuartierProtoMap)))
	{
		return false;
	}

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT07nVerifierCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
