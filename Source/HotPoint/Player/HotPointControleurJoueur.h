// Le contrôleur du joueur (fiche T02z ; remplace celui des anciennes voitures) : le message de la touche E au bas de l'écran (à pied
// ce que ferait E sur la chose regardée, au volant « E — Descendre »), la caméra de la voiture (la caméra 20/20, posée sur l'écran
// de ce joueur), et, hors version publique, le panneau de réglage du joueur à pied (F10). La conduite n'a pas de panneau.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "HotPointControleurJoueur.generated.h"

class FHotPointMessageInteraction;
class FHotPointPanneauReglage;

UCLASS()
class AHotPointControleurJoueur : public APlayerController
{
	GENERATED_BODY()

public:
	/** Ouvre ou ferme le panneau de réglage du joueur à pied (touche F10) */
	void BasculerPanneauReglage();

#if !UE_BUILD_SHIPPING
	/** Le panneau de réglage (tests) ; nul tant qu'il n'a jamais été ouvert */
	FHotPointPanneauReglage* GetPanneauReglage() const { return Panneau.Get(); }
#endif

	/** Le message de la touche E (tests) */
	const FHotPointMessageInteraction* GetMessageInteraction() const { return MessageInteraction.Get(); }

protected:
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
	virtual void EndPlay(const EEndPlayReason::Type RaisonFin) override;

private:
	TSharedPtr<FHotPointMessageInteraction> MessageInteraction;

#if !UE_BUILD_SHIPPING
	TSharedPtr<FHotPointPanneauReglage> Panneau;
#endif
};
