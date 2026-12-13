// Personnalisation des joueurs (TP1) : pose le composant d'apparence sur l'état de chaque joueur qui arrive.
//
// Sur le serveur, à l'arrivée d'un joueur (FGameModeEvents::OnGameModePostLoginEvent, GameModeBase.h:655), le composant
// UHotPointApparenceEtat est créé sur son état (APlayerState) et envoyé à tous les clients avec lui. Ainsi aucun fichier d'une
// autre session n'est modifié (mode de jeu, état du joueur, personnage). Les policiers IA n'en ont pas (ils n'arrivent pas).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "HotPointPersonnagesSousSysteme.generated.h"

class AGameModeBase;
class APlayerController;
class APlayerState;
class UHotPointApparenceEtat;

UCLASS()
class UHotPointPersonnagesSousSysteme : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Serveur : le composant d'apparence de cet état de joueur, créé s'il manque ; un joueur revenu retrouve son choix */
	static UHotPointApparenceEtat* AjouterA(APlayerState* Etat);

	/** Serveur : retient le choix accepté de ce joueur pour toute la partie (par son identifiant unique) */
	static void Retenir(APlayerState* Etat, const FHotPointApparence& Choix);

	//~ Begin UWorldSubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End UWorldSubsystem interface

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type TypeMonde) const override;

private:
	void QuandJoueurArrive(AGameModeBase* Mode, APlayerController* Joueur);

	FDelegateHandle PoigneeArrivee;

	/** Les choix acceptés, par identifiant unique de joueur (en mémoire : la version 1 les gardera sur Nakama) */
	TMap<FString, FHotPointApparence> Choisis;

	static FString CleDe(const APlayerState* Etat);
};
