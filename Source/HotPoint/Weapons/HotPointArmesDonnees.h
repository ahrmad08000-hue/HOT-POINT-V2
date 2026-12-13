// Les réglages des armes à feu (S8 armes-tir, 11/11 ; fiche TASKS/T05c-armes-tir.md) : trois tables en plus d'Armes.csv (T03), qui garde
// les chiffres de jeu (dégâts, cadence, chargeur, portée, rechargement, calibre, chaleur, rafale, chute des dégâts, vitesse, voitures).
//   - Data/Armes_Tir.csv      : la sensation du tir (mode, plombs, dispersion, recul, visée, sortie, traceur), une ligne par arme ;
//   - Data/Armes_Visuels.csv  : ce qu'on voit et entend (nom affiché, modèle, points d'attache, étui, animations, sons, effets), par arme ;
//   - Data/Armes_Reglages.csv : les règles communes (une ligne REGLAGES : arme au sol, première personne, écran, effets, bornes du tir).
// Comme les autres tables (HotPointTableCsv.h) : le CSV est lu dans l'éditeur, la Data Table livrée /Game/Armes/Donnees/DT_* dans le jeu
// (créées par l'outil Atelier.CreerTablesArmes, vérifiées par HotPoint.T05c.Tables).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointArmesDonnees.generated.h"

class FHotPointTableCsv;
class UPrimitiveComponent;
class USceneComponent;
class USkeletalMesh;
class USkeletalMeshComponent;

/** La sensation du tir d'une arme (Data/Armes_Tir.csv) */
USTRUCT(BlueprintType)
struct FHotPointLigneArmeTir : public FTableRowBase
{
	GENERATED_BODY()

	/** COUP (un tir par clic), AUTO (tant que le clic est tenu), POMPE ou VERROU (un tir par clic, réarmement compris dans la cadence) */
	UPROPERTY(EditAnywhere, Category = "Tir")
	FName mode = TEXT("COUP");

	/** Nombre de projectiles par tir (8 pour le fusil à pompe) ; les dégâts d'Armes.csv sont ceux d'un projectile */
	UPROPERTY(EditAnywhere, Category = "Tir")
	int32 plombs = 1;

	/** Demi-angle du cône des plombs autour de la visée [deg] (fusil à pompe), en plus de la dispersion */
	UPROPERTY(EditAnywhere, Category = "Tir")
	float plombs_cone_deg = 0.f;

	/** Dispersion (demi-angle du cône) [deg] : à la hanche, en visée */
	UPROPERTY(EditAnywhere, Category = "Tir")
	float dispersion_hanche_deg = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Tir")
	float dispersion_visee_deg = 0.3f;

	/** Ajoutée à pleine vitesse de course [deg] (proportionnelle à la vitesse au sol) */
	UPROPERTY(EditAnywhere, Category = "Tir")
	float dispersion_mouvement_deg = 1.5f;

	/** Ajoutée en l'air [deg] */
	UPROPERTY(EditAnywhere, Category = "Tir")
	float dispersion_saut_deg = 4.f;

	/** Ouverture ajoutée par tir [deg], son plafond [deg], son retour [deg/s] */
	UPROPERTY(EditAnywhere, Category = "Tir")
	float dispersion_par_tir_deg = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Tir")
	float dispersion_max_deg = 4.f;

	UPROPERTY(EditAnywhere, Category = "Tir")
	float dispersion_retour_deg_s = 6.f;

	/** Recul de la caméra par tir [deg] : vers le haut, de côté (au hasard, ±) ; temps de retour quand on cesse de tirer [s] */
	UPROPERTY(EditAnywhere, Category = "Recul")
	float recul_vertical_deg = 1.f;

	UPROPERTY(EditAnywhere, Category = "Recul")
	float recul_horizontal_deg = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Recul")
	float recul_retour_s = 0.35f;

	/** Recul en visée, en % du recul à la hanche */
	UPROPERTY(EditAnywhere, Category = "Recul")
	float recul_visee_pct = 70.f;

	/** Le motif de recul (13/11, d'après les courbes du pack TPS/FPS, outil Saved/Claude/S8/outils/motifs_recul.py) : l'arme du pack d'où il
	 *  vient ; par tir de la rafale (1er, 2e, ... ; le dernier se répète, « | » entre deux) la montée en fois recul_vertical_deg et le côté en
	 *  fois recul_vertical_deg (+ droite, - gauche) : un motif qui s'apprend (Counter-Strike, Rainbow Six Siege) ; la part de hasard qui
	 *  reste, en % de recul_horizontal_deg (côté) et de 15 % de la montée ; après ce délai sans tirer, la visée redescend et le motif recule */
	UPROPERTY(EditAnywhere, Category = "Recul")
	FString recul_source;

	UPROPERTY(EditAnywhere, Category = "Recul")
	FString recul_motif_v = TEXT("1");

	UPROPERTY(EditAnywhere, Category = "Recul")
	FString recul_motif_h = TEXT("0");

	UPROPERTY(EditAnywhere, Category = "Recul")
	float recul_aleatoire_pct = 100.f;

	UPROPERTY(EditAnywhere, Category = "Recul")
	float recul_retour_delai_s = 0.12f;

	/** Recul de l'arme à l'écran (1re personne) [cm] vers l'arrière et [deg] vers le haut */
	UPROPERTY(EditAnywhere, Category = "Recul")
	float recul_arme_cm = 3.f;

	UPROPERTY(EditAnywhere, Category = "Recul")
	float recul_arme_deg = 4.f;

	/** Champ de vision en visée [deg] ; temps pour viser [s] */
	UPROPERTY(EditAnywhere, Category = "Visée")
	float visee_fov_deg = 70.f;

	UPROPERTY(EditAnywhere, Category = "Visée")
	float visee_duree_s = 0.2f;

	/** Lunette (fusil de précision) : en visée, l'arme disparaît et l'écran montre la lunette */
	UPROPERTY(EditAnywhere, Category = "Visée")
	bool lunette = false;

	/** Temps pour sortir l'arme [s] : le serveur refuse le tir avant */
	UPROPERTY(EditAnywhere, Category = "Tir")
	float sortie_s = 0.35f;

	/** Un traceur visible tous les N tirs (1 = chaque tir) */
	UPROPERTY(EditAnywhere, Category = "Effets")
	int32 traceur_tous_les = 1;
};

/** Ce qu'on voit et entend d'une arme (Data/Armes_Visuels.csv) ; les chemins sont des chemins d'assets (/Game/... ou /NarrativePro/...) */
USTRUCT(BlueprintType)
struct FHotPointLigneArmeVisuel : public FTableRowBase
{
	GENERATED_BODY()

	/** Le nom vu par le joueur (inventé : GAME_DESIGN §13) */
	UPROPERTY(EditAnywhere, Category = "Arme")
	FString nom_affiche;

	/** COUTEAU, PISTOLET ou FUSIL : la tenue du corps et des bras */
	UPROPERTY(EditAnywhere, Category = "Arme")
	FName famille = TEXT("PISTOLET");

	/** Le modèle de l'arme (SkeletalMesh ou StaticMesh) */
	UPROPERTY(EditAnywhere, Category = "Modèle")
	FString maillage;

	/** Les pièces d'une arme livrée en carcasse (fusil d'assaut, mitrailleuse, précision) : « chemin@os|chemin@os », chaque pièce
	 *  attachée à l'os du même nom, sans décalage (comme les Blueprints d'exemple du pack, propriété AttachToName) */
	UPROPERTY(EditAnywhere, Category = "Modèle")
	FString pieces;

	/** La douille éjectée (StaticMesh) ; vide : aucune */
	UPROPERTY(EditAnywhere, Category = "Modèle")
	FString maillage_douille;

	/** Le point du squelette du mannequin où va la poignée, et le réglage fin (cm, degrés) */
	UPROPERTY(EditAnywhere, Category = "Main")
	FName point_main = TEXT("HandGrip_R");

	UPROPERTY(EditAnywhere, Category = "Main")
	float main_x = 0.f;
	UPROPERTY(EditAnywhere, Category = "Main")
	float main_y = 0.f;
	UPROPERTY(EditAnywhere, Category = "Main")
	float main_z = 0.f;
	UPROPERTY(EditAnywhere, Category = "Main")
	float main_tangage = 0.f;
	UPROPERTY(EditAnywhere, Category = "Main")
	float main_lacet = 0.f;
	UPROPERTY(EditAnywhere, Category = "Main")
	float main_roulis = 0.f;

	/** L'arme non tenue : CUISSE, DOS, CEINTURE ; le point du squelette, le réglage fin */
	UPROPERTY(EditAnywhere, Category = "Étui")
	FName etui = TEXT("CUISSE");

	UPROPERTY(EditAnywhere, Category = "Étui")
	FName point_etui = TEXT("thigh_r");

	UPROPERTY(EditAnywhere, Category = "Étui")
	float etui_x = 0.f;
	UPROPERTY(EditAnywhere, Category = "Étui")
	float etui_y = 0.f;
	UPROPERTY(EditAnywhere, Category = "Étui")
	float etui_z = 0.f;
	UPROPERTY(EditAnywhere, Category = "Étui")
	float etui_tangage = 0.f;
	UPROPERTY(EditAnywhere, Category = "Étui")
	float etui_lacet = 0.f;
	UPROPERTY(EditAnywhere, Category = "Étui")
	float etui_roulis = 0.f;

	/** L'étui lui-même (SkeletalMesh porté en suiveur du corps, ou StaticMesh au point d'étui) ; vide : aucun */
	UPROPERTY(EditAnywhere, Category = "Étui")
	FString maillage_etui;

	/** Les bras à la 1re personne par rapport à la caméra [cm] : à la hanche, en visée (avant, droite, haut) */
	UPROPERTY(EditAnywhere, Category = "Première personne")
	float fp_hanche_x = 0.f;
	UPROPERTY(EditAnywhere, Category = "Première personne")
	float fp_hanche_y = 0.f;
	UPROPERTY(EditAnywhere, Category = "Première personne")
	float fp_hanche_z = 0.f;
	UPROPERTY(EditAnywhere, Category = "Première personne")
	float fp_visee_x = 0.f;
	UPROPERTY(EditAnywhere, Category = "Première personne")
	float fp_visee_y = 0.f;
	UPROPERTY(EditAnywhere, Category = "Première personne")
	float fp_visee_z = 0.f;

	/** Animations (squelette du mannequin) : pose tenue, visée verticale (AimOffset), tir, rechargement, sortie */
	UPROPERTY(EditAnywhere, Category = "Animations")
	FString anim_pose;
	UPROPERTY(EditAnywhere, Category = "Animations")
	FString anim_visee;
	UPROPERTY(EditAnywhere, Category = "Animations")
	FString anim_tir;
	UPROPERTY(EditAnywhere, Category = "Animations")
	FString anim_recharge;
	UPROPERTY(EditAnywhere, Category = "Animations")
	FString anim_sortie;

	/** Sons : tir proche, queue lointaine, rechargement, sortie, clic à vide ; plusieurs chemins séparés par « | » = tirés au hasard */
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_tir;
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_queue;
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_recharge;
	/** La fin du rechargement (chargeur mis, culasse), jouée aux trois quarts de sa durée */
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_recharge_fin;
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_sortie;
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_vide;

	/** Hauteur (1 = telle quelle), volume, portée du tir proche [m] */
	UPROPERTY(EditAnywhere, Category = "Sons")
	float son_hauteur = 1.f;
	UPROPERTY(EditAnywhere, Category = "Sons")
	float son_volume = 1.f;
	UPROPERTY(EditAnywhere, Category = "Sons")
	float son_portee_m = 120.f;

	/** Effets : éclair (Niagara), sa taille ; traceur (Niagara) */
	UPROPERTY(EditAnywhere, Category = "Effets")
	FString eclair;
	UPROPERTY(EditAnywhere, Category = "Effets")
	float eclair_taille = 1.f;
	UPROPERTY(EditAnywhere, Category = "Effets")
	FString traceur;
};

/** Les règles communes des armes (Data/Armes_Reglages.csv, ligne REGLAGES) */
USTRUCT(BlueprintType)
struct FHotPointLigneArmesReglages : public FTableRowBase
{
	GENERATED_BODY()

	/** Une arme au sol : portée pour la ramasser [cm], durée avant les scellés [s] */
	UPROPERTY(EditAnywhere, Category = "Au sol")
	float ramasser_portee_cm = 250.f;
	UPROPERTY(EditAnywhere, Category = "Au sol")
	float au_sol_duree_s = 300.f;

	/** Une arme trouvée en fouille arrive avec ce nombre de chargeurs en réserve (en plus du chargeur plein) */
	UPROPERTY(EditAnywhere, Category = "Au sol")
	int32 chargeurs_trouves = 1;

	/** Cadence : avance tolérée sur l'instant de tir annoncé par le client [s] (les tirs d'un joueur honnête sont espacés par sa cadence ;
	 *  ceux qui arrivent groupés par le réseau gardent leur instant d'origine) */
	UPROPERTY(EditAnywhere, Category = "Tir")
	float cadence_tolerance_s = 0.01f;

	/** 1re comme 3e personne (GAME_DESIGN §3, 12/11) : la balle part de la tête du tireur, le haut de sa capsule moins ceci [cm]
	 *  (accroupi compris) ; la caméra (à l'épaule en 3e personne) ne donne que la direction */
	UPROPERTY(EditAnywhere, Category = "Tir")
	float tir_tete_sous_sommet_cm = 15.f;
	/** Un obstacle entre la tête et le point visé, plus près que (distance − marge) [cm], arrête la balle : pas de tir à travers un mur
	 *  depuis l'épaule */
	UPROPERTY(EditAnywhere, Category = "Tir")
	float tir_mur_marge_cm = 10.f;

	/** Première personne : champ de vision et échelle des bras (rendu « première personne » d'Unreal) */
	UPROPERTY(EditAnywhere, Category = "Première personne")
	float fp_champ_vision_deg = 74.f;
	UPROPERTY(EditAnywhere, Category = "Première personne")
	float fp_echelle = 0.6f;

	/** Balancement des bras : en marchant [cm], au regard (souris) [deg par deg/s, borné], respiration [cm] */
	UPROPERTY(EditAnywhere, Category = "Première personne")
	float fp_pas_cm = 0.7f;
	UPROPERTY(EditAnywhere, Category = "Première personne")
	float fp_regard_deg = 0.012f;
	UPROPERTY(EditAnywhere, Category = "Première personne")
	float fp_regard_max_deg = 4.f;
	UPROPERTY(EditAnywhere, Category = "Première personne")
	float fp_respiration_cm = 0.15f;

	/** Visée (greffes de Narrative Arsenal, accord S16) : sensibilité de la souris en visée et à la lunette (1 = inchangée) ;
	 *  ouverture du flou de profondeur en visée (0 = aucun flou ; plus petit = plus flou), la mise au point sur ce qui est visé */
	UPROPERTY(EditAnywhere, Category = "Visée")
	float visee_sensibilite = 0.65f;
	UPROPERTY(EditAnywhere, Category = "Visée")
	float lunette_sensibilite = 0.35f;
	UPROPERTY(EditAnywhere, Category = "Visée")
	float visee_flou_fstop = 4.f;

	/** Écran : durée du marqueur de touche [s], taille du réticule [pixels par degré de dispersion] */
	UPROPERTY(EditAnywhere, Category = "Écran")
	float marqueur_duree_s = 0.25f;
	UPROPERTY(EditAnywhere, Category = "Écran")
	float reticule_px_par_deg = 14.f;

	/** Effets : durée d'une douille éjectée [s], lumière de l'éclair (intensité, durée [s], rayon [cm]) */
	UPROPERTY(EditAnywhere, Category = "Effets")
	float douille_duree_s = 2.f;
	UPROPERTY(EditAnywhere, Category = "Effets")
	float eclair_lumiere = 6000.f;
	UPROPERTY(EditAnywhere, Category = "Effets")
	float eclair_lumiere_s = 0.05f;
	UPROPERTY(EditAnywhere, Category = "Effets")
	float eclair_lumiere_rayon_cm = 600.f;

	/** Sons : portée de la queue lointaine [m] (au-delà, le personnage n'est plus envoyé : pertinence réseau) */
	UPROPERTY(EditAnywhere, Category = "Sons")
	float queue_portee_m = 150.f;

	/** Effets d'impact (Niagara) : béton (par défaut), métal, bois, verre ; trous (décalques) ; son d'impact béton, métal, verre */
	UPROPERTY(EditAnywhere, Category = "Effets")
	FString impact_beton;
	UPROPERTY(EditAnywhere, Category = "Effets")
	FString impact_metal;
	UPROPERTY(EditAnywhere, Category = "Effets")
	FString impact_bois;
	UPROPERTY(EditAnywhere, Category = "Effets")
	FString impact_verre;
	UPROPERTY(EditAnywhere, Category = "Effets")
	FString impact_trous;
	UPROPERTY(EditAnywhere, Category = "Effets")
	FString douilles;
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_impact_beton;
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_impact_metal;
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_impact_verre;
	/** Une balle sur un personnage (son seul : pas de sang, STYLE §7) */
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_impact_corps;
	/** Douilles qui tombent au sol (jouées `douille_son_delai_s` après le tir, près du tireur) */
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_douille;
	UPROPERTY(EditAnywhere, Category = "Sons")
	float douille_son_delai_s = 0.4f;
	/** Une balle qui passe près de soi (tirée par un autre) : sifflement, jusqu'à cette distance [cm] de la tête */
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_sifflement;
	UPROPERTY(EditAnywhere, Category = "Sons")
	float sifflement_distance_cm = 300.f;
	/** Marqueur de touche ; cible tombée ; couteau : fendre l'air, toucher */
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_touche;
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_touche_a_terre;
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_couteau_air;
	UPROPERTY(EditAnywhere, Category = "Sons")
	FString son_couteau_touche;

	/** Bras du couteau à la 1re personne : attaques (squelette du mannequin, « | » = au hasard) */
	UPROPERTY(EditAnywhere, Category = "Animations")
	FString anim_couteau_coups;
};

/** Où en est un tireur dans le motif de recul de son arme (côté du joueur qui tire : sa caméra ; le serveur rejoue la visée envoyée) */
struct FHotPointMotifRecul
{
	double DernierTirS = -1.0e9;
	/** Tirs de rafale continue « en mémoire » : +1 par tir, redescend après recul_retour_delai_s au rythme de la cadence */
	float TirsMotif = 0.f;

	/** Le coup de recul de ce tir [deg] (Pitch : monte, Yaw : côté), puis le motif avance */
	FRotator Tirer(const FHotPointLigneArmeTir& T, float CadenceParS, double Maintenant, float AlphaVisee, int32 Graine);
	/** Le rang dans le motif du prochain tir (0 = premier tir d'une rafale) */
	int32 Rang(const FHotPointLigneArmeTir& T, float CadenceParS, double Maintenant) const;
	/** La valeur n° Index d'une liste « a|b|c » (la dernière se répète ; Defaut si vide) */
	static float LireMotif(const FString& Motif, int32 Index, float Defaut);
};

/** Accès aux trois tables */
namespace HotPointArmesDonnees
{
	FHotPointTableCsv& TableTir();
	FHotPointTableCsv& TableVisuels();
	FHotPointTableCsv& TableReglages();

	UScriptStruct* StructureTir();
	UScriptStruct* StructureVisuels();
	UScriptStruct* StructureReglages();

	bool TrouverTir(FName Arme, FHotPointLigneArmeTir& LigneOut);
	bool TrouverVisuel(FName Arme, FHotPointLigneArmeVisuel& LigneOut);

	/** La ligne REGLAGES (valeurs par défaut si elle manque, écrit une fois dans le journal) */
	const FHotPointLigneArmesReglages& Reglages();

	/** Le nom affiché d'une arme (la ligne d'Armes.csv si aucun nom) */
	FText NomAffiche(FName Arme);

	/** Les modes de tir */
	inline bool EstAuto(const FHotPointLigneArmeTir& L) { return L.mode == TEXT("AUTO"); }

	/** Un chemin « a|b|c » : un des chemins au hasard (vide s'il n'y en a pas) */
	FString UnChemin(const FString& Chemins, int32 Graine);

	/** Monte les pièces d'une arme (colonne `pieces`) sur sa carcasse ; chaque pièce est préparée par `Preparer` avant d'être enregistrée */
	void MonterPieces(USkeletalMeshComponent* Carcasse, const FString& Pieces, TFunctionRef<void(UPrimitiveComponent*)> Preparer);
	/** Applique `Faire` à l'arme et à ses pièces montées */
	void PourArmeEtPieces(USceneComponent* Arme, TFunctionRef<void(UPrimitiveComponent*)> Faire);
	/** Détruit les pièces montées sur une carcasse */
	void DemonterPieces(USceneComponent* Arme);
	/** La boîte de l'arme montée (carcasse et pièces), dans le repère de la carcasse */
	FBox BoiteArme(const USkeletalMesh* Carcasse, const FString& Pieces);
}
