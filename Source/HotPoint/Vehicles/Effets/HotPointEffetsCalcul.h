// Les effets du pack PACK_CONDUITE (T02q) : le calcul pur, sans monde ni UObject (testable seul : HotPoint.T02q.Logique.Effets).
// Fumée des pneus, traces au sol, étincelles des chocs, turbo (effet et feux arrière), gyrophares et halos de la police, flash à l'écran
// quand la police est proche. Le composant d'effets (tâche 4) lit l'état déjà répliqué de la voiture (Tableau.Crissement, vitesse du
// corps, Tableau.bTurbo, EstPolice) et demande ici quoi dessiner ; rien n'est jamais écrit dans la voiture ni dans le pas de la physique.
// Tous les chiffres viennent de Data/Effets.csv (ligne DEFAUT) ; la logique est la nôtre, simple (fiche T02q).
// Glissement : Tableau.Crissement / 255 (0 à 1, calculé par le serveur), le même pour les roues d'une voiture.

#pragma once

#include "CoreMinimal.h"
#include "Vehicles/Effets/HotPointReglagesEffets.h"

/** Un morceau de trace au sol : une bande de Debut à Fin, posée sur le sol de normale Normale (une case du tampon des traces) */
struct FHotPointMorceauTrace
{
	/** Début et fin du morceau, sur le sol, dans le monde [cm] */
	FVector Debut = FVector::ZeroVector;
	FVector Fin = FVector::ZeroVector;

	/** Normale du sol sous le morceau (vers le haut) */
	FVector Normale = FVector::UpVector;

	/** Force (opacité) de la trace au début et à la fin du morceau (0 à 1) */
	float ForceDebut = 0.f;
	float ForceFin = 0.f;
};

/** La trace d'une roue d'une image à l'autre (une par roue) ; Couper() quand la voiture est replacée (R) ou quittée */
struct FHotPointTraceRoue
{
	void Couper() { *this = FHotPointTraceRoue(); }

	/** Fin du dernier morceau posé (ou début de la trace), dans le monde [cm] */
	FVector DernierPoint = FVector::ZeroVector;

	/** Place de la roue à l'image d'avant, dans le monde [cm] (pour voir un saut impossible : R, téléportation) */
	FVector PointPrecedent = FVector::ZeroVector;

	/** Force de la trace à DernierPoint */
	float DerniereForce = 0.f;

	/** Une trace est en train d'être posée */
	bool bEnCours = false;

	/** PointPrecedent est connu */
	bool bPointConnu = false;
};

/**
 * Le tampon circulaire des traces au sol, partagé par toutes les voitures du monde (comme le pack) : au plus Capacite morceaux
 * (trace_morceaux) ; une fois plein, chaque nouveau morceau prend la place du plus vieux.
 */
class FHotPointTamponTraces
{
public:
	explicit FHotPointTamponTraces(int32 InCapacite = 0) { Reinitialiser(InCapacite); }

	/** Vide le tampon et fixe sa capacité (au moins 0) */
	void Reinitialiser(int32 InCapacite);

	/** Ajoute un morceau ; renvoie la case écrite (celle du plus vieux morceau quand le tampon est plein), -1 si la capacité est 0 */
	int32 Ajouter(const FHotPointMorceauTrace& Nouveau);

	/** Nombre de morceaux gardés (au plus Capacite()) */
	int32 Num() const { return Morceaux.Num(); }

	/** Nombre de cases du tampon */
	int32 Capacite() const { return CapaciteMax; }

	/** La case que le prochain morceau écrira */
	int32 ProchaineCase() const { return Prochaine; }

	/** Le morceau de la case Case (0 à Num() - 1) */
	const FHotPointMorceauTrace& Morceau(int32 Case) const { return Morceaux[Case]; }

private:
	TArray<FHotPointMorceauTrace> Morceaux;
	int32 CapaciteMax = 0;
	int32 Prochaine = 0;
};

/** La taille d'une gerbe d'étincelles, selon la vitesse du choc */
enum class EHotPointEtincelles : uint8
{
	Aucune = 0,
	Petites,
	Grosses
};

namespace HotPointEffetsCalcul
{
	// ---- Fumée des pneus ----

	/**
	 * Le glissement lissé après Dt : au sol, il suit le glissement (Glissement01, 0 à 1) en montant à fumee_montee_par_s plus la part de
	 * rotation de la roue, min(|RotationRadS| × fumee_rotation_facteur ; 1) (le pack : 0,5 + spin), et en descendant à
	 * fumee_descente_par_s ; roue en l'air, il retombe à fumee_air_baisse_par_s. Toujours dans [0, 1]. RotationRadS : vitesse de rotation
	 * de la roue [rad/s] (AHotPointVoiture::GetRotationRoue). Du pack, nous gardons la cible = le glissement : ni son × 0,75 sur le taux,
	 * ni sa cible réduite selon la rotation (notre glissement vient de Tableau.Crissement, déjà calculé par le serveur).
	 */
	float AvancerGlissementLisse(float GlissementLisse, float Glissement01, bool bAuSol, float RotationRadS, float Dt, const FHotPointLigneEffets& E);

	/** La fumée est allumée : glissement lissé au-dessus de fumee_seuil */
	bool FumeeAllumee(float GlissementLisse, const FHotPointLigneEffets& E);

	/** Taille de la fumée à cette vitesse : fumee_taille_par_m_s × vitesse, au plus fumee_taille_max */
	float TailleFumee(float VitesseMS, const FHotPointLigneEffets& E);

	/** Couleur de la fumée (fumee_couleur_*, sRGB), en couleur linéaire pour Niagara et les matériaux */
	FLinearColor CouleurFumee(const FHotPointLigneEffets& E);

	// ---- Traces au sol ----

	/** Force de la trace pour ce glissement : glissement − trace_retrait, dans [0, 1] */
	float ForceTrace(float Glissement01, const FHotPointLigneEffets& E);

	/**
	 * Fait avancer la trace d'une roue posée en PointSol (sur le sol de normale NormaleSol) : elle commence quand sa force dépasse
	 * trace_debut (roue au sol), s'arrête quand sa force tombe à 0 ou que la roue quitte le sol ; en cours, un morceau de trace_pas_cm
	 * exactement chaque fois que la roue a parcouru trace_pas_cm (plusieurs par image à grande vitesse, au plus trace_morceaux),
	 * ajoutés à MorceauxOut. Un saut plus long que ce que la vitesse permet pendant Dt (plus un pas) coupe la trace : aucun morceau
	 * entre l'ancienne et la nouvelle place (R, téléportation). VitesseCmS : vitesse du point de la roue [cm/s] (VitessePointCmS : une
	 * voiture qui tourne sur elle-même déplace ses roues plus vite que son centre ; avec la vitesse du centre, la trace serait coupée à
	 * chaque image aux faibles cadences).
	 */
	void AvancerTrace(FHotPointTraceRoue& Roue, const FVector& PointSol, const FVector& NormaleSol, float Glissement01, bool bAuSol, float VitesseCmS, float Dt,
		const FHotPointLigneEffets& E, TArray<FHotPointMorceauTrace>& MorceauxOut);

	/**
	 * La vitesse d'un point lié au corps de la voiture (le bas d'une roue) : |vitesse du centre de masse + rotation × bras| [cm/s].
	 * VitesseCentreCmS : vitesse du centre de masse [cm/s] ; RotationRadS : vitesse de rotation du corps [rad/s] ; BrasCm : du centre de
	 * masse au point [cm].
	 */
	float VitessePointCmS(const FVector& VitesseCentreCmS, const FVector& RotationRadS, const FVector& BrasCm);

	/**
	 * Les 4 coins de la bande d'un morceau, posée trace_hauteur_cm au-dessus du sol, large de 2 × trace_demi_largeur_cm, dans le monde :
	 * 0 début à gauche, 1 début à droite, 2 fin à droite, 3 fin à gauche (gauche et droite dans le sens du morceau, normale vers le haut)
	 */
	void CoinsMorceau(const FHotPointMorceauTrace& Morceau, const FHotPointLigneEffets& E, FVector (&CoinsOut)[4]);

	/** Couleur de la trace (trace_couleur_*, sRGB), en couleur linéaire */
	FLinearColor CouleurTrace(const FHotPointLigneEffets& E);

	// ---- Étincelles des chocs (le choc est décidé par le serveur) ----

	/** La gerbe pour un choc à cette vitesse : grosses au-delà de etincelles_grosses_kmh, petites au-delà de etincelles_petites_kmh */
	EHotPointEtincelles Etincelles(float VitesseChocKmh, const FHotPointLigneEffets& E);

	/** Une nouvelle gerbe est permise : la dernière date d'au moins etincelles_fenetre_s */
	bool EtincellesPermises(float DepuisDernieresS, const FHotPointLigneEffets& E);

	// ---- Turbo ----

	/**
	 * L'effet du turbo après Dt (0 à 1 : secousse des caméras, flamme) : turbo allumé, il part d'au moins turbo_effet_depart et devient
	 * plein en turbo_montee_s ; éteint, il retombe de 1 à 0 en turbo_retombee_s
	 */
	float AvancerNiveauTurbo(float Niveau, bool bTurbo, float Dt, const FHotPointLigneEffets& E);

	/** Intensité des feux arrière après Dt : turbo_feux_intensite pendant le turbo, puis retour à feux_intensite en turbo_feux_arret_s */
	float AvancerFeuxArriere(float Intensite, bool bTurbo, float Dt, const FHotPointLigneEffets& E);

	// ---- Police : gyrophares, halos, flash ----

	/** Angle d'un gyrophare à cet instant [degrés, 0 à 360] : il tourne à gyrophare_vitesse_deg_s (les deux d'une voiture ensemble) */
	float AngleGyrophareDeg(double TempsS, const FHotPointLigneEffets& E);

	/** Un halo est allumé à cet instant : halo_allume_s allumé, puis halo_eteint_s éteint, en boucle, décalé de PhaseS [s] */
	bool HaloAllume(double TempsS, float PhaseS, const FHotPointLigneEffets& E);

	/**
	 * Force du flash à l'écran du joueur local à cette distance de la voiture de police la plus proche [cm] : 1 jusqu'à flash_plein_m,
	 * 0 au-delà de flash_nul_m, entre les deux en baissant avec le carré de la distance (0,65 à 50 m)
	 */
	float ForceFlash(float DistanceCm, const FHotPointLigneEffets& E);

	/** Couleur des gyrophares (gyrophare_couleur_*, sRGB), en couleur linéaire */
	FLinearColor CouleurGyrophare(const FHotPointLigneEffets& E);
}
