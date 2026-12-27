// Où passe une voiture conduite par le serveur HORS des rues (27/12, fiche TASKS/POURSUITE-2712.md) : herbe, places, plage, cours.
// Les voies de la circulation ne couvrent que les chaussées ; 41 % du sol de la ville est à plus de 80 m d'une rue : la police tournait
// autour des parcs. Ici, une grille de cases de 2,5 m, jugées au besoin (sol, pente, eau, place pour toute la caisse) et gardées un moment,
// et le plus court chemin de case en case. Rien n'est écrit en dur sur la ville ; les voitures et les gens ne comptent pas (l'évitement
// s'en occupe). Fil du jeu, serveur.

#pragma once

#include "CoreMinimal.h"

class UWorld;

class HOTPOINT_API FHotPointTerrainVoiture
{
public:
	/** Côté d'une case [cm] */
	static constexpr double CaseCm = 250.0;
	/** Cases nouvelles jugées au plus par recherche (trois requêtes chacune) ; la recherche suivante continue avec celles qu'elle connaît */
	static constexpr int32 NouvellesMax = 450;

	/** Une voiture tient ici, au sol (Lieu : à moins de 2,5 m au-dessus ou au-dessous du sol) ; SolZ : la hauteur du sol [cm] */
	bool Libre(const UWorld& Monde, const FVector& Lieu, float* SolZ = nullptr);

	/** De A à B, tout droit, une voiture passe (cases libres, pentes douces) */
	bool LigneLibre(const UWorld& Monde, const FVector& A, const FVector& B);

	/**
	 * Le chemin de Depart à Arrivee [cm], un point tous les 2,5 m environ, virages adoucis. S'il n'y en a pas, Out va jusqu'à la case
	 * atteinte la plus proche d'Arrivee (vide si l'on ne s'en rapproche pas). ResteCm : ce qui manque pour arriver. Vrai : arrivé.
	 */
	bool Chemin(const UWorld& Monde, const FVector& Depart, const FVector& Arrivee, TArray<FVector>& Out, float& ResteCm);

	int32 NbCases() const { return Cases.Num(); }
	void Vider() { Cases.Reset(); }

private:
	struct FCase
	{
		float Z = 0.f;
		bool bLibre = false;
		double Le = 0.0;
	};
	/** Une case peut avoir plusieurs étages (pont, quai) */
	TMap<FIntPoint, TArray<FCase, TInlineAllocator<1>>> Cases;
	int32 Nouvelles = 0;

	/** La case P vue de la hauteur ZRef ; nulle si elle est à juger et que le compte de nouvelles est épuisé (bToujours : la juge quand même) */
	const FCase* Case(const UWorld& Monde, const FIntPoint& P, float ZRef, bool bToujours);
	FCase Juger(const UWorld& Monde, const FIntPoint& P, float ZRef) const;
	/** De la case P (hauteur Z) à sa voisine : libre, et une pente, pas un mur ni une marche */
	const FCase* Pas(const UWorld& Monde, const FIntPoint& P, float Z, const FIntPoint& Vers, bool bToujours);
};
