// Le calcul de l'endurance (T08a, élément A1 ; modèle de Payday 2, étude TASKS/JEU-arrestation.md §3), seul, sans personnage :
//   - courir retire endurance_baisse_par_s par seconde ; à zéro, le joueur est « épuisé » et marche ;
//   - la course ne reprend qu'au-dessus de endurance_reprise ;
//   - après endurance_pause_s sans courir, la réserve remonte de endurance_recharge_par_s par seconde, jusqu'à la réserve du camp ;
//   - un saut retire endurance_saut.
// Le composant de mouvement (HotPointMouvement) appelle ce calcul à chaque mouvement, chez le joueur ET sur le serveur : le même calcul
// sur les mêmes mouvements donne la même réserve. Un essai le vérifie seul (HotPoint.T08a.EnduranceCalcul).

#pragma once

#include "CoreMinimal.h"

struct FHotPointLigneArrestation;

/** L'endurance d'un personnage à un instant */
struct FHotPointEtatEndurance
{
	/** La réserve [unités] ; négative tant qu'elle n'est pas connue (elle est alors pleine au premier calcul) */
	float Endurance = -1.f;

	/** Depuis combien de temps on ne court plus [s] (la recharge attend la pause) */
	float SansCourirS = 0.f;

	/** Vrai depuis que la réserve est tombée à zéro, jusqu'à ce qu'elle dépasse le seuil de reprise */
	bool bEpuise = false;
};

namespace HotPointEndurance
{
	/** Remplit la réserve si elle n'est pas encore connue ; la ramène à `Reserve` si elle la dépasse (changement de camp ou de version) */
	void Borner(FHotPointEtatEndurance& Etat, float Reserve);

	/** Peut-on courir avec cette endurance ? (non vide, pas épuisé) */
	bool PeutCourir(const FHotPointEtatEndurance& Etat);

	/** Fait avancer le temps de `DtS` secondes ; `bVeutCourir` : on court pendant ce temps (si c'est possible) */
	void Avancer(FHotPointEtatEndurance& Etat, const FHotPointLigneArrestation& Ligne, float Reserve, float DtS, bool bVeutCourir);

	/** Un saut */
	void Sauter(FHotPointEtatEndurance& Etat, const FHotPointLigneArrestation& Ligne, float Reserve);

	/** Un effort ponctuel (saut, escalade) : retire `Cout` et relance la pause */
	void Depenser(FHotPointEtatEndurance& Etat, float Cout, float Reserve);
}
