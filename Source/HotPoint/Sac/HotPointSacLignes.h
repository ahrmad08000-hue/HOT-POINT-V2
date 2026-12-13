// Les lignes des deux tables du sac (S6, fiche TASKS/T06s-argent-sac-rangement.md, « Mise d'accord du 11/11 ») :
//   - Data/Sac.csv : une ligne « SAC », les réglages (emplacements, butin visible, tailles, charge et vitesses, poser et lancer, sac à main) ;
//   - Data/SacObjets.csv : le catalogue de ce qui se range dans le sac (valeur, pile, charge, butin ou équipement, ce qu'il donne).
// Les champs s'appellent comme les colonnes (lecture d'Unreal : Data/HotPointTableCsv.h). Tout chiffre est une hypothèse à l'essai.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointSacLignes.generated.h"

/** Data/Sac.csv, ligne « SAC » */
USTRUCT(BlueprintType)
struct FHotPointLigneSac : public FTableRowBase
{
	GENERATED_BODY()

	// ---- Contenu (GD §4 point 2, décision du créateur du 07/11) ----

	/** Emplacements du sac à dos au départ (hors armes, gilet, munitions, argent et poche sûre) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	int32 emplacements = 6;

	/** Au-delà de ce butin ($ : argent et valeur des objets volés), le sac de butin se voit et rend recherché (Q12 B) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	int32 butin_visible_min = 200;

	/** Tailles du sac de butin vu de tous : 1 jusqu'à taille_1_max $, 2, 3, puis 4 au-delà de taille_3_max (QG, RC §1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	int32 taille_1_max = 500;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	int32 taille_2_max = 1500;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	int32 taille_3_max = 4000;

	// ---- Charge et vitesses (D-S6-1 à D-S6-3 ; repère : Payday 2) ----

	/** Charge de 1 000 $ de billets */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float charge_par_1000 = 1.f;

	/** Seuils des paliers : moyen, lourd, très lourd (en dessous du premier : léger) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float charge_moyen = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float charge_lourd = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float charge_tres_lourd = 15.f;

	/** Facteurs de la marche et de la course par palier (très lourd : ni course ni saut) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float marche_moyen = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float course_moyen = 0.88f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float marche_lourd = 0.92f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float course_lourd = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float marche_tres_lourd = 0.8f;

	// ---- Poser et lancer (touche G, D-S6-4 ; repère : Payday 2 et 3) ----

	/** G tenu au moins ce temps [s] puis relâché = lancer ; moins = poser */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float lancer_maintien_s = 0.35f;

	/** Vitesse du lancer au palier léger, vers le regard, et vers le haut [cm/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float lancer_vitesse_cm_s = 700.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float lancer_haut_cm_s = 250.f;

	/** Facteur du lancer par palier (Payday 2 : un sac plus lourd part moins loin) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float lancer_moyen = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float lancer_lourd = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float lancer_tres_lourd = 0.35f;

	/** Deux demandes G d'un même joueur : au moins ce délai [s] (tricheur : 10 demandes par seconde → une seule) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float g_delai_s = 0.5f;

	/** Un sac posé l'est à cette distance devant soi [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float poser_distance_cm = 70.f;

	// ---- Sac au sol (GD §4, §7.3 ; Q10) ----

	/** Le sac d'un voleur tué reste là où il est mort ce temps, puis disparaît (scellés) [s] (4 min : décision du créateur, 11/11) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float tue_au_sol_s = 240.f;

	/** Arrestation confirmée : la part du butin qu'il garde [%] (0 : créateur, 15/11 ; seule la poche sûre revient) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	int32 arrestation_garde_pct = 0;

	/** Ramasser (voleur) ou saisir (policier) : E maintenu [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float ramasser_s = 1.f;

	/** Un sac au sol que personne ne prend part aux scellés après [s] (5 min, Q10) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float au_sol_s = 300.f;

	// ---- Ce qui se voit (D-S6-7) ----

	/** Échelle du sac de sport porté, tailles 1 à 4 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float echelle_taille_1 = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float echelle_taille_2 = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float echelle_taille_3 = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float echelle_taille_4 = 1.15f;

	/** 1 : les sacs portés se balancent (corps physiques du pack), chez chaque joueur ; 0 : rigides */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	int32 balancement = 1;

	// ---- Sac à main des civils (D-S6-9 ; GD §6 « Les civils ») ----

	/** En douce, de dos : E maintenu [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float sac_main_douce_s = 1.5f;

	/** Un civil (étiquette HotPoint.Civil) à cette distance qui regarde le vol est un témoin [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float sac_main_temoin_m = 15.f;

	/** Le sac arraché, vidé et jeté, reste au sol ce temps [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float sac_main_jete_s = 30.f;

	/** « De dos » : le voleur est derrière si le cosinus (avant du civil, direction du voleur) est sous cette valeur */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float sac_main_dos_cos = -0.3f;

	// ---- Où se portent les sacs (D-S6-7, D-S6-9) : dans l'espace du corps du personnage (Manny : +Y devant, +X à gauche, Z depuis
	//      les pieds), en pose de référence, puis accrochés à un os ; réglables sans compiler ----

	/** L'os qui porte le sac à dos et le sac de butin */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	FName dos_os = TEXT("spine_05");

	/** Le dos du personnage (Y du corps) [cm] : le sac s'y appuie */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float dos_y = -12.f;

	/** Hauteur du centre du sac à dos et du sac de butin [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float dos_z_sac = 122.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float dos_z_butin = 126.f;

	/** Le sac à main d'un civil : os, centre du sac (corps du civil) [cm], cap [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	FName sac_main_os = TEXT("spine_01");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float sac_main_x = 21.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float sac_main_y = -6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float sac_main_z = 104.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float sac_main_lacet = 90.f;

	// ---- Kit de départ sans salon (E1, proposition du QG) : « OBJET:quantité;… » ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	FString kit_voleur = TEXT("CROCHETS_1:1;PANSEMENT:2");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	FString kit_police = TEXT("PANSEMENT:3");

	/** Un sac qui tombe d'un personnage (à terre, menotté, départ) tombe à cette distance sur son côté [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float lache_distance_cm = 45.f;

	/** Un témoin regarde le voleur si le cosinus (son regard, la direction du voleur) dépasse cette valeur (0,5 : ± 60°) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float sac_main_temoin_cos = 0.5f;

	/** Reprendre ce qui est resté dans un sac à main jeté : E maintenu [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float sac_main_fouille_s = 0.5f;

	// ---- Extraction (GD §1) ----

	/** Bonus du temps bonus (40:00 à 45:00) [%] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float extraction_bonus_pct = 25.f;
};

/** Data/SacObjets.csv : une chose qui se range dans le sac */
USTRUCT(BlueprintType)
struct FHotPointLigneSacObjet : public FTableRowBase
{
	GENERATED_BODY()

	/** OBJET (de valeur), CONTENANT (ouvert au vol : son argent et ce qu'il donne), EQUIPEMENT, SOIN, NOURRITURE */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	FName categorie;

	/** Valeur tirée par le serveur au vol [$] (contenant : l'argent qu'il contient) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	int32 valeur_min = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	int32 valeur_max = 0;

	/** Combien du même objet tiennent dans un emplacement */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	int32 pile = 1;

	/** Charge d'un objet (D-S6-1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float charge = 0.f;

	/** 1 : du butin (lâché par G, compté dans le butin visible, extrait) ; 0 : de l'équipement (reste dans le sac à dos) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	int32 butin = 1;

	/** Ce qu'un contenant donne en plus de son argent, et sa chance [%] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	FName donne;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	float donne_pct = 0.f;

	/** D'où vient la valeur */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac")
	FString source;
};
