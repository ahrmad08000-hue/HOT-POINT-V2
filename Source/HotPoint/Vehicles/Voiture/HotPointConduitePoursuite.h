// La conduite de poursuite (T02p) : une conduite neuve, écrite par nous, pensée pour les poursuites (très rapide, tourne très vite,
// aucune glissade non demandée, stable dans les chocs). Un calcul pur : aucun UObject, aucun monde, aucune table lue ici ; il reçoit
// l'état du corps, les touches et 4 sondes de sol, et rend une force et un couple à appliquer au centre de masse. AHotPointVoiture
// l'appelle à chaque pas de la physique (pas fixe, 60 par seconde) sur le serveur ; les copies des joueurs n'en font que les ressorts.
//
// Le cœur (fiche T02p, « Les choix ») :
//   - le volant donne une VITESSE DE ROTATION VISÉE, jamais plus que ce que l'adhérence permet à cette vitesse ; un couple suit cette
//     rotation (un choc qui fait tourner la voiture est freiné par le même couple : elle garde son cap) ;
//   - l'ACCROCHE LATÉRALE, au centre de masse, ramène la trajectoire vers le nez, plafonnée par l'adhérence ; elle passe AVANT la
//     poussée (cercle d'adhérence) : le patinage ne fait jamais partir l'arrière ;
//   - pas de boîte de vitesses physique : une poussée qui suit la puissance, coupée en douceur à la vitesse de pointe ; rapport et régime
//     sont seulement calculés pour le son et le tableau de bord ;
//   - frein à main (Espace) : la seule glissade voulue ; turbo (Maj) : +30 % de poussée et de vitesse de pointe, à toutes les vitesses.
//
// Repère Unreal : X avant, Y droite, Z haut ; le monde en cm. Calcul interne en mètres et newtons ; à la sortie, force ×100
// (kg·cm/s²) et couple ×10 000 (kg·cm²/s²), les unités de Chaos. Tous les chiffres de réglage viennent de la ligne DEFAUT de
// Data/ConduitePoursuite.csv (FHotPointLigneConduitePoursuite), copiée par Configurer sur le fil du jeu : le pas ne lit jamais une table.

#pragma once

#include "CoreMinimal.h"
#include "Vehicles/Voiture/HotPointEntreesVoiture.h"
#include "Vehicles/Voiture/HotPointReglagesPoursuite.h"

/** Ce que la sonde d'une roue a trouvé sous elle (une sphère lancée depuis l'attache de la roue vers le bas de la voiture) */
struct FHotPointSolRoue
{
	/** La sonde a touché un sol */
	bool bTouche = false;
	/** Distance parcourue par le centre de la sphère de sonde depuis l'attache [cm] */
	float DistanceCm = 0.f;
	/** Normale du sol touché, dans le monde */
	FVector NormaleMonde = FVector::UpVector;
	/** Point touché, dans le monde [cm] */
	FVector PointMonde = FVector::ZeroVector;
};

/** Le corps de la voiture au début du pas (monde, unités Unreal) */
struct FHotPointCorpsPoursuite
{
	FTransform Transform;
	/** Vitesse du centre de masse [cm/s] */
	FVector VitesseCmS = FVector::ZeroVector;
	/** Vitesse de rotation, dans le monde [rad/s] */
	FVector VitesseAngulaireRadS = FVector::ZeroVector;
	/** Centre de masse, dans le monde [cm] */
	FVector CentreMasseMonde = FVector::ZeroVector;
	float MasseKg = 0.f;
	/** Inertie autour des axes de la voiture (X avant, Y droite, Z haut) [kg·cm²] */
	FVector InertieLocaleKgCm2 = FVector::ZeroVector;

	/** Vitesse du point PointMonde du corps [cm/s] */
	FVector VitesseAuPoint(const FVector& PointMonde) const
	{
		return VitesseCmS + FVector::CrossProduct(VitesseAngulaireRadS, PointMonde - CentreMasseMonde);
	}
};

/** Ce que le pas demande d'appliquer au corps, au centre de masse (unités Unreal) */
struct FHotPointCommandePoursuite
{
	/** Force [kg·cm/s²] */
	FVector Force = FVector::ZeroVector;
	/** Couple [kg·cm²/s²] */
	FVector Couple = FVector::ZeroVector;
	/** Sur le toit, arrêtée, depuis remise_sur_roues_s : la voiture doit être remise sur ses roues sur place (côté acteur, fil du jeu) */
	bool bRemettreSurRoues = false;
};

/** Ce que le dernier pas a mesuré (tableau de bord, son, télémétrie, essais) */
struct FHotPointMesuresPoursuite
{
	/** Vitesse vers le nez [km/h] (négative en reculant) et vitesse au sol, dans le plan horizontal [km/h] */
	float VitesseAvantKmh = 0.f;
	float VitesseSolKmh = 0.f;
	/** Angle entre le nez et la trajectoire [degrés] (positif : la voiture va vers la droite de son nez) */
	float GlisseDeg = 0.f;
	/** Angle des roues avant [degrés] (positif à droite) */
	float BraquageDeg = 0.f;
	/** Vrai si ce pas a calculé la direction, sur le serveur ou chez le conducteur qui prédit. */
	bool bBraquageSimule = false;
	/** Vitesse de rotation autour du haut de la voiture [degrés/s] (positif : tourne à droite) */
	float LacetDegS = 0.f;
	/** Force de l'accroche latérale appliquée, rapportée au poids [g] */
	float AccelLateraleG = 0.f;
	/** Régime virtuel [tr/min] */
	float Regime = 0.f;
	/** La pédale qui fait avancer (gaz lissé ; en marche arrière, le frein), 0 à 1 */
	float Charge01 = 0.f;
	/** Crissement des pneus, 0 à 1 */
	float Crissement01 = 0.f;
	/** Réserve de turbo, 0 à 1 */
	float Turbo01 = 1.f;
	/** Gain réel arrondi, pendant le bref retour de réception. */
	uint8 GainSautPct = 0;
	/** Bonus effectivement versé pendant la dérive en cours, hors recharge normale. */
	uint8 GainDerivePct = 0;
	int32 RouesAuSol = 0;
	/** Rapport virtuel (-1 marche arrière) */
	int32 Rapport = 1;
	bool bTurbo = false;
	bool bMarcheArriere = false;
	bool bFreinMain = false;
	/** S17 : le drift est pris (tenu au gaz) ; l'angle visé par la loi de drift [degrés, 0 hors drift] */
	bool bDrift = false;
	float DriftAngleViseDeg = 0.f;
	/** Écrasement de chaque ressort [cm] (0 AvG, 1 AvD, 2 ArG, 3 ArD) */
	float CompressionCm[4] = { 0.f, 0.f, 0.f, 0.f };
	/** TC4 : charge et contact mesurés (avant G/D, arrière G/D), poussée et freinage effectivement transmis. */
	float ChargeRoueN[4] = {};
	bool bContact[4] = {};
	float PousseeN = 0.f;
	float FreinN = 0.f;
	bool bPivot = false;
	float RotationPivotDeg = 0.f;
	/** Pas faits depuis la dernière remise à zéro (T02u : les essais mesurent leurs fenêtres en pas de physique, pas en images) */
	int32 NombrePas = 0;
};

/** La conduite de poursuite d'une voiture : l'état qui passe d'un pas au suivant (volant, gaz, turbo, minuteries) et le pas lui-même */
class FHotPointConduitePoursuite
{
public:
	/** Copie la ligne de réglages (fil du jeu : au début de la partie, puis à chaque relecture du CSV) */
	void Configurer(const FHotPointLigneConduitePoursuite& Reglages);

	/** Volant, gaz lissé, marche arrière, minuteries, frein à main, mémoire des roues : à zéro ; turbo plein (téléportation, touche R) */
	void Reinitialiser();

	/** Changement de conducteur, sur le fil physique : couper les aides et les commandes,
	 * sans recharger le turbo, réparer le moteur ou supprimer la vitesse. */
	void AnnulerCommandesTC4();

	/** Attache de la roue Roue dans le repère de la voiture [cm] : 0 AvG, 1 AvD, 2 ArG, 3 ArD ; la sonde part de là vers le bas */
	FVector AttacheLocale(int32 Roue) const;
	/** Longueur de la sonde depuis l'attache [cm] (= longueur_ressort_cm) */
	float LongueurSondeCm() const;
	/** Rayon de la sphère de sonde [cm] */
	float RayonSondeCm() const;

	/**
	 * Un pas de la conduite (pas fixe de la physique, serveur). bSuspensionSeule (copies des joueurs) : seulement les ressorts.
	 * Rend la force et le couple à appliquer au centre de masse pendant ce pas.
	 */
	FHotPointCommandePoursuite Pas(const FHotPointCorpsPoursuite& Corps, const FHotPointEntreesVoiture& Touches, const FHotPointSolRoue (&Sols)[4], float Dt, bool bSuspensionSeule);

	/** Moteur cassé (chocs des poursuites) : gaz et turbo forcés à 0 ; le volant et les freins marchent encore */
	void DefinirMoteurCasse(bool bCasse) { bMoteurCasse = bCasse; }
	bool EstMoteurCasse() const { return bMoteurCasse; }

	/** Outil d'essai (T02u, F6 du tour d'essai) : l'entrée en glisse d'avant T02u (frein à main d'un coup, moteur coupé, 0,6 g) au lieu de
	 *  la progressive ; gardé à travers Reinitialiser */
	void DefinirEntreeAncienne(bool bAncienne) { bEntreeAncienne = bAncienne; }
	bool EstEntreeAncienne() const { return bEntreeAncienne; }

	const FHotPointMesuresPoursuite& Mesures() const { return MesuresPas; }
	const FHotPointLigneConduitePoursuite& GetReglages() const { return R; }

private:
	/** TC4 : une seule tentative de pivot par pression du frein à main. */
	struct FEtatPivot
	{
		bool bFreinPrecedent = false;
		bool bEngage = false;
		float Sens = 0.f;
		float Duree = 0.f;
		float AngleDeg = 0.f;
		FVector AxePrecedent = FVector::ForwardVector;
		FVector VitessePrecedente = FVector::ZeroVector;
	};
	FEtatPivot Pivot;
	void SuivrePivot(const FHotPointEntreesVoiture& Entree, const FVector& Avant, const FVector& Vitesse,
		float VitesseKmh, float Vf, bool bAppuis, float Dt);
	FHotPointLigneConduitePoursuite R;
	FHotPointMesuresPoursuite MesuresPas;

	/** Volant lissé (-1 à 1) */
	float Volant = 0.f;
	/** La pédale qui fait avancer, lissée (0 à 1) */
	float GazLisse = 0.f;
	/** Réserve de turbo (0 à 1) et turbo allumé (il tient jusqu'à vide) */
	float Turbo = 1.f;
	bool bTurboActif = false;
	bool bTurboEpuise = false;
	float PressionTurbo = 0.f;
	float GainDerive = 0.f;
	struct FSaut
	{
		float AppuiS = 0.f;
		float UneRoueS = 0.f;
		float VolS = 0.f;
		float AffichageS = 0.f;
		bool bEnVol = false;
		bool bValide = false;
	};
	FSaut Saut;
	void Reception(float Dt, int32 Roues, float AvantKmh, float VerticaleMS, float HautZ, bool bAutorise);
	bool bMarcheArriere = false;
	/** Frein tenu presque à l'arrêt depuis cette durée [s] (passage en marche arrière) */
	float TempsFreinArret = 0.f;
	/** Effet du frein à main (0 : accroche latérale entière ; 1 : réduite à frein_main_adherence) */
	float EffetFreinMain = 0.f;
	/** Sur le toit, presque arrêtée, depuis cette durée [s] */
	float TempsSurToit = 0.f;
	bool bMoteurCasse = false;
	bool bEntreeAncienne = false;
	/** S17 : le drift est pris (lancé par Espace, tenu par le gaz) ; son effet sur l'accroche (0 à 1, revient en drift_retour_s) */
	bool bDrift = false;
	float EffetDrift = 0.f;
	/** 29/11 : les degrés retirés à l'angle visé du drift pendant que le gaz est lâché (drift_leve_deg_s) */
	float DriftLeveDeg = 0.f;
};

/** Les lois de la conduite, pures (testées seules : HotPoint.T02p.Logique) */
namespace HotPointPoursuiteCalcul
{
	/**
	 * Le volant suit la touche par un seul limiteur : de 0 à fond en volant_entree_lent_s (basse vitesse) à volant_entree_rapide_s
	 * (grande vitesse), retour à 0 en volant_retour_s, d'un côté à fond à l'autre en volant_inversion_s.
	 */
	float VolantSuivant(float Actuel, float Cible, float VitesseKmh, float Dt, const FHotPointLigneConduitePoursuite& R);

	/** Direction plus fine autour du centre à haute vitesse : la part retirée à un petit volant (0 sous 55 km/h, 0,32 à 145 et plus) ; la
	 *  direction vaut volant × (1 − part × (1 − |volant|)). Lue par la conduite et par les pilotes, qui l'inversent. */
	inline float PrecisionVolant(float VitesseKmh) { return 0.32f * FMath::SmoothStep(55.f, 145.f, VitesseKmh); }

	/** Adhérence latérale [g] : adherence_lat_g_50 jusqu'à 50 km/h, adherence_lat_g_200 à partir de 200 km/h, en ligne droite entre les deux */
	float AdherenceLateraleG(float VitesseKmh, const FHotPointLigneConduitePoursuite& R);

	/**
	 * Vitesse de rotation visée [rad/s] (positive : vers la droite) : celle des roues braquées (braquage_lent_deg à
	 * braquage_rapide_deg selon la vitesse), course répartie sur l’angle utile à cette vitesse ; de signe inversé en marche arrière.
	 * Frein à main : celle des roues braquées, sans le plafond de l'adhérence, jusqu'à frein_main_lacet_deg_s. FreinMain01 : la part du
	 * frein à main (T02u : 0 à 1 pendant l'entrée progressive ; true / false comme avant T02u), le plafond passe de l'un à l'autre.
	 */
	float RotationViseeRadS(float Volant, float VitesseAvantMS, float FreinMain01, const FHotPointLigneConduitePoursuite& R, float* AngleRouesDeg = nullptr);

	/**
	 * Poussée du moteur [N] : acceleration_depart_g au départ, puis la puissance (puissance_kw / vitesse), coupée en douceur jusqu'à 0 à
	 * vitesse_max_kmh. Turbo : poussée +turbo_bonus_pct, vitesse de pointe +turbo_pointe_pct.
	 */
	float PousseeN(float VitesseAvantMS, float Gaz01, bool bTurbo, const FHotPointLigneConduitePoursuite& R);

	/**
	 * S17, le drift : l'angle de glisse visé [degrés, ≥ 0] selon le volant ramené au virage (VolantDansVirage : 1 à fond dans le virage,
	 * 0 au milieu, -1 à fond à l'opposé) : drift_angle_neutre_deg au milieu, drift_angle_max_deg à fond dans le virage, 0 à fond à l'opposé
	 */
	float AngleDriftViseDeg(float VolantDansVirage, const FHotPointLigneConduitePoursuite& R);

	/** Réserve de turbo après Dt : se vide en turbo_vidage_s (actif), se remplit en turbo_recharge_s (sinon) ; toujours dans [0, 1] */
	float TurboSuivant(float Turbo01, bool bActif, float Dt, const FHotPointLigneConduitePoursuite& R);

	/** Régime [tr/min] et rapport virtuels (rapports de même largeur jusqu'à vitesse_max_kmh ; -1 en marche arrière), pour le son et le tableau */
	void RegimeEtRapport(float VitesseAvantMS, float Gaz01, bool bMarcheArriere, const FHotPointLigneConduitePoursuite& R, float& OutRegime, int32& OutRapport);
}
