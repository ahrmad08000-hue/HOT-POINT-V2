// Les réglages des effets et des caméras du pack (T02q : effets et caméras du pack PACK_CONDUITE, refaits par notre code).
//   - Data/CamerasVoitures.csv : une ligne par voiture du plugin de conduite (nom de sa ligne dans les tableaux du plugin, exemple
//     Thunderbolt_T40), plus DEFAUT, la première, pour une voiture absente du fichier. Fabriqué par Tools/effets/cameras_pack.py à
//     partir de CAMERA_ET_SENSATIONS/cameras_par_voiture.csv et des *_Config.json du pack (ne pas l'écrire à la main : relancer l'outil).
//     Repère de la voiture, comme dans le pack : origine au sol sous le centre de la voiture, X vers l'avant, Y vers la droite, Z vers
//     le haut, en cm et en degrés.
//   - Data/Effets.csv : une ligne, DEFAUT : les chiffres des effets (fumée, traces, étincelles, turbo, gyrophares, flash de police) et
//     du mouvement des caméras du pack (champ, retard, secousses, saut), les mêmes pour toutes les voitures.
// Le CSV est la source de vérité ; les noms de colonnes sont ceux des champs (ARCHITECTURE.md §6), en minuscules, l'unité dans le nom.
// Les valeurs par défaut des champs sont celles de la ligne DEFAUT de chaque CSV (vérifié par HotPoint.T02q.Tables).
// Aucune logique ici : seulement les chiffres. Les chiffres viennent du pack (fiche T02q, « Ce que le pack donne ») ; les couleurs, les
// seuils des étincelles et quelques intensités sont nos choix (fiche T02q, « Hypothèses à valider par le QG »), dits champ par champ.
// Tables livrées /Game/Donnees/DT_CamerasVoitures et /Game/Donnees/DT_Effets : pas encore créées (l'éditeur lit le CSV ; jeu empaqueté :
// point à suivre, comme les tables de T02p). Exprès hors de HotPointTablesJeu::Toutes() (HotPoint.T03.Livrees exigerait l'asset).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointReglagesEffets.generated.h"

/**
 * Les caméras du pack pour une voiture (Data/CamerasVoitures.csv) : ses trois supports, yeux du conducteur, bras de poursuite et
 * support avant, avec les chiffres de sa Config dans le pack. Une cellule vide dans le pack a été remplie par l'outil : défaut du
 * Blueprint de base du pack (bras 450 cm, pivot (0, 0, 115), tangage -7°, yeux (0, 30, 100), support avant (140, 0, 90)), sinon la
 * valeur la plus fréquente des voitures du pack, sinon 0. Les valeurs par défaut des champs sont celles de la ligne DEFAUT.
 */
USTRUCT(BlueprintType)
struct FHotPointLigneCameraVoiture : public FTableRowBase
{
	GENERATED_BODY()

	// ---- Yeux du conducteur (vues yeux et tableau de bord) ----

	/** Place de la tête du conducteur, en avant du centre de la voiture [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yeux")
	float yeux_x_cm = 0.f;

	/** Place de la tête, vers la droite (positive : volant à droite, comme la plupart des voitures du pack) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yeux")
	float yeux_y_cm = 30.f;

	/** Place de la tête, au-dessus du sol sous le centre de la voiture [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yeux")
	float yeux_z_cm = 100.f;

	/** Tangage du regard (négatif : vers le bas) [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yeux")
	float yeux_tangage_deg = 0.f;

	/** Vue tableau de bord : la tête avancée de cette distance vers l'avant [cm] (DashboardOffset du pack) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yeux")
	float yeux_tableau_avance_cm = 25.f;

	/** Vue tableau de bord : la tête montée de cette hauteur [cm] (DashboardHeightOffset du pack) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yeux")
	float yeux_tableau_hauteur_cm = 1.f;

	// ---- Bras de poursuite (vues poursuite, poursuite fixe, éloignée, GoPro) ----

	/** Pivot du bras, en avant du centre de la voiture [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_x_cm = 0.f;

	/** Pivot du bras, au-dessus du sol sous le centre de la voiture [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_z_cm = 115.f;

	/** Tangage du bras (négatif : la caméra au bout du bras est au-dessus du pivot et regarde vers le bas) [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_tangage_deg = -7.f;

	/** Longueur du bras, vue poursuite, à l'arrêt (il s'allonge avec la vitesse : Data/Effets.csv, bras_allonge_*) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_poursuite_cm = 450.f;

	/** Longueur du bras, vue poursuite fixe [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_fixe_cm = 425.f;

	/** Vue poursuite fixe : la caméra montée de cette hauteur au bout du bras [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_fixe_hauteur_cm = 0.f;

	/** Vue poursuite fixe : inclinaison de la caméra au bout du bras, ajoutée au tangage (sens déduit par le pack) [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_fixe_inclinaison_deg = 1.f;

	/** Longueur du bras, vue éloignée [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_eloigne_cm = 550.f;

	/** Vue éloignée : la caméra montée de cette hauteur au bout du bras [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_eloigne_hauteur_cm = 15.f;

	/** Vue éloignée : inclinaison de la caméra au bout du bras [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_eloigne_inclinaison_deg = -4.f;

	/** Longueur du bras, vue GoPro [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_gopro_cm = 235.f;

	/** Vue GoPro : la caméra montée de cette hauteur au bout du bras [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_gopro_hauteur_cm = -5.f;

	/** Vue GoPro : inclinaison de la caméra au bout du bras [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_gopro_inclinaison_deg = -6.f;

	// ---- Support avant (vue capot ; les vues toit, pare-chocs et bas de caisse sont décalées depuis lui) ----

	/** Place de la caméra capot, en avant du centre de la voiture [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avant")
	float capot_x_cm = 140.f;

	/** Place de la caméra capot, au-dessus du sol sous le centre de la voiture [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avant")
	float capot_z_cm = 90.f;

	/** Tangage du support avant (négatif : vers le bas) [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avant")
	float capot_tangage_deg = 0.f;

	/** Vue toit : décalage depuis la caméra capot, vers l'avant (négatif : vers l'arrière) [cm] (RoofOffset du pack) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avant")
	float toit_x_cm = -120.f;

	/** Vue toit : décalage depuis la caméra capot, vers le haut [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avant")
	float toit_z_cm = 30.f;

	/** Vue pare-chocs : décalage depuis la caméra capot, vers l'avant [cm] (BumperOffset du pack) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avant")
	float pare_chocs_x_cm = 60.f;

	/** Vue pare-chocs : décalage depuis la caméra capot, vers la droite [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avant")
	float pare_chocs_y_cm = 0.f;

	/** Vue pare-chocs : décalage depuis la caméra capot, vers le haut (négatif : plus bas) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avant")
	float pare_chocs_z_cm = -30.f;

	/** Vue bas de caisse : décalage depuis la caméra capot, vers l'avant (négatif : vers l'arrière) [cm] (SideSkirtOffset du pack) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avant")
	float bas_caisse_x_cm = -190.f;

	/** Vue bas de caisse : décalage depuis la caméra capot, vers la droite (le côté de la caméra) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avant")
	float bas_caisse_y_cm = 130.f;

	/** Vue bas de caisse : décalage depuis la caméra capot, vers le haut (négatif : plus bas) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avant")
	float bas_caisse_z_cm = -50.f;
};

/** Les effets et le mouvement des caméras du pack : une seule ligne, DEFAUT (Data/Effets.csv) */
USTRUCT(BlueprintType)
struct FHotPointLigneEffets : public FTableRowBase
{
	GENERATED_BODY()

	// ---- Champ de vision des vues du pack (la 20/20 garde le sien) ----

	/** Champ de vision des vues extérieures et de poursuite, et des vues embarquées [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Champ")
	float champ_deg = 90.f;

	/** Champ de vision de la vue GoPro [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Champ")
	float champ_gopro_deg = 140.f;

	/** Vue GoPro : densité de l'œil de poisson (0 : aucun ; 4 : le plus fort) ; paramètre « Densite » de notre M_OeilPoisson */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Champ")
	float gopro_oeil_poisson_densite = 3.63f;

	/** Vue GoPro : rayon de l'œil de poisson (0 à 2 ; le pack : 1,0) ; paramètre « Rayon » de notre M_OeilPoisson */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Champ")
	float gopro_oeil_poisson_rayon = 1.f;

	// ---- Bras de poursuite (vues poursuite, éloignée, GoPro) ----

	/** Retard du bras : vitesse à laquelle la caméra rejoint sa place [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_retard_par_s = 30.f;

	/** Retard du bras : vitesse à laquelle la caméra rejoint son orientation [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_retard_rotation_par_s = 6.f;

	/** Retard du bras : la caméra jamais plus loin que cette distance de sa place [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_retard_max_cm = 60.f;

	/** Vue poursuite : le bras s'allonge de 0 à cette longueur… [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_allonge_cm = 75.f;

	/** … entre 0 et cette vitesse (au-delà : allongement plein) [km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_allonge_kmh = 300.f;

	/** Pente de la courbe d'allongement au départ (courbe en S, Hermite) [cm par km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_allonge_tangente_debut = 0.010565f;

	/** Pente de la courbe d'allongement à bras_allonge_kmh [cm par km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bras")
	float bras_allonge_tangente_fin = 0.009985f;

	// ---- Supports embarqués (yeux, pare-chocs, toit, bas de caisse ; capot et tableau de bord fixes, comme le pack) et GoPro : la caméra
	//      penche avec la voiture ----

	/** Tangage de la caméra par unité d'accélération en long [degrés par m/s²] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Supports")
	float support_tangage_deg_par_m_s2 = 0.1f;

	/** Tangage le plus grand, d'un côté ou de l'autre [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Supports")
	float support_tangage_max_deg = 2.f;

	/** Roulis de la caméra par unité d'accélération latérale [degrés par m/s²] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Supports")
	float support_roulis_deg_par_m_s2 = 0.1f;

	/** Roulis le plus grand, d'un côté ou de l'autre [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Supports")
	float support_roulis_max_deg = 1.5f;

	/** Vue GoPro : roulis par unité d'accélération latérale [degrés par m/s²] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Supports")
	float gopro_roulis_deg_par_m_s2 = 0.5f;

	/** Vue GoPro : roulis le plus grand [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Supports")
	float gopro_roulis_max_deg = 10.f;

	/**
	 * L'accélération qui fait pencher les caméras est lissée sur cette durée [s] (notre choix, absent du pack : le pas de la physique,
	 * 60 par seconde, et l'image, jusqu'à 144 par seconde, ne tombent pas ensemble ; mesurée d'image en image, elle sauterait)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Supports")
	float support_lissage_s = 0.1f;

	// ---- Secousses des vues du pack (bruit de Perlin ; jamais en vue 20/20 ni en poursuite fixe) ----

	/** Amplitude de la secousse de place, à la force 1 [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_position_cm = 0.33f;

	/** Fréquence de la secousse de place [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_position_frequence_hz = 10.f;

	/** Amplitude de la secousse d'orientation, à la force 1 [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_rotation_deg = 0.1f;

	/** Fréquence de la secousse d'orientation [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_rotation_frequence_hz = 10.f;

	/** Une secousse arrive et s'en va en fondu sur cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_fondu_s = 0.5f;

	/** Force de la secousse selon la vitesse : 0 à l'arrêt, secousse_pleine_force à cette vitesse (courbe en S) [km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_pleine_kmh = 150.f;

	/** Force de la secousse à secousse_pleine_kmh et au-delà */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_pleine_force = 0.5f;

	/** Sous cette vitesse, la secousse du ralenti (orientation seule), pleine à l'arrêt, nulle à cette vitesse [km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_ralenti_kmh = 5.f;

	/** Secousse du ralenti : amplitude d'orientation [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_ralenti_rotation_deg = 0.6f;

	/** Secousse du ralenti : fréquence [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_ralenti_frequence_hz = 0.35f;

	/** Vue toit : la force de la secousse multipliée par ce chiffre */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_toit_facteur = 0.5f;

	// Vues pare-chocs, bas de caisse et capot : leurs chiffres REMPLACENT l'amplitude et la fréquence de place de base
	// (secousse_position_cm, secousse_position_frequence_hz) ; le pack : « à l'activation, les multiplicateurs de position sont remplacés
	// par ceux de la vue ». La force (vitesse, toit, turbo, atterrissage) les multiplie comme pour les autres vues.

	/** Vue pare-chocs : amplitude de la secousse de place, à la force 1, à la place de secousse_position_cm [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_pare_chocs_amplitude = 2.f;

	/** Vue pare-chocs : fréquence de la secousse de place, à la place de secousse_position_frequence_hz [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_pare_chocs_frequence = 10.f;

	/** Vue bas de caisse : amplitude de la secousse de place, à la force 1, à la place de secousse_position_cm [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_bas_caisse_amplitude = 0.75f;

	/** Vue bas de caisse : fréquence de la secousse de place, à la place de secousse_position_frequence_hz [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_bas_caisse_frequence = 5.f;

	/**
	 * Vue capot : amplitude de la secousse de place, à la force 1, à la place de secousse_position_cm (non écrite dans le pack : nous
	 * reprenons l'amplitude de base, 0,33) [cm]
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_capot_amplitude = 0.33f;

	/** Vue capot : fréquence de la secousse de place, à la place de secousse_position_frequence_hz [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secousses")
	float secousse_capot_frequence = 10.f;

	// ---- Saut et atterrissage (vues du bras de poursuite) ----

	/** En l'air depuis plus que cette durée, l'effet du saut commence… [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float saut_debut_s = 0.7f;

	/** … et il est plein après cette durée en l'air [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float saut_plein_s = 1.3f;

	/** L'effet du saut monte en cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float saut_montee_s = 0.5f;

	/** En l'air : champ de vision multiplié par ce chiffre */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float saut_champ_facteur = 1.1f;

	/** En l'air : longueur du bras multipliée par ce chiffre */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float saut_bras_facteur = 1.15f;

	/** En l'air : la caméra montée de cette hauteur [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float saut_hauteur_cm = 20.f;

	/** En l'air : tangage ajouté (négatif : vers le bas) [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float saut_tangage_deg = -4.f;

	/** Atterrissage : le coup (champ, bras, hauteur) est donné en cette durée… [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float atterrissage_coup_s = 0.1f;

	/** … le champ et le bras reviennent à 1 après cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float atterrissage_retour_s = 0.5f;

	/** Atterrissage : champ de vision multiplié par ce chiffre au coup */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float atterrissage_champ_facteur = 0.95f;

	/** Atterrissage : longueur du bras multipliée par ce chiffre au coup */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float atterrissage_bras_facteur = 0.8f;

	/** Atterrissage : la caméra descendue de cette hauteur au coup (négatif : vers le bas) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float atterrissage_hauteur_cm = -80.f;

	/** Atterrissage : la hauteur du coup tenue jusqu'à cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float atterrissage_hauteur_tenue_s = 0.5f;

	/** Atterrissage : en revenant, la hauteur dépasse de ce chiffre… [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float atterrissage_rebond_cm = 2.5f;

	/** … à cette durée après l'atterrissage [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float atterrissage_rebond_s = 1.7f;

	/** Atterrissage : la hauteur revient à 0 après cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float atterrissage_hauteur_retour_s = 2.f;

	/** Atterrissage : la force de la secousse multipliée par ce chiffre */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saut")
	float atterrissage_secousse_facteur = 10.f;

	// ---- Turbo (Tableau.bTurbo, rempli par le serveur) ----

	/** Turbo actif : la force de la secousse multipliée par ce chiffre */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float turbo_secousse_facteur = 1.5f;

	/** Turbo allumé : l'effet part de cette part… (0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float turbo_effet_depart = 0.2f;

	/** … et il est plein après cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float turbo_montee_s = 0.2f;

	/** Turbo éteint : l'effet retombe à 0 en cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float turbo_retombee_s = 0.6f;

	/** Intensité des feux arrière, turbo éteint (repère pour turbo_feux_intensite) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float feux_intensite = 1.f;

	/** Intensité des feux arrière, turbo actif */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float turbo_feux_intensite = 15.f;

	/** Turbo éteint : les feux arrière reviennent en cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float turbo_feux_arret_s = 0.25f;

	// ---- Turbo à l'écran du conducteur (T02t ; chiffres de départ : CORRECTIFS_2026-11-02\nitro_camera\LISEZMOI.md) ----

	/** 1 : tremblement et lignes de vitesse quand le turbo pousse ; 0 : coupés (l'option « effets de caméra du nitro ») */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_ecran = 1.f;

	/** Tremblement de la caméra : côté et haut-bas [cm] (pas d'avant-arrière) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_tremblement_position_cm = 1.f;

	/** … à cette fréquence [Hz] (bruit de Perlin) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_tremblement_position_hz = 35.f;

	/** Tremblement : tangage et lacet [degrés] (pas de roulis) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_tremblement_rotation_deg = 0.07f;

	/** … à cette fréquence [Hz] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_tremblement_rotation_hz = 25.f;

	/** Le tremblement s'installe en cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_tremblement_entree_s = 0.1f;

	/** … et s'éteint en cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_tremblement_sortie_s = 0.5f;

	/** Lignes de vitesse (montée et descente : turbo_effet_depart, turbo_montee_s, turbo_retombee_s) : leur nombre */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_lignes_nombre = 18.f;

	/** Le centre reste libre jusqu'à cette part du rayon de l'écran (0 : centre ; 1 : coin) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_lignes_centre_libre = 0.69f;

	/** Longueur d'une ligne, en part du rayon de l'écran */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_lignes_longueur = 0.2f;

	/** Une ligne traverse de centre_libre au coin ce nombre de fois par seconde, à 150 km/h (proportionnel à la vitesse, de ×0,5 à ×1,5) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_lignes_vitesse = 1.6f;

	/** Épaisseur d'une ligne [pixels, pour un écran de 1080 de haut] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_lignes_epaisseur_px = 2.5f;

	/** Opacité d'une ligne au plus fort (0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboEcran")
	float turbo_lignes_opacite = 0.26f;

	// ---- Le boost « dessin animé » (S17, 12/11 : « l'effet de boost doit être vraiment beau ») : repères Rocket League, Need for Speed
	//      Heat et Unbound, Mario Kart 8, Burnout Paradise, Forza Horizon ; lignes en pointe façon manga (Fortnite, ROB RUN) ----

	/** 1 : les lignes de vitesse sont des pointes (larges au bord de l'écran, effilées vers le centre, façon manga) ; 0 : des traits */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_lignes_pointes = 1.f;

	/** Champ de vision ajouté quand le turbo pousse [degrés] (la vue s'ouvre : la vitesse se sent) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_champ_deg = 8.f;

	/** … atteint en cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_champ_montee_s = 0.24f;

	/** … et rendu en cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_champ_retombee_s = 0.65f;

	/** Le coup de départ : au moment où le turbo s'allume, le champ s'ouvre encore de ce chiffre [degrés], qui s'éteint en turbo_coup_s */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_champ_coup_deg = 2.5f;

	/** Durée du coup de départ : élan du champ et anneau qui part du centre de l'écran [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_coup_s = 0.35f;

	/** Anneau du coup de départ : opacité au départ (0 à 1 ; 0 : pas d'anneau) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_anneau_opacite = 0.f;

	/** … et épaisseur au départ [pixels, pour un écran de 1080 de haut] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_anneau_epaisseur_px = 16.f;

	/** Image qui se déforme sur les bords quand le turbo pousse : aberration chromatique (SceneFringeIntensity, 0 à 5) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_aberration = 0.5f;

	/** … vignette (bords assombris, 0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_vignette = 0.45f;

	/** … flou de mouvement (MotionBlurAmount, 0 à 1 ; 0 : conseil de S15, pas de flou photographique dans un style dessin animé) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_flou = 0.4f;

	/** … couleurs plus vives (saturation, 1 : inchangée) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_saturation = 1.f;

	/** 1 : la flamme du turbo se voit même quand la touche H coupe les effets du pack (le boost fait partie du jeu) ; 0 : H la coupe aussi */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TurboBoost")
	float turbo_flamme_toujours = 1.f;

	// ---- Le turbo réaliste et le drift (S17, 13/11 : « le turbo, c'est trop enfantin » ; calage du style : réalisme stylisé) ----

	/** 1 : le turbo réaliste (cônes de flamme, air chaud, traînées des feux : M_BoostFlamme, M_BoostChaleur, M_BoostTrainee) ; 0 : l'ancienne flamme (NS_FlammeTurbo) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost")
	float boost_realiste = 1.f;

	/** Longueur de la flamme d'un échappement, turbo plein [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost")
	float boost_flamme_longueur_cm = 75.f;

	/** Rayon de la flamme à l'échappement [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost")
	float boost_flamme_rayon_cm = 7.f;

	/** Éclat du cœur de la flamme (émissif ; l'enveloppe en a une part) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost")
	float boost_flamme_eclat = 30.f;

	/** À l'allumage la flamme est bleue et plus longue ; elle devient orangée en cette durée [s] (le cœur reste bleu-blanc) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost")
	float boost_bleu_s = 0.7f;

	/** Air chaud derrière les échappements : indice de réfraction au centre (1 : rien) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost")
	float boost_chaleur_indice = 1.1f;

	/** Traînée rouge derrière chaque feu arrière, turbo plein : longueur à 200 km/h et plus [cm] (0 : aucune) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost")
	// 13/11 au soir, essai du créateur (conduite 20/20) : « l'effet dégradé au niveau du phare, qu'il faut supprimer » : 0 = aucune traînée
	float boost_trainee_longueur_cm = 0.f;

	/** … largeur [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost")
	float boost_trainee_largeur_cm = 16.f;

	/** … éclat (émissif) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost")
	float boost_trainee_eclat = 14.f;

	/** … seulement au-dessus de cette vitesse [km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost")
	float boost_trainee_vitesse_kmh = 60.f;

	/** 1 : la fumée et les traces des pneus se voient même quand la touche H coupe les effets du pack (le drift fait partie du jeu) ; 0 : H les coupe aussi */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost")
	float glisse_effets_toujours = 1.f;

	/** Flou de mouvement au volant, hors turbo (MotionBlurAmount, 0 à 1 ; le moteur met 0,5 : en drift, la caméra qui tourne rendait
	 *  l'image « très floue », remarque de la session chef du 13/11) ; -1 : celui du moteur */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boost")
	float conduite_flou = 0.15f;

	// ---- Flou de mouvement des vues du pack ----

	/** Quantité de flou de mouvement (0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flou")
	float flou_quantite = 0.2f;

	/** Flou le plus grand, en part de la largeur de l'écran [%] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flou")
	float flou_max_pct = 2.f;

	// ---- Fumée des pneus (glissement = Tableau.Crissement / 255, calculé par le serveur) ----

	/** La fumée s'allume au-dessus de ce glissement lissé (0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fumee")
	float fumee_seuil = 0.25f;

	/** Taille de la fumée par unité de vitesse [par m/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fumee")
	float fumee_taille_par_m_s = 0.03f;

	/** Taille de la fumée la plus grande */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fumee")
	float fumee_taille_max = 2.f;

	/** Le glissement lissé monte vers le glissement à cette vitesse, roue arrêtée (plus la part de rotation : fumee_rotation_facteur) [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fumee")
	float fumee_montee_par_s = 2.5f;

	/** Le glissement lissé descend vers le glissement à cette vitesse [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fumee")
	float fumee_descente_par_s = 1.f;

	/**
	 * Part de rotation de la roue : |vitesse de rotation| × ce chiffre, au plus 1, ajoutée à fumee_montee_par_s (le pack : montée à
	 * 0,5 + min(|ω| × 0,02 ; 1) ; pleine dès 50 rad/s) [par rad/s]. Le × 0,75 du pack sur ces taux n'est pas repris (notre choix, écrit
	 * dans la fiche T02q : les chiffres de la fiche, montée 0,5 et descente 1,0, sont les taux eux-mêmes)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fumee")
	float fumee_rotation_facteur = 0.02f;

	/** Roue en l'air : le glissement lissé retombe de cette part par seconde [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fumee")
	float fumee_air_baisse_par_s = 4.f;

	/** Couleur de la fumée sur l'asphalte, rouge (sRGB, 0 à 1 ; notre choix : gris clair, le pack ne l'écrit pas) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fumee")
	float fumee_couleur_r = 0.8f;

	/** Couleur de la fumée, vert (sRGB, 0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fumee")
	float fumee_couleur_v = 0.8f;

	/** Couleur de la fumée, bleu (sRGB, 0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fumee")
	float fumee_couleur_b = 0.8f;

	// ---- Traces au sol (un seul tampon circulaire partagé par toutes les voitures, les plus vieux morceaux réécrits) ----

	/** Un morceau de trace tous les trace_pas_cm parcourus par la roue [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces")
	float trace_pas_cm = 31.6f;

	/** Nombre de morceaux du tampon (toutes les voitures du monde ensemble) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces")
	int32 trace_morceaux = 1000;

	/** Force de la trace = glissement moins ce chiffre (0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces")
	float trace_retrait = 0.3f;

	/** La trace commence quand sa force dépasse ce chiffre (0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces")
	float trace_debut = 0.05f;

	/** Demi-largeur d'une trace [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces")
	float trace_demi_largeur_cm = 13.f;

	/** La trace posée à cette hauteur au-dessus de la route [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces")
	float trace_hauteur_cm = 1.5f;

	/** Couleur de la trace, rouge (sRGB, 0 à 1 ; notre choix : presque noir, le pack ne l'écrit pas) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces")
	float trace_couleur_r = 0.03f;

	/** Couleur de la trace, vert (sRGB, 0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces")
	float trace_couleur_v = 0.03f;

	/** Couleur de la trace, bleu (sRGB, 0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces")
	float trace_couleur_b = 0.03f;

	// ---- Étincelles des chocs (le choc est décidé par le serveur : vitesse de rapprochement de OnChoc) ----

	/** Petites étincelles au-delà de cette vitesse de choc (notre choix, à régler d'après l'essai) [km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Etincelles")
	float etincelles_petites_kmh = 15.f;

	/** Grosses étincelles au-delà de cette vitesse de choc (notre choix, à régler d'après l'essai) [km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Etincelles")
	float etincelles_grosses_kmh = 40.f;

	/** Au plus une gerbe d'étincelles par voiture dans cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Etincelles")
	float etincelles_fenetre_s = 0.1f;

	// ---- Police : gyrophares (2 par voiture, outil d'essai) et halos ----

	/** Vitesse de rotation des gyrophares [degrés/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float gyrophare_vitesse_deg_s = 540.f;

	/** Cône intérieur de la lumière d'un gyrophare [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float gyrophare_cone_interieur_deg = 10.f;

	/** Cône extérieur de la lumière d'un gyrophare [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float gyrophare_cone_exterieur_deg = 42.f;

	/** Intensité de la lumière d'un gyrophare (défaut du moteur, comme le pack) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float gyrophare_intensite = 5000.f;

	/** Portée de la lumière d'un gyrophare (défaut du moteur, comme le pack) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float gyrophare_portee_cm = 1000.f;

	/** Place des gyrophares, en avant du centre de la voiture (sur le toit) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float gyrophare_x_cm = -27.62f;

	/** Place des gyrophares, de part et d'autre de l'axe de la voiture (un à gauche, un à droite) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float gyrophare_y_cm = 32.98f;

	/** Couleur des gyrophares, rouge (sRGB, 0 à 1 ; STYLE.md : gyrophare #3A7BFF, bleu ; la police du pack est rouge) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float gyrophare_couleur_r = 0.2275f;

	/** Couleur des gyrophares, vert (sRGB, 0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float gyrophare_couleur_v = 0.4824f;

	/** Couleur des gyrophares, bleu (sRGB, 0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float gyrophare_couleur_b = 1.f;

	/** Un halo reste allumé cette durée… [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float halo_allume_s = 0.25f;

	/** … puis éteint cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float halo_eteint_s = 2.f;

	/** Éclat d'un halo allumé (Intensity du halo de police du pack) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float halo_intensite = 10.f;

	/** Taille la plus petite d'un halo (MinFlareSize du pack) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float halo_taille_min = 0.1f;

	/** Taille la plus grande d'un halo (MaxFlareSize du pack) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float halo_taille_max = 5.f;

	/** Côté du quad d'un halo du pack (S_QuadLightFlare, 50 × 50 cm) : diamètre d'un halo = halo_quad_cm × sa taille [cm] (T02q [4.1]) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float halo_quad_cm = 50.f;

	/**
	 * Distance à la caméra où un halo atteint halo_taille_max (CameraFadeLenght du halo du pack : 50 000 cm) ; notre choix : la taille
	 * grandit en ligne droite de halo_taille_min (contre la caméra) à halo_taille_max (à cette distance et au-delà), comme le halo du pack
	 * dont la taille va de l'une à l'autre selon la distance [cm] (T02q [4.1])
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float halo_taille_max_distance_cm = 50000.f;

	// ---- Police : flash à l'écran du joueur local quand une voiture de police est proche ----

	/** Flash plein jusqu'à cette distance de la voiture de police la plus proche [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flash")
	float flash_plein_m = 20.f;

	/** Aucun flash au-delà de cette distance (entre les deux, il baisse avec le carré de la distance) [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flash")
	float flash_nul_m = 80.f;

	/** Matériau du flash : rayon du masque radial (0 : centre de l'écran ; 1 : bord) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flash")
	float flash_masque_rayon = 0.7f;

	/** Matériau du flash : douceur du bord du masque radial */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flash")
	float flash_masque_densite = 0.2f;

	/** Matériau du flash : vitesse du clignotement [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flash")
	float flash_vitesse = 2.f;

	// ---- Lumières des effets (aucune ombre : fiche T02q, « Contraintes générales ») ----

	/** Les lumières des effets ne sont plus dessinées au-delà de cette distance de la caméra (notre choix : la portée du flash) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lumieres")
	float lumiere_distance_max_cm = 8000.f;
};

/** Accès à Data/CamerasVoitures.csv (table livrée /Game/Donnees/DT_CamerasVoitures, pas encore créée) */
namespace HotPointTableCamerasVoitures
{
	/** La ligne des voitures absentes du fichier (la première) */
	inline FName LigneDefaut() { return TEXT("DEFAUT"); }

	/**
	 * La ligne de la voiture NomVoiture (nom de sa ligne dans les tableaux du plugin, exemple Thunderbolt_T40) ; si elle n'est pas dans
	 * le fichier, la ligne DEFAUT (prévu : rien au journal). LigneUtiliseeOut (facultatif) dit laquelle a servi. Faux (et écrit dans le
	 * journal) si même DEFAUT manque. Fil du jeu seulement ; à garder par celui qui l'appelle (pas à chaque image : la lecture du CSV
	 * regarde la date du fichier).
	 */
	bool Trouver(FName NomVoiture, FHotPointLigneCameraVoiture& LigneOut, FName* LigneUtiliseeOut = nullptr);

	/** Les noms de toutes les lignes, dans l'ordre du CSV (DEFAUT d'abord) */
	TArray<FName> NomsLignes();

	/** Chemin complet de Data/CamerasVoitures.csv */
	FString CheminCsv();
}

/** Accès à Data/Effets.csv (table livrée /Game/Donnees/DT_Effets, pas encore créée) */
namespace HotPointTableEffets
{
	/** Nom de l'unique ligne */
	inline FName NomLigne() { return TEXT("DEFAUT"); }

	/** La ligne DEFAUT ; renvoie faux (et écrit dans le journal) si elle manque. Fil du jeu seulement ; à garder par celui qui l'appelle */
	bool Trouver(FHotPointLigneEffets& LigneOut);

	/** Chemin complet de Data/Effets.csv */
	FString CheminCsv();
}
