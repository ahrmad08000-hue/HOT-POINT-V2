// 08.15 (fiche TASKS/T0815-police-voiture.md) : par où passe une voiture de police IA.
// Le plus court chemin, en temps, sur les voies de la circulation (FHotPointCirculationReseau, lu dans le plan de la ville) : conduite à
// droite, virages par les raccords des carrefours. La voie de droite sert aux virages à droite ; on y roule décalé vers la gauche, à côté
// des voitures garées (géométrie mesurée le 25/12 dans les deux villes : fiche, (f)).
// Rien n'est écrit en dur sur la ville : un autre plan donne d'autres voies. Les ruelles n'ont pas de voie : la police n'y entre pas.
// C++ pur (aucun UObject) : essayé sans monde (HotPoint.T0815.Routes).

#pragma once

#include "CoreMinimal.h"

class FHotPointCirculationReseau;

/** Un chemin de voiture sur les voies */
struct FHotPointCheminRoute
{
	/** Dans le monde [cm], un point tous les 2,5 m environ, du départ à l'arrivée ramenés sur les voies */
	TArray<FVector> Points;
	/** Les voies prises, dans l'ordre (essais, journal) */
	TArray<int32> Voies;
	float LongueurCm = 0.f;
	/** Durée estimée [s] */
	float DureeS = 0.f;
	/** Le chemin part dans le dos de la voiture : elle commence par un demi-tour */
	bool bDemiTour = false;

	void Vider() { *this = FHotPointCheminRoute(); }
};

namespace HotPointRoutesPolice
{
	/**
	 * Le chemin de Depart (la voiture, nez vers Nez ; nul : sans sens) à Arrivee [cm]. Faux (Out vide) si l'un des deux est trop loin d'une
	 * voie, ou si aucun chemin ne les relie. Un demi-tour ne se fait qu'au départ (le chemin est refait toutes les secondes : il se fait
	 * donc dès qu'il devient le plus court), jamais par-dessus un terre-plein.
	 */
	HOTPOINT_API bool Chemin(const FHotPointCirculationReseau& R, const FVector& Depart, const FVector& Nez, const FVector& Arrivee, FHotPointCheminRoute& Out);

	/** La voie la plus à gauche du même sens, au même endroit : là où aucune voiture n'est garée */
	HOTPOINT_API int32 VoieLibre(const FHotPointCirculationReseau& R, int32 Voie);

	/** De combien rouler à côté du milieu de la voie [cm, à droite] : à gauche des voitures garées sur une voie de droite */
	HOTPOINT_API float DecalageLibre(const FHotPointCirculationReseau& R, int32 Voie, float S);

	/** Le point des voies le plus proche de Lieu (à 120 m au plus) et sa distance [cm] ; faux s'il n'y en a pas */
	HOTPOINT_API bool PlusProche(const FHotPointCirculationReseau& R, const FVector& Lieu, FVector& Out, float& DistanceCm);

	/** Un point d'une voie (la plus à gauche) entre MinCm et MaxCm de Centre, au hasard ; faux après 24 essais sans voie */
	HOTPOINT_API bool PointAuHasard(const FHotPointCirculationReseau& R, const FVector& Centre, float MinCm, float MaxCm, FRandomStream& Hasard, FVector& Lieu, FVector& Direction);
}
