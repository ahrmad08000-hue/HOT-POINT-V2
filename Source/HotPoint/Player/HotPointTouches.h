// POINT CHAUD : LES TOUCHES DU JOUEUR À PIED, rangées chez nous (15/11 ; décision du créateur du 14/11 : son pack de menus pour les
// réglages, une seule source pour les valeurs).
//
// Le pack du joueur (RPG_Engine) range plusieurs actions sur une même touche (MAJ : courir, élan, élan en l'air ; R : recharger,
// utiliser vite, tourner un objet...). Changer « une action » n'a donc pas de sens pour le joueur : on change UNE FONCTION, c'est-à-dire
// une touche et tout ce que le pack y a mis. Chaque fonction a sa touche d'origine ; le choix du joueur est enregistré dans
// GameUserSettings.ini ([HotPoint.Touches]) et appliqué EN MÉMOIRE aux entrées du pack (son asset n'est jamais réécrit).
//
// Règles (paquet « input-systems », jeux de référence : Warzone, ARC Raiders) : une touche prise par une autre fonction est ÉCHANGÉE,
// jamais partagée ; ÉCHAP n'est pas modifiable (le chemin vers le menu ne se perd pas) ; remise aux touches d'origine en un bouton ;
// les touches sont rangées par leur PLACE sur le clavier (Player/HotPointClavier.h : ZQSD sur un AZERTY = WASD) et affichées avec la
// lettre du clavier du joueur.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class APlayerController;
class UWorld;

struct FHotPointFonctionTouche
{
	/** Nom court, sans accent : clé du fichier de réglages et nom de la barre du menu (« HP_Touche_<Cle> ») */
	FName Cle;
	/** Touche d'origine, par sa place sur un clavier QWERTY */
	FKey Defaut;
	/** Touche acceptée en plus tant que la fonction garde sa touche d'origine (rangée du haut d'un AZERTY : « & » pour 1, « é » pour 2) */
	FKey Secours;
	/** Vrai : la touche est dans les entrées du pack ; faux : lue par notre code (armes 1 et 2, vue) */
	bool bEntreesDuPack = true;
};

namespace HotPointTouches
{
	const TArray<FHotPointFonctionTouche>& Fonctions();
	const FHotPointFonctionTouche* Trouver(FName Fonction);

	/** La touche en service pour cette fonction (par sa place) */
	FKey Touche(FName Fonction);

	/**
	 * Donne une touche à une fonction. Si une autre fonction l'avait, elle reçoit l'ancienne touche de celle-ci (échange) et son nom
	 * est rendu dans Echangee. Faux si la touche est refusée (invalide, ÉCHAP).
	 */
	bool Changer(FName Fonction, const FKey& Nouvelle, FName* Echangee = nullptr);

	/** Toutes les fonctions reprennent leur touche d'origine */
	void Reinitialiser();

	/** Toutes les touches en service (pour mémoriser et remettre pendant un essai) */
	TMap<FName, FKey> Toutes();
	void Remettre(const TMap<FName, FKey>& Touches);

	void Enregistrer();

	/** Applique les touches en service aux entrées du pack du joueur local (en mémoire) ; à refaire après chaque changement */
	void AppliquerAuJoueur(const UWorld* Monde);

	/** Pour les fonctions lues par notre code : la touche vient d'être pressée */
	bool JustePressee(const APlayerController* PC, FName Fonction);

	/** La touche reçue de l'interface (lettre du clavier du joueur) ramenée à sa place : « Z » d'un AZERTY devient W */
	FKey ParPlace(const FKey& Recue);

	/** Ce qu'on écrit au joueur pour cette touche : la lettre de SON clavier, en français pour les touches nommées */
	FString Etiquette(const FKey& Touche);

	/** Adapte uniquement les raccourcis des invites de jeu, sans modifier les noms ni le texte de la cible. */
	FString InviteAction(const FString& Texte);
}
