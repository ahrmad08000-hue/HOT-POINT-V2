#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "DVKCarPreset.generated.h"

/**
 * One row per car. Import a CSV with this row struct as a DataTable, then call
 * UDVKVehicleDataAsset::ApplyPresetRow to fill a vehicle data asset.
 * Values equal to 0 / empty mean "leave the data asset default".
 */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKCarPresetRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Year = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MassKg = 0.f;

	/** 0 = FWD, 1 = RWD, 2 = AWD */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 DriveLayout = 1;

	// Powertrain
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> GearRatios;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FinalDrive = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RpmLimit = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EngineInertia = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxTurboBoost = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AutoUpshiftRpm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AutoDownshiftRpm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ShiftTimeSec = 0.f;
	/** Engine torque curve: X = rpm, Y = Nm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector2D> TorqueCurveRpmNm;

	// Chassis
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BrakeTorqueNm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BrakeBias = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HandbrakeTorqueNm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxSteerDeg = 0.f;

	// Wheels / suspension (metres, N/m, N*s/m)
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontWheelRadiusM = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearWheelRadiusM = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontSpring = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontDamper = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearSpring = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearDamper = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontAntiRoll = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearAntiRoll = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontCamberDeg = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearCamberDeg = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontToeDeg = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearToeDeg = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontWheelWidthM = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearWheelWidthM = 0.f;

	// Aero (relative coefficients)
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DragCoefficient = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontDownforce = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearDownforce = 0.f;

	// Tyres: friction coefficient curves summarised as peak / slip at peak / value at the end of the curve
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LongPeakMu = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LongPeakSlip = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LongEndMu = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LatPeakMu = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LatPeakAngleDeg = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LatEndMu = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LateralLongMix = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OptimalLoadN = 0.f;

	// Catalogue figures (informational)
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CatalogPS = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CatalogNm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CatalogTopSpeedKph = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CatalogAccel0To100 = 0.f;

	// Per-car aids and drivetrain details. 0 / false = not stored in the reference data (the plugin default is kept).
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DragAreaM2 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float IdleRpm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EngineFrictionTorqueNm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClutchMaxTorqueNm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClutchLockRpm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DiffPowerStiffness = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DiffCoastStiffness = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DiffPreload = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CenterDiffPowerStiffness = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CenterDiffCoastStiffness = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TorqueSplitterStiffness = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool AbsEnabled = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AbsMinSlip = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AbsMaxSlip = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool TcsEnabled = false;
	/** 0 = Street, 1 = Sport, 2 = custom slip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 TcsMode = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TcsCustomSlip = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool SteeringAidEnabled = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteeringAidLimitRatio = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteeringAidLimitProportionality = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CasterAngleDeg = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GamepadSensitivity = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ManualShiftDownThrottle = 0.f;

	// Original tyre model (game values). TireModel: 5 = Original, 6 = OriginalV2, 8 = OriginalV4; all are mapped to the Original model.
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 TireModel = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bLateralLongMixClamp = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LateralExpMix = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LateralExpMixAmount = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LongitudinalExpMix = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LongitudinalExpMixAmount = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ContactCamberStiffness = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D AdherentPeakPart = FVector2D::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D SlipAreaFactor = FVector2D::ZeroVector;
	/** (Steering, SteeringEQ, CamberMin, CamberMax); all zero = keep the reference's default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector4 SlipReductionArcade = FVector4(0, 0, 0, 0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector4 SlipReductionSimcade = FVector4(0, 0, 0, 0);
	/** Friction curves as keys (X = time, Y = value, Z = arrive tangent, W = leave tangent). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector4> LongitudinalCurveKeys;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector4> LateralCurveKeys;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector4> LateralCurveArcadeKeys;
};
