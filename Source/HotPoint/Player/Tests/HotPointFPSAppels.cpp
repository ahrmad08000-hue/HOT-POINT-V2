#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR
#include "Reseau/HotPointPiloteReseau.h"
#include "GameFramework/Character.h"
#include "Engine/BlueprintGeneratedClass.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointFPSAppels, "HotPoint.JoueurPack.FPS.Appels",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointFPSAppels::RunTest(const FString& Parameters)
{
	struct FEntree { const TCHAR* Chemin; int32 Nombre; };
	const FEntree Classes[] = {
		{ TEXT("BP_BaseCharacter"), 33 },
		{ TEXT("GameModes/PC_Controller_MP"), 2 },
		{ TEXT("GameModes/GS_GameStateBase"), 1 },
		{ TEXT("AI/BP_Enemy"), 1 }
	};
	for (const FEntree& E : Classes)
	{
		const FString Objet = FString(TEXT("/Game/MultiplayerFPSKIT/Blueprints/")) + E.Chemin;
		const FString Chemin = Objet + TEXT(".") + FPaths::GetCleanFilename(Objet) + TEXT("_C");
		const UClass* Classe = LoadClass<UObject>(nullptr, *Chemin);
		if (!TestNotNull(Chemin, Classe)) { continue; }
		int32 Nombre = 0;
		for (TFieldIterator<UFunction> It(Classe, EFieldIterationFlags::None); It; ++It)
		{
			if (!It->HasAnyFunctionFlags(FUNC_NetServer)) { continue; }
			++Nombre;
			TestEqual(It->GetPathName(), HotPointPortesPack::Decider(*It), EHotPointPortePack::Refusee);
			TestEqual(It->GetName(), HotPointPortesPack::DeciderFerme(*It), EHotPointPortePack::Refusee);
		}
		AddInfo(FString::Printf(TEXT("FPS %s : %d appels serveur contrôlés"), E.Chemin, Nombre));
		TestEqual(Chemin, Nombre, E.Nombre);
	}
	const UFunction* Mouvement = ACharacter::StaticClass()->FindFunctionByName(TEXT("ServerMovePacked"));
	if (TestNotNull(TEXT("Mouvement natif"), Mouvement))
	{
		TestEqual(TEXT("Simulation du serveur préservée"), HotPointPortesPack::Decider(Mouvement), EHotPointPortePack::HorsPack);
	}
	return true;
}
#endif
