// Mode de jeu du prototype (T02c) : le joueur apparaît À PIED, à la première personne, au point de départ.
// Les voitures posées dans la carte n'ont pas de conducteur : on y monte avec E (libres) ou en les volant (garées).
// La voiture (T02z) : AHotPointVoiture ; le contrôleur : AHotPointControleurJoueur.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HotPointJeuGameMode.generated.h"

UCLASS()
class AHotPointJeuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AHotPointJeuGameMode();

	/** Le vrai jeu prend le joueur à pied actuel (celui du pack), même sans le lanceur ; les essais automatiques et
	 *  l'option -AncienJoueur gardent l'ancien corps que leurs outils pilotent */
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;

	/**
	 * S10 (fiche T08c, éléments E2, E3, E11) : où (ré)apparaît un joueur ou une IA.
	 *   - un agent IA des forces de l'ordre (policier, SWAT) resté à terre ne réapparaît jamais au point de départ de la carte : il est
	 *     retiré, un autre viendra près de la zone (UHotPointPolice::ServeurRemplacerAgent) ;
	 *   - un policier humain (ré)apparaît au commissariat, sur un point libre, protégé 15 s (UHotPointCommissariat) ;
	 *   - les autres (voleurs) : le choix du moteur (et des planques de l'arrestation, qui appelle RestartPlayerAtTransform).
	 */
	virtual void RestartPlayer(AController* NouveauJoueur) override;
};
