// Une ligne de Data/Arrestation.csv (T08a, fiche TASKS/T08a-arrestation.md, « Données ») : les chiffres de l'endurance, du plaquage,
// des menottes, de la mise à l'abri, de la réapparition et des mesures. Trois lignes : FACILE, MOYEN (par défaut), DUR (« facile »
// = pour le bandit), choisies par la version de la partie (élément A16). Les mêmes chiffres valent pour les humains et pour l'IA.
// Unités d'endurance : celles de Payday 2 (étude TASKS/JEU-arrestation.md §3) ; 50 unités à 2 par seconde = 25 s de course.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointLigneArrestation.generated.h"

USTRUCT(BlueprintType)
struct FHotPointLigneArrestation : public FTableRowBase
{
	GENERATED_BODY()

	// ---- Endurance (A1, A2) ----

	/** Réserve d'endurance d'un bandit [unités] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float endurance_reserve_bandit = 50.f;

	/** Réserve d'endurance d'un policier, humain ou IA [unités] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float endurance_reserve_police = 50.f;

	/** Ce que coûte une seconde de course [unités/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float endurance_baisse_par_s = 2.f;

	/** Ce que rend une seconde sans courir, après la pause [unités/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float endurance_recharge_par_s = 3.f;

	/** Temps sans courir avant que la réserve remonte [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float endurance_pause_s = 1.f;

	/** Après une réserve vide, la course ne reprend qu'au-dessus de ce niveau [unités] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float endurance_reprise = 4.f;

	/** Ce que coûte un saut [unités] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float endurance_saut = 2.f;

	/** Ce que coûte une esquive (élan, écart de côté, roulade) [unités] : plus qu'un saut (règle du créateur, 14/11) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float endurance_esquive = 3.f;

	/** Ce que coûte le second saut d'un double saut, en plus du premier [unités] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float endurance_double_saut = 3.f;

	/** Écart toléré entre la réserve du joueur et celle du serveur avant une correction [unités] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float endurance_ecart = 1.f;

	// ---- Plaquage, protection, menottes (A3 à A7) ----

	/** Portée du plaquage [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float plaquage_portee_m = 1.5f;

	/** Temps au sol après un plaquage [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float plaquage_au_sol_s = 5.f;

	/** Après un plaquage sans arrestation, temps pendant lequel on ne peut plus être plaqué [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float protection_plaquage_s = 5.f;

	/** Durée des menottes (E maintenu) [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float menottes_s = 4.f;

	/** Le bandit arrêté reste menotté sur place, à genoux, avant de partir en cellule s'il n'est pas délivré [s] (GDD maître §5 : 30 s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float arrete_sur_place_s = 30.f;

	// ---- La cellule du commissariat (T133 ; GDD maître §5) ----

	/** Peine en cellule, si la grille n'est pas forcée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float cellule_s = 180.f;

	/** Forcer la grille : E maintenu par un voleur libre [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float forcer_cellule_s = 8.f;

	// ---- Mise à l'abri, réapparition (A11, A12) ----

	/** Temps à rester dans une planque sans être vu pour mettre le butin à l'abri [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float abri_s = 10.f;

	/** Une planque de réapparition n'a aucun policier à moins de cette distance [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float reapparition_sans_police_m = 50.f;

	// ---- Mesures (A17, A18) ----

	/** Un bandit vu après ce temps sans l'avoir été : une nouvelle rencontre [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float rencontre_apres_s = 90.f;

	/** Un résumé de partie toutes les ... [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float resume_toutes_s = 600.f;

	// ---- S'accroupir, ramper, grimper (A20 ; GAME_DESIGN §3, 07/11) ----

	/** Vitesse accroupi [cm/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float accroupi_vitesse_cm_s = 180.f;

	/** Vitesse couché, en rampant [cm/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float rampe_vitesse_cm_s = 90.f;

	/** Demi-hauteur de la capsule accroupi ou couché (la même pour tous) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float accroupi_demi_hauteur_cm = 60.f;

	/** Hauteur des yeux couché (la vue du joueur) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float rampe_hauteur_yeux_cm = 45.f;

	/** Un obstacle plus bas se franchit d'un saut, pas en grimpant [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float grimper_hauteur_min_cm = 60.f;

	/** Le plus haut obstacle qu'on grimpe [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float grimper_hauteur_max_cm = 250.f;

	/** Durée d'une escalade [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float grimper_duree_s = 1.2f;

	/** Distance à laquelle on cherche l'obstacle devant soi, depuis le bord de la capsule [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float grimper_portee_cm = 90.f;

	/** Ce que coûte une escalade [unités d'endurance] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float endurance_grimper = 2.f;

	// ---- Menotté sur place, libération, succomber (GAME_DESIGN §8 et §9, décision du créateur du 08/11 ; fiche T08a, L1 à L6) ----

	/** Libérer un arrêté : E maintenu par un voleur [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float liberation_s = 5.f;

	/** Portée de la libération [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float liberation_portee_m = 2.f;

	/** Santé du libéré [points] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float liberation_sante = 50.f;

	/** Après sa libération, temps pendant lequel il ne peut pas être plaqué [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float liberation_protection_s = 10.f;

	/** Arrestation confirmée : la part saisie par la police ; seule la poche sûre revient [%] (créateur, 15/11, GAME_DESIGN §1, §8, §9) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float saisie_arrestation_pct = 100.f;

	/** Après avoir succombé et choisi le QG, le corps reste au sol [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float corps_s = 60.f;

	// ---- Blessés : à terre, ramper, se relever, dose de relevage (GAME_DESIGN §6 ; fiche T08a, B1 à B9 ; gestes du pack IRAP) ----

	/** Relever un allié avec une dose de relevage (au lieu des 5 s de Sante.csv) [s] (GAME_DESIGN §6, « Soins ») */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float releve_dose_s = 2.f;

	/** À terre, sur le ventre : ramper en avant [cm/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float blesse_ventre_cm_s = 30.f;

	/** À terre, sur le dos : se tirer en arrière, face à la menace [cm/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float blesse_dos_cm_s = 45.f;

	/** À terre : ramper sur le côté [cm/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float blesse_cote_cm_s = 25.f;

	/** À terre : hauteur des yeux (la vue du joueur) [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float blesse_yeux_cm = 30.f;

	/** La chute, au moment de la mise à terre : ni ramper ni tourner [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float blesse_chute_s = 0.8f;

	/** Se relever (seul, par un allié, après un plaquage) : le geste, immobile [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrestation")
	float blesse_relever_s = 2.f;

	/** La réserve du camp (vrai = policier) */
	float Reserve(bool bPolicier) const { return bPolicier ? endurance_reserve_police : endurance_reserve_bandit; }
};
