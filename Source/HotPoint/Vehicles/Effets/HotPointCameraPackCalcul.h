// Les caméras du pack PACK_CONDUITE (T02q) : le calcul pur, sans monde ni UObject (testable seul : HotPoint.T02q.Logique.Cameras).
// La touche C fait défiler les vues (EHotPointVueCamera) ; la 20/20 (UHotPointCameraVoiture) n'est jamais calculée ici : pour elle,
// CalculerVue ne fait rien et le modificateur du pack (tâche 3) laisse la vue telle quelle.
//
// Les chiffres sont ceux de Data/CamerasVoitures.csv (une ligne par voiture : où sont les caméras) et de Data/Effets.csv (comment elles
// bougent) ; la logique est la nôtre, simple (fiche T02q, « Ce qui n'est pas fait » : les chiffres du pack, pas ses formules) :
//   - vues du bras (poursuite, poursuite fixe, éloignée, GoPro) : un bras accroché au pivot de la voiture, incliné de bras_tangage_deg,
//     qui suit le cap et le tangage de la voiture mais pas son roulis (horizon droit) ; poursuite, éloignée et GoPro : le pivot suit la
//     voiture en retard (bras_retard_par_s, jamais plus loin que bras_retard_max_cm) et le bras tourne en retard
//     (bras_retard_rotation_par_s), suivi exact d'une voiture à vitesse constante pendant l'image (le même retard, v / bras_retard_par_s,
//     à toutes les cadences) ; vue poursuite : le bras s'allonge avec la vitesse (courbe en S d'Hermite, tangentes du pack) ;
//     saut et atterrissage (Data/Effets.csv, saut_*, atterrissage_*) ; poursuite fixe : rigide, sans retard, sans secousse, sans saut ;
//   - vues embarquées (bas de caisse, pare-chocs, capot, toit, tableau de bord, yeux) : fixées à la voiture ; yeux, toit, pare-chocs et
//     bas de caisse penchent avec l'accélération (tangage borné, roulis borné : la caméra se lève en accélérant, plonge en freinant,
//     penche vers l'extérieur du virage) ; capot et tableau de bord ne bougent pas (le pack : « aucun mouvement ») ;
//   - secousses de toutes les vues sauf la poursuite fixe : bruit de Perlin, force selon la vitesse (courbe en S), × secousse_toit_facteur
//     en vue toit, × turbo et à l'atterrissage, en fondu à l'entrée dans la vue ; pare-chocs, bas de caisse et capot : leur amplitude et
//     leur fréquence de place REMPLACENT celles de base (le pack) ; au ralenti (poursuite et éloignée seulement), une lente secousse
//     d'orientation ;
//   - champ de vision du pack (90°, GoPro 140°), changé par le saut et l'atterrissage ; GoPro : densité et rayon de l'œil de poisson
//     (gopro_oeil_poisson_*), que le modificateur donne à notre matière de post-traitement M_OeilPoisson ;
//   - la première image d'une vue (changement de vue ou de voiture, téléportation : Reinitialiser) saute sans retard : bCoupure, que le
//     modificateur passe au moteur (coupure de caméra : l'image d'avant n'est pas mélangée à la nouvelle) ; EstTeleportee dit quand une
//     voiture a sauté d'une image à l'autre plus loin, ou tourné plus, que son mouvement ne le permet (R, téléportation).
// Repère de la voiture : origine au sol sous son centre (AHotPointVoiture::GetSolSousCentreLocal), X vers l'avant, Y vers la droite,
// Z vers le haut, en cm et en degrés (comme Data/CamerasVoitures.csv).
// Réseau : rien ; la caméra ne vit que sur l'écran du joueur local, à partir de l'état de la voiture déjà connu sur sa machine.

#pragma once

#include "CoreMinimal.h"
#include "Vehicles/Effets/HotPointReglagesEffets.h"

/** Les vues de la touche C, dans l'ordre où elle les fait défiler (fiche T02q, choix 2) ; VingtSurVingt : la caméra 20/20 (rien ici) */
enum class EHotPointVueCamera : uint8
{
	VingtSurVingt = 0,
	Poursuite,
	PoursuiteFixe,
	Eloignee,
	GoPro,
	BasDeCaisse,
	PareChocs,
	Capot,
	Toit,
	TableauDeBord,
	Yeux
};

/** Ce que le calcul lit de la voiture à chaque image : un état déjà connu sur chaque machine (rien n'est écrit dans la voiture) */
struct FHotPointEtatVoitureCamera
{
	/** Repère de la voiture : origine au sol sous son centre, axes de la voiture, sans échelle */
	FTransform Repere = FTransform::Identity;

	/** Vitesse du corps de la voiture, dans le monde [cm/s] */
	FVector VitesseMonde = FVector::ZeroVector;

	/** Aucune roue au sol */
	bool bEnLAir = false;

	/** Turbo en marche (FHotPointTableauVoiture::bTurbo, rempli par le serveur) */
	bool bTurbo = false;
};

/** Le point de vue d'une vue du pack */
struct FHotPointVueCalculee
{
	/** Place de la caméra, dans le monde [cm] */
	FVector Lieu = FVector::ZeroVector;

	/** Orientation de la caméra, dans le monde [degrés] */
	FRotator Rotation = FRotator::ZeroRotator;

	/** Champ de vision [degrés] */
	float ChampDeg = 90.f;

	/**
	 * D'où lancer la sonde anti-mur vers Lieu (même sonde que la 20/20) : le pivot du bras (vues du bras), ou l'axe de la voiture à la
	 * hauteur de la caméra (vues embarquées), dans le monde [cm]
	 */
	FVector OrigineSonde = FVector::ZeroVector;

	/** Densité de l'œil de poisson à donner au post-traitement (GoPro : gopro_oeil_poisson_densite ; les autres vues : 0) */
	float OeilPoissonDensite = 0.f;

	/** Rayon de l'œil de poisson à donner au post-traitement (GoPro : gopro_oeil_poisson_rayon ; les autres vues : 0) */
	float OeilPoissonRayon = 0.f;

	/**
	 * La vue saute à cette image : première image d'une vue du pack, changement de vue, ou état lissé remis à zéro (autre voiture, Tab, F7,
	 * téléportation) ; aucun retard. Le modificateur en fait une coupure de caméra pour le rendu (ni mélange avec l'image d'avant, ni flou
	 * de mouvement du saut).
	 */
	bool bCoupure = false;
};

/** Ce que le calcul garde d'une image à l'autre, un par joueur local ; Reinitialiser() quand la voiture conduite change */
struct FHotPointCameraPackLisse
{
	void Reinitialiser() { *this = FHotPointCameraPackLisse(); }

	/** Faux : la prochaine image part de zéro (aucun retard, aucune secousse, aucun saut) */
	bool bInitialise = false;

	/** La vue de l'image d'avant (un changement de vue remet le retard du bras à zéro et relance le fondu des secousses) */
	EHotPointVueCamera Vue = EHotPointVueCamera::VingtSurVingt;

	/** Temps écoulé depuis la première image [s] (le bruit des secousses en dépend) */
	double Temps = 0.0;

	/** Temps passé dans la vue [s] (fondu des secousses) */
	float TempsDansLaVue = 0.f;

	/** Vitesse de la voiture à l'image d'avant, dans le monde [cm/s] */
	FVector VitessePrecedente = FVector::ZeroVector;

	/** Accélération de la voiture dans son repère, lissée sur support_lissage_s [m/s²] */
	FVector AccelerationLissee = FVector::ZeroVector;

	/** Vues du bras : le pivot affiché (en retard sur celui de la voiture), dans le monde [cm] */
	FVector PivotAffiche = FVector::ZeroVector;

	/** Vues du bras : l'orientation affichée du bras (en retard sur celle de la voiture), dans le monde */
	FQuat RotationBras = FQuat::Identity;

	/** Vues du bras : le pivot de la voiture et l'orientation visée du bras à l'image d'avant (suivi exact du retard), dans le monde */
	FVector PivotVraiAvant = FVector::ZeroVector;
	FQuat RotationBrasViseeAvant = FQuat::Identity;

	/** Temps passé en l'air, depuis la dernière roue au sol [s] */
	float TempsEnLAir = 0.f;

	/** Force de l'effet du saut, en l'air (0 à 1) */
	float EffetEnLAir = 0.f;

	/** Force de l'effet du saut au moment du dernier atterrissage (0 : aucun atterrissage à jouer) */
	float ForceAtterrissage = 0.f;

	/** Temps depuis le dernier atterrissage [s] */
	float TempsDepuisAtterrissage = 0.f;

	/** Effet du turbo (0 à 1 : HotPointEffetsCalcul::AvancerNiveauTurbo) */
	float NiveauTurbo = 0.f;
};

/** Ce que le saut et l'atterrissage changent à une vue du bras, à un instant */
struct FHotPointEffetSaut
{
	/** Champ de vision multiplié par ce chiffre */
	float FacteurChamp = 1.f;

	/** Longueur du bras multipliée par ce chiffre */
	float FacteurBras = 1.f;

	/** Caméra montée de cette hauteur (négatif : descendue), le long du haut du bras [cm] */
	float HauteurCm = 0.f;

	/** Tangage ajouté à la caméra [degrés] */
	float TangageDeg = 0.f;

	/** Force des secousses multipliée par ce chiffre */
	float FacteurSecousse = 1.f;
};

namespace HotPointCameraPackCalcul
{
	/** Nombre de vues de la touche C (la 20/20 comprise) : 11 appuis reviennent à la vue de départ */
	constexpr int32 NombreVues = 11;

	/** La vue suivante (touche C) : 20/20 → poursuite → … → yeux → 20/20 */
	EHotPointVueCamera VueSuivante(EHotPointVueCamera Vue);

	/** Le nom de la vue pour l'écran de l'outil d'essai (« poursuite », « capot »…) */
	const TCHAR* NomVue(EHotPointVueCamera Vue);

	/** Vue portée par le bras de poursuite (poursuite, poursuite fixe, éloignée, GoPro) */
	bool EstVueDuBras(EHotPointVueCamera Vue);

	/** Place de la caméra à l'arrêt (sans retard, secousse ni saut), dans le repère de la voiture [cm] ; 20/20 : zéro */
	FVector PlaceAuReposLocale(EHotPointVueCamera Vue, const FHotPointLigneCameraVoiture& C);

	/** Orientation de la caméra à l'arrêt, dans le repère de la voiture [degrés] ; 20/20 : zéro */
	FRotator RotationAuReposLocale(EHotPointVueCamera Vue, const FHotPointLigneCameraVoiture& C);

	/** Champ de vision de la vue sans saut [degrés] : champ_gopro_deg pour la GoPro, champ_deg pour les autres */
	float ChampDeg(EHotPointVueCamera Vue, const FHotPointLigneEffets& E);

	/** Vue poursuite : allongement du bras à cette vitesse [cm] (0 à l'arrêt, bras_allonge_cm à bras_allonge_kmh et au-delà, en S) */
	float AllongementBrasCm(float Kmh, const FHotPointLigneEffets& E);

	/**
	 * Force des secousses de place et d'orientation (0 : aucune) : secousse_pleine_force × courbe en S de 0 à secousse_pleine_kmh,
	 * × secousse_toit_facteur en vue toit, × turbo (de 1 à turbo_secousse_facteur selon NiveauTurbo), × FacteurAtterrissage ;
	 * 0 en 20/20 et en poursuite fixe
	 */
	float ForceSecousse(EHotPointVueCamera Vue, float Kmh, float NiveauTurbo, float FacteurAtterrissage, const FHotPointLigneEffets& E);

	/** Force de la secousse du ralenti (orientation seule) : 1 à l'arrêt, 0 à secousse_ralenti_kmh, en S ; poursuite et éloignée seulement */
	float ForceRalenti(EHotPointVueCamera Vue, float Kmh, const FHotPointLigneEffets& E);

	/**
	 * Inclinaison de la caméra due à l'accélération (repère de la voiture, m/s²) [degrés] : tangage (Pitch, positif en accélérant) et
	 * roulis (Roll, vers l'extérieur du virage), bornés. Yeux, toit, pare-chocs, bas de caisse : support_* ; GoPro : roulis seul,
	 * gopro_roulis_* ; les autres vues : zéro.
	 */
	FRotator InclinaisonDeg(EHotPointVueCamera Vue, const FVector& AccelerationLocaleMS2, const FHotPointLigneEffets& E);

	/**
	 * L'effet du saut et de l'atterrissage à un instant. En l'air (EffetEnLAir > 0) : champ, bras, hauteur et tangage vers leurs valeurs
	 * saut_* selon EffetEnLAir. Sinon, après un atterrissage de force ForceAtterrissage : de la valeur en l'air au coup
	 * (atterrissage_*_facteur, atterrissage_hauteur_cm) en atterrissage_coup_s, retour à 1 en atterrissage_retour_s ; hauteur tenue
	 * jusqu'à atterrissage_hauteur_tenue_s, rebond à atterrissage_rebond_s, 0 à atterrissage_hauteur_retour_s (en S entre deux points) ;
	 * secousses × atterrissage_secousse_facteur, retombant en atterrissage_retour_s. Tout est proportionnel à la force.
	 */
	FHotPointEffetSaut EffetSaut(float EffetEnLAir, float ForceAtterrissage, float TempsDepuisAtterrissage, const FHotPointLigneEffets& E);

	/**
	 * Fait avancer le saut de Dt : en l'air, l'effet vise une courbe en S de saut_debut_s à saut_plein_s (temps en l'air) et ne monte
	 * pas plus vite que de 0 à 1 en saut_montee_s ; à l'atterrissage, sa force est gardée pour l'atterrissage. Un petit saut (effet nul)
	 * ne coupe pas un atterrissage en cours.
	 */
	void AvancerSaut(FHotPointCameraPackLisse& Lisse, bool bEnLAir, float Dt, const FHotPointLigneEffets& E);

	/**
	 * La voiture a sauté d'une image à l'autre (R, téléportation) : son repère a bougé de plus de max(300 cm, 2 × VitesseCmS × Dt) (les
	 * bornes des effets, UHotPointEffetsVoiture, et du banc réseau de T02p) ou tourné de plus de max(30°, 2 × RotationDegS × Dt).
	 * VitesseCmS : sa vitesse [cm/s] ; RotationDegS : sa vitesse de rotation [degrés/s]. Le modificateur remet alors l'état lissé à zéro
	 * (la vue repart à la nouvelle place, au nouveau cap, sans balancer le bras).
	 */
	bool EstTeleportee(const FTransform& RepereAvant, const FTransform& Repere, float VitesseCmS, float RotationDegS, float Dt);

	/**
	 * Le point de vue de la vue Vue pour cette image (Dt : durée de l'image [s]). 20/20 : renvoie faux, ne touche pas à Sortie et remet
	 * Lisse à zéro (la vue suivante du pack repartira de zéro). Les autres vues : renvoie vrai et remplit Sortie. Au premier appel et à
	 * chaque changement de vue, aucun retard : la caméra est tout de suite à sa place.
	 */
	bool CalculerVue(EHotPointVueCamera Vue, const FHotPointEtatVoitureCamera& Voiture, const FHotPointLigneCameraVoiture& C, const FHotPointLigneEffets& E,
		float Dt, FHotPointCameraPackLisse& Lisse, FHotPointVueCalculee& Sortie);
}
