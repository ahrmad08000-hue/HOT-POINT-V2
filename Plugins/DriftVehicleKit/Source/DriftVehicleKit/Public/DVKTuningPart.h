#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "DVKTypes.h"
#include "DVKTuningPart.generated.h"

/** One upgrade part (turbo stage, ECU chip, sport tyres...). Import DVK_TuningParts.csv with this row type. */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKTuningPartRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString DisplayName;
	/** Name of the DVK_CarPresets.csv row (car) this part belongs to; empty for the generic parts that fit every car. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Car;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 UpgradeLevel = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Price = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FDVKTuningModifier> Modifiers;
};
