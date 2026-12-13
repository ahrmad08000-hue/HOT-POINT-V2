// Les touches du conducteur de LA voiture (AHotPointVoiture), envoyées au serveur 30 fois par seconde ; aussi celles des pilotes
// automatiques des essais.

#pragma once

#include "CoreMinimal.h"
#include "HotPointEntreesVoiture.generated.h"

/** Les touches du conducteur, envoyées au serveur */
USTRUCT()
struct FHotPointEntreesVoiture
{
	GENERATED_BODY()

	/** Accélérateur, 0 ou 1 au clavier */
	UPROPERTY()
	float Gaz = 0.f;

	/** Frein (et marche arrière à l'arrêt), 0 ou 1 */
	UPROPERTY()
	float Frein = 0.f;

	/** Volant : -1 à gauche, 1 à droite */
	UPROPERTY()
	float Volant = 0.f;

	UPROPERTY()
	bool bFreinMain = false;

	/** Nitro (plugin de conduite : un réservoir qui se vide en quelques secondes et se recharge en dérivant) */
	UPROPERTY()
	bool bNitro = false;

	bool operator==(const FHotPointEntreesVoiture& Autre) const
	{
		return Gaz == Autre.Gaz && Frein == Autre.Frein && Volant == Autre.Volant && bFreinMain == Autre.bFreinMain && bNitro == Autre.bNitro;
	}
};
