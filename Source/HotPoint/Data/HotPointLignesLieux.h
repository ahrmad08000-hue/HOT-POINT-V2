// Les lignes des tableaux des lieux et de la fouille (T06a, fiche TASKS/T06a-lieux-fouille-butin.md, « Les données ») :
//   Data/Lieux.csv      : un lieu par ligne (supérette, maison, armurerie, planque, point d'extraction...) ;
//   Data/TypesLieux.csv : un type de lieu par ligne (ses objectifs, sa hauteur, ses durées, sa recharge) ;
//   Data/Fouille.csv    : une ligne REGLAGES (alarme, barre, taille des objectifs...).
// Le CSV est la source de vérité ; les noms de colonnes sont ceux des champs (ARCHITECTURE.md §6). Aucune logique ici.
//
// Cases vides (lecture d'une Data Table, UE 5.8) : un nombre réel vide vaut 0 (PropertyNumeric.cpp l.141-158) ; un entier vide
// garde la valeur par défaut du champ (l.132-136 : la lecture échoue sans message, DataTableUtils.cpp l.27-80) ; un FName vide
// vaut None. Une colonne qui doit distinguer « vide » de « 0 » (les heures d'ouverture) est donc une chaîne.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointLignesLieux.generated.h"

/** Un lieu (GAME_DESIGN §4) : Data/Lieux.csv. Les colonnes « de jeu » vides prennent la valeur du type (TypesLieux.csv). */
USTRUCT(BlueprintType)
struct FHotPointLigneLieu : public FTableRowBase
{
	GENERATED_BODY()

	/** Le type de lieu : une ligne de TypesLieux.csv (SUPERETTE, MAISON, ARMURERIE, PLANQUE, EXTRACTION...) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	FName type;

	/** La carte où il est posé (L_Quartier_Proto, L_VilleNeuve) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	FName carte;

	/** Le nom affiché sur la plaque et dans les appels radio (« Supérette du city stade ») */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	FString nom_affiche;

	/** Centre du sol du lieu [m], dans le repère de la carte */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	float x_m = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	float y_m = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	float z_m = 0.f;

	/** Rotation autour de la verticale [degrés] : l'ouverture (vitrine, porte) est la face +X locale */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	float lacet_deg = 0.f;

	/** Taille au sol [m] : longueur selon X local, largeur selon Y local */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	float longueur_m = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	float largeur_m = 0.f;

	/** Hauteur des murs [m] ; vide ou 0 : celle du type */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	float hauteur_m = 0.f;

	/** Les objectifs du lieu, séparés par « ; » (CAISSE;COFFRE;RESERVE) ; vide : ceux du type */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	FString objectifs;

	/** Forcer (Maj + E) [s] ; vide ou 0 : la durée du type */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	float fouille_rapide_s = 0.f;

	/** Crocheter (E) [s] ; vide ou 0 : la durée du type */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	float fouille_discrete_s = 0.f;

	/** Recharge du lieu [s] ; vide ou 0 : celle du type */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	float restock_s = 0.f;

	/** Caméras du lieu (session piste) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	int32 cameras = 0;

	/** Policiers IA postés (T07c) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	int32 gardes = 0;

	/** Agents de sécurité civils postés (pnj-civils) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	int32 vigiles = 0;

	/** 1 : un forçage fait sonner le lieu ; 0 : lieu sans alarme (planque, point d'extraction) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	int32 alarme = 1;

	/** 1 : une alarme venue d'ailleurs (bouton du guichetier) ne sonne pas (banque, E5) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	int32 alarme_bouton_muette = 0;

	/** 0 : lieu public ; 1 : tout le lieu est privé ; sinon le nom d'une boîte de Data/Interieurs/Volumes_Interieurs.csv (E6) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	FString zone_privee;

	/** Heures d'ouverture (heures du jeu, décimales) ; les deux vides : toujours ouvert ; égales : toujours fermé (E14) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	FString ouvert_de_h;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	FString ouvert_a_h;

	/** Objectifs disponibles selon l'heure : CAISSE:OUVERT;COFFRE_BUREAU:FERME ; un objectif non cité est toujours disponible */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	FString disponible_si;

	/** Pour un lieu sans boîte (grappe de distributeurs) : le lieu dont il prend le nom et la place ; vide sinon */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	FName porteur;

	/** Cour devant le lieu [m] (commissariat) ; 0 : aucune */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	float cour_longueur_m = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lieu")
	float cour_largeur_m = 0.f;
};

/** Un type de lieu : Data/TypesLieux.csv, une ligne par type (le nom de la ligne est le type) */
USTRUCT(BlueprintType)
struct FHotPointLigneTypeLieu : public FTableRowBase
{
	GENERATED_BODY()

	/** Les objectifs, séparés par « ; » ; vide : aucun point posé (le lieu existe, mais il n'est pas encore braquable) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TypeLieu")
	FString objectifs;

	/** Hauteur des murs [m] (bâtiments de la ville neuve, Tools/ville_neuve/blender/batiments.py) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TypeLieu")
	float hauteur_m = 0.f;

	/** Forcer (Maj + E) [s] ; 0 : on ne force pas ici */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TypeLieu")
	float fouille_rapide_s = 0.f;

	/** Crocheter (E) [s] ; 0 : on ne crochète pas ici */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TypeLieu")
	float fouille_discrete_s = 0.f;

	/** Recharge [s] (GAME_DESIGN §4 : 10 min) ; 0 : rien à recharger */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TypeLieu")
	float restock_s = 0.f;

	/** Niveau du joueur requis pour fouiller (version 1 ; 0 au prototype) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TypeLieu")
	int32 niveau_requis = 0;

	/** Types d'objectifs que le gérant braqué remet (E19), séparés par « ; » ; vide : aucun */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TypeLieu")
	FString braquage_ouvre;

	/** La session qui écrit le butin de ce type (fouille, banque, commerces, grands-coups...) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TypeLieu")
	FName butin_ecrit_par;
};

/** Les réglages de la fouille : Data/Fouille.csv, une seule ligne REGLAGES */
USTRUCT(BlueprintType)
struct FHotPointLigneFouille : public FTableRowBase
{
	GENERATED_BODY()

	/** L'alarme d'un lieu sonne ce temps [s] (R7 : 3 min) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float alarme_duree_s = 180.f;

	/** On l'entend jusqu'à cette distance [m] (R7 : GTA Online) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float alarme_portee_m = 100.f;

	/** La barre d'un fouilleur se voit jusqu'à cette distance [m] (R10, Q2) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float barre_vue_m = 20.f;

	/** Taille d'un objectif gris [m] (R11) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float objectif_longueur_m = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float objectif_largeur_m = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float objectif_hauteur_m = 1.f;

	/** Écart minimal entre deux objectifs [m] (R11) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float objectif_ecart_m = 1.5f;

	/** Contrôle des planques, du « dedans » et de la vue de la police, toutes les ... [s] (R14) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float test_positions_s = 0.5f;

	/** Le pied-de-biche fait forcer plus vite [%] (R20, version 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float pied_de_biche_bonus_pct = 25.f;

	/** Les actes de crime qui font remettre un objectif au bandit (E19), séparés par « ; » */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	FString actes_remise;

	/** Butin d'un braquage en plus de celui d'une fouille [%] (Q7 = A : 0) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float braquage_bonus_pct = 0.f;

	/** Lieux gris (J1) : largeur de l'ouverture au milieu de la façade [m] (une porte double de commerce, E1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float ouverture_m = 3.f;

	/** Lieux gris : épaisseur des murs [m] (une cloison de parpaing, E1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float mur_epaisseur_m = 0.2f;

	/** Lieux gris : épaisseur du sol [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float sol_epaisseur_m = 0.1f;

	/** Mesures : policiers comptés à moins de cette distance [m] (l'étiquette rouge d'un policier joueur, GAME_DESIGN §8 ; E15) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fouille")
	float mesure_police_m = 50.f;
};
