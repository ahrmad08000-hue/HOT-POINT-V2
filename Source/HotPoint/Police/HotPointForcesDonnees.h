// Les forces de l'ordre (sous-session S10, fiches TASKS/T07s-swat-militaires.md et TASKS/T08c-commissariat.md ; GAME_DESIGN §1 et §3) :
// les données. Source de vérité : les CSV de Data/ ; tables livrées /Game/Police/Donnees/DT_* (Atelier.CreerTablesPolice).
//   Data/PoliceForces.csv       : une ligne par force IA (POLICE, SWAT, MILITAIRE) : nombre, vue, heure d'entrée, arrestation au contact
//   Data/PoliceTenues.csv       : les tenues de chaque force : pièces fixes, puis un couvre-chef, un visage et des lunettes tirés au sort
//   Data/PolicePieces.csv       : les pièces (packs Modular_Police et Soldier_03, ou les copies de TP1), leur emplacement, leur teinte
//   Data/PoliceCommissariat.csv : le commissariat (réapparition, protection, voitures de la cour, armoire)
//   Data/PoliceCommissariat_Points.csv : les points du commissariat, dans le repère du mur de la cour (porte du vestiaire)
// Les corps nus, les cheveux, les barbes et les 8 teintes de peau sont ceux des joueurs (TP1, Data/Personnages) : une seule palette.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointForcesDonnees.generated.h"

class FHotPointTableCsv;

/** Les trois forces IA (GAME_DESIGN §3, « Police, SWAT et militaires ») ; la police jouable s'habille avec TP1 */
UENUM()
enum class EHotPointForce : uint8
{
	Aucune,
	Police,
	Swat,
	Militaire
};

/** Une force IA : Data/PoliceForces.csv (lignes POLICE, SWAT, MILITAIRE) */
USTRUCT(BlueprintType)
struct FHotPointLigneForce : public FTableRowBase
{
	GENERATED_BODY()

	/** Ses tenues (lignes de PoliceTenues.csv), séparées par « | » ; tirées au sort selon leur poids */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	FString tenues;

	/** Police : l'arme en main par palier de chaleur (1 à 4), séparées par « | » ; elle suit la chaleur (GAME_DESIGN §5) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	FString armes_paliers;

	/** Les autres forces : l'arme en main, tirée au sort parmi celles-ci (lignes de Data/Armes.csv) ; le pistolet reste à l'étui */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	FString armes;

	/** Vitesse de marche [cm/s] ; 0 : celle de Police.csv */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float marche_cm_s = 0.f;

	/** Portée [m] et angle [degrés] de la vue ; 0 : ceux de Police.csv */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float vue_distance_m = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float vue_angle_deg = 0.f;

	/** Apparition hors de vue, entre ces deux distances du centre de la zone (ou du joueur visé) [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float apparition_min_m = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float apparition_max_m = 150.f;

	/** Jamais plus près que cela d'un joueur visé (on n'apparaît pas sous son nez) [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float apparition_loin_m = 40.f;

	/** Un à la fois, toutes les… [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float apparition_intervalle_s = 3.f;

	/** Au plus en même temps, hors assaut */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	int32 max = 0;

	/** Au plus en même temps pendant l'assaut final (de entree_partie_s à la fin) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	int32 max_assaut = 0;

	/** Combien par voleur recherché au palier 3, puis au palier 4 (SWAT, GAME_DESIGN §3) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	int32 par_recherche_palier_3 = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	int32 par_recherche_palier_4 = 0;

	/** Pendant l'assaut final ou le bouclage : combien par joueur visé (voleur pour les SWAT ; tout joueur libre pour les militaires) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	int32 par_joueur = 0;

	/** Heure de partie où la force entre en masse [s] (SWAT : assaut à 40:00 ; militaires : 44:00) ; 0 : jamais en masse */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float entree_partie_s = 0.f;

	/** Heure de partie de la fin [s] (militaires : 45:00, tout joueur encore libre est arrêté) ; 0 : sans fin */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float fin_partie_s = 0.f;

	/** Annoncée à tous tant de secondes avant son entrée (sirène d'état d'urgence à 35:00 pour l'assaut) ; 0 : sans annonce */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float annonce_s = 0.f;

	/** Pendant l'assaut : renforts toutes les… [s] (les morts et les retirés sont remplacés par vagues, comme Payday 2) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float renfort_s = 0.f;

	/** Départ après la perte de la piste [s] (SWAT : 90 s, GAME_DESIGN §3) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float retrait_s = 0.f;

	/** Arrestation au contact (militaires, GAME_DESIGN §1) : à moins de cette distance [m]… */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float arret_distance_m = 0.f;

	/** …pendant cette durée sans interruption [s] ; 0 : cette force n'arrête pas au contact */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	float arret_duree_s = 0.f;

	/** Arrête aussi les policiers (militaires : « voleurs comme policiers ») */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	int32 arrete_police = 0;

	/** 1 : aucun dégât ne compte (militaires : « ne peuvent pas être vaincus ») */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Force")
	int32 intouchable = 0;

	/** Lot A (13/11) : tireurs au plus sur un même recherché « armé » (jetons d'attaque de Narrative Pro) ; 0 : cette force ne tire pas */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	int32 combat_tireurs_par_cible = 0;

	/** Un jeton se garde au plus ce temps [s], puis il est rendu (un autre tire) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	float combat_jeton_s = 0.f;

	/** Après avoir rendu un jeton, temps avant d'en redemander un [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	float combat_repos_s = 0.f;

	/** Un agent vole le jeton du tireur le plus loin s'il est plus près que lui de cette part (0,3 : 30 % plus près) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	float combat_vol_part = 0.f;

	/** Erreur de visée de l'agent [deg] (cône), en plus de la dispersion de l'arme (S8) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	float combat_erreur_deg = 0.f;

	/** Erreur de visée en plus par m/s de la cible [deg] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	float combat_erreur_vitesse_deg = 0.f;

	/** Tirs d'une rafale, au moins */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	int32 combat_rafale_min = 1;

	/** Tirs d'une rafale, au plus */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	int32 combat_rafale_max = 1;

	/** Pause entre deux rafales [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	float combat_pause_s = 0.f;

	/** Distance de tir voulue, au moins [m] (plus près : il recule à couvert) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	float combat_distance_min_m = 0.f;

	/** Distance de tir voulue, au plus [m] (plus loin : il avance) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	float combat_distance_max_m = 0.f;

	/** Rayon où chercher une couverture autour de soi [m] ; 0 : jamais à couvert */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	float couverture_rayon_m = 0.f;

	/** Vitesse de course en poursuite ou au combat [cm/s] ; 0 : sa marche */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	float course_cm_s = 0.f;

	/** Le nom de la ligne (rempli à la lecture ; pas une colonne) */
	FName Nom;
};

/** Une tenue d'une force : Data/PoliceTenues.csv. Nommée par ce qu'on voit, jamais par une origine (GAME_DESIGN §13) */
USTRUCT(BlueprintType)
struct FHotPointLigneTenueForce : public FTableRowBase
{
	GENERATED_BODY()

	/** POLICE, SWAT ou MILITAIRE */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	FName force;

	/** Les pièces toujours portées (lignes de PolicePieces.csv), séparées par « | » */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	FString pieces;

	/** Le couvre-chef, tiré au sort parmi ceux-ci (« - » : tête nue) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	FString tetes;

	/** Le visage (cagoule, masque à gaz), tiré au sort (« - » : visage nu) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	FString visages;

	/** Les lunettes, tirées au sort (« - » : sans) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	FString yeux;

	/** Les coupes permises (lignes de Data/Personnages/Pieces.csv, emplacement Cheveux ; « - » : crâne rasé), tirées au sort */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	FString coupes;

	/** Les barbes permises (lignes de Data/Personnages/Pieces.csv, emplacement Barbe), tirées au sort quand il y a une barbe */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	FString barbes;

	/** Part des personnages qui ont une barbe (si rien ne la cache), de 0 à 1 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	float barbe = 0.f;

	/** Poids du tirage parmi les tenues de la force */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	int32 poids = 1;

	/** Ce qu'on voit (pour les humains) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	FString notes;

	FName Nom;
};

/** Une pièce : Data/PolicePieces.csv */
USTRUCT(BlueprintType)
struct FHotPointLignePieceForce : public FTableRowBase
{
	GENERATED_BODY()

	/** Haut, Bas, Pieds, Mains, Gilet, Ceinture, Etui, Poches, Dos, Radio, Couvre_Chef, Visage, Yeux : jamais deux pièces au même endroit */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	FName emplacement;

	/** Chemin du maillage (Skeletal Mesh, squelette du mannequin : Leader Pose, vérification TP1 du 06/11) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	FString maillage;

	/** Matière posée sur toute la pièce (vide : celles du maillage ; prioritaire sur la teinte) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	FString matiere;

	/** Teinte des pièces du pack Soldier_03 : NOIR, SABLE ou VERT (chaque matière remplacée par sa sœur de la même famille) ; vide : telle quelle */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	FName teinte;

	/** Ce que la pièce cache : des emplacements du corps de TP1 (Corps_Torse…), Cheveux, Barbe, séparés par « | » */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	FString cache;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	FString notes;

	FName Nom;
};

/** Le commissariat : Data/PoliceCommissariat.csv (une ligne COMMISSARIAT ; T08c, données de l'étape 3) */
USTRUCT(BlueprintType)
struct FHotPointLigneCommissariat : public FTableRowBase
{
	GENERATED_BODY()

	/** Le lieu de la ville neuve (Data/VilleNeuve/Lieux_VilleNeuve.csv) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Commissariat")
	FName lieu;

	/** Le repère de la ville neuve d'où partent les points (Data/VilleNeuve/Reperes_VilleNeuve.csv : le mur de la porte du vestiaire) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Commissariat")
	FName repere_mur;

	/** Le préfixe des places de la cour (Reperes_VilleNeuve.csv : COMMISSARIAT_1_PLACE_1 à _10) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Commissariat")
	FString prefixe_places;

	/** Protection d'un policier humain qui réapparaît [s] (choix 5.1 B du créateur, 06/11) ; perdue au premier tir ou coup */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Commissariat")
	float protection_s = 15.f;

	/** Les voitures de la cour, une par place, dans l'ordre des places (lignes de Data/Carrosseries.csv, camp police) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Commissariat")
	FString voitures;

	/** Le type de jeu des voitures de la cour (Data/Vehicules.csv) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Commissariat")
	FName type_voiture;

	/** Une voiture de la cour vide, sans joueur à moins de voiture_abandon_distance_m pendant ce temps, revient à sa place [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Commissariat")
	float voiture_abandon_s = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Commissariat")
	float voiture_abandon_distance_m = 150.f;

	/** Distance à laquelle l'armoire répond à E [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Commissariat")
	float armoire_distance_m = 2.5f;

	/** Le maillage de l'armoire (QAPoliceStation) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Commissariat")
	FString armoire_maillage;

	FName Nom;
};

/** Un point du commissariat : Data/PoliceCommissariat_Points.csv, dans le repère du mur (x vers la cour, y à droite vu de la cour, en m) */
USTRUCT(BlueprintType)
struct FHotPointLignePointCommissariat : public FTableRowBase
{
	GENERATED_BODY()

	/** REAPPARITION, ARMOIRE, CASIERS, DRAPEAU, DECOR */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Point")
	FName role;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Point")
	float dx_m = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Point")
	float dy_m = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Point")
	float dz_m = 0.f;

	/** Lacet par rapport au mur [degrés] (0 : face à la cour) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Point")
	float lacet_deg = 0.f;

	/** Pour un décor : le maillage (Static Mesh, QAPoliceStation) ; vide pour un point */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Point")
	FString maillage;

	FName Nom;
};

namespace HotPointForcesDonnees
{
	FHotPointTableCsv& Forces();
	FHotPointTableCsv& Tenues();
	FHotPointTableCsv& Pieces();
	FHotPointTableCsv& Commissariat();
	FHotPointTableCsv& Points();

	/** Les 5 tables, leur CSV et leur structure (outil d'atelier, essais) */
	struct FTable
	{
		const TCHAR* Nom;
		FHotPointTableCsv& (*Table)();
		UScriptStruct* (*Structure)();
	};
	TArray<FTable> Toutes();

	/** Le nom de ligne d'une force : POLICE, SWAT, MILITAIRE (NAME_None pour Aucune) */
	FName NomForce(EHotPointForce Force);
	EHotPointForce ForceDuNom(FName Nom);

	// ---- Lecture (faux, sans rien écrire au journal, si la ligne n'existe pas) ----

	bool TrouverForce(EHotPointForce Force, FHotPointLigneForce& LigneOut);
	bool TrouverTenue(FName Nom, FHotPointLigneTenueForce& LigneOut);
	bool TrouverPiece(FName Nom, FHotPointLignePieceForce& LigneOut);
	bool TrouverCommissariat(FHotPointLigneCommissariat& LigneOut);
	TArray<FHotPointLigneTenueForce> TenuesDe(EHotPointForce Force);
	TArray<FHotPointLignePieceForce> ToutesLesPieces();
	TArray<FHotPointLignePointCommissariat> TousLesPoints();

	/** Découpe « a|b|c » (espaces retirés, vides ignorés) ; « - » donne NAME_None (le choix « rien ») */
	TArray<FName> Liste(const FString& Texte);
}
