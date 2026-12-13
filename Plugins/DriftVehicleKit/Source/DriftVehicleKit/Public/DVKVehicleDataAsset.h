#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DVKTypes.h"
#include "DVKCarPreset.h"
#include "DVKVehicleDataAsset.generated.h"

/** One asset holds the complete physical description of a car. */
UCLASS(BlueprintType)
class DRIFTVEHICLEKIT_API UDVKVehicleDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UDVKVehicleDataAsset();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body") float MassKg = 1250.f;
	/** Centre-of-mass offset from the body origin, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body") FVector CenterOfMassOffset = FVector(0.f, 0.f, -12.f);
	/** Scale applied to the inertia the engine computes from the collision shape (the reference uses about 1.1-1.3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body") FVector InertiaTensorScale = FVector(1.f, 1.f, 1.f);
	/**
	 * If true, the inertia scale is computed at BeginPlay so the body's principal moments (roll, pitch, yaw, kg*m^2)
	 * match TargetInertiaKgM2, whatever collision shape the pawn uses. Off by default: the estimate comes from the
	 * game's simplified body, and the scale is clamped to 0.25..4.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body") bool bMatchTargetInertia = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body") FVector TargetInertiaKgM2 = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body") float LinearDamping = 0.01f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body") float AngularDamping = 0.15f;

	/** Wheel order: 0 = front left, 1 = front right, 2 = rear left, 3 = rear right. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheels") FDVKWheelSetup FrontLeft;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheels") FDVKWheelSetup FrontRight;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheels") FDVKWheelSetup RearLeft;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheels") FDVKWheelSetup RearRight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tires") FDVKTireSettings FrontTire;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tires") FDVKTireSettings RearTire;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tires") FDVKTireThermalSettings TireThermal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspension") FDVKAxleSuspensionSettings FrontSuspension;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspension") FDVKAxleSuspensionSettings RearSuspension;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Powertrain") FDVKEngineSettings Engine;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Powertrain") FDVKGearboxSettings Gearbox;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Powertrain") FDVKDrivelineSettings Driveline;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chassis") FDVKBrakeSettings Brakes;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chassis") FDVKSteeringSettings Steering;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chassis") FDVKAeroSettings Aerodynamics;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chassis") FDVKAidsSettings Aids;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scoring") FDVKDriftScoreSettings DriftScore;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nitro") FDVKNitroRechargeSettings NitroRecharge;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chassis") FDVKBalanceSettings Balance;

	/** Fill this asset from a preset row (see FDVKCarPresetRow). Zero/empty values keep the current setting. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Preset")
	void ApplyPresetRow(const FDVKCarPresetRow& Row);

	/** Applies the Original tyre model (game friction curves and parameters) from a preset row. Call after ApplyPresetRow. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Preset")
	void ApplyOriginalPreset(const FDVKCarPresetRow& Row);

	/** Apply tuning part effects (percentage / absolute / override) to this asset. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Preset")
	void ApplyTuningModifiers(const TArray<FDVKTuningModifier>& Modifiers);

	/** Nitro recharge rules of stage 1, 2 or 3 (the original game has three nitro stages). */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Preset")
	void ApplyNitroStage(int32 Stage);

	const FDVKWheelSetup& GetWheel(int32 Index) const;
	const FDVKTireSettings& GetTireForWheel(int32 Index) const { return Index < 2 ? FrontTire : RearTire; }
	const FDVKAxleSuspensionSettings& GetSuspensionForWheel(int32 Index) const { return Index < 2 ? FrontSuspension : RearSuspension; }
};
