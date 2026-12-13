// Tests automatiques de TP1 (personnalisation des joueurs), tâche 7 : accrocher une arme à son point (fiche TASKS/TP1-personnages-bandits.md).
//   HotPoint.TP1.Armes : sur un personnage posé dans le monde de l'éditeur (corps meneur Manny), chaque arme placée par PlacerArmes
//                        (couteau et pistolet rangés ; une arme en main) va à l'os et au décalage de PointsArme.csv ; un point inconnu
//                        est refusé. La règle des 2 armes (couteau compris) est vérifiée sur les tableaux par HotPoint.TP1.Donnees.Armes.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Editor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Personnages/HotPointAssemblage.h"
#include "Personnages/HotPointPersonnagesDonnees.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTP1ArmesTest, "HotPoint.TP1.Armes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTP1ArmesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointPersonnages;

	UWorld* Monde = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!TestNotNull(TEXT("Monde de l'éditeur"), Monde))
	{
		return false;
	}
	FActorSpawnParameters Parametres;
	Parametres.ObjectFlags |= RF_Transient;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACharacter* Personnage = Monde->SpawnActor<ACharacter>(FVector(0.0, 0.0, 10000.0), FRotator::ZeroRotator, Parametres);
	if (!TestNotNull(TEXT("Personnage d'essai posé"), Personnage))
	{
		return false;
	}
	HotPointAssemblage::PreparerMeneur(Personnage);
	USkeletalMeshComponent* Meneur = Personnage->GetMesh();
	TestTrue(TEXT("Le corps meneur est Manny"), Meneur->GetSkeletalMeshAsset() && Meneur->GetSkeletalMeshAsset()->GetName() == TEXT("SKM_Manny_Simple"));

	const FName Tenue = ParDefaut(EHotPointEquipe::Bandit).Tenue;
	TArray<FHotPointPlaceArme> Places;
	FString Raison;
	// au départ et à chaque réapparition : couteau et pistolet (rangés), puis le pistolet en main et le couteau rangé
	for (int32 Cas = 0; Cas < 2; ++Cas)
	{
		const bool bPlacees = Cas == 0
			? PlacerArmes(Tenue, NAME_None, { TEXT("COUTEAU"), TEXT("PISTOLET") }, Places, Raison)
			: PlacerArmes(Tenue, TEXT("PISTOLET"), { TEXT("COUTEAU") }, Places, Raison);
		if (!TestTrue(FString::Printf(TEXT("Cas %d : armes placées (%s)"), Cas, *Raison), bPlacees))
		{
			continue;
		}
		for (const FHotPointPlaceArme& Place : Places)
		{
			UStaticMeshComponent* Arme = NewObject<UStaticMeshComponent>(Personnage);
			Arme->RegisterComponent();
			FHotPointLignePointArme Ligne;
			TestTrue(FString::Printf(TEXT("Cas %d : le point %s existe"), Cas, *Place.Point.ToString()), TrouverPointArme(Place.Point, Ligne));
			if (TestTrue(FString::Printf(TEXT("Cas %d : %s accrochée au point %s"), Cas, *Place.Arme.ToString(), *Place.Point.ToString()),
				HotPointAssemblage::AccrocherArme(Personnage, Arme, Place.Point)))
			{
				TestEqual(FString::Printf(TEXT("Cas %d : %s sur le corps meneur"), Cas, *Place.Arme.ToString()), Arme->GetAttachParent(), static_cast<USceneComponent*>(Meneur));
				TestEqual(FString::Printf(TEXT("Cas %d : %s à l'os %s"), Cas, *Place.Arme.ToString(), *Ligne.os.ToString()), Arme->GetAttachSocketName(), Ligne.os);
				TestEqual(FString::Printf(TEXT("Cas %d : %s au décalage du tableau"), Cas, *Place.Arme.ToString()), Arme->GetRelativeLocation(), FVector(Ligne.x, Ligne.y, Ligne.z));
			}
			Arme->DestroyComponent();
		}
	}

	UStaticMeshComponent* Autre = NewObject<UStaticMeshComponent>(Personnage);
	Autre->RegisterComponent();
	TestFalse(TEXT("Point inconnu : refusé"), HotPointAssemblage::AccrocherArme(Personnage, Autre, TEXT("POINT_INCONNU")));
	TestFalse(TEXT("Sans arme : refusé"), HotPointAssemblage::AccrocherArme(Personnage, nullptr, PointMain()));
	Personnage->Destroy();
	return true;
}

#endif
