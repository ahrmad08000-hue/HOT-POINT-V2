// Lancement d'une partie dans l'éditeur (PIE) pour nos essais automatiques.
//
// Pourquoi ce fichier : en Unreal 5.9, FStartPIEForAutomationCommand
// (Engine/Source/Editor/UnrealEd/Public/Tests/AutomationEditorCommon.h:312) est déclarée sans UNREALED_API :
// le moteur installé ne l'exporte pas, et nos essais ne se lient plus (LNK2001).
// Cette classe reprend son comportement 5.9 (AutomationEditorCommon.cpp:1197-1340) avec les seules fonctions
// exportées : GEditor->RequestPlaySession, FEditorDelegates, AutomationCommon::GetAnyGameWorld (ENGINE_API),
// UAutomationTestSettings::PIEStartTimeoutSeconds. À retirer si Epic exporte de nouveau la classe.
#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "Editor.h"
#include "Misc/AutomationTest.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationTestSettings.h"
#include "GameFramework/GameStateBase.h"
#include "Engine/World.h"

class FHotPointDemarrerPIE : public IAutomationLatentCommand
{
public:
	explicit FHotPointDemarrerPIE(FRequestPlaySessionParams InParametres)
		: Parametres(MoveTemp(InParametres))
	{
		FEditorDelegates::PostPIEStarted.AddRaw(this, &FHotPointDemarrerPIE::QuandPIEDemarree);
		FEditorDelegates::EndPIE.AddRaw(this, &FHotPointDemarrerPIE::QuandPIEFinie);
	}

	virtual ~FHotPointDemarrerPIE() override
	{
		FEditorDelegates::PostPIEStarted.RemoveAll(this);
		FEditorDelegates::EndPIE.RemoveAll(this);
		// Équilibre le AddToRoot() fait par l'essai sur ses réglages de jeu, comme le moteur.
		if (ULevelEditorPlaySettings* Reglages = Parametres.EditorPlaySettings.Get())
		{
			Reglages->RemoveFromRoot();
		}
	}

	virtual bool Update() override
	{
		if (!bDemandee)
		{
			bDemandee = true;
			GEditor->RequestPlaySession(Parametres);
			GEditor->StartQueuedPlaySessionRequest();
			return false;
		}

		const float Limite = FMath::Max(GetDefault<UAutomationTestSettings>()->PIEStartTimeoutSeconds, 1.0f);

		if (bDemarree)
		{
			if (bFinie)
			{
				Erreur(TEXT("HotPointDemarrerPIE : la partie s'est arrêtée avant que le monde soit prêt."));
				return true;
			}
			if (UWorld* Monde = AutomationCommon::GetAnyGameWorld(); Monde && Monde->AreActorsInitialized())
			{
				if (const AGameStateBase* Etat = Monde->GetGameState(); Etat && Etat->HasMatchStarted())
				{
					return true;
				}
			}
			if (GetCurrentRunTime() > Limite)
			{
				Erreur(FString::Printf(TEXT("HotPointDemarrerPIE : monde pas prêt après %.0f s."), GetCurrentRunTime()));
				return true;
			}
			return false;
		}

		if (bFinie)
		{
			Erreur(TEXT("HotPointDemarrerPIE : la partie n'a pas démarré (Blueprint en erreur ou autre échec)."));
			return true;
		}
		if (GetCurrentRunTime() > Limite)
		{
			Erreur(FString::Printf(TEXT("HotPointDemarrerPIE : la partie n'a pas démarré après %.0f s."), GetCurrentRunTime()));
			return true;
		}
		return false;
	}

private:
	void QuandPIEDemarree(const bool) { bDemarree = true; }
	void QuandPIEFinie(const bool) { bFinie = true; }

	static void Erreur(const FString& Texte)
	{
		if (FAutomationTestBase* Essai = FAutomationTestFramework::Get().GetCurrentTest())
		{
			Essai->AddError(Texte);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("%s"), *Texte);
		}
	}

	FRequestPlaySessionParams Parametres;
	bool bDemandee = false;
	bool bDemarree = false;
	bool bFinie = false;
};

#endif // WITH_EDITOR
