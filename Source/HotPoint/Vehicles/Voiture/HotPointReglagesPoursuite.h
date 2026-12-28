// Les réglages de la conduite de poursuite (T02p, conduite neuve écrite par nous) et des IA d'essai qui poursuivent ou fuient.
//   - Data/ConduitePoursuite.csv : une ligne, DEFAUT (la voiture du joueur et des IA : même voiture, aucune triche d'adhérence) ;
//   - Data/PiloteIA.csv : une ligne par comportement d'IA d'essai, POLICE (poursuit) et BANDIT (fuit).
// Le CSV est la source de vérité ; les noms de colonnes sont ceux des champs (ARCHITECTURE.md §6), en minuscules, l'unité dans le nom.
// Les valeurs par défaut des champs sont celles de la première ligne de chaque CSV (DEFAUT, POLICE).
// Aucune logique ici : seulement les chiffres. Le pas de physique ne lit jamais une table : la ligne est copiée sur le fil du jeu, le pas
// se sert de la copie (fiche T02p, « Contraintes générales »).
// Tables livrées /Game/Donnees/DT_ConduitePoursuite et /Game/Donnees/DT_PiloteIA : pas encore créées (l'éditeur lit le CSV ; jeu
// empaqueté : point à suivre, comme les tables du pack). Exprès hors de HotPointTablesJeu::Toutes() (HotPoint.T03.Livrees exigerait l'asset).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointReglagesPoursuite.generated.h"

/** La conduite de poursuite : une seule ligne, DEFAUT (Data/ConduitePoursuite.csv) */
USTRUCT(BlueprintType)
struct FHotPointLigneConduitePoursuite : public FTableRowBase
{
	GENERATED_BODY()

	// TC4 : données calculées par profil après lecture de la table, sans modifier le format CSV.
	bool bTC4 = false;
	float PartMotriceAvant = 0.f;
	float HauteurEffortM = 0.f;

	// ---- Corps ----

	/** Masse de la voiture [kg] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps")
	float masse_kg = 1300.f;

	/** Multiplie l'inertie du corps (1 : telle quelle ; plus : la voiture pivote plus lentement) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps")
	float echelle_inertie = 1.0f;

	/** Le centre de masse est abaissé de cette hauteur sous le centre de la boîte [cm] (plus bas : moins de roulis, moins de tonneaux) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps")
	float centre_masse_bas_cm = 15.f;

	/** Demi-longueur de la boîte de collision [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps")
	float demi_longueur_cm = 230.f;

	/** Demi-largeur de la boîte de collision [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps")
	float demi_largeur_cm = 92.f;

	/** Demi-hauteur de la boîte de collision [cm] (la boîte reste centrée à 55 cm du sol, caméra 20/20) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps")
	float demi_hauteur_cm = 30.f;

	// ---- Roues (une sonde sphérique par roue, lancée depuis son attache vers le bas de la voiture) ----

	/** Distance du centre aux essieux, avant et arrière [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roues")
	float demi_empattement_cm = 135.f;

	/** Distance du centre aux roues, gauche et droite [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roues")
	float demi_voie_cm = 80.f;

	/** Rayon d'une roue [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roues")
	float rayon_roue_cm = 34.f;

	/** Rayon de la sphère de sonde sous chaque roue [cm] (une sphère, pas un rayon fin : pas d'à-coups sur les bordures) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roues")
	float rayon_sonde_cm = 18.f;

	/** Longueur du ressort au repos, aussi la longueur de la sonde depuis l'attache [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roues")
	float longueur_ressort_cm = 32.f;

	/** Écrasement le plus grand du ressort avant la butée [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roues")
	float debattement_cm = 22.f;

	/** Raideur d'un ressort [N/m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roues")
	float raideur_n_m = 29000.f;

	/** Amortissement d'un ressort, sur la vitesse réelle du point de contact [N·s/m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roues")
	float amortissement_n_s_m = 3000.f;

	/** Barre anti-roulis, par essieu : force par mètre d'écart d'écrasement entre la roue gauche et la droite [N/m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roues")
	float anti_roulis_n_m = 12000.f;

	// ---- Moteur (pas de boîte de vitesses physique : une poussée qui suit la puissance) ----

	/** Vitesse de pointe, sans turbo [km/h] (la poussée s'y coupe en douceur) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moteur")
	float vitesse_max_kmh = 240.f;

	/** « Coupée en douceur » : la poussée s'éteint en ligne droite sur cette part de la vitesse de pointe, juste sous elle (0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moteur")
	float coupure_pointe_part = 0.05f;

	/** Accélération au départ, plein gaz, sur le plat [g] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moteur")
	float acceleration_depart_g = 0.85f;

	/** Puissance qui limite la poussée une fois lancée [kW] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moteur")
	float puissance_kw = 270.f;

	/** Traînée de l'air : force = ce chiffre × vitesse² [N·s²/m²] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moteur")
	float trainee_n_m2_s2 = 0.30f;

	/** Frein moteur, gaz lâché [g] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moteur")
	float frein_moteur_g = 0.05f;

	/** Freinage, frein à fond [g] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moteur")
	float frein_g = 1.2f;

	/** Adhérence en long, plafond de la poussée et du freinage [g] (réduite par l'accroche latérale en virage : l'accroche latérale passe avant) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moteur")
	float adherence_long_g = 1.4f;

	/** Vitesse la plus grande en marche arrière [km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moteur")
	float marche_arriere_max_kmh = 40.f;

	/** Frein tenu à l'arrêt pendant cette durée avant de passer en marche arrière [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moteur")
	float marche_arriere_delai_s = 0.15f;

	// ---- Virage (une vitesse de rotation visée, jamais plus que ce que l'adhérence permet) ----

	/** Adhérence latérale à 50 km/h et moins [g] (S17, 12/11 : 1,3 → 2,8, la conduite arcade : entre GTA Online ≈ 2 g et Rocket League
	 *  3 à 4,7 g ; rayon à 60 km/h 21,6 → 10,3 m) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Virage")
	float adherence_lat_g_50 = 3.5f;

	/** Adhérence latérale à 200 km/h et plus [g] (entre les deux : en ligne droite) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Virage")
	float adherence_lat_g_200 = 2.6f;

	/** Vitesse à laquelle l'accroche latérale ramène la trajectoire vers le nez [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Virage")
	float reponse_laterale_par_s = 20.f;

	/** Braquage des roues avant à basse vitesse, volant à fond [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Virage")
	float braquage_lent_deg = 36.f;

	/** Braquage des roues avant à grande vitesse, volant à fond [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Virage")
	float braquage_rapide_deg = 7.f;

	/** Vitesse à laquelle la rotation rejoint la rotation visée [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Virage")
	float lacet_reactivite_par_s = 12.f;

	/** Plafond du couple de lacet, en accélération angulaire [rad/s²] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Virage")
	float lacet_couple_max_rad_s2 = 9.f;

	/** Au-delà de cette vitesse de roulis ou de tangage, un couple ramène la part en trop [rad/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Virage")
	float roulis_tangage_max_rad_s = 2.5f;

	// ---- Volant (un seul limiteur, pas deux lissages empilés) ----

	/** De 0 à fond, à basse vitesse [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Volant")
	float volant_entree_lent_s = 0.12f;

	/** De 0 à fond, à grande vitesse [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Volant")
	float volant_entree_rapide_s = 0.20f;

	/** De fond à 0, touche lâchée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Volant")
	float volant_retour_s = 0.10f;

	/** D'un côté à fond à l'autre côté à fond [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Volant")
	float volant_inversion_s = 0.14f;

	// ---- Frein à main (Espace : la seule glissade voulue) ----

	/** Part de l'accroche latérale gardée frein à main tiré (0 à 1) (S17 : 0,65 → 0,3 avec l'adhérence à 2,8 g : la même accroche en glisse
	 *  qu'avant, ≈ 0,85 g, et l'élan gardé : 87 à 99 % de la vitesse) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreinMain")
	float frein_main_adherence = 0.3f;

	/** Ralentissement du frein à main sans gaz [g] (S17 : 0,6 → 0,9, le demi-tour garde 80° en 1,5 s avec la glisse bornée à 25°) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreinMain")
	float frein_main_decel_g = 0.9f;

	/** Rotation permise frein à main tiré, volant à fond [degrés/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreinMain")
	float frein_main_lacet_deg_s = 110.f;

	/** Angle de glisse au-delà duquel la rotation n'est plus poussée [degrés] (elle s'éteint sur 10° de plus ; avec l'élan de la rotation,
	 *  la glisse plafonne une dizaine de degrés plus haut : 44,5° mesurés à 35, tâche 4) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreinMain")
	float glisse_max_deg = 25.f;

	/** Frein à main lâché, l'accroche latérale revient en cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreinMain")
	float frein_main_retour_s = 0.25f;

	/** T02u, l'entrée en glisse progressive : l'effet du frein à main (rotation permise, accroche, freinage, poussée) monte régulièrement
	 *  en cette durée [s] (avant T02u : 0,05 s, d'un coup). Étude du 03/11 : Forza Horizon 4 atteint 20° de glisse en 0,34 s, le pack
	 *  (jugé plus fluide par le créateur) en 0,6 s ; le créateur donne des coups brefs (médiane 0,4 s) : 0,35 s donne 20° en 0,45 s */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreinMain")
	float frein_main_entree_s = 0.45f;

	/** T02u, l'élan gardé : part de la poussée du moteur gardée frein à main tiré (0 à 1 ; avant T02u : 0, le moteur coupé) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreinMain")
	float frein_main_poussee_part = 0.7f;

	/** T02u : le frein à main freine de frein_main_decel_g sans gaz (demi-tour), de cette valeur gaz à fond (glisse qui garde l'élan) [g] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreinMain")
	float frein_main_decel_gaz_g = 0.15f;

	/** T02u, la glisse qui se pose en douceur (le contre-braquage du jeu) : frein à main tiré, la rotation en plus de celle de la trajectoire
	 *  vaut ce nombre × les degrés qui restent jusqu'à glisse_max_deg [°/s par degré, soit par s] ; avant T02u, la rotation restait entière
	 *  jusqu'à glisse_max_deg puis s'éteignait sur 10° : la caisse s'arrêtait net (110 → 13 °/s en 0,3 s, trace du 03/11) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreinMain")
	float frein_main_tenue_par_s = 3.f;

	/** T02u, le filet de sécurité de la glisse : frein à main tiré, l'accélération de la rotation ne dépasse pas cette valeur, à la part du
	 *  frein à main (lacet_couple_max_rad_s2 sans frein à main : les virages normaux gardent leur vivacité) [rad/s²] ; 4,2 ≈ 240 °/s² (étude
	 *  du 03/11 : Forza Horizon 4 au frein à main 206 en moyenne, le pack 120 à 256 ; avant T02u 515) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreinMain")
	float frein_main_lacet_accel_max_rad_s2 = 4.2f;

	/** S17 (12/11), la sortie de glisse nette (le contre-braquage automatique des jeux d'arcade : Burnout, Need for Speed Most Wanted, Mario
	 *  Kart) : frein à main lâché, au-delà de sortie_glisse_seuil_deg de glisse, la rotation qui l'augmente encore ne dépasse pas celle de la
	 *  trajectoire moins ce nombre × les degrés en trop [°/s par degré, soit par s] ; 0 : comme avant S17 (la voiture continuait de pivoter
	 *  plus vite que sa trajectoire : 59 à 71° de glisse après avoir lâché Espace en virage, 1,5 s pour revenir, mesure du 12/11) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreinMain")
	float sortie_glisse_par_s = 8.f;

	/** S17 : la glisse permise sans contre-braquage automatique [degrés] (un virage serré à 2,8 g en garde 5 à 7) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreinMain")
	float sortie_glisse_seuil_deg = 8.f;

	// ---- Le drift (S17, 13/11 : « le dérapage doit ressembler à un vrai drift ») : lancé par Espace, tenu par le gaz, réglé au volant
	//      (CarX Street, Need for Speed Heat, Forza Horizon) ----

	/** 1 : le drift tenu au gaz ; 0 : comme le 12/11 (la glisse se referme dès qu'Espace est lâché) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_maintien = 1.f;

	/** Le drift est pris à partir de cette glisse [degrés] (Espace et gaz tenus) ; il finit sous drift_fin_deg */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_debut_deg = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_fin_deg = 5.f;

	/** … et sous cette vitesse [km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_vitesse_min_kmh = 30.f;

	/** Angle visé volant au milieu [degrés] (Forza Horizon : 30 à 35° idéal) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_angle_neutre_deg = 26.f;

	/** Angle visé volant à fond dans le virage [degrés] ; volant à fond à l'opposé (contre-braquage) : 0, le drift se referme */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_angle_max_deg = 38.f;

	/** Le nez rejoint l'angle visé à ce rythme [°/s par degré d'écart, soit par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_tenue_par_s = 4.f;

	/** Rotation du nez la plus forte en drift [°/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_lacet_max_deg_s = 200.f;

	/** Part de l'accroche latérale gardée en drift (0 à 1) : c'est elle qui fait tourner la trajectoire */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_adherence = 0.5f;

	/** Part de l'adhérence en long toujours donnée à la poussée en drift (les roues patinent mais poussent : la vitesse est tenue) ;
	 *  hors drift : 0,35 (forme du calcul) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_adherence_long_part = 0.7f;

	/** Drift fini : l'accroche revient en cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_retour_s = 0.25f;

	/** 29/11 (« améliorer le drift ») : en drift, gaz tenu, les pneus ne freinent pas plus que cela le long de la trajectoire [g] (la part
	 *  qui la fait tourner ne change pas) : la vitesse se tient au gaz, comme CarX Street et Forza Horizon ; 99 : aucune borne (avant) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_ralentissement_max_g = 99.f;

	/** 29/11 (drift 15/20 : « il sort trop vite du drift ») : gaz lâché en drift, l'angle visé baisse de tant par seconde au lieu que le
	 *  drift s'arrête (DirtFish : moins de gaz, moins d'angle, les pneus arrière reprennent peu à peu) ; le drift finit sous drift_fin_deg.
	 *  0 : le gaz lâché finit le drift aussitôt (avant) [degrés/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_leve_deg_s = 0.f;

	/** 29/11 : gaz repris, l'angle perdu revient à cette vitesse [degrés/s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_reprise_deg_s = 60.f;

	/** Le drift recharge le turbo : part de la réserve gagnée par seconde au-delà de drift_recharge_angle_deg (en plus de la recharge
	 *  normale ; Burnout, Need for Speed, Ridge Racer) ; 0 : non */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float turbo_recharge_drift_par_s = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift")
	float drift_recharge_angle_deg = 15.f;

	// ---- Turbo (Maj ; GAME_DESIGN §16 : vide en 5 s, plein en 10 s) ----

	/** Poussée en plus, turbo actif [%] (T02u : la poussée seule ; 120 = deux fois le +60 % du 03/11, demandé par le créateur) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float turbo_bonus_pct = 120.f;

	/** Vitesse de pointe en plus, turbo actif [%] (T02u ; 60 : 240 × 1,6 = 384 km/h, la pointe sous turbo d'avant le doublement) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float turbo_pointe_pct = 60.f;

	/** Plafond d'adhérence en long tant que le turbo pousse [g], au lieu de adherence_long_g (T02u : à 1,4 g, la poussée doublée était
	 *  rabotée sous 120 km/h ; 2,0 laisse passer 2,2 × acceleration_depart_g = 1,87 g) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float turbo_adherence_long_g = 2.f;

	/** Durée pour vider la jauge pleine [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float turbo_vidage_s = 5.f;

	/** Durée pour remplir la jauge vide [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float turbo_recharge_s = 10.f;

	/** Réserve nécessaire pour allumer le turbo [%] (une fois allumé, il tient jusqu'à vide) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turbo")
	float turbo_minimum_pct = 10.f;

	// ---- En l'air ----

	/** Vitesse à laquelle la voiture se remet à plat en l'air [par s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Air")
	float air_redressement_par_s = 3.f;

	/** En l'air, « un peu de lacet au volant » : cette part du couple de lacet permis au sol (0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Air")
	float air_lacet_part = 0.25f;

	/** Sur le toit et à l'arrêt pendant cette durée : remise sur ses roues sur place [s] (GAME_DESIGN §16) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Air")
	float remise_sur_roues_s = 2.f;

	// ---- Son et tableau de bord (rapport et régime seulement calculés, aucune boîte physique) ----

	/** Nombre de rapports virtuels */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Son")
	int32 rapports = 6;

	/** Régime au ralenti [tr/min] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Son")
	float regime_ralenti_rpm = 900.f;

	/** Régime le plus haut [tr/min] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Son")
	float regime_max_rpm = 7000.f;

	/** Cylindres du moteur, pour le son */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Son")
	int32 cylindres = 8;

	// ---- Mode ----

	/** 1 : la conduite du pack au départ (F7 pour passer à la conduite neuve) ; 0 : la conduite neuve au départ */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mode")
	bool mode_pack_au_depart = false;
};

/** Une IA d'essai (Data/PiloteIA.csv) : POLICE poursuit, BANDIT fuit ; les valeurs par défaut sont celles de POLICE */
USTRUCT(BlueprintType)
struct FHotPointLignePiloteIA : public FTableRowBase
{
	GENERATED_BODY()

	/** Le point visé sur le chemin est à vitesse × cette durée devant la voiture [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pilote")
	float anticipation_s = 0.8f;

	/** Distance la plus courte du point visé [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pilote")
	float anticipation_min_m = 10.f;

	/** Distance la plus longue du point visé [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pilote")
	float anticipation_max_m = 45.f;

	/** Part de l'adhérence latérale utilisée pour choisir la vitesse d'un virage (0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pilote")
	float marge_adherence = 0.85f;

	/** La cible est visée là où elle sera dans cette durée [s] (0 : là où elle est) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Poursuite")
	float prediction_cible_s = 1.0f;

	/** Plus près que cette distance et cible visible : droit sur elle, sans chemin [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Poursuite")
	float distance_directe_m = 35.f;

	/** Plus près que cette distance : plein gaz vers la portière arrière, pour percuter [m] (0 : ne percute jamais) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Poursuite")
	float distance_percuter_m = 18.f;

	/** Percuter : de combien de km/h au plus la police va plus vite que sa cible (0 : elle ne percute pas, elle suit à distance_percuter_m ;
	 *  500 : plein gaz) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Poursuite")
	float percuter_ecart_kmh = 500.f;

	/** Proche et visible, les rangs 1 et 2 visent à cette distance à gauche ou à droite de la position prévue de la cible [largeurs de voiture] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Poursuite")
	float decalage_rang_largeurs = 1.5f;

	/** Cible arrêtée : la police se pose contre sa portière et s'arrête à cette distance d'elle [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Poursuite")
	float arret_contre_m = 1.0f;

	/** Cible arrêtée : plus près que cette distance de sa portière, plus de gaz (pédales lâchées : le frein de maintien) [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Poursuite")
	float arret_pedales_m = 1.5f;

	/** Cible arrêtée : la vitesse d'approche compte sur cette part du freinage (frein_g) pour s'arrêter à arret_contre_m (0 à 1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Poursuite")
	float freinage_arret_part = 0.5f;

	/** Le chemin est recalculé toutes les replanif_s [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pilote")
	float replanif_s = 1.0f;

	/** Fuite : le but choisi est au moins à cette distance [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fuite")
	float fuite_distance_min_m = 150.f;

	/** Fuite : plus près du but que cette distance, il est atteint (un autre est choisi) [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fuite")
	float but_atteint_m = 20.f;

	/** Sous 3 km/h avec du gaz pendant cette durée : la voiture est coincée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Degager")
	float coince_s = 1.5f;

	/** Coincée : marche arrière, volant inversé, pendant cette durée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Degager")
	float recul_s = 1.2f;

	/** Bloquée : elle veut rouler mais ne sort pas d'un rond de ce rayon (la distance de « dégagée » de l'essai Poursuite.Coincee) [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Degager")
	float degage_m = 8.f;

	/** Bloquée (pas sortie du rond de degage_m) plus longtemps que cette durée, et aucun joueur proche en vue : reposée sur la chaussée la
	 *  plus proche [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Degager")
	float bloque_teleport_s = 6.f;

	/** Turbo quand la cible (poursuite) est plus loin, ou une police (fuite) plus près, que cette distance [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pilote")
	float turbo_au_dela_m = 40.f;

	/** Vitesse la plus grande que l'IA se permet [km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pilote")
	float vitesse_max_kmh = 230.f;
};

/** Accès à Data/ConduitePoursuite.csv (table livrée /Game/Donnees/DT_ConduitePoursuite, pas encore créée) */
namespace HotPointTableConduitePoursuite
{
	/** Nom de l'unique ligne */
	inline FName NomLigne() { return TEXT("DEFAUT"); }

	/** La ligne DEFAUT ; renvoie faux (et écrit dans le journal) si elle manque. Fil du jeu seulement, jamais dans le pas de physique */
	bool Trouver(FHotPointLigneConduitePoursuite& LigneOut);

	/** 29/11 : la conduite d'avant la reprise (le 20/20 du 13/11, 240 km/h), pour comparer au volant (F12) */
	inline FName NomLigneAvant() { return TEXT("AVANT_2911"); }

	/** La ligne Ligne (DEFAUT ou AVANT_2911) ; renvoie faux (et écrit dans le journal) si elle manque */
	bool Trouver(FName Ligne, FHotPointLigneConduitePoursuite& LigneOut);

	/** Chemin complet de Data/ConduitePoursuite.csv */
	FString CheminCsv();
}

/** Accès à Data/PiloteIA.csv (table livrée /Game/Donnees/DT_PiloteIA, pas encore créée) */
namespace HotPointTablePiloteIA
{
	/** La ligne Ligne (POLICE ou BANDIT) ; renvoie faux (et écrit dans le journal) si elle manque */
	bool Trouver(FName Ligne, FHotPointLignePiloteIA& LigneOut);

	/** Chemin complet de Data/PiloteIA.csv */
	FString CheminCsv();
}
