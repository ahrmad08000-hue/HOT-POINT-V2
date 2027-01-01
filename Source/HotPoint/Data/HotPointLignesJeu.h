// Les lignes des tableaux de réglage du jeu (T03) : armes, munitions, butin, chaleur, « Se faire oublier ».
// Un CSV par tableau, dans Data/ ; le CSV est la source de vérité ; les noms de colonnes sont ceux des champs (ARCHITECTURE.md §6).
// Aucune logique ici : seulement les chiffres. Ce qui s'en sert vient avec T04 (chaleur), T05 (armes), T06 (butin).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointLignesJeu.generated.h"

/** Une arme (GAME_DESIGN §6) : Data/Armes.csv, une ligne par arme (COUTEAU, PISTOLET, MITRAILLETTE, MITRAILLEUSE) */
USTRUCT(BlueprintType)
struct FHotPointLigneArme : public FTableRowBase
{
	GENERATED_BODY()

	/** Dégâts d'un coup ou d'un tir, sur 100 de santé, quand c'est un joueur qui tient l'arme (GDD maître §9) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float degats = 0.f;

	/** Les mêmes quand une IA tient l'arme (police, vigile, commerçant) : plus doux, sinon ils abattraient en trois balles (T132) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float degats_ia = 0.f;

	/** Les dégâts d'un coup selon qui tient l'arme ; sans chiffre pour l'IA, les mêmes pour tous */
	float DegatsDe(bool bTenueParUneIA) const { return (bTenueParUneIA && degats_ia > 0.f) ? degats_ia : degats; }

	/** Coups ou tirs par seconde */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float cadence_par_s = 1.f;

	/** Munitions dans un chargeur (0 : pas de chargeur, le couteau) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	int32 chargeur = 0;

	/** Portée [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float portee_m = 1.f;

	/** Durée du rechargement [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float rechargement_s = 0.f;

	/** Le stock de munitions utilisé : LEGER, LOURD ou AUCUN (Munitions.csv) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	FName calibre = TEXT("AUCUN");

	/** L'acte de chaleur de cette arme (ChaleurActes.csv) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	FName acte_chaleur;

	/** Une rafale est une série de tirs séparés de moins de cette durée [s] (0 : un tir = un acte) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float rafale_pause_s = 0.f;

	/** Au-delà de cette distance [m], les dégâts baissent (0 : jamais) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float degats_baisse_apres_m = 0.f;

	/** Perte de dégâts à la portée maximale [%], en descendant de façon régulière depuis `degats_baisse_apres_m` */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float degats_baisse_pct = 0.f;

	/** Vitesse du porteur [%] (100 : normale ; la mitrailleuse ralentit) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float vitesse_porteur_pct = 100.f;

	/** Silencieuse : n'alerte personne */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	bool silencieux = false;

	/** Part de la vie d'un véhicule retirée par tir [%] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float degats_vehicule_pct = 0.f;

	/** Temps pour mettre à terre quelqu'un qui a `Sante` points de santé, tous les tirs au but [s] : nombre de coups / cadence */
	float TempsMiseATerreS(float Sante) const
	{
		return (degats > 0.f && cadence_par_s > 0.f) ? FMath::CeilToFloat(Sante / degats) / cadence_par_s : 0.f;
	}
};

/** Un stock de munitions partagé par calibre (GAME_DESIGN §6) : Data/Munitions.csv, lignes LEGER et LOURD */
USTRUCT(BlueprintType)
struct FHotPointLigneMunitions : public FTableRowBase
{
	GENERATED_BODY()

	/** Munitions à la première apparition */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Munitions")
	int32 depart = 0;

	/** Munitions à la réapparition */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Munitions")
	int32 reapparition = 0;

	/** Maximum qu'on peut porter */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Munitions")
	int32 plafond = 0;
};

/** Une chose qu'un point de fouille peut contenir (GAME_DESIGN §4 et §6) : Data/Butin.csv, par type de lieu ET par type de point (T06a) */
USTRUCT(BlueprintType)
struct FHotPointLigneButin : public FTableRowBase
{
	GENERATED_BODY()

	/** Le type de lieu : une ligne de Data/TypesLieux.csv (SUPERETTE, MAISON, ARMURERIE...) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Butin")
	FName lieu;

	/** Le type de point de fouille (T06a, E2) : CAISSE, COFFRE, RESERVE, RATELIER... ; chaque point de ce type tire ses lignes */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Butin")
	FName objectif;

	/** PIECES, MUNITIONS ou ARME */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Butin")
	FName categorie;

	/** PIECES, un calibre (LEGER, LOURD) ou une arme (Armes.csv) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Butin")
	FName objet;

	/** Quantité trouvée : entre ces deux nombres (pièces, munitions ; 1 pour une arme) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Butin")
	int32 quantite_min = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Butin")
	int32 quantite_max = 1;

	/** Chance que le point de fouille contienne cette chose [%] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Butin")
	float chance_pct = 100.f;

	/** Groupe exclusif (T06a, E2) : dans un groupe, les lignes sont tirées dans l'ordre du CSV et la première qui sort arrête le groupe ; vide : aucun */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Butin")
	FName groupe;

	/** Quand la ligne vaut (T06a, E2) : vide = toujours ; OUVERT ou FERME = selon l'état du lieu au début de la visite */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Butin")
	FName quand;
};

/** Un palier de chaleur (GAME_DESIGN §5) : Data/Chaleur.csv, lignes PALIER_1 à PALIER_4 */
USTRUCT(BlueprintType)
struct FHotPointLignePalierChaleur : public FTableRowBase
{
	GENERATED_BODY()

	/** Numéro du palier, de 1 à 4 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chaleur")
	int32 palier = 1;

	/** Le palier couvre la chaleur de `chaleur_min` à `chaleur_max` (échelle de 0 à 100) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chaleur")
	int32 chaleur_min = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chaleur")
	int32 chaleur_max = 25;

	/** Rayon de la zone de recherche donnée à la police [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chaleur")
	float zone_rayon_m = 300.f;

	/** La zone est donnée à la police toutes les `zone_periode_s` secondes */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chaleur")
	float zone_periode_s = 60.f;

	/** La zone est centrée sur le dernier délit (palier 1) plutôt que sur le joueur */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chaleur")
	bool zone_sur_dernier_delit = false;

	/** Le centre de la zone est décalé au hasard jusqu'à ce pourcentage du rayon (la zone contient toujours le joueur) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chaleur")
	float zone_decalage_pct = 0.f;
};

/** Les points de chaleur d'un acte (GAME_DESIGN §5 et §6) : Data/ChaleurActes.csv, une ligne par acte */
USTRUCT(BlueprintType)
struct FHotPointLigneActeChaleur : public FTableRowBase
{
	GENERATED_BODY()

	/** Points de chaleur ajoutés à chaque fois que l'acte se produit */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chaleur")
	float points = 0.f;

	/** Sorte de l'acte (GAME_DESIGN §5, posture) : vrai = violence (le bandit devient « armé » quand elle est signalée), faux = délit (T04b, A1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chaleur")
	bool violence = false;

	/** Signalement que l'acte produit de lui-même (une ligne de Signalements.csv) : seulement les tirs, COUP_DE_FEU ou RAFALE ; vide sinon (T04b, A1, règle 10) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chaleur")
	FName signalement;

	/** L'acte rend-il recherché ? Faux pour les délits discrets, connus seulement si quelqu'un les voit, et pour les marqueurs à 0 point (T04b, A1 et A4) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chaleur")
	bool rend_recherche = true;
};

/** « Se faire oublier » (GAME_DESIGN §5) : Data/Oubli.csv, une seule ligne, OUBLI */
USTRUCT(BlueprintType)
struct FHotPointLigneOubli : public FTableRowBase
{
	GENERATED_BODY()

	/** Temps pour remplir la barre et baisser d'un palier [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Oubli")
	float duree_palier_s = 60.f;

	/** La barre se remplit plus vite en planque (multiplicateur) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Oubli")
	float multiplicateur_planque = 2.f;

	/** ... et plus lentement en portant du butin */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Oubli")
	float multiplicateur_butin = 0.5f;

	/** Part de la barre gagnée en changeant de voiture (une fois par palier) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Oubli")
	float bonus_voiture = 0.3333f;

	/** Part de la barre gagnée en changeant de tenue (une fois par palier ; pas dans le prototype) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Oubli")
	float bonus_tenue = 0.3333f;

	/** Vu par un policier plus longtemps que cela : la barre retombe à zéro [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Oubli")
	float vu_remise_a_zero_s = 3.f;

	/** À partir de ce palier, la barre ne se remplit qu'en planque ou à un point d'extraction */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Oubli")
	int32 palier_planque_seulement = 4;
};

/** La santé et la mise à terre (GAME_DESIGN §6 « Mise à terre », T05a) : Data/Sante.csv, une seule ligne, SANTE */
USTRUCT(BlueprintType)
struct FHotPointLigneSante : public FTableRowBase
{
	GENERATED_BODY()

	/** Un allié (même camp) relève un personnage à terre en maintenant E pendant ce temps [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sante")
	float releve_allie_s = 5.f;

	/** Agonie (GAME_DESIGN §6) : à terre, personne ne se relève seul ; au bout de ce temps sans relève ni menottes, il meurt [s].
	 *  Un policier hors joueur de la base garde `reapparition_police_s` ; 2 min 30, chiffre du créateur */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sante")
	float agonie_s = 150.f;

	/** Sans aide, un policier à terre réapparaît après ce temps [s] (au commissariat ; prototype : au point de départ) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sante")
	float reapparition_police_s = 30.f;

	/** Santé rendue par un relevé par un allié (hypothèse T05a) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sante")
	float sante_releve_allie = 50.f;

	/** Largeur de la trace d'un coup de couteau (rayon de la sphère tracée depuis les yeux) [cm] (hypothèse T05a) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sante")
	float coup_rayon_cm = 20.f;
};

/** Les policiers IA à pied (GAME_DESIGN §3 et §5, T07a) : Data/Police.csv, une seule ligne, POLICE */
USTRUCT(BlueprintType)
struct FHotPointLignePolice : public FTableRowBase
{
	GENERATED_BODY()

	/** Places de police par serveur (GAME_DESIGN §3 : 10) ; les policiers IA ne dépassent jamais les places libres */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	int32 places_police = 10;

	/** Policiers IA voulus quand le palier le plus haut parmi les recherchés est 1, 2, 3 ou 4 (hypothèse T07a) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	int32 ia_palier_1 = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	int32 ia_palier_2 = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	int32 ia_palier_3 = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	int32 ia_palier_4 = 8;

	/** Un policier IA apparaît au plus toutes ces secondes (ils arrivent un par un) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float apparition_intervalle_s = 3.f;

	/** Il apparaît entre ces deux distances du centre de la zone de recherche [m], sur le maillage de navigation */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float apparition_distance_min_m = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float apparition_distance_max_m = 150.f;

	/** ...et jamais à moins de cette distance d'un recherché [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float apparition_loin_des_bandits_m = 40.f;

	/** Plus personne de recherché : les policiers IA disparaissent après ce temps [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float retrait_s = 20.f;

	/** Vitesse de marche du policier IA [cm/s] (la course vient avec T07b) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float vitesse_marche_cm_s = 350.f;

	/** Il est « arrivé » à cette distance du point visé [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float arrivee_rayon_cm = 150.f;

	/** Pause entre deux points parcourus dans la zone [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float recherche_pause_s = 1.5f;

	/** Il voit jusqu'à cette distance [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float vue_distance_m = 40.f;

	/** Ouverture totale de son cône de vision [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float vue_angle_deg = 90.f;

	/** À cette distance ou moins [m], la jauge de repérage se remplit en `reperage_pres_s` ; à `vue_distance_m`, en `reperage_loin_s` (GAME_DESIGN §5 : 1 à 3 s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float reperage_pres_m = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float reperage_pres_s = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float reperage_loin_s = 3.f;

	/** Hors de vue, la jauge (0 à 1) redescend de cette part par seconde */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float reperage_baisse_par_s = 0.5f;

	/** Voitures de police IA voulues quand le palier le plus haut est 1, 2, 3 ou 4 (08.15) ; une voiture = une place : son conducteur est
	 *  un des policiers IA ci-dessus */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	int32 voitures_palier_1 = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	int32 voitures_palier_2 = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	int32 voitures_palier_3 = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	int32 voitures_palier_4 = 3;

	/** Une voiture de police arrive au plus toutes ces secondes */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_renfort_s = 20.f;

	/** Elle arrive par la route, entre ces deux distances du centre de la zone [m]... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_apparition_min_m = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_apparition_max_m = 260.f;

	/** ...et jamais à moins de cette distance d'un joueur, ni sous ses yeux [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_loin_des_joueurs_m = 90.f;

	/** Au volant, il voit une VOITURE jusqu'à cette distance [m] (un piéton : vue_distance_m, comme à pied) et sous cet angle [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_vue_distance_m = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_vue_angle_deg = 130.f;

	/** Perdu de vue : il va où sa cible allait pendant ce temps [s], puis fouille la zone */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_memoire_s = 6.f;

	/** Fouiller la zone à cette vitesse, sirène éteinte [km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_patrouille_kmh = 45.f;

	/** Le recherché est à pied à moins de cette distance : il s'arrête et descend [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_descente_m = 20.f;

	/** 27/12 : hors des rues (herbe, place, plage), il ne roule pas plus vite que cela [km/h] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_terrain_kmh = 60.f;

	/** 27/12 : à pied, celui qu'il poursuit (déjà « vu ») reste vu jusqu'à cette distance [m] et sous cet angle [degrés], tant que rien ne le cache */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float poursuite_vue_distance_m = 65.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float poursuite_vue_angle_deg = 200.f;

	/** 27/12 : à pied, il l'a perdu : il court là où il l'a vu pendant ce temps au plus [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float poursuite_piste_s = 12.f;

	/** Descendu, il reprend sa voiture si elle est à moins de cette distance et que le recherché repart [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_remonter_m = 40.f;

	/** Sa voiture laissée vide disparaît après ce temps, quand aucun joueur n'est à moins de 60 m [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_abandon_s = 60.f;

	/** Un policier à pied plus loin que cela de sa zone, que personne ne voit, est relevé par une voiture [m] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police")
	float voiture_releve_m = 150.f;

	/** Voitures de police IA voulues pour un palier de chaleur */
	int32 VoituresPourPalier(int32 Palier) const
	{
		switch (Palier)
		{
		case 1: return voitures_palier_1;
		case 2: return voitures_palier_2;
		case 3: return voitures_palier_3;
		case 4: return voitures_palier_4;
		default: return 0;
		}
	}

	/** Policiers IA voulus pour un palier de chaleur (0 : aucun) */
	int32 PoliciersPourPalier(int32 Palier) const
	{
		switch (Palier)
		{
		case 1: return ia_palier_1;
		case 2: return ia_palier_2;
		case 3: return ia_palier_3;
		case 4: return ia_palier_4;
		default: return 0;
		}
	}

	/** Temps pour remplir la jauge à cette distance [s] : `reperage_pres_s` de près, `reperage_loin_s` à la limite de la vue, en ligne droite entre les deux */
	float TempsReperageS(float DistanceM) const
	{
		const float Largeur = vue_distance_m - reperage_pres_m;
		const float Part = Largeur > 0.f ? FMath::Clamp((DistanceM - reperage_pres_m) / Largeur, 0.f, 1.f) : 0.f;
		return FMath::Lerp(reperage_pres_s, reperage_loin_s, Part);
	}
};

/** Le tir vérifié par le serveur malgré le retard (T05b, fiche T05b) : Data/Tir.csv, une seule ligne, TIR */
USTRUCT(BlueprintType)
struct FHotPointLigneTir : public FTableRowBase
{
	GENERATED_BODY()

	/** Le serveur garde les positions de chaque personnage pendant ce temps [s] (pour rejouer les cibles à l'instant du tir) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tir")
	float historique_s = 1.f;

	/** Un tir n'est jamais rejoué plus loin dans le passé que cela [s] (un client ne peut pas tirer « dans le passé ») */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tir")
	float rembobinage_max_s = 0.3f;

	/** Réglage fin de l'instant auquel le client voit les autres [s], retiré à l'heure du serveur estimée chez lui (déjà en retard d'un aller simple) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tir")
	float vue_delai_s = 0.f;

	/** Écart admis entre l'œil envoyé par le client et l'œil connu du serveur [cm] ; au-delà, le serveur prend le sien */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tir")
	float oeil_tolerance_cm = 150.f;

	/** Épaisseur d'une balle [cm] (le couteau a sa propre largeur dans Sante.csv) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tir")
	float balle_rayon_cm = 5.f;

	/** Durée du trait provisoire d'un tir [s] (ligne de débogage, absente du jeu livré) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tir")
	float trait_duree_s = 0.15f;

	/** Tirer avec un chargeur vide lance le rechargement tout seul */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tir")
	bool rechargement_auto = true;
};
