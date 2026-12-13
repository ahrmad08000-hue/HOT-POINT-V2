// 02.17 (30/11) : les tirs à la tête (fiche TASKS/PRODUCTION-AAA/02_combat-arrestation.md, section 02.17 ; règle B1).
// Une sphère de tête dans le haut de la capsule du personnage (rembobinée comme la capsule), jugée par le serveur seul :
// centre = sommet de la capsule − sous_sommet_cm, rayon rayon_cm (Data/TirTeteZone.csv) ; multiplicateur par arme (Data/TirTete.csv).
// Règle pure, sans monde : essayée seule (HotPoint.L02.Tete).

#pragma once

#include "CoreMinimal.h"

struct HOTPOINT_API FHotPointTete
{
	/** Rayon de la sphère de tête et distance de son centre sous le sommet de la capsule [cm] (Data/TirTeteZone.csv) */
	static float RayonCm();
	static float SousSommetCm();

	/** Le multiplicateur de la tête pour cette arme (Data/TirTete.csv) ; 1 si l'arme n'y est pas */
	static float Multiplicateur(FName Arme);

	/** Le centre de la tête d'une capsule verticale de centre `Centre` et de demi-hauteur `DemiHauteur` */
	static FVector Centre(const FVector& CentreCapsule, float DemiHauteur);

	/** La balle (segment A → B, rayon `RayonBalle`) passe-t-elle par la tête ? (à vérifier seulement si elle touche déjà la capsule) */
	static bool Touche(const FVector& A, const FVector& B, const FVector& CentreCapsule, float DemiHauteur, float RayonBalle);
};
