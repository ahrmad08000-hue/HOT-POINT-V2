// La boutique du salon (S14 salon, fiche TASKS/TL1-salon-boutique.md ; GAME_DESIGN §7 point 6) : un article par ligne de
// Data/Boutique.csv (arme, munitions, gilet, plaque, soin, outil, voiture), avec son camp, son niveau requis, son prix et sa monnaie
// (argent sale ou propre). Réglages du salon (plafond de valeur, remise en état, départ) : Data/Salon.csv.

#pragma once

#include "CoreMinimal.h"

enum class EHotPointCategorieArticle : uint8
{
	Arme,
	Munitions,
	Gilet,
	Plaque,
	Soin,
	Outil,
	Voiture,
	/** T16 : un accessoire d'arme (Data/Mods.csv) : il se monte à l'atelier, il ne se met pas dans le sac */
	Accessoire,
	Inconnue
};

struct FHotPointArticle
{
	FName Nom;
	EHotPointCategorieArticle Categorie = EHotPointCategorieArticle::Inconnue;
	/** 0 : les deux camps ; 1 : voleurs ; 2 : police */
	uint8 Camp = 0;
	int32 Niveau = 1;
	int32 Prix = 0;
	/** Ce que l'objet compte dans le plafond de valeur emportée (T14) : son prix, sauf les armes de police, au prix du voleur */
	int32 Valeur = 0;
	/** Payé en argent sale (marché noir) ; sinon propre */
	bool bSale = false;
	/** La ligne de l'autre système : Armes.csv, munitions (LEGER, LOURD), Armure.csv, SacObjets.csv, VoituresJouables.csv */
	FName Objet;
	int32 Quantite = 1;
	/** Kit de base : gratuit, illimité, jamais retiré de la réserve */
	bool bKit = false;
	FString NomAffiche;

	bool PourCamp(bool bPolice) const { return Camp == 0 || Camp == (bPolice ? 2 : 1); }
	/** Le niveau demandé à ce camp : pour un policier, au moins celui du grade qui ouvre l'objet (T36 : jumelles, voleur 5, Lieutenant 10) */
	int32 NiveauPour(bool bPolice) const;
};

namespace HotPointBoutique
{
	/** Ce qui se vend aujourd'hui. Les lignes « pret = 0 » (T14) en sont absentes : un objet pas encore construit ne se vend jamais
	 *  (Data/Catalogue/, Salon/HotPointCatalogue.h) */
	const TArray<FHotPointArticle>& Articles();
	const FHotPointArticle* Trouver(FName Nom);
	/** L'article de la voiture de départ (kit) de ce camp */
	const FHotPointArticle* VoitureDeDepart(bool bPolice);
	/** La peinture de la voiture achetée : celle de sa photo du garage (Data/Lobby/PeintureVoitures.csv) ; -1 : au hasard */
	int32 PeintureVoiture(FName Carrosserie);
	/** Une ligne de Data/Salon.csv (Name, valeur) */
	float Reglage(const TCHAR* Nom, float ParDefaut);
	/** Le plafond de valeur emportée à ce niveau (GAME_DESIGN §7 point 3) */
	int32 Plafond(int32 Niveau);
	void Recharger();
	FString NomCategorie(EHotPointCategorieArticle Categorie);
}
