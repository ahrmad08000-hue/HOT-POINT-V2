// Ce qu'une balle peut abîmer en dehors des personnages (T05b, module Weapons) : le point d'accroche des voitures.
// GAME_DESIGN §6 « Balles contre les véhicules » : pistolet 0,5 %, mitraillette 0,3 %, mitrailleuse 0,5 % de la vie du véhicule par tir
// (colonne degats_vehicule_pct d'Armes.csv). La vie des voitures et la panne « moteur cassé » sont T02h (Vehicles/Degats/) : la voiture
// du pack implémentera cette interface ; tant qu'aucune voiture ne la porte, la balle s'arrête sur la carrosserie sans effet.
// Appelé sur le serveur seulement, par UHotPointArmes::ServeurTirer.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HotPointCibleBalle.generated.h"

UINTERFACE(MinimalAPI)
class UHotPointCibleBalle : public UInterface
{
	GENERATED_BODY()
};

class IHotPointCibleBalle
{
	GENERATED_BODY()

public:
	/**
	 * Une balle touche cet acteur (serveur seulement).
	 * @param PartDeViePct  part de la vie à retirer, en pour cent de la vie maximale (0,5 pour le pistolet)
	 * @param Tireur        celui qui a tiré (un personnage)
	 * @param Impact        où la balle a touché
	 */
	virtual void RecevoirBalle(float PartDeViePct, AActor* Tireur, const FHitResult& Impact) = 0;
};
