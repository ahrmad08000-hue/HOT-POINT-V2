// Outils communs des essais de l'atelier B (HotPoint.TR1.*) : un monde de jeu fabriqué par le code, sans carte ni image, où le service de
// la partie est créé comme dans le jeu (UWorld::CreateWorld, Engine/World.h), et des joueurs sans personnage (contrôleur + état).

#pragma once

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/DefaultPawn.h"
#include "Partie/Filieres/HotPointFilieres.h"
#include "Partie/HotPointDepartsExtraction.h"
#include "Partie/HotPointPartie.h"

#include "Misc/AutomationTest.h"

/**
 * Base des essais TR1 : les erreurs de chargement de contenu (paquets absents ou en pointeur Git LFS dans l'atelier B, qui ne télécharge
 * pas les packs : les tenues que l'état-major des forces précharge au départ de chaque monde, par exemple) ne comptent pas. Nos systèmes
 * écrivent dans LogHotPoint, qui reste capté ; les vérifications de l'essai (TestTrue…) comptent toujours.
 */
class FHotPointTR1Test : public FAutomationTestBase
{
public:
	FHotPointTR1Test(const FString& InName, const bool bInComplexTask) : FAutomationTestBase(InName, bInComplexTask) {}

	virtual bool ShouldCaptureLogCategory(const FName& Category) const override
	{
		static const TSet<FName> Contenu = { TEXT("LoadErrors"), TEXT("LogLinker"), TEXT("LogStreaming"), TEXT("LogUObjectGlobals"), TEXT("LogPackageName"), TEXT("LogAssetRegistry") };
		return !Contenu.Contains(Category);
	}
};

namespace HotPointTR1
{
	/** Un monde de jeu d'essai (serveur sans réseau : NM_Standalone, qui décide comme un serveur) */
	class FMonde
	{
	public:
		UWorld* Monde = nullptr;

		/** ViesVoleur : vies imposées au voleur (HotPoint.Vies.VoleurEssai). Les essais écrits avant la règle du 10/12 (GD §9 bis : une seule
		 *  vie au voleur, puis réanimation) éprouvent d'autres mécanismes (retour, déconnexion, bilan) avec 4 vies : c'est le défaut ;
		 *  les essais des vies et de la réanimation passent 0 (la table, Partie.csv). */
		explicit FMonde(const TCHAR* Nom = TEXT("TR1_Essai"), int32 ViesVoleur = 4)
		{
			if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Vies.VoleurEssai")))
			{
				C->Set(ViesVoleur, ECVF_SetByCode);
			}
			// T01 : les départs de la section 1 (façon GD1, allumée par la table) se taisent dans ces essais, qui ouvrent leurs points eux-mêmes ;
			// l'essai des départs (HotPoint.TR1.Departs) les rallume
			UHotPointDepartsExtraction::ForcerActive(false);
			// T79 : le fourgon, les navettes et la commission aussi ; HotPoint.T79 les rallume
			UHotPointFilieres::ForcerActives(false);
			Monde = UWorld::CreateWorld(EWorldType::Game, false, FName(Nom));
			FWorldContext& Contexte = GEngine->CreateNewWorldContext(EWorldType::Game);
			Contexte.SetCurrentWorld(Monde);
			Monde->InitializeActorsForPlay(FURL());
			Monde->BeginPlay();
			// sans mode de jeu, personne ne donne le départ aux acteurs : on le donne (AWorldSettings::NotifyBeginPlay, WorldSettings.h)
			if (AWorldSettings* Reglages = Monde->GetWorldSettings())
			{
				Reglages->NotifyBeginPlay();
			}
		}

		~FMonde()
		{
			UHotPointDepartsExtraction::ForcerActive(TOptional<bool>());
			UHotPointFilieres::ForcerActives(TOptional<bool>());
			if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Vies.VoleurEssai")))
			{
				C->Set(0, ECVF_SetByCode);
			}
			if (Monde)
			{
				GEngine->DestroyWorldContext(Monde);
				Monde->DestroyWorld(false);
			}
		}

		UHotPointPartie* Partie() const { return UHotPointPartie::Get(Monde); }

		/** Un joueur inscrit, de ce camp (Aucune : sans camp) */
		APlayerState* Joueur(EHotPointEquipe Camp, const TCHAR* Nom)
		{
			APlayerController* PC = Monde->SpawnActor<APlayerController>();
			APlayerState* PS = Monde->SpawnActor<APlayerState>();
			PS->SetOwner(PC);
			PS->SetPlayerName(Nom);
			PC->PlayerState = PS;
			Partie()->ServeurInscrire(PC);
			if (Camp != EHotPointEquipe::Aucune)
			{
				Partie()->ServeurDefinirCamp(PS, Camp);
			}
			return PS;
		}

		/** Fait avancer la partie de Secondes, par pas de Pas */
		void Passer(float Secondes, float Pas = 0.25f)
		{
			for (float T = 0.f; T < Secondes - 1e-4f; T += Pas)
			{
				Partie()->ServeurAvancer(FMath::Min(Pas, Secondes - T));
			}
		}
	};
}

#endif
