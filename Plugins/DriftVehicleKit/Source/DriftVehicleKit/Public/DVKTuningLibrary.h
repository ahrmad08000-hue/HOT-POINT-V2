#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DVKTuningLibrary.generated.h"

class UDataTable;
class UDVKVehicleDataAsset;

/** Helpers to fit a car with the performance parts of the reference (DVK_TuningParts.csv, row type FDVKTuningPartRow). */
UCLASS()
class DRIFTVEHICLEKIT_API UDVKTuningLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Fits the car with the highest stage of every performance part family the reference has for it (rows whose Car column is CarName).
	 * Each stage holds the total effect of that stage (the percentages grow from stage to stage), so only the highest stage of a
	 * family is applied. The supercharger (an alternative to the turbo), the drivetrain conversion (a choice, not an upgrade) and,
	 * unless bIncludeNitro, the nitro are left out. Returns the number of part families applied.
	 */
	UFUNCTION(BlueprintCallable, Category = "DVK|Tuning")
	static int32 ApplyHighestStages(UDVKVehicleDataAsset* Asset, const UDataTable* PartsTable, const FString& CarName, bool bIncludeNitro = false);
};
