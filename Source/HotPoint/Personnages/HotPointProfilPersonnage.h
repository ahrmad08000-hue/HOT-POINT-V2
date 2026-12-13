// Personnalisation des joueurs (TP1) : le choix enregistré du joueur (prototype : sur son PC ; version 1 : Nakama, écrit par le
// serveur seulement, GAME_DESIGN.md §12). Au retour, le client renvoie ce choix au serveur, qui le vérifie comme un nouveau.
//
// Emplacement : « ProfilPersonnage », suivi de -ProfilPersonnage=<nom> sur la ligne de commande (deux joueurs sur le même PC,
// lanceur Tools/personnages/Essayer_personnages.bat) ou du numéro de l'instance quand on joue dans l'éditeur.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "HotPointProfilPersonnage.generated.h"

class UWorld;

UCLASS()
class UHotPointProfilPersonnage : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 Version = 1;

	UPROPERTY()
	FHotPointApparence Apparence;

	/** Le nom de l'emplacement d'enregistrement du joueur de ce monde */
	static FString Emplacement(const UWorld* Monde);

	/** L'emplacement d'une instance de jeu dans l'éditeur (tests : effacer avant de jouer) */
	static FString EmplacementEditeur(int32 Instance);

	/** Lit le choix enregistré ; faux s'il n'y en a pas */
	static bool Charger(const UWorld* Monde, FHotPointApparence& ApparenceOut);
	static bool Enregistrer(const UWorld* Monde, const FHotPointApparence& Apparence);
	static bool EnregistrerDans(const FString& Nom, const FHotPointApparence& Apparence);

	/** Efface le choix enregistré (commande HotPoint.Personnage.Recreer) */
	static void Effacer(const UWorld* Monde);
};
