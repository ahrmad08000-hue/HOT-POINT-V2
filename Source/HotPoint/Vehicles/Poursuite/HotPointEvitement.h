// L'évitement d'une voiture conduite par le serveur (08.15 la police, T80 le fourgon du passeur) : elle regarde le long de son chemin,
// essaie des trajectoires décalées, prend la plus libre et dit à quelle vitesse passer. Sorti du policier IA le 25/12 pour servir à tous.

#pragma once

#include "CoreMinimal.h"

class AActor;
class AHotPointVoiture;
class FHotPointCirculationReseau;
class FHotPointTerrainVoiture;
struct FHotPointPiloteIA;

namespace HotPointVolantForme
{
	/** La sphère qui cherche un obstacle [cm] : son rayon, sa hauteur au-dessus du centre de la voiture (55 cm du sol) : elle passe à 35 cm
	 *  au-dessus du sol (trottoirs, dos d'âne) */
	constexpr float SphereCm = 95.f;
	constexpr float SphereHautCm = 75.f;
	/** Un piéton à moins de cela de la trajectoire serait renversé [cm] (demi-voiture, son corps, un peu d'air) */
	constexpr double PietonCm = 150.0;
	/** Une surface plus couchée que cela est du sol, pas un obstacle */
	constexpr float SolZ = 0.6f;
	/** Les trajectoires essayées [m, à droite] et le prix d'un mètre d'écart, d'un changement d'avis, d'une trajectoire bouchée */
	constexpr float Decalages[] = { 0.f, -0.8f, 0.8f, -1.6f, 1.6f, -2.4f, 2.4f, -3.2f, 3.2f, -4.f, 4.f };
	/** Il regarde aussi loin qu'il lui faut pour s'arrêter, jusqu'à [m] ; en ce nombre de pas */
	constexpr float RegardMaxM = 90.f;
	constexpr float RegardPas = 9.f;
	constexpr float PrixEcart = 0.12f;
	/** Changer de trajectoire à cette vitesse, sur le côté [m/s] */
	constexpr float EcartMS = 3.5f;
	constexpr float PrixChange = 0.15f;
	constexpr float PrixBouche = 6.f;
	/** Devant l'obstacle : il s'arrêterait à cette distance [m] avec ce freinage [m/s²] ; jamais moins que cette vitesse (sinon il ne
	 *  saurait pas qu'il est coincé) [km/h] */
	constexpr float MargeObstacleM = 3.f;
	constexpr float FreinageObstacle = 7.f;
	constexpr float VitesseMinKmh = 8.f;
	/** Un virage de plus de [degrés] dans les [m] qui viennent, avec quelque chose à éviter : pas plus vite que [km/h] (à 30 km/h, elle
	 *  coupait le coin et touchait la voiture garée juste après : 0 à 8 chocs selon le trajet, 25/12) */
	constexpr float VirageDeg = 30.f;
	constexpr float VirageM = 24.f;
	constexpr float VirageKmh = 18.f;
	/** Sur la chaussée : à cette distance au plus du milieu d'une voie [cm] */
	constexpr float ChausseeCm = 270.f;

	/** Les voies de la ville ; nul s'il n'y en a pas ici */
	const FHotPointCirculationReseau* Voies(const UObject* Contexte);
	/** La hauteur du chemin au point le plus proche de P [cm] */
	double Hauteur(const TArray<FVector>& Chemin, const FVector2D& P, double ParDefaut);
	/** Lieu est sur la chaussée d'une voie [cm] */
	bool SurChaussee(const FHotPointCirculationReseau& R, const FVector& Lieu);
}

struct FHotPointEvitement
{
	/** À refaire tous les [s] */
	static constexpr double PasS = 0.1;

	double Evitement = 0.0;
	/** La trajectoire décalée [m, à droite], la vitesse permise par l'obstacle [km/h], la place libre devant [m] */
	float DecalageM = 0.f;
	/** Celle que suit la voiture : elle la rejoint peu à peu (un écart d'un coup la jetait sur les voitures garées) */
	float DecalageSuiviM = 0.f;
	float VitesseObstacleKmh = 500.f;
	float LibreM = 0.f;
	float DemiTourLibreM = 1000.f;

	/** 27/12 : par où passer hors des rues (nul : jamais hors des rues, comme le fourgon) ; elle y est, ou y entre dans les 20 m */
	FHotPointTerrainVoiture* Terrain = nullptr;
	bool bHorsRoute = false;

	/** Juge les trajectoires. Suivi : celui qu'elle suit (jamais un piéton à éviter) ; bTraverserSuivi : sa voiture non plus n'est pas un obstacle */
	void Chercher(const AHotPointVoiture& Moi, const FHotPointPiloteIA& Pilote, const TArray<FVector>& Chemin, const AActor* Suivi = nullptr, bool bTraverserSuivi = false);

	/** La place devant elle sur son cercle, volant à fond [m] */
	static float PlaceDemiTour(const AHotPointVoiture& Moi, float Cote);
};
