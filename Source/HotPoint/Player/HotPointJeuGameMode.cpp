// Mode de jeu du prototype : voir HotPointJeuGameMode.h

#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Player/HotPointJoueurFPS.h"
#include "HotPoint.h"
#include "Misc/CommandLine.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointControleurJoueur.h"
#include "Police/HotPointCommissariat.h"
#include "Police/HotPointPolice.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Salon/HotPointLobby.h"

AHotPointJeuGameMode::AHotPointJeuGameMode()
{
	PlayerControllerClass = AHotPointControleurJoueur::StaticClass();
	DefaultPawnClass = AHotPointPersonnage::StaticClass();
	PlayerStateClass = AHotPointEtatJoueur::StaticClass();
}

void AHotPointJeuGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	// AHotPointModeFPS fait ce choix lui-même ; ici c'est le réglage de la carte (jeu fabriqué, serveur, « jouer » de l'éditeur)
	if (GetClass() != StaticClass() || GIsAutomationTesting || FParse::Param(FCommandLine::Get(), TEXT("AncienJoueur")))
	{
		return;
	}
	FString Refus;
	if (!HotPointChoisirJoueurFPS(*this, Refus))
	{
		DefaultPawnClass = AHotPointPersonnage::StaticClass();
		UE_LOG(LogHotPoint, Error, TEXT("%s : ancien joueur gardé"), *Refus);
	}
}

void AHotPointJeuGameMode::RestartPlayer(AController* NouveauJoueur)
{
	// TL3 : tant qu'il est au lobby, le joueur n'a pas de personnage en ville
	if (UHotPointLobby::Retient(NouveauJoueur))
	{
		return;
	}
	// T08c E11 : un agent IA ne réapparaît jamais au point de départ de la carte
	if (UHotPointPolice* Police = UHotPointPolice::Get(this))
	{
		if (Police->ServeurRemplacerAgent(NouveauJoueur))
		{
			return;
		}
	}
	// T08c E2 et E3 : un policier humain (ré)apparaît au commissariat, protégé
	const AHotPointEtatJoueur* Etat = NouveauJoueur ? NouveauJoueur->GetPlayerState<AHotPointEtatJoueur>() : nullptr;
	UHotPointCommissariat* Commissariat = UHotPointCommissariat::Get(this);
	FTransform Point;
	if (Etat && NouveauJoueur->IsPlayerController() && Etat->GetEquipe() == EHotPointEquipe::Police && Commissariat && Commissariat->ChoisirReapparition(Point))
	{
		RestartPlayerAtTransform(NouveauJoueur, Point);
		if (APawn* Pion = NouveauJoueur->GetPawn())
		{
			Commissariat->ServeurProteger(Pion);
			return;
		}
		// l'apparition au commissariat a échoué (point bloqué) : le choix du moteur, pour ne jamais laisser un policier sans personnage
	}
	Super::RestartPlayer(NouveauJoueur);
}
