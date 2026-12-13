#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DVKCarPreset.h"
#include "DVKCarGeometry.generated.h"

class UDVKVehicleDataAsset;

/**
 * Real wheel layout of a car (read from the reference's car Blueprints). One row per car, import
 * DVK_CarGeometry.csv as a DataTable with this row struct. Distances are in cm, body origin at ground level,
 * X forward, Y right, Z up.
 */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKCarGeometryRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontAxleXCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearAxleXCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontTrackCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearTrackCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WheelCenterZCm = 0.f;
	/** Game value: 0 = basic, 2 = MacPherson. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 SuspensionType = 2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontCamberImpact = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearCamberImpact = 0.f;

	// Mass properties of the body (from the car's physics asset). Centre of mass in cm, same frame as the wheels.
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MassKg = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ComXCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ComYCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ComZCm = 0.f;
	/** Principal moments of inertia in kg*m^2 (informational; the data asset does not use them yet). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float InertiaRollKgM2 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float InertiaPitchKgM2 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float InertiaYawKgM2 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float InertiaScale = 1.f;

	/**
	 * The reference's own body settings. ComNudge is what the engine expects: an OFFSET from the centre of mass it computes
	 * itself from the collision shape (Com*Cm above is the absolute position, for information only).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ComNudgeXCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ComNudgeYCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ComNudgeZCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AngularDamping = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LinearDamping = 0.f;
	/** "physics asset" = stored in the reference; "catalog weight" = mass taken from the catalogue figure. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString MassSource;
};

UCLASS()
class DRIFTVEHICLEKIT_API UDVKGeometryLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Place the four wheel mounts of a vehicle data asset from a geometry row. Zero values are ignored. */
	UFUNCTION(BlueprintCallable, Category = "DriftVehicleKit|Preset")
	static void ApplyGeometryRow(UDVKVehicleDataAsset* Asset, const FDVKCarGeometryRow& Row);

	/**
	 * One-call car setup: applies the car preset (powertrain, brakes, suspension rates, tyres...) first, then the
	 * geometry (wheel layout, mass, centre of mass), so the measured body mass replaces the catalogue mass.
	 */
	UFUNCTION(BlueprintCallable, Category = "DriftVehicleKit|Preset")
	static void ApplyCarSetup(UDVKVehicleDataAsset* Asset, const FDVKCarPresetRow& Preset, const FDVKCarGeometryRow& Geometry);
};
