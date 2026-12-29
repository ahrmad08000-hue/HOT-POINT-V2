// Copyright Epic Games, Inc. All Rights Reserved.

#include "HotPoint.h"
#include "Modules/ModuleManager.h"

#if WITH_EDITOR
#include "Engine/GameInstance.h"
#include "GameMapsSettings.h"
#include "Misc/AutomationTest.h"
#endif

// Les essais automatiques gardent le GameInstance du moteur. Celui du pack de menus (réglage du projet) écrit des erreurs dès qu'il
// démarre sans vraie fenêtre, et ces erreurs faisaient échouer des essais sans rapport avec lui. Les menus se vérifient en jeu.
class FHotPointModule : public FDefaultGameModuleImpl
{
#if WITH_EDITOR
public:
	virtual void StartupModule() override
	{
		FAutomationTestFramework::Get().PreTestingEvent.AddLambda([this]()
		{
			UGameMapsSettings* Reglages = GetMutableDefault<UGameMapsSettings>();
			AvantEssais = Reglages->GameInstanceClass;
			Reglages->GameInstanceClass = FSoftClassPath(UGameInstance::StaticClass());
		});
		FAutomationTestFramework::Get().PostTestingEvent.AddLambda([this]()
		{
			GetMutableDefault<UGameMapsSettings>()->GameInstanceClass = AvantEssais;
		});
	}

private:
	FSoftClassPath AvantEssais;
#endif
};

IMPLEMENT_PRIMARY_GAME_MODULE( FHotPointModule, HotPoint, "HotPoint" );

DEFINE_LOG_CATEGORY(LogHotPoint)
