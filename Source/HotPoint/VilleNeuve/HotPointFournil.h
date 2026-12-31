#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointFournil.generated.h"

/** DA7. Habillage local du seul Fournil des Halles, au chargement de Ville-Neuve.
 *  Aucun acteur enregistré, aucune collision et aucune décision de jeu. */
UCLASS()
class UHotPointFournil final : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
};