// Les lignes des trois tables des civils (S11 animations-civils, fiche TASKS/TM2-circulation-pietons.md, partie « S11 ») :
//   - Data/PNJ/Gestes.csv  : chaque animation d'un civil, rangée par groupe (marche, fuite, téléphone, parler, mains levées, caisse…) ;
//   - Data/PNJ/Foule.csv   : une ligne « FOULE », les réglages de la foule (densité, vitesses, réactions, menace, commerces, réseau) ;
//   - Data/PNJ/Civils.csv  : les 17 civils (session pnj-civils, 06-07/11) et leurs colonnes d'animation (allure, marche, fuite, rôles).
// Les champs s'appellent comme les colonnes (lecture d'Unreal : Data/HotPointTableCsv.h). Chiffres sourcés dans la fiche.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointPnjLignes.generated.h"

/** Data/PNJ/Gestes.csv : une animation d'un groupe */
USTRUCT(BlueprintType)
struct FHotPointLigneGestePnj : public FTableRowBase
{
	GENERATED_BODY()

	/** Le groupe (MARCHE_NEUTRE, FUITE_PANIQUE, TELEPHONE, PARLER, MAINS_LEVEES, POSTE…) que le serveur choisit */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geste")
	FName groupe;

	/** DEBUT (jouée une fois en entrant), BOUCLE (tirées au hasard l'une après l'autre), FIN (jouée en sortant) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geste")
	FName place;

	/** Chemin de l'animation (reciblée sur Manny) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geste")
	FString animation;

	/** Une BOUCLE tirée se joue ce nombre de fois de suite */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geste")
	int32 repetitions = 1;

	/** Cadence de base (la variation de ±10 % par civil s'y ajoute) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geste")
	float cadence = 1.f;

	/** Fondu d'entrée [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geste")
	float fondu_s = 0.3f;

	/** Poids au tirage dans le groupe */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geste")
	float poids = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geste")
	FString notes;

	/** Boucle de marche ou de fuite : sa vitesse de marche réelle [cm/s], mesurée au pied d'appui (Tools/pnj/mesurer_s11.py) ;
	 *  0 : mesurée au mouvement de la racine pendant la partie */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geste")
	float vitesse_propre_cms = 0.f;
};

/** Data/PNJ/Foule.csv, ligne « FOULE » */
USTRUCT(BlueprintType)
struct FHotPointLigneFoule : public FTableRowBase
{
	GENERATED_BODY()

	// ---- Densité (AC Unity : peu de PNJ pilotés, réutilisés ; 8 à 12 visibles par joueur) ----
	UPROPERTY(EditAnywhere, Category = "Foule") int32 par_joueur = 8;
	UPROPERTY(EditAnywhere, Category = "Foule") int32 plafond = 60;
	UPROPERTY(EditAnywhere, Category = "Foule") float rayon_joueur_m = 120.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float apparition_min_m = 60.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float apparition_hors_vue_min_m = 25.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float retrait_m = 160.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float corps_s = 180.f;

	// ---- Vitesses [cm/s] (Bohannon 1997) ----
	UPROPERTY(EditAnywhere, Category = "Foule") float marche_jeune_cms = 140.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float marche_adulte_cms = 130.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float marche_age_cms = 100.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float jogging_cms = 280.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float ecart_vitesse = 0.1f;
	UPROPERTY(EditAnywhere, Category = "Foule") float fuite_jeune_cms = 350.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float fuite_adulte_cms = 300.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float fuite_age_cms = 180.f;

	// ---- Vie de rue (Watch Dogs 2, GTA V) ----
	UPROPERTY(EditAnywhere, Category = "Foule") float part_activite = 0.3f;
	UPROPERTY(EditAnywhere, Category = "Foule") float part_groupe = 0.25f;
	UPROPERTY(EditAnywhere, Category = "Foule") float activite_min_s = 15.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float activite_max_s = 60.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float parler_min_s = 30.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float parler_max_s = 120.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float banc_min_s = 60.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float banc_max_s = 180.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float abribus_min_s = 20.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float abribus_max_s = 60.f;

	// ---- Réactions (Watch Dogs 2, Hitman, RDR2, Payday 2 ; contre Cyberpunk 2077) ----
	UPROPERTY(EditAnywhere, Category = "Foule") float audition_tir_m = 70.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float audition_tir_mur_m = 35.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float audition_coup_m = 15.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float contagion_m = 15.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float part_contagion = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Foule") float delai_min_s = 0.2f;
	UPROPERTY(EditAnywhere, Category = "Foule") float delai_max_s = 1.2f;
	UPROPERTY(EditAnywhere, Category = "Foule") float part_fuite = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Foule") float part_cache = 0.25f;
	UPROPERTY(EditAnywhere, Category = "Foule") float part_couche = 0.1f;
	UPROPERTY(EditAnywhere, Category = "Foule") float part_appel = 0.1f;
	UPROPERTY(EditAnywhere, Category = "Foule") float part_curieux = 0.05f;
	UPROPERTY(EditAnywhere, Category = "Foule") float peur_s = 30.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float mefiance_s = 60.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float cache_min_s = 20.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float cache_max_s = 40.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float appel_s = 15.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float fuite_distance_m = 40.f;

	// ---- Menace (GAME_DESIGN §4 : 8 m, 6 s, 3 s) ----
	UPROPERTY(EditAnywhere, Category = "Foule") float menace_m = 8.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float menace_s = 6.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float apres_menace_s = 3.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float visee_tolerance_cm = 60.f;

	// ---- Coups, blessures ----
	UPROPERTY(EditAnywhere, Category = "Foule") float a_terre_min_s = 2.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float a_terre_max_s = 4.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float vie = 100.f;

	// ---- Bousculade, voitures ----
	UPROPERTY(EditAnywhere, Category = "Foule") float bouscule_vitesse_cms = 350.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float bouscule_rayon_cm = 70.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float voiture_ecart_m = 8.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float voiture_vitesse_cms = 300.f;

	// ---- Clients des commerces (l'employé du comptoir est à S13 : Ville/Commerces) et serveurs de terrasse ----
	/** Types de lieux où des clients viennent au comptoir (repères CLIENT_1, CLIENT_2 ; séparés par « | ») */
	UPROPERTY(EditAnywhere, Category = "Foule") FString commerces_clients;
	UPROPERTY(EditAnywhere, Category = "Foule") float client_intervalle_min_s = 30.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float client_intervalle_max_s = 90.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float client_duree_min_s = 20.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float client_duree_max_s = 45.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float salut_rayon_m = 4.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float salut_intervalle_s = 60.f;
	/** Serveurs de café postés aux terrasses (Mobilier_VilleNeuve.csv, TERRASSE) près des joueurs, au plus */
	UPROPERTY(EditAnywhere, Category = "Foule") int32 serveurs_max = 6;
	/** Écart du serveur au centre de la terrasse [cm] */
	UPROPERTY(EditAnywhere, Category = "Foule") float serveur_ecart_cm = 140.f;

	// ---- Places des scènes (bancs, abribus de Data/VilleNeuve/Mobilier_VilleNeuve.csv) ----
	UPROPERTY(EditAnywhere, Category = "Foule") int32 banc_places = 2;
	UPROPERTY(EditAnywhere, Category = "Foule") float banc_ecart_cm = 55.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float banc_avant_cm = 35.f;
	UPROPERTY(EditAnywhere, Category = "Foule") int32 abribus_places = 3;
	UPROPERTY(EditAnywhere, Category = "Foule") float abribus_avant_cm = 120.f;

	// ---- Réseau ----
	UPROPERTY(EditAnywhere, Category = "Foule") float frequence_reseau_hz = 6.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float distance_reseau_m = 150.f;

	UPROPERTY(EditAnywhere, Category = "Foule") FString notes;

	// ---- Rythme de la rue (poids des activités ; le touriste : rôle TOURISTE de Civils.csv) ----
	/** Part des envies d'activité qui cherchent d'abord une scène (banc, abribus) */
	UPROPERTY(EditAnywhere, Category = "Foule") float scene_part = 0.4f;
	UPROPERTY(EditAnywhere, Category = "Foule") float poids_telephone = 3.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float poids_pause = 2.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float poids_flaner = 2.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float poids_lacets = 1.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float poids_attente = 1.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float poids_photo = 0.3f;
	UPROPERTY(EditAnywhere, Category = "Foule") float poids_photo_touriste = 4.f;
	/** Regarder une vitrine (seulement à moins de vitrine_rayon_m d'un commerce) */
	UPROPERTY(EditAnywhere, Category = "Foule") float poids_vitrine = 2.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float vitrine_rayon_m = 12.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float curieux_min_s = 10.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float curieux_max_s = 20.f;
	/** Deux passants qui se croisent à moins de ce rayon peuvent s'arrêter parler (un salut qui se touche : moins d'1,4 m) */
	UPROPERTY(EditAnywhere, Category = "Foule") float rencontre_rayon_cm = 140.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float rencontre_part = 0.3f;
	UPROPERTY(EditAnywhere, Category = "Foule") float rencontre_periode_s = 2.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float bouscule_repos_s = 3.f;

	// ---- Voitures : s'écarter ----
	UPROPERTY(EditAnywhere, Category = "Foule") float voiture_passage_cm = 250.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float voiture_delai_s = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Foule") float voiture_fuite_cm = 300.f;
	/** Au-delà de ce délai avant le passage : un petit pas (0,6 m) ; en deçà : le grand pas (1 m) */
	UPROPERTY(EditAnywhere, Category = "Foule") float voiture_ecart_court_s = 0.8f;

	// ---- Voitures : le choc (GAME_DESIGN §6 : ne bloquent jamais une voiture, peuvent être tués ; GTA V) ----
	/** En dessous : bousculé ; au-dessus : renversé (à terre, blessé) */
	UPROPERTY(EditAnywhere, Category = "Foule") float voiture_renverse_cms = 300.f;
	/** Au-dessus : tué (40 km/h) */
	UPROPERTY(EditAnywhere, Category = "Foule") float voiture_tue_cms = 1100.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float voiture_degats_min = 20.f;
	/** Marge autour de la caisse de la voiture [cm] */
	UPROPERTY(EditAnywhere, Category = "Foule") float voiture_marge_cm = 15.f;

	// ---- Riposte du volé (GAME_DESIGN §6 « parfois il frappe ou sort une arme » ; 15 % se défendent : JP-StreetRobbery, T06d [C47]) ----
	UPROPERTY(EditAnywhere, Category = "Foule") float riposte_frappe_part = 0.12f;
	UPROPERTY(EditAnywhere, Category = "Foule") float riposte_tir_part = 0.03f;
	UPROPERTY(EditAnywhere, Category = "Foule") float riposte_frappe_portee_m = 1.8f;
	UPROPERTY(EditAnywhere, Category = "Foule") float riposte_frappe_degats = 10.f;
	/** Le coup part à cet instant du geste [s] */
	UPROPERTY(EditAnywhere, Category = "Foule") float riposte_frappe_instant_s = 0.35f;
	UPROPERTY(EditAnywhere, Category = "Foule") float riposte_tir_degats = 20.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float riposte_tir_precision_pct = 35.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float riposte_tir_portee_m = 15.f;
	/** Les coups de feu partent à ces instants après le début du geste (dégainer, viser) [s], séparés par « | » */
	UPROPERTY(EditAnywhere, Category = "Foule") FString riposte_tir_instants_s;

	// ---- « À terre ! » (GAME_DESIGN §6, TB1 QB7 = B) ----
	UPROPERTY(EditAnywhere, Category = "Foule") float a_terre_ordre_m = 15.f;
	/** Tant qu'un bandit armé reste à moins de ce rayon, ils restent couchés et n'appellent pas */
	UPROPERTY(EditAnywhere, Category = "Foule") float a_terre_bandit_m = 20.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float a_terre_relever_s = 10.f;

	// ---- Témoins ----
	/** Un corps vu à moins de cette distance, ligne dégagée : il fuit puis appelle (CORPS_TROUVE) */
	UPROPERTY(EditAnywhere, Category = "Foule") float corps_vu_m = 12.f;

	// ---- Distributeurs (D10 de T06d ; durée, détour et rythme : Data/Distributeurs.csv) ----
	/** La journée de jeu [s] (GAME_DESIGN §6 : 2 h) : un retrait par distributeur toutes les jour_jeu_s / civil_retraits_par_jour_jeu */
	UPROPERTY(EditAnywhere, Category = "Foule") float jour_jeu_s = 7200.f;
	/** Après un retrait, sa carte est sûre dans son portefeuille pendant ce temps [s] (T06d : 100 %) */
	UPROPERTY(EditAnywhere, Category = "Foule") float distributeur_apres_s = 600.f;

	// ---- Heure du jeu (horloge commune Data/HotPointHorloge) ----
	UPROPERTY(EditAnywhere, Category = "Foule") float nuit_debut_h = 22.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float nuit_fin_h = 6.f;
	/** La nuit, la densité et le plafond sont multipliés par ce nombre */
	UPROPERTY(EditAnywhere, Category = "Foule") float densite_nuit = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Foule") float terrasse_ouverture_h = 7.f;
	UPROPERTY(EditAnywhere, Category = "Foule") float terrasse_fermeture_h = 23.f;

	// ---- Sons et objet de la riposte (chemins ; vide : muet, en attendant la demande d'assets) ----
	UPROPERTY(EditAnywhere, Category = "Foule") FString son_cri;
	UPROPERTY(EditAnywhere, Category = "Foule") FString son_panique;
	UPROPERTY(EditAnywhere, Category = "Foule") FString son_appel;
	UPROPERTY(EditAnywhere, Category = "Foule") FString son_supplie;
	UPROPERTY(EditAnywhere, Category = "Foule") FString son_bousculade;
	UPROPERTY(EditAnywhere, Category = "Foule") FString son_frappe;
	UPROPERTY(EditAnywhere, Category = "Foule") FString son_tir;
	/** Part des civils qui crient en se mettant à fuir (les autres fuient en silence) */
	UPROPERTY(EditAnywhere, Category = "Foule") float cri_part = 0.4f;
	UPROPERTY(EditAnywhere, Category = "Foule") FString pistolet_maillage;
	UPROPERTY(EditAnywhere, Category = "Foule") FName pistolet_point;
	/** Les actes d'un commerce (crimes ButinPorte de S13) qui se voient : les civils à 15 m réagissent (séparés par « | ») */
	UPROPERTY(EditAnywhere, Category = "Foule") FString actes_vus;
};

/** Data/PNJ/Civils.csv : un civil (colonnes de pnj-civils, puis celles de S11) */
USTRUCT(BlueprintType)
struct FHotPointLigneCivilPnj : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Civil") FString type;
	UPROPERTY(EditAnywhere, Category = "Civil") FString dossier;
	UPROPERTY(EditAnywhere, Category = "Civil") int32 age = 30;
	UPROPERTY(EditAnywhere, Category = "Civil") FString peau;
	UPROPERTY(EditAnywhere, Category = "Civil") FString variation_peau;
	UPROPERTY(EditAnywhere, Category = "Civil") FString corpulence;
	UPROPERTY(EditAnywhere, Category = "Civil") FString cheveux;
	UPROPERTY(EditAnywhere, Category = "Civil") FString barbe;
	UPROPERTY(EditAnywhere, Category = "Civil") FString tenue;
	UPROPERTY(EditAnywhere, Category = "Civil") FString objets_portes;
	UPROPERTY(EditAnywhere, Category = "Civil") FString source_temoin;
	UPROPERTY(EditAnywhere, Category = "Civil") FString quartiers;
	UPROPERTY(EditAnywhere, Category = "Civil") FString notes;

	// ---- S11 ----
	/** Le maillage du civil (sur le squelette de Manny) */
	UPROPERTY(EditAnywhere, Category = "Civil") FString maillage;
	/** JEUNE, ADULTE ou AGE : ses vitesses (Foule.csv) */
	UPROPERTY(EditAnywhere, Category = "Civil") FName allure;
	/** Groupe de Gestes.csv de sa marche et de sa fuite */
	UPROPERTY(EditAnywhere, Category = "Civil") FName marche;
	UPROPERTY(EditAnywhere, Category = "Civil") FName fuite;
	/** PASSANT, COMMERCE, GARDE (séparés par « | ») */
	UPROPERTY(EditAnywhere, Category = "Civil") FString roles;
	/** Poids au tirage des passants (0 : jamais dans la rue) */
	UPROPERTY(EditAnywhere, Category = "Civil") float poids_foule = 0.f;
	/** Multiplie ses chances de riposter quand on le vole (Foule.csv, riposte_*) : 0 jamais. Aucun type n'est plus armé qu'un
	 *  autre (GAME_DESIGN §13 : rien n'est lié au type) ; seule l'allure compte (un âgé ne sort jamais d'arme) */
	UPROPERTY(EditAnywhere, Category = "Civil") float riposte = 1.f;
};
