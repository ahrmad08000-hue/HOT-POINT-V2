// Les lignes des tables de la sous-session S13 (commerces, distributeurs, banque ; fiches TASKS/T06c-commerces.md,
// TASKS/T06d-distributeurs.md, TASKS/TB1-banque.md). Les champs s'appellent comme les colonnes des CSV (lecture par
// FHotPointTableCsv, Data/HotPointTableCsv.h : le CSV dans l'éditeur, la table livrée dans le jeu).
//   Data/Commerces.csv            : une ligne par type de commerce (et GUICHETIER, VIGILE pour la banque)
//   Data/Commerces_Mobilier.csv   : le mobilier et les places d'un type de commerce (et de la banque)
//   Data/Commerces_Gestes.csv     : les gestes des employés, par groupe et par état
//   Data/Distributeurs.csv        : les règles des distributeurs (une ligne DEFAUT)
//   Data/Distributeurs_Modeles.csv: le modèle de distributeur selon le lieu porteur
//   Data/VilleNeuve/Distributeurs_VilleNeuve.csv : les places (écrites par la session carte, lues seulement)
//   Data/Banque.csv               : une ligne par banque ou agence
//   Data/Nourriture.csv           : les aliments vendus

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointVilleLignes.generated.h"

/** Data/Commerces.csv : le comportement d'un type de commerce et de son employé (chances : étude JEU-commerces §7 et §8 ter) */
USTRUCT(BlueprintType)
struct FHotPointLigneCommerce : public FTableRowBase
{
	GENERATED_BODY()

	/** Portique antivol (grandes surfaces, O10) */
	UPROPERTY(EditAnywhere, Category = "Commerce") int32 portique = 0;
	UPROPERTY(EditAnywhere, Category = "Commerce") int32 clients_min = 0;
	UPROPERTY(EditAnywhere, Category = "Commerce") int32 clients_max = 2;
	/** Relevé de la menace (arme pointée) toutes les N s (A9) */
	UPROPERTY(EditAnywhere, Category = "Commerce") float verif_arme_s = 0.5f;
	/** Retour du gérant enfui sans vol, après le départ du dernier bandit armé (A4, S2) */
	UPROPERTY(EditAnywhere, Category = "Commerce") float fermeture_fuite_s = 120.f;
	/** FUITE (le gérant fuit une arme), BOUTON (le guichetier appuie tout de suite et se cache), DEFENSE (le vigile tire) */
	UPROPERTY(EditAnywhere, Category = "Commerce") FName reaction_arme = TEXT("FUITE");
	/** ZONE_PRIVEE : il réagit aussi à un bandit derrière le comptoir (banque, B6) */
	UPROPERTY(EditAnywhere, Category = "Commerce") FName zone_alarme;
	/** TABLIER, POLO, BLOUSE, GUICHET, VIGILE : la tenue (et le groupe de gestes par défaut) */
	UPROPERTY(EditAnywhere, Category = "Commerce") FName tenue;
	UPROPERTY(EditAnywhere, Category = "Commerce") int32 serveur_terrasse = 0;
	/** Les aliments vendus (lignes de Nourriture.csv), séparés par « | » */
	UPROPERTY(EditAnywhere, Category = "Commerce") FString aliments;
	/** Chances de riposte en % (A6, A7) : braqué à l'arme à feu, au couteau, objectif attaqué sans arme, vol à l'étalage */
	UPROPERTY(EditAnywhere, Category = "Commerce") float riposte_arme_feu_pct = 10.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float riposte_couteau_pct = 20.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float riposte_sans_arme_pct = 30.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float riposte_etalage_pct = 49.f;
	/** Points de riposte ajoutés pendant la méfiance (après un braquage ou un meurtre chez lui) */
	UPROPERTY(EditAnywhere, Category = "Commerce") float riposte_repete_pts = 25.f;
	/** OUI (armé au départ), NUIT (armé la nuit seulement), NON (O11) */
	UPROPERTY(EditAnywhere, Category = "Commerce") FName gerant_arme = TEXT("NON");
	UPROPERTY(EditAnywhere, Category = "Commerce") float degainer_s = 1.8f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float precision_pct = 25.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float riposte_max_s = 10.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float mains_levees_s = 6.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float braquage_s = 20.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float tir_intimidation = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float coup_degats = 10.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float a_terre_releve_s = 10.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float fermeture_mort_min_s = 600.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float mefiance_s = 3600.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float arme_retour_s = 600.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float dos_tourne_s = 1.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float dos_tourne_deg = 90.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") int32 enregistreur = 0;
	UPROPERTY(EditAnywhere, Category = "Commerce") float enregistreur_consulter_s = 3.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float enregistreur_casser_s = 2.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float enregistreur_memoire_s = 300.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float camera_entree_portee_m = 30.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float menace_portee_m = 8.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float menace_s = 6.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float menace_alarme_s = 3.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float menace_cone_deg = 15.f;

	// ---- Colonnes ajoutées par S13 (11/11) ----

	/** Heures d'ouverture du type, quand la ligne du lieu n'en donne pas (GAME_DESIGN §4 : horaires usuels en France) ; égales = 24 h sur 24 */
	UPROPERTY(EditAnywhere, Category = "Commerce") float ouvert_de_h = 7.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float ouvert_a_h = 20.f;
	/** Les lieux de ce type ouverts jour et nuit (ex. la supérette de nuit SUPERETTE_1), séparés par « | » */
	UPROPERTY(EditAnywhere, Category = "Commerce") FString ouverts_24h;
	/** Les modèles d'employés (maillages squelettiques de la chaîne des civils, os de Manny), séparés par « | » */
	UPROPERTY(EditAnywhere, Category = "Commerce") FString modeles;
	/** Le groupe de gestes (Commerces_Gestes.csv) : CAISSIER, BARMAN, GUICHETIER, VIGILE */
	UPROPERTY(EditAnywhere, Category = "Commerce") FName gestes = TEXT("CAISSIER");
	/** Santé de l'employé (règle commune des civils) */
	UPROPERTY(EditAnywhere, Category = "Commerce") float sante = 100.f;
	/** Sa vue de civil (règle 10) : cône et portée */
	UPROPERTY(EditAnywhere, Category = "Commerce") float vue_cone_deg = 120.f;
	UPROPERTY(EditAnywhere, Category = "Commerce") float vue_portee_m = 15.f;
	/** Portée de la touche E sur l'employé (braquer, acheter au comptoir) */
	UPROPERTY(EditAnywhere, Category = "Commerce") float portee_e_m = 2.5f;
	/** Frapper : portée de main */
	UPROPERTY(EditAnywhere, Category = "Commerce") float coup_portee_m = 1.6f;
	/** Vol à l'étalage : E maintenu */
	UPROPERTY(EditAnywhere, Category = "Commerce") float etalage_s = 1.f;
	/** Articles par présentoir (refaits à la fin de la recharge du lieu) */
	UPROPERTY(EditAnywhere, Category = "Commerce") int32 stock_presentoir = 6;
	/** Durée de la fuite du comptoir à la porte de service (s) */
	UPROPERTY(EditAnywhere, Category = "Commerce") float fuite_s = 4.f;
	/** L'objectif que l'employé ouvre et vide sous la menace (A9 ; ceux du braquage : colonne braquage_ouvre de TypesLieux.csv, fouille E19) */
	UPROPERTY(EditAnywhere, Category = "Commerce") FName menace_ouvre = TEXT("COFFRE_BUREAU");
	/** > 0 : le vendeur n'existe que si un joueur est à moins de tant de mètres (les petites boutiques, très nombreuses) */
	UPROPERTY(EditAnywhere, Category = "Commerce") float proximite_m = 0.f;
};

/**
 * Data/Commerces_Mobilier.csv (et Data/Banque_Mobilier.csv) : un objet ou une place d'un type de lieu, dans le repère du lieu
 * (origine au centre du sol, x vers la façade, y vers la droite en regardant la rue depuis l'intérieur : HotPointLieuxGeometrie.h).
 * Position = (fx × longueur / 2 + dx_m, fy × largeur / 2 + dy_m, z_m) : la même ligne sert aux lieux de toutes les tailles.
 */
USTRUCT(BlueprintType)
struct FHotPointLigneMobilier : public FTableRowBase
{
	GENERATED_BODY()

	/** Le type de lieu (TABAC, SUPERETTE…) ou le nom d'un lieu précis (BANQUE_1) */
	UPROPERTY(EditAnywhere, Category = "Mobilier") FName type;
	/**
	 * DECOR (vu, bloque), PRODUITS (rangées d'articles sur une étagère, vus seulement), et les places de jeu : COMPTOIR (l'employé),
	 * PRESENTOIR (articles à vendre ou voler), CAMERA, ENREGISTREUR, ARME_GERANT (étui), BOUTON_ALARME, PORTE_SERVICE, RIDEAU, CLIENT,
	 * et pour la fouille : CAISSE, COFFRE, COFFRE_BUREAU, RESERVE, STOCK, RAYON (écrits dans Reperes_Interieurs.csv par Tools/commerces) ;
	 * HABIT_<TYPE> : le maillage qui habille l'objectif de la fouille de ce type (sa place est celle de l'objectif)
	 */
	UPROPERTY(EditAnywhere, Category = "Mobilier") FName role = TEXT("DECOR");
	/** Les maillages possibles, séparés par « | » : un est tiré par lieu (graine du nom du lieu), le même sur toutes les machines */
	UPROPERTY(EditAnywhere, Category = "Mobilier") FString maillages;
	UPROPERTY(EditAnywhere, Category = "Mobilier") float fx = 0.f;
	UPROPERTY(EditAnywhere, Category = "Mobilier") float fy = 0.f;
	UPROPERTY(EditAnywhere, Category = "Mobilier") float dx_m = 0.f;
	UPROPERTY(EditAnywhere, Category = "Mobilier") float dy_m = 0.f;
	UPROPERTY(EditAnywhere, Category = "Mobilier") float z_m = 0.f;
	UPROPERTY(EditAnywhere, Category = "Mobilier") float lacet_deg = 0.f;
	/** La plus grande dimension voulue (m) : le maillage est mis à l'échelle d'après sa boîte ; 0 = sa taille */
	UPROPERTY(EditAnywhere, Category = "Mobilier") float taille_m = 0.f;
	/** Répétition : nombre le long de x, le long de y, en hauteur (étages), et les pas (m) */
	UPROPERTY(EditAnywhere, Category = "Mobilier") int32 nx = 1;
	UPROPERTY(EditAnywhere, Category = "Mobilier") int32 ny = 1;
	UPROPERTY(EditAnywhere, Category = "Mobilier") int32 nz = 1;
	UPROPERTY(EditAnywhere, Category = "Mobilier") float pas_x_m = 0.f;
	UPROPERTY(EditAnywhere, Category = "Mobilier") float pas_y_m = 0.f;
	UPROPERTY(EditAnywhere, Category = "Mobilier") float pas_z_m = 0.f;
	/** 1 : bloque les joueurs et les balles (meubles) ; 0 : seulement vu (petits objets) */
	UPROPERTY(EditAnywhere, Category = "Mobilier") int32 collision = 1;
	/** PRESENTOIR : l'aliment (Nourriture.csv) ; vide = le premier des aliments du commerce */
	UPROPERTY(EditAnywhere, Category = "Mobilier") FName aliment;
	/** Visible seulement : JOUR (commerce ouvert), NUIT (fermé), vide = toujours */
	UPROPERTY(EditAnywhere, Category = "Mobilier") FName quand;
	UPROPERTY(EditAnywhere, Category = "Mobilier") FString notes;
};

/**
 * Data/Commerces_Kit.csv : le mobilier d'un pack posé tel quel dans les lots d'une carte (13/11 : l'armurerie Gun_Shop sur la ville
 * neuve). Transformée complète dans le repère du lieu (m et degrés : x vers la façade), comme dans la scène de démonstration du pack.
 * Chaque machine pose les mêmes instances (rien n'est envoyé) ; un maillage = un composant d'instances (une commande de dessin).
 */
USTRUCT(BlueprintType)
struct FHotPointLigneKit : public FTableRowBase
{
	GENERATED_BODY()

	/** Le type de lieu (ARMURERIE) */
	UPROPERTY(EditAnywhere, Category = "Kit") FName type;
	/** La carte dont les lots reçoivent ce kit (L_VilleNeuve) : les lieux gris d'essai gardent leur mobilier */
	UPROPERTY(EditAnywhere, Category = "Kit") FName carte;
	/** DECOR (toujours vu), CONTENU_<TYPE> (vu tant qu'un objectif de ce type n'est pas vidé : les armes du râtelier), LUMIERE */
	UPROPERTY(EditAnywhere, Category = "Kit") FName role = TEXT("DECOR");
	UPROPERTY(EditAnywhere, Category = "Kit") FString maillage;
	UPROPERTY(EditAnywhere, Category = "Kit") float x_m = 0.f;
	UPROPERTY(EditAnywhere, Category = "Kit") float y_m = 0.f;
	UPROPERTY(EditAnywhere, Category = "Kit") float z_m = 0.f;
	UPROPERTY(EditAnywhere, Category = "Kit") float lacet_deg = 0.f;
	UPROPERTY(EditAnywhere, Category = "Kit") float tangage_deg = 0.f;
	UPROPERTY(EditAnywhere, Category = "Kit") float roulis_deg = 0.f;
	UPROPERTY(EditAnywhere, Category = "Kit") float ech_x = 1.f;
	UPROPERTY(EditAnywhere, Category = "Kit") float ech_y = 1.f;
	UPROPERTY(EditAnywhere, Category = "Kit") float ech_z = 1.f;
	/** 1 : bloque les joueurs et les balles (meubles) ; 0 : seulement vu, sans ombre, caché au-delà de distance_m */
	UPROPERTY(EditAnywhere, Category = "Kit") int32 collision = 0;
	/** Petits objets : cachés au-delà (m) ; 0 = toujours */
	UPROPERTY(EditAnywhere, Category = "Kit") float distance_m = 0.f;
	/** LUMIERE : intensité (unités du pack), rayon (m), couleur « r:g:b » (0 à 1) */
	UPROPERTY(EditAnywhere, Category = "Kit") float intensite = 0.f;
	UPROPERTY(EditAnywhere, Category = "Kit") float rayon_m = 0.f;
	UPROPERTY(EditAnywhere, Category = "Kit") FString couleur;
	UPROPERTY(EditAnywhere, Category = "Kit") FString notes;
};

/** Data/Commerces_Gestes.csv : « GROUPE_ETAT » → les gestes (reciblés sur Manny) joués par l'employé dans cet état */
USTRUCT(BlueprintType)
struct FHotPointLigneGesteEmploye : public FTableRowBase
{
	GENERATED_BODY()

	/** Une ou plusieurs animations, séparées par « | » : la première est le début, la dernière la boucle (un seul nom = boucle) */
	UPROPERTY(EditAnywhere, Category = "Gestes") FString animations;
	UPROPERTY(EditAnywhere, Category = "Gestes") int32 boucle = 1;
	UPROPERTY(EditAnywhere, Category = "Gestes") float vitesse = 1.f;
	UPROPERTY(EditAnywhere, Category = "Gestes") FString notes;
};

/** Data/Nourriture.csv : un aliment vendu (A1, A2 ; Q12 = B : la nourriture soigne moins que les soins) */
USTRUCT(BlueprintType)
struct FHotPointLigneNourriture : public FTableRowBase
{
	GENERATED_BODY()

	/** PETIT, MOYEN (dans le sac : NOURRITURE_PETIT, NOURRITURE_MOYEN de SacObjets.csv), REPAS (mangé sur place) */
	UPROPERTY(EditAnywhere, Category = "Nourriture") FName taille;
	UPROPERTY(EditAnywhere, Category = "Nourriture") float soin = 10.f;
	UPROPERTY(EditAnywhere, Category = "Nourriture") int32 prix = 1;
	UPROPERTY(EditAnywhere, Category = "Nourriture") int32 sur_place = 0;
	UPROPERTY(EditAnywhere, Category = "Nourriture") float duree_manger_s = 1.6f;
	/** Le maillage montré sur le présentoir */
	UPROPERTY(EditAnywhere, Category = "Nourriture") FString modele;
};

/** Data/Distributeurs.csv : les règles des distributeurs (ligne DEFAUT ; étude JEU-distributeurs §8) */
USTRUCT(BlueprintType)
struct FHotPointLigneDistributeur : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Distributeur") float forcer_s = 5.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float forcer_pied_de_biche_s = 3.75f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float bruit_forcage_m = 60.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") int32 retrait_carte_min = 20;
	UPROPERTY(EditAnywhere, Category = "Distributeur") int32 retrait_carte_max = 80;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float retrait_s = 10.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") int32 retraits_par_heure_max = 10;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float code_note_pct = 5.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") int32 code_essais = 3;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float code_essai_pct = 1.9f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float code_vu_distance_cm = 200.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float code_vu_cone_deg = 120.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float opposition_h_jeu = 8.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float civil_retraits_par_jour_jeu = 69.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float civil_retrait_s = 10.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float civil_detour_m = 6.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") int32 retrait_force_min = 20;
	UPROPERTY(EditAnywhere, Category = "Distributeur") int32 retrait_force_max = 80;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float retrait_force_s = 10.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float place_devant_cm = 200.f;
	// Les sons (08/11) sont repris par la bibliothèque des sons d'interaction (S7, lignes DISTRIBUTEUR.* de SonsInteraction.csv)
	UPROPERTY(EditAnywhere, Category = "Distributeur") FString son_touches;
	UPROPERTY(EditAnywhere, Category = "Distributeur") FString son_bip;
	UPROPERTY(EditAnywhere, Category = "Distributeur") FString son_refus;
	UPROPERTY(EditAnywhere, Category = "Distributeur") FString son_billets;
	UPROPERTY(EditAnywhere, Category = "Distributeur") FString son_forcage;
	UPROPERTY(EditAnywhere, Category = "Distributeur") FString son_alarme;
	UPROPERTY(EditAnywhere, Category = "Distributeur") FString son_masquer;

	// ---- Colonnes ajoutées par S13 (11/11) ----

	/** Butin du forçage (D4) */
	UPROPERTY(EditAnywhere, Category = "Distributeur") int32 butin_min = 55;
	UPROPERTY(EditAnywhere, Category = "Distributeur") int32 butin_max = 160;
	/** Recharge de la grappe (D5) */
	UPROPERTY(EditAnywhere, Category = "Distributeur") float recharge_s = 600.f;
	/** Alarme de la grappe (D6) : durée, portée */
	UPROPERTY(EditAnywhere, Category = "Distributeur") float alarme_duree_s = 180.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float alarme_portee_m = 100.f;
	/** Caméra (D18) : masquer (E maintenu), et combien de temps elle reste masquée */
	UPROPERTY(EditAnywhere, Category = "Distributeur") float masquer_s = 2.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float masque_duree_s = 900.f;
	/** Portée de la caméra du distributeur (la place de l'utilisateur, D6) */
	UPROPERTY(EditAnywhere, Category = "Distributeur") float camera_portee_m = 4.f;
};

/** Data/Distributeurs_Modeles.csv : le modèle de distributeur selon le lieu porteur (D15) */
USTRUCT(BlueprintType)
struct FHotPointLigneModeleDistributeur : public FTableRowBase
{
	GENERATED_BODY()

	/** Préfixes du nom du porteur (BANQUE_1|AGENCE_), séparés par « | » */
	UPROPERTY(EditAnywhere, Category = "Distributeur") FString prefixes_porteur;
	/** MURAL ou BORNE */
	UPROPERTY(EditAnywhere, Category = "Distributeur") FName forme;
	/** Les modèles possibles, séparés par « | » */
	UPROPERTY(EditAnywhere, Category = "Distributeur") FString modeles;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float pivot_au_dessus_du_sol_cm = 0.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float boite_l_cm = 80.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float boite_p_cm = 80.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float boite_h_cm = 180.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") FString matieres;
};

/** Data/VilleNeuve/Distributeurs_VilleNeuve.csv (session carte) : la place d'un distributeur */
USTRUCT(BlueprintType)
struct FHotPointLignePlaceDistributeur : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Distributeur") FName grappe;
	UPROPERTY(EditAnywhere, Category = "Distributeur") FName porteur;
	UPROPERTY(EditAnywhere, Category = "Distributeur") FName forme;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float x_m = 0.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float y_m = 0.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float z_m = 0.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") float lacet_deg = 0.f;
	UPROPERTY(EditAnywhere, Category = "Distributeur") FString nom_affiche;
};

/** Data/Banque.csv : une banque ou une agence (TB1, §5) */
USTRUCT(BlueprintType)
struct FHotPointLigneBanque : public FTableRowBase
{
	GENERATED_BODY()

	/** BANQUE, AGENCE, BANQUE_INTERNATIONALE */
	UPROPERTY(EditAnywhere, Category = "Banque") FName type;
	UPROPERTY(EditAnywhere, Category = "Banque") float perceuse_pose_s = 3.f;
	UPROPERTY(EditAnywhere, Category = "Banque") float perceuse_s = 160.f;
	UPROPERTY(EditAnywhere, Category = "Banque") float perceuse_arret_s = 2.f;
	UPROPERTY(EditAnywhere, Category = "Banque") float perceuse_relance_s = 3.f;
	UPROPERTY(EditAnywhere, Category = "Banque") float code_entrer_s = 3.f;
	UPROPERTY(EditAnywhere, Category = "Banque") float temporisation_s = 90.f;
	UPROPERTY(EditAnywhere, Category = "Banque") float bureau_crocheter_s = 12.f;
	UPROPERTY(EditAnywhere, Category = "Banque") float bureau_forcer_s = 3.f;
	UPROPERTY(EditAnywhere, Category = "Banque") float alarme_ouverture_nuit_s = 60.f;

	// ---- Colonnes ajoutées par S13 (11/11) ----

	/** Heures d'ouverture (B2) */
	UPROPERTY(EditAnywhere, Category = "Banque") float ouvert_de_h = 9.f;
	UPROPERTY(EditAnywhere, Category = "Banque") float ouvert_a_h = 17.f;
	/** Guichetiers (B3) et vigiles (B8) postés de jour */
	UPROPERTY(EditAnywhere, Category = "Banque") int32 guichets = 2;
	UPROPERTY(EditAnywhere, Category = "Banque") int32 vigiles = 4;
	/** Coffret électrique (B9) : E maintenu pour couper, durée de la coupure */
	UPROPERTY(EditAnywhere, Category = "Banque") float coffret_s = 6.f;
	UPROPERTY(EditAnywhere, Category = "Banque") float coffret_coupure_s = 900.f;
	/** Recharge de la banque (B16) et alarme (B7) */
	UPROPERTY(EditAnywhere, Category = "Banque") float recharge_s = 900.f;
	/** Jauge des zones (B6) : un bandit vu dans la zone privée par un garde ou une caméra pendant N s */
	UPROPERTY(EditAnywhere, Category = "Banque") float jauge_zone_s = 2.f;
	/** Portée des caméras (B9) */
	UPROPERTY(EditAnywhere, Category = "Banque") float camera_portee_m = 40.f;
	/** Niveau requis (B1, GD §4 : niveau 20 ; 0 tant que la progression n'existe pas) */
	UPROPERTY(EditAnywhere, Category = "Banque") int32 niveau_requis = 0;
	/** Le modèle de la porte et de son mur (B13 : SM_VaultDoor dans SM_WallDoorVault) */
	UPROPERTY(EditAnywhere, Category = "Banque") FString porte_modele = TEXT("/Game/BankHeistBundlePack/Meshes/SM_VaultDoor");
	UPROPERTY(EditAnywhere, Category = "Banque") FString porte_mur = TEXT("/Game/BankHeistBundlePack/Meshes/SM_WallDoorVault");
	/** Ouverture de la porte (degrés) et durée du mouvement (s) */
	UPROPERTY(EditAnywhere, Category = "Banque") float porte_ouverture_deg = 100.f;
	UPROPERTY(EditAnywhere, Category = "Banque") float porte_mouvement_s = 4.f;

	// ---- Colonnes ajoutées pour la cathédrale (TG1F, 25/12) : vides, la banque ne change pas ----

	/** Vigiles qui restent la nuit (les premiers : GARDE_3, GARDE_4…) */
	UPROPERTY(EditAnywhere, Category = "Banque") int32 vigiles_nuit = 0;
	/** La nuit, ils regardent devant eux puis derrière : durée de l'aller-retour (s) ; 0 : immobiles (sans quoi personne ne passe sans être vu) */
	UPROPERTY(EditAnywhere, Category = "Banque") float vigile_ronde_s = 0.f;
	/** Places de policiers IA postés (GARDE_1, GARDE_2) : la banque seule en a (GD §6, « Les gardes ») */
	UPROPERTY(EditAnywhere, Category = "Banque") int32 postes_police = 2;
	/** Faisceaux mobiles devant la salle des coffres (repères FAISCEAU_1…), coupés au coffret pendant coupure_s de Dispositifs.csv */
	UPROPERTY(EditAnywhere, Category = "Banque") int32 faisceaux = 0;
	/** Longueur d'un faisceau (m) et durée d'un aller-retour du bas en haut (s) */
	UPROPERTY(EditAnywhere, Category = "Banque") float faisceau_long_m = 5.f;
	UPROPERTY(EditAnywhere, Category = "Banque") float faisceau_tour_s = 5.f;
	/** Où est le code, à l'écran : « Crocheter {tiroir_nom} » et « Il faut le code ({code_ou}) » ; vides : ceux de la banque */
	UPROPERTY(EditAnywhere, Category = "Banque") FString tiroir_nom;
	UPROPERTY(EditAnywhere, Category = "Banque") FString code_ou;
	/** Le meuble qui garde le code ; vide : le classeur de la banque */
	UPROPERTY(EditAnywhere, Category = "Banque") FString tiroir_modele;
};
