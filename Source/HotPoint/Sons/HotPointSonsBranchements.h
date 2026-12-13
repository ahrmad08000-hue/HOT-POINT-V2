// Les branchements des cibles déjà écrites par d'autres sessions (S7) : leur état sonore lu d'après leur état répliqué public,
// sans toucher à leurs fichiers. Une nouvelle cible rend son état elle-même (IHotPointInteractif::DonnerEtatSonore).
//   - AHotPointPorte (Player/HotPointPorte.h) : objet PORTE, état OUVERTE ou FERMEE (EstOuverte) ;
//   - AHotPointObjectif (Crime/Lieux/HotPointObjectif.h, fouille T06a) : objet = son type (CAISSE, COFFRE, RESERVE, RATELIER,
//     DISTRIBUTEUR...), état CROCHETAGE ou FORCAGE pendant une fouille (occupant, forçage, début et durée répliqués ; fin =
//     début + durée en temps du serveur), REPOS sinon. Une fouille finie joue « TYPE.CROCHETAGE_FINI » ou « TYPE.FORCAGE_FINI ».

#pragma once

#include "CoreMinimal.h"
#include "Player/HotPointInteractif.h"

class AActor;

namespace HotPointSonsBranchements
{
	/** L'état sonore d'une cible déjà écrite ; muet si la cible n'est pas branchée */
	FHotPointEtatSonore Lire(const AActor* Cible);

	/** L'état sonore d'une cible : le sien (DonnerEtatSonore) s'il n'est pas muet, sinon le branchement ci-dessus */
	FHotPointEtatSonore EtatDe(const AActor* Cible);

	/** Vrai si la bibliothèque doit suivre cet acteur (il a une interaction, ou il est branché) */
	bool ASuivre(const AActor* Cible);
}
