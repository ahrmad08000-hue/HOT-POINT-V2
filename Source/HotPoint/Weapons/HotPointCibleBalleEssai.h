// Une cible d'essai pour les balles (T05b, module Weapons) : un bloc qui compte les balles reçues par l'interface IHotPointCibleBalle.
// Sert aux tests (HotPointT05bTest.cpp) tant qu'aucune voiture ne porte l'interface (T02h). Pas utilisé par le jeu.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Weapons/HotPointCibleBalle.h"
#include "HotPointCibleBalleEssai.generated.h"

UCLASS()
class AHotPointCibleBalleEssai : public AStaticMeshActor, public IHotPointCibleBalle
{
	GENERATED_BODY()

public:
	/** Balles reçues et part de vie totale retirée [%] */
	int32 NbBalles = 0;
	float PartDeVieRecuePct = 0.f;
	TWeakObjectPtr<AActor> DernierTireur;

	//~ Begin IHotPointCibleBalle interface
	virtual void RecevoirBalle(float PartDeViePct, AActor* Tireur, const FHitResult& Impact) override
	{
		++NbBalles;
		PartDeVieRecuePct += PartDeViePct;
		DernierTireur = Tireur;
	}
	//~ End IHotPointCibleBalle interface
};
