// L'écouteur d'un joueur : voir HotPointEcouteurSons.h

#include "Sons/HotPointEcouteurSons.h"
#include "Sons/HotPointSonsInteraction.h"

AHotPointEcouteurSons::AHotPointEcouteurSons()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	// vu par son propriétaire seul (le contrôleur du joueur), jamais par les autres : aucun octet chez eux
	bOnlyRelevantToOwner = true;
	bAlwaysRelevant = false;
	SetReplicatingMovement(false);
	// rien à répliquer d'autre que son existence : une mise à jour par seconde suffit (les appels partent sans attendre)
	SetNetUpdateFrequency(1.f);
	// posé par la partie, jamais chargé avec la carte (comme AHotPointObjectif)
	bNetLoadOnClient = false;
	SetCanBeDamaged(false);
	SetActorEnableCollision(false);
}

void AHotPointEcouteurSons::ClientJouer_Implementation(FName Objet, FName Action, FVector_NetQuantize Lieu, bool bActeur)
{
	if (UHotPointSonsInteraction* Sons = UHotPointSonsInteraction::Get(this))
	{
		Sons->JouerIci(Objet, Action, Lieu, bActeur);
	}
}
