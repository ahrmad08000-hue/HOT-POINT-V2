// La grille des rues de L_Ville (T02p, tâche 5) : où une voiture peut rouler, par cases de 2 m, et le chemin d'un point à un autre
// pour les IA d'essai (police qui poursuit, bandit qui fuit). Un calcul pur : aucun UObject, aucun monde ; la grille vient de
// HotPointRuesVille.inl, écrit par Tools/poursuite/grille_rues.py d'après le relevé au mètre de la ville (HotPoint.Atelier.ReleveParis).
//
// Tout est en mètres, dans le plan du monde (X, Y d'Unreal divisés par 100), comme le relevé. Une case est :
//   - interdite : bâti, obstacle, trottoir, sol trop haut, hors du relevé, ou à moins de 2 m de tout cela (le « dégagement ») ;
//   - de chaussée (les pièces de route de City Streets, au niveau de la rue) ;
//   - de sol plat hors chaussée (places, parkings, le grand sol autour de la ville), au niveau de la rue.
// Le dégagement d'une case roulable (2 à 9 m, plafonné à 9) est sa distance au plus proche obstacle ou trottoir.
//
// Fonctions sans état (const) : appelables de plusieurs fils à la fois. Ville() construit la grille au premier appel (environ 1 ms).

#pragma once

#include "CoreMinimal.h"

/** Une zone où l'on ne roule pas, posée par le code au lancement et absente du relevé (le tremplin et le mur du tour d'essai) : un
 *  rectangle tourné, dans le plan du monde [m] (T02p, tâche 7) */
struct FHotPointZoneInterdite
{
	FVector2D CentreM = FVector2D::ZeroVector;
	/** Demi-longueur le long de Axe, demi-largeur en travers [m] */
	FVector2D DemiTailleM = FVector2D::ZeroVector;
	/** La direction de la longueur (unitaire) */
	FVector2D Axe = FVector2D(1.0, 0.0);

	/** Le point est dans la zone agrandie de MargeM tout autour */
	bool Contient(const FVector2D& PointM, double MargeM) const
	{
		const FVector2D Ecart = PointM - CentreM;
		const FVector2D Travers(-Axe.Y, Axe.X);
		return FMath::Abs(FVector2D::DotProduct(Ecart, Axe)) <= DemiTailleM.X + MargeM && FMath::Abs(FVector2D::DotProduct(Ecart, Travers)) <= DemiTailleM.Y + MargeM;
	}
};

struct FHotPointRuesVille
{
	/** La grille de L_Ville (construite une seule fois, au premier appel) */
	static const FHotPointRuesVille& Ville();

	/** Le point est sur une case roulable (chaussée ou sol plat, dégagement d'au moins 2 m) */
	bool EstRoulable(const FVector2D& PointM) const;

	/** Le point est sur une case roulable de chaussée */
	bool EstChaussee(const FVector2D& PointM) const;

	/** Le dégagement de la case du point [m] (2 à 9) ; 0 si elle est interdite ou hors de la grille */
	float DegagementM(const FVector2D& PointM) const;

	/**
	 * Le point lui-même s'il est roulable ; sinon le centre de la meilleure case roulable à 12 m ou moins (score : dégagement
	 * − 0,4 × distance, comme accrocher() de Tools/paris/choisir_tour.py). Faux si aucune case roulable n'est à 12 m.
	 */
	bool Accrocher(const FVector2D& PointM, FVector2D& OutM) const;

	/**
	 * Le chemin de DepartM à ArriveeM (tous deux accrochés d'abord) : A* de case en case (8 voisins, jamais en coupant le coin d'une
	 * case interdite), une case de chaussée coûte 1 et une de sol plat 4, multipliés par (1 + 6 / dégagement) ; puis lissé par
	 * visibilité (deux points se rejoignent en ligne droite si toutes les cases traversées sont roulables et dégagées de 3 m : T02p,
	 * tâche 7 ; à 2 m, le chemin lissé frôlait le bord aux coins intérieurs et la voiture qui le suit coupe un peu plus) et rendu avec un point
	 * tous les 5 m au plus (les coins du chemin lissé gardés). Le premier point est le départ accroché, le dernier l'arrivée
	 * accrochée. Faux (OutM vide) s'il n'y a pas de chemin. Interdites (T02p, tâche 7) : des zones où ce chemin ne passe pas (leurs
	 * cases et celles à moins de 2 m d'elles, comme le dégagement du relevé ; une zone qui contient le départ ou l'arrivée ne compte pas).
	 */
	bool Chemin(const FVector2D& DepartM, const FVector2D& ArriveeM, TArray<FVector2D>& OutM,
		TConstArrayView<FHotPointZoneInterdite> Interdites = TConstArrayView<FHotPointZoneInterdite>()) const;

	/**
	 * Le centre d'une case de chaussée au hasard (toujours la même pour une même graine), de dégagement 3 m ou plus, dans la grande
	 * zone roulable d'un seul tenant (jamais une cour fermée d'où aucun chemin ne sort)
	 */
	FVector2D CaseAuHasard(int32 Graine) const;

private:
	FHotPointRuesVille();

	/** Les indices de la case du point ; faux hors de la grille */
	bool Indices(const FVector2D& PointM, int32& OutI, int32& OutJ) const;
	/** Le centre de la case (I, J) [m] */
	FVector2D Centre(int32 I, int32 J) const;
	/** La case (I, J) est dans la grille et roulable (et pas bouchée par une zone interdite : Bouchees, une case par case, ou nullptr) */
	bool RoulableCase(int32 I, int32 J, const TArray<bool>* Bouchees = nullptr) const;
	/** On passe de la case (I, J) à son voisin numéro Voisin (0 à 7) : il est roulable et, en diagonale, les deux cases du coin aussi */
	bool Passage(int32 I, int32 J, int32 Voisin, const TArray<bool>* Bouchees = nullptr) const;
	/** Toutes les cases que traverse le segment de A à B sont roulables, de dégagement DegagementMinM au moins */
	bool Visible(const FVector2D& AM, const FVector2D& BM, const TArray<bool>* Bouchees = nullptr, uint8 DegagementMinM = 1) const;

	/** Dégagement de chaque case [m] (0 : interdite), rangée par rangée de X (indice I × NY + J) */
	TArray<uint8> Degagement;
	/** La case est de chaussée (sinon, si elle est roulable : sol plat) */
	TArray<bool> Chaussee;
	/** Numéro de la zone roulable d'un seul tenant de chaque case (-1 : interdite) */
	TArray<int32> Zone;
	/** Les cases que peut rendre CaseAuHasard */
	TArray<int32> CasesLarges;
};
