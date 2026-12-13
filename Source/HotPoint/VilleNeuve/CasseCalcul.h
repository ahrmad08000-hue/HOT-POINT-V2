// La casse des objets de la ville neuve (fiche TASKS/TM3e-casse.md) : le calcul pur, sans monde (essais HotPoint.TM3.Casse.*).
//   - les réglages : Data/VilleNeuve/Cassables.csv (une ligne par type d'objet ; les lignes « _… » sont les réglages communs) ;
//   - la perte de vitesse d'un choc : le plus petit d'un pourcentage et d'un plafond en km/h, puis le limiteur de la voiture (une perte
//     toutes les 0,3 s au plus, 30 % de la vitesse par seconde au plus) : on est ralenti, jamais arrêté ;
//   - le contact : la boîte de la voiture, balayée d'un pas de la physique au suivant, contre le cercle de l'objet (son pied), avec les
//     hauteurs (un objet sur un pont ne touche pas la voiture qui passe dessous) ;
//   - la grille : les objets rangés par cases de 8 m, pour ne regarder que ceux qui sont près de la voiture.
// Aucune dépendance au code de la voiture (Vehicles/) : la casse marche avec toute voiture du jeu (le corps qui simule sa physique).

#pragma once

#include "CoreMinimal.h"

/** Un type d'objet cassable : une ligne de Data/VilleNeuve/Cassables.csv */
struct FHotPointCasseType
{
	/** Nom de la ligne (LAMPADAIRE, CORBEILLE, ARBRE_PLATANE…) */
	FName Nom;
	/** 1 : il casse ; 0 : il reste tel qu'aujourd'hui (on le traverse) */
	bool bCassable = true;
	/** Les maillages (noms des fichiers d'Unreal) posés en instances pour ce type */
	TArray<FName> Maillages;
	/** Vrai : un poteau (cercle de RayonM au pied, multiplié par l'échelle de l'objet) ; faux : la boîte du maillage */
	bool bPoteau = true;
	/** Forme « vitre » (07/11) : une vitre de Data/VilleNeuve/Vitres.csv, sans maillage ; elle ne vole pas, seuls ses éclats partent */
	bool bVitre = false;
	float RayonM = 0.15f;
	/** Perte de vitesse d'un choc : PertePct % de la vitesse, PerteMaxKmh au plus */
	float PertePct = 5.f;
	float PerteMaxKmh = 10.f;
	/** Masse de l'objet qui vole [kg] */
	float MasseKg = 50.f;
	/** Vitesse de l'objet qui vole, en part de la vitesse de la voiture */
	float Envol = 1.f;
	/** Petits morceaux lancés en plus de l'objet, et leur couleur */
	int32 Eclats = 0;
	FLinearColor CouleurEclats = FLinearColor(0.3f, 0.3f, 0.3f);
	/** Temps avant que l'objet revienne [s] (le serveur décide ; personne à moins de RetourDistanceM) */
	float RetourS = 180.f;
	/** La famille de sons du pack Crash_and_Smash-Designed (glass, wood, metal, plastic, stone ; vide : aucun son) (08/11) */
	FName Son;
};

/** Les réglages communs (lignes « _nom » du CSV, colonne valeur) */
struct FHotPointCasseReglages
{
	/** Une perte de vitesse toutes les IntervallePerteS au plus (les objets touchés entre-temps cassent quand même) [s] */
	float IntervallePerteS = 0.3f;
	/** Au plus PerteMaxPctParS % de la vitesse perdus sur une seconde */
	float PerteMaxPctParS = 30.f;
	/** Un objet revient seulement si aucun joueur n'est à moins de cette distance [m] */
	float RetourDistanceM = 100.f;
	/** Chez l'invité : un objet cassé chez lui que le serveur n'a pas confirmé dans ce temps revient [s] */
	float ConfirmationS = 2.f;
	/** Objets qui volent à la fois (les plus anciens disparaissent) ; petits morceaux à la fois */
	int32 DebrisMax = 40;
	int32 EclatsMax = 120;
	/** Temps de vol d'un objet avant qu'il disparaisse (il rapetisse sur la dernière demi-seconde) [s] */
	float DebrisDureeS = 6.f;
	float EclatsDureeS = 3.f;
	/** Rien ne vole plus loin que cette distance de la caméra (seul l'objet disparaît) [m] */
	float DebrisDistanceM = 250.f;
	/** Vitesse maximale d'un objet qui vole [m/s] */
	float EnvolMaxMS = 30.f;
	/** Le bas de la boîte de la voiture descend de cette marge (les roues) [m] */
	float MargeBasM = 0.35f;
	/** Taille des cases de la grille [m] */
	float CaseM = 8.f;

	/**
	 * La secousse de caméra du conducteur à chaque perte de vitesse (07/11) : échelle envoyée = SecousseEchelle × min(1, perte ÷
	 * SecoussePleineKmh) ; 0 coupe tout. La secousse : une onde de SecousseFrequenceHz qui s'éteint en SecousseDureeS, au plus
	 * SecousseTangageDeg et SecousseRoulisDeg de rotation et SecousseHauteurCm de hauteur, à l'échelle 1.
	 */
	float SecousseEchelle = 1.f;
	float SecoussePleineKmh = 15.f;
	float SecousseDureeS = 0.25f;
	float SecousseFrequenceHz = 16.f;
	float SecousseTangageDeg = 0.5f;
	float SecousseRoulisDeg = 0.35f;
	float SecousseHauteurCm = 1.5f;

	/**
	 * Les vitres (07/11) : E maintenu VitreMaintienS pour casser au coude une vitre à moins de VitreProcheM des yeux ; le crime
	 * « vitre brisée » d'une vitrine cassée par une balle seulement si le tireur est à pied à moins de VitreCrimeDistanceM
	 */
	float VitreMaintienS = 1.f;
	float VitreProcheM = 2.f;
	float VitreCrimeDistanceM = 20.f;

	/** Les sons de casse (08/11) : variantes chargées par famille, distance d'écoute [m], sons de casse joués à la fois au plus */
	int32 SonVariantes = 8;
	float SonDistanceM = 60.f;
	int32 SonSimultanes = 6;

	/** Solides à pied (08/11) : les objets intacts à moins de SolideRayonM d'un joueur à pied deviennent des boîtes ; SolideMax boîtes par machine */
	float SolideRayonM = 12.f;
	int32 SolideMax = 256;
};

/** Une vitre peinte sur une façade (une ligne de Data/VilleNeuve/Vitres.csv, écrite par la session carte) */
struct FHotPointVitre
{
	FName Nom;
	/** Le type (ligne de Cassables.csv : VITRE_TOUR, VITRE_RDC, VITRE_VITRINE) */
	FName Type;
	/** Centre de la vitre [cm], à 2 cm devant le mur */
	FVector Centre = FVector::ZeroVector;
	/** Normale horizontale, vers la rue (longueur 1) */
	FVector Normale = FVector::ForwardVector;
	float LargeurCm = 100.f;
	float HauteurCm = 100.f;

	/** Le sens de la largeur (horizontal, dans le plan de la vitre) */
	FVector Largeur() const { return FVector::CrossProduct(FVector::UpVector, Normale).GetSafeNormal(); }
};

namespace HotPointCasseCalcul
{
	/** Data/VilleNeuve/Cassables.csv (chemin complet) */
	HOTPOINT_API FString Chemin();

	/**
	 * Lit le contenu du CSV : les types (lignes sans « _ ») et les réglages communs (lignes « _nom », colonne valeur). Les lignes vides et
	 * celles qui commencent par « # » sont sautées. Erreurs : une phrase par problème (colonne absente, nombre illisible, réglage inconnu).
	 * Faux si aucun type n'est lu ou si une colonne manque.
	 */
	HOTPOINT_API bool Lire(const FString& Texte, TArray<FHotPointCasseType>& Types, FHotPointCasseReglages& Reglages, TArray<FString>& Erreurs);

	/** Lire() sur Data/VilleNeuve/Cassables.csv */
	HOTPOINT_API bool LireFichier(TArray<FHotPointCasseType>& Types, FHotPointCasseReglages& Reglages, TArray<FString>& Erreurs);

	/** La vitesse perdue en heurtant ce type à cette vitesse, avant le limiteur : min(PertePct %, PerteMaxKmh) [cm/s] */
	HOTPOINT_API double PerteBrute(const FHotPointCasseType& Type, double VitesseCmS);

	/**
	 * Contact pendant un pas de la physique : la voiture (boîte de demi-tailles Demi [cm] centrée sur sa place, tournée de Rotation) passe
	 * de PlaceAvant à Place ; l'objet est un cercle (Centre, Rayon [cm]) vu d'en haut, de Bas à Haut en hauteur [cm]. Le bas de la boîte
	 * descend de MargeBas [cm] (les roues). Le mouvement est pris en ligne droite dans le repère de la voiture à la fin du pas (la rotation
	 * d'un pas est négligée) : rien n'est manqué même à 400 km/h (1,9 m par pas).
	 */
	HOTPOINT_API bool Touche(const FVector& PlaceAvant, const FVector& Place, const FQuat& Rotation, const FVector& Demi, double MargeBas,
		const FVector2D& Centre, double Rayon, double Bas, double Haut);

	/**
	 * Les cercles qui couvrent la boîte d'un objet vue d'en haut (Boite : boîte du maillage, dans son repère ; Transfo : la place de
	 * l'objet) : des cercles du rayon de la demi-largeur, le long de sa longueur (un banc : 3 cercles ; une corbeille : 1).
	 */
	HOTPOINT_API void CerclesBoite(const FBox& Boite, const FTransform& Transfo, TArray<FVector2D>& Centres, double& Rayon);

	/** Data/VilleNeuve/Vitres.csv (chemin complet) */
	HOTPOINT_API FString CheminVitres();

	/**
	 * Lit les vitres : colonnes par nom (Name, type, x_cm, y_cm, z_cm, nx, ny, largeur_cm, hauteur_cm), dans l'ordre du fichier (le même
	 * sur toutes les machines). Une phrase par ligne fausse (la ligne est sautée) ; faux si une colonne manque.
	 */
	HOTPOINT_API bool LireVitres(const FString& Texte, TArray<FHotPointVitre>& Vitres, TArray<FString>& Erreurs);

	/** LireVitres() sur Data/VilleNeuve/Vitres.csv ; faux si le fichier manque */
	HOTPOINT_API bool LireFichierVitres(TArray<FHotPointVitre>& Vitres, TArray<FString>& Erreurs);

	/** Le point est-il sur la vitre ? Dans son rectangle, et à moins de MargeCm de son plan (devant ou derrière) */
	HOTPOINT_API bool DansVitre(const FHotPointVitre& Vitre, const FVector& Point, double MargeCm);

	/** La distance du point au rectangle de la vitre [cm] (0 dessus) */
	HOTPOINT_API double DistanceVitre(const FHotPointVitre& Vitre, const FVector& Point);

	/** Les cercles qui couvrent le bas d'une vitre vue d'en haut (pour la grille et les voitures) : rayon RayonCm, tous les 2 rayons */
	HOTPOINT_API void CerclesVitre(const FHotPointVitre& Vitre, double RayonCm, TArray<FVector2D>& Centres);

	/** Les numéros des N variantes de sons gardées sur Total (1 à Total), réparties régulièrement : 8 sur 50 → 1, 8, 15… 50 */
	HOTPOINT_API void VariantesSon(int32 N, int32 Total, TArray<int32>& Numeros);

	/** Le chemin du Cue n° Numero d'une famille : /Game/Crash_and_Smash-Designed/cues/<famille>_NNN_Cue.<famille>_NNN_Cue */
	HOTPOINT_API FString CheminSon(FName Famille, int32 Numero);

	/** Le volume d'un son de casse pour un choc à VitesseCmS : de 0,4 (à l'arrêt) à 1 (30 m/s et plus) */
	HOTPOINT_API float VolumeSon(double VitesseCmS);

	/** L'échelle de secousse envoyée au conducteur pour une perte de PerteKmh : SecousseEchelle × min(1, PerteKmh ÷ SecoussePleineKmh) */
	HOTPOINT_API float EchelleSecousse(double PerteKmh, const FHotPointCasseReglages& Reglages);

	/**
	 * La secousse T secondes après son départ, à l'échelle 1 : rotation (tangage, roulis) et hauteur [cm]. Une onde qui s'éteint en
	 * (1 − T ÷ durée)² ; tout est nul hors de [0, durée]. Faux une fois finie.
	 */
	HOTPOINT_API bool Secousse(double T, const FHotPointCasseReglages& Reglages, FRotator& Rotation, double& HauteurCm);
}

/**
 * Les pertes déjà subies par une voiture (une par voiture et par machine ; le serveur et l'invité qui prédit sa voiture voient les mêmes
 * chocs aux mêmes pas, donc les mêmes pertes) : une perte toutes les IntervallePerteS au plus ; au plus PerteMaxPctParS % sur une seconde.
 */
struct HOTPOINT_API FHotPointCasseLimiteur
{
	/** La part de vitesse (0 à 1) vraiment retirée pour un choc qui en voudrait Voulue au temps T [s] ; 0 si refusée */
	double Appliquer(double T, double Voulue, const FHotPointCasseReglages& Reglages);

	/** (temps [s], part retirée) des pertes de la dernière seconde */
	TArray<TPair<double, double>> Pertes;
	double DernierePerte = -1.0e9;
};

/** La grille des objets cassables, vus d'en haut : chaque objet est un ou plusieurs cercles */
struct HOTPOINT_API FHotPointCasseGrille
{
	struct FCercle
	{
		int32 Objet = INDEX_NONE;
		float X = 0.f;
		float Y = 0.f;
		float Rayon = 0.f;
	};

	/** Tout effacer ; TailleCm : côté d'une case */
	void Vider(double TailleCm);
	void Ajouter(int32 Objet, const FVector2D& Centre, double Rayon);
	/** Les cercles (index dans Cercles) dont la case touche la zone (élargie du plus grand rayon) */
	void Chercher(const FBox2D& Zone, TArray<int32>& Sortie) const;

	int32 NombreCercles() const { return Cercles.Num(); }
	const FCercle& Cercle(int32 I) const { return Cercles[I]; }

private:
	FIntPoint Case(double X, double Y) const;

	double Taille = 800.0;
	double RayonMax = 0.0;
	TArray<FCercle> Cercles;
	TMap<FIntPoint, TArray<int32>> Cases;
};
