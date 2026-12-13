#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataAsset.h"
#include "DVKPresentationTypes.h"
#include "DVKForceFeedback.generated.h"

/** Controller vibration settings of the reference (DVKPadForceFeedbackSettings). Defaults are the reference's values. */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKPadFeedbackSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CollisionsGlobalScale = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SurfaceEffectsGlobalScale = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CarEffectsGlobalScale = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RubberBurnFeedbackScale = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ABSImpulseDelay = 0.12f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ABSMaxSensitivity = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ABSMinSpeed = 30.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RumbleStripsMaxSpeedVibrationFactor = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GrassMaxSpeedVibrationFactor = 15.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WaterMinSpeedRequired = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WaterMaxSpeedClamp = 125.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MinimumDriftAngleToUseForceFeedback = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LargeVibrationThresholdAngle = 55.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriftVibrationEffectTime = 0.5f;
};

/** Steering wheel force-feedback settings of the reference (DVKForceFeedbackDataAsset). Defaults are the reference's values. */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKWheelFeedbackSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ForceAdditionalScale = 1.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LowPassFilterForceCutoffHz = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LowPassFilterDampingCutoffHz = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LowPassFilterSteeringCutoffHz = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DampingBiasFactor = 3.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DampingAdditionalScale = 0.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NotchCenterHz = 8.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NotchQ = 4.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NotchGainDB = -60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AdditionalSelfAligningScale = 1.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AdditionalLateralTorqueScale = 1.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteeringAssistGain = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriftAssistGain = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlipAssistGain = 0.f;
};

UCLASS(BlueprintType)
class DVKPRESENTATION_API UDVKForceFeedbackSettings : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pad") FDVKPadFeedbackSettings Pad;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wheel") FDVKWheelFeedbackSettings Wheel;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDVKOnWheelForce, float, Force);

/**
 * Controller rumble and steering-wheel force from the vehicle state, following the settings of the original game.
 *  - Pad: two motors (large = low frequency, small = high frequency) from drift angle, tyre slip, ABS pulses, surface, engine limiter and impacts.
 *  - Wheel: self-aligning feedback + damping, run through the reference's low-pass filters and notch filter. The result is GetWheelForce() (-1..1)
 *    and OnWheelForce. Unreal itself has no steering-wheel force-feedback output: send the value to your wheel's SDK (Logitech, SDL, DirectInput)
 *    from the OnWheelForce event.
 * Add it to a Pawn. Feed it with SetState each frame.
 */
UCLASS(ClassGroup = (Vehicle), meta = (BlueprintSpawnableComponent))
class DVKPRESENTATION_API UDVKForceFeedbackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDVKForceFeedbackComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback") TObjectPtr<UDVKForceFeedbackSettings> Settings;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback") bool bPadRumble = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback") bool bWheelForce = true;
	/** 0..1 overall strength of the pad rumble. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (ClampMin = "0", ClampMax = "1")) float PadStrength = 1.f;

	UPROPERTY(BlueprintAssignable, Category = "Feedback") FDVKOnWheelForce OnWheelForce;

	UFUNCTION(BlueprintCallable, Category = "Feedback") void SetState(const FDVKPresentationState& InState) { State = InState; }
	UFUNCTION(BlueprintPure, Category = "Feedback") float GetWheelForce() const { return WheelForce; }
	/** Last computed motor values, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Feedback") float GetLargeMotor() const { return LargeMotor; }
	UFUNCTION(BlueprintPure, Category = "Feedback") float GetSmallMotor() const { return SmallMotor; }

	/** One update step (called by the tick; callable by hand for tests). */
	UFUNCTION(BlueprintCallable, Category = "Feedback") void Step(float DeltaTime);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void BeginPlay() override;

private:
	FDVKPresentationState State;
	float LargeMotor = 0.f, SmallMotor = 0.f, WheelForce = 0.f;
	// filter memory
	float ForceLP = 0.f, DampingLP = 0.f, SteerLP = 0.f, PrevSteerLP = 0.f;
	float NotchX1 = 0.f, NotchX2 = 0.f, NotchY1 = 0.f, NotchY2 = 0.f;
	float AbsTimer = 0.f, DriftTimer = 0.f, PrevImpact = 0.f;
	bool bAbsPulse = false;

	static float LowPassAlpha(float CutoffHz, float Dt);
	float Notch(float X, float Dt);
	void ComputePad(float Dt);
	void ComputeWheel(float Dt);
	void ApplyPad();
};
