// 07.8 à 07.10 (06/12, session Développement ; méthode : TASKS/PRODUCTION-AAA/07_interface-son-sensation.md, partie (m)) :
// ce que la carte d'état du corps affiche chez le joueur local (à terre, plaqué, menotté, un geste sur lui). Rempli par
// UHotPointATerrePack à partir de valeurs répliquées (le serveur décide), dessiné par l'interface de jeu (HotPointInterfaceJeu).
#pragma once

#include "CoreMinimal.h"

enum class EHotPointEtatCorpsEcran : uint8
{
	Aucun,
	ATerre,
	Plaque,
	Menotte,
	/** T133 : en cellule au commissariat (la peine, ou un complice qui force la grille) */
	Cellule,
	/** Un autre agit sur moi : relève, menottage, délivrance */
	Geste,
	/** Mort ou arrêté : la carte de fin de vie prend le relais (lot 07 n° 20) */
	Fini,
};

struct FHotPointEcranCorps
{
	EHotPointEtatCorpsEcran Etat = EHotPointEtatCorpsEcran::Aucun;
	/** « À TERRE », « MENOTTÉ »… */
	FString Titre;
	/** Le compte à rebours écrit (« 2:12 ») ; vide sans compte à rebours */
	FString Compteur;
	/** L'anneau d'or : ce qui reste, de 1 à 0 ; négatif : pas d'anneau */
	float Anneau = -1.f;
	/** Une ou deux lignes d'aide */
	FString Aide;
	FString Aide2;
	/** La touche et l'action (« X », « maintenir 3 s : abandonner ») ; vide : pas d'action */
	FString Touche;
	FString Action;
	/** L'action est interdite pour l'instant : la raison (« dans 0:12 », « Policier trop proche ») */
	FString RaisonGrisee;
	/** Le geste maintenu en cours, de 0 à 1 ; négatif : aucun */
	float ActionAvancee = -1.f;

	bool EstActif() const { return Etat != EHotPointEtatCorpsEcran::Aucun; }
};

/** 07.10 : une étiquette au-dessus d'un personnage à terre ou menotté (déjà projetée à l'écran, en pixels de l'écran) */
struct FHotPointEtiquetteCorps
{
	FVector2f Position = FVector2f::ZeroVector;
	FString Texte;
	float DistanceM = 0.f;
	bool bAllie = false;
	bool bMenotte = false;
};
