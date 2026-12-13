// Ligne de Data/Joueur.csv : tous les réglages du joueur à pied et de ses interactions (T02c).
// Le CSV est la source de vérité ; les noms de colonnes sont ceux des champs (ARCHITECTURE.md §6).
// La santé complète, les armes, le butin et la chaleur viennent avec T03 à T08.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointLigneJoueur.generated.h"

/** Le joueur : une seule ligne, JOUEUR */
USTRUCT(BlueprintType)
struct FHotPointLigneJoueur : public FTableRowBase
{
	GENERATED_BODY()

	// ---- Santé ----

	/** Santé maximale */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sante")
	float sante_max = 100.f;

	/** Santé perdue en sautant d'une voiture en marche (GAME_DESIGN §3) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sante")
	float sante_perdue_saut = 10.f;

	// ---- Déplacement à pied ----

	/** Vitesse de marche [cm/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deplacement")
	float vitesse_marche_cm_s = 350.f;

	/** Vitesse de course (Maj) [cm/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deplacement")
	float vitesse_course_cm_s = 600.f;

	/** Vitesse verticale au début d'un saut [cm/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deplacement")
	float saut_cm_s = 420.f;

	/** Contrôle en l'air, 0 à 1 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deplacement")
	float controle_en_l_air = 0.35f;

	/** Accélération au sol [cm/s²] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deplacement")
	float acceleration_marche_cm_s2 = 2000.f;

	/** Freinage au sol, quand on lâche les touches [cm/s²] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deplacement")
	float freinage_marche_cm_s2 = 2400.f;

	// ---- Corps et vue ----

	/** Hauteur des yeux au-dessus des pieds [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vue")
	float hauteur_yeux_cm = 165.f;

	/** Champ de vision à pied [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vue")
	float champ_vision_deg = 90.f;

	/** Rayon de la capsule de collision [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps")
	float rayon_capsule_cm = 34.f;

	/** Demi-hauteur de la capsule de collision [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps")
	float demi_hauteur_capsule_cm = 90.f;

	// ---- Interaction (touche E) ----

	/** Portée de la touche E [cm] (GAME_DESIGN §3 : environ 2 m) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	float distance_interaction_cm = 200.f;

	/** « Regarder » une chose, c'est l'avoir dans ce cône autour de la direction du regard [degrés, demi-angle] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	float cone_interaction_deg = 40.f;

	/** Durée de maintien de E pour voler une voiture garée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	float duree_vol_voiture_s = 2.f;

	// ---- Voiture ----

	/** Sous cette vitesse la sortie de voiture est normale ; au-dessus, le joueur saute [km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voiture")
	float vitesse_sortie_normale_kmh = 20.f;

	/** Distance à laquelle le joueur sort, mesurée depuis le côté de la voiture [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voiture")
	float distance_sortie_cm = 70.f;

	/** Saut d'une voiture : part de la vitesse de la voiture gardée par le joueur [%] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voiture")
	float saut_voiture_part_vitesse_pct = 60.f;

	/** Saut d'une voiture : vitesse vers l'extérieur [cm/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voiture")
	float saut_voiture_lateral_cm_s = 350.f;

	/** Saut d'une voiture : vitesse vers le haut [cm/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voiture")
	float saut_voiture_vertical_cm_s = 220.f;

	// ---- Portes ----

	/** Angle d'ouverture d'une porte [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Porte")
	float porte_angle_deg = 100.f;

	/** Durée d'ouverture ou de fermeture d'une porte [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Porte")
	float porte_duree_s = 0.6f;
};
