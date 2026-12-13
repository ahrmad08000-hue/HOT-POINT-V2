// L'écran du tireur (S8 armes-tir ; fiche TASKS/T05c-armes-tir.md, élément A10), dessiné en Slate par l'affichage des armes (aucun
// fichier d'interface d'une autre session n'est touché) : réticule qui s'ouvre avec la dispersion (caché en visée), marqueur de touche
// (blanc ; rouge si la cible tombe), munitions « chargeur | réserve », nom de l'arme et des deux emplacements (1, 2), barre de
// rechargement, lunette du fusil de précision. Il ne lit que l'état préparé par UHotPointArmesVisuel (FHotPointEtatViseur).

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class UHotPointArmesVisuel;

class SHotPointViseur : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SHotPointViseur) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UHotPointArmesVisuel>, Visuel)
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments);

	virtual FVector2D ComputeDesiredSize(float Echelle) const override { return FVector2D(64.0, 64.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometrie, const FSlateRect& Decoupe, FSlateWindowElementList& Elements,
		int32 Couche, const FWidgetStyle& Style, bool bParentActif) const override;

private:
	TWeakObjectPtr<UHotPointArmesVisuel> Visuel;
};
