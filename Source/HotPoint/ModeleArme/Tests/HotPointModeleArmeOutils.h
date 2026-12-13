// Outils des essais du modèle d'arme (autonomes : rien de Partie/, pour entrer seuls dans l'atelier A).
//   - FHotPointModeleArmeTest : base des essais ; les erreurs de CHARGEMENT de contenu (paquets absents de l'atelier B, préchargements
//     d'autres systèmes au départ d'un monde) ne comptent pas ; nos journaux (LogHotPoint) et les vérifications comptent toujours.
//   - FMondeArme : un monde de jeu fabriqué par le code (UWorld::CreateWorld), avec le départ donné aux acteurs
//     (AWorldSettings::NotifyBeginPlay), sans carte ni image.

#pragma once

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"

class FHotPointModeleArmeTest : public FAutomationTestBase
{
public:
	FHotPointModeleArmeTest(const FString& InName, const bool bInComplexTask) : FAutomationTestBase(InName, bInComplexTask) {}

	virtual bool ShouldCaptureLogCategory(const FName& Category) const override
	{
		static const TSet<FName> Contenu = { TEXT("LoadErrors"), TEXT("LogLinker"), TEXT("LogStreaming"), TEXT("LogUObjectGlobals"), TEXT("LogPackageName"), TEXT("LogAssetRegistry") };
		return !Contenu.Contains(Category);
	}
};

namespace HotPointModeleArmeEssai
{
	class FMondeArme
	{
	public:
		UWorld* Monde = nullptr;

		FMondeArme()
		{
			Monde = UWorld::CreateWorld(EWorldType::Game, false, FName(TEXT("ModeleArme_Essai")));
			FWorldContext& Contexte = GEngine->CreateNewWorldContext(EWorldType::Game);
			Contexte.SetCurrentWorld(Monde);
			Monde->InitializeActorsForPlay(FURL());
			Monde->BeginPlay();
			if (AWorldSettings* Reglages = Monde->GetWorldSettings())
			{
				Reglages->NotifyBeginPlay();
			}
		}

		~FMondeArme()
		{
			if (Monde)
			{
				GEngine->DestroyWorldContext(Monde);
				Monde->DestroyWorld(false);
			}
		}
	};
}

#endif
