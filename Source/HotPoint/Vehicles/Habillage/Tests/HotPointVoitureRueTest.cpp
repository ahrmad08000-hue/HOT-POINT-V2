#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Tests/AutomationEditorCommon.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointVoitureRueTest, "HotPoint.TC1.VoitureRue", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointVoitureRueTest::RunTest(const FString& Parameters)
{
	const auto& Catalogue = HotPointCarrosserie::Legeres();
	TestEqual(TEXT("13 modèles de rue sans scooter"), Catalogue.Num(), 13);
	UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
	AHotPointVoiture* V = Monde ? Monde->SpawnActor<AHotPointVoiture>() : nullptr;
	if (!TestNotNull(TEXT("Véhicule de rue"), V))
	{
		return false;
	}
	V->bModeleDeRue = true;
	TSet<FName> Types;
	for (const auto& Paire : Catalogue)
	{
		const FHotPointCarrosserie& C = Paire.Value;
		Types.Add(C.TypeGaree);
		if (!TestTrue(*C.Nom, V->ChoisirVoiture(Paire.Key.ToString())))
		{
			continue;
		}
		TestEqual(TEXT("Nom de la voiture de rue"), V->GetNomCarrosserie(), C.Nom);
		const UStaticMeshComponent* Caisse = V->GetCaisse3D();
		TestTrue(TEXT("Même caisse que dans la rue"), Caisse && Caisse->IsVisible()
			&& Caisse->GetStaticMesh() && FSoftObjectPath(Caisse->GetStaticMesh()) == C.Maillage);
		TestFalse(TEXT("Pas de boîte témoin"), V->GetBoite()->IsVisible());
		int32 Roues = 0;
		TInlineComponentArray<UStaticMeshComponent*> Pieces(V);
		for (const UStaticMeshComponent* Piece : Pieces)
		{
			if (Piece->IsVisible() && Piece->GetStaticMesh() && FSoftObjectPath(Piece->GetStaticMesh()) == C.MaillageRoue)
			{
				++Roues;
				TestTrue(TEXT("Roue à sa place sur la voie"),
					FMath::IsNearlyEqual(FMath::Abs(Piece->GetRelativeLocation().Y), C.VoieAvantCm * 0.5, 0.01));
			}
		}
		TestEqual(TEXT("Quatre roues du même modèle"), Roues, 4);
	}
	TestEqual(TEXT("13 types de stationnement distincts"), Types.Num(), 13);
	V->bModeleDeRue = false;
	TestTrue(TEXT("Retour au modèle civil détaillé partageant la ligne DVK"), V->ChoisirVoiture(TEXT("car_043")));
	TestEqual(TEXT("La civile détaillée conserve son identité"), V->GetNomCarrosserie(), FString(TEXT("Volute_Sautille")));
	V->Destroy();
	return true;
}

#endif
