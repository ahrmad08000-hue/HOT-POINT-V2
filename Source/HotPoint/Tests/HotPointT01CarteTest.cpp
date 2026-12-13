// Test automatique de la tâche T01 : la carte L_Quartier_Proto se charge en jeu,
// avec World Partition, au moins 1 voiture et au moins 2 points de départ de joueurs.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointT01
{
	/** Carte créée par la tâche T01 */
	static const TCHAR* QuartierProtoMap = TEXT("/Game/Maps/L_Quartier_Proto");
}

/** Vérifie le contenu de la partie lancée sur L_Quartier_Proto */
DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FHotPointT01VerifierCarteCommand, FAutomationTestBase*, Test);

bool FHotPointT01VerifierCarteCommand::Update()
{
	UWorld* World = AutomationCommon::GetAnyGameWorld();
	if (!Test->TestNotNull(TEXT("Une partie est lancée"), World))
	{
		return true;
	}

	Test->TestTrue(FString::Printf(TEXT("Carte chargée : L_Quartier_Proto (trouvée : %s)"), *World->GetMapName()),
		World->GetMapName().EndsWith(TEXT("L_Quartier_Proto")));
	Test->TestNotNull(TEXT("World Partition actif"), World->GetWorldPartition());

	int32 NombreVoitures = 0;
	// T02z : les voitures posées (anciennes voitures arcade, renvoyées vers la voiture du jeu) sont des AHotPointVoiture
	for (TActorIterator<AHotPointVoiture> It(World); It; ++It)
	{
		++NombreVoitures;
	}

	int32 NombreDeparts = 0;
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		++NombreDeparts;
	}

	Test->TestTrue(FString::Printf(TEXT("Au moins 1 voiture (trouvées : %d)"), NombreVoitures), NombreVoitures >= 1);
	Test->TestTrue(FString::Printf(TEXT("Au moins 2 points de départ (trouvés : %d)"), NombreDeparts), NombreDeparts >= 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT01CarteQuartierProtoTest, "HotPoint.T01.CarteQuartierProto",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT01CarteQuartierProtoTest::RunTest(const FString& Parameters)
{
	// Ouvre la carte dans l'éditeur, puis lance une partie (PIE) et attend qu'elle démarre
	if (!TestTrue(TEXT("Ouverture de la carte"), AutomationOpenMap(HotPointT01::QuartierProtoMap)))
	{
		return false;
	}

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT01VerifierCarteCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
