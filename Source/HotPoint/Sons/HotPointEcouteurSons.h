// L'écouteur d'un joueur (S7) : un petit acteur posé par le serveur pour chaque contrôleur de joueur (propriétaire), vu par lui
// seul (bOnlyRelevantToOwner, Actor.h). Il porte l'unique appel réseau des sons d'interaction : ClientJouer, du serveur vers ce
// joueur, pour un son d'événement que le serveur a décidé (HotPointSons::JouerPourTous) et qu'il n'envoie qu'aux joueurs à portée.
// Aucun appel du client vers le serveur : un client ne peut faire entendre aucun son aux autres.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "HotPointEcouteurSons.generated.h"

UCLASS(NotPlaceable, NotBlueprintable, Transient)
class HOTPOINT_API AHotPointEcouteurSons : public AActor
{
	GENERATED_BODY()

public:
	AHotPointEcouteurSons();

	/** Serveur → ce joueur : joue « Objet.Action » au lieu donné (non fiable : un son perdu n'est pas renvoyé, comme un effet) */
	UFUNCTION(Client, Unreliable)
	void ClientJouer(FName Objet, FName Action, FVector_NetQuantize Lieu, bool bActeur);
};
