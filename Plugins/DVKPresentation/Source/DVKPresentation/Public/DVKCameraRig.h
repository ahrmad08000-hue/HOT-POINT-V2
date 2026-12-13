#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"
#include "DVKPresentationTypes.h"
#include "DVKCameraRig.generated.h"

/** One 'movement' block of the reference's camera settings (classic, dynamic open-world, GoPro). Defaults are the reference's values. */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKCameraMovement
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AngularAimSpeed = -0.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AngularAimMin = -90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AngularAimMax = 90.f;
	/** Speed (1/s) at which the camera yaw follows the direction of the velocity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SmoothLastVelAngleSpeed = 2.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SmoothLastVelAngleMinChangeValue = 0.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AccelerationPitchMinValue = -2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AccelerationPitchMaxValue = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AccelerationPitchFactor = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AccelerationRollMinValue = -1.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AccelerationRollMaxValue = 1.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AccelerationRollFactor = 0.1f;
	/** Share of the angle between heading and velocity that the camera takes (plus the speed term below). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DeltaAngleMultiplier = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DeltaAngleVehicleSpeedMultiplier = 0.001f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FinalResultAngleMultiplier = 50.f;
};

/** Global camera settings of the reference (DVKCameraSettings...), as a data asset. */
UCLASS(BlueprintType)
class DVKPRESENTATION_API UDVKCameraSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	UDVKCameraSettings();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FOV") float CockpitFov = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FOV") float ExteriorFov = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FOV") float ChaseFov = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FOV") float GoProFov = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement") FDVKCameraMovement Classic;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement") FDVKCameraMovement Dynamic;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement") FDVKCameraMovement GoPro;

	/** Camera boom lengthening by speed (km/h -> cm): 0 -> 0, 300 -> 75 in the reference. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speed") FRuntimeFloatCurve AdditionalLengthBySpeed;
	/** Engine-idle shake by speed (km/h): 1 at standstill, 0 from 5 km/h. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") FRuntimeFloatCurve IdleShakeBySpeed;
	/** Road shake by speed (km/h): 0 below 10, 1 from 50. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") FRuntimeFloatCurve RoadShakeBySpeed;

	/** Base shake amplitude (cm) and frequency (Hz) that the per-mode multipliers below scale. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") float ShakeAmplitudeCm = 0.12f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") float ShakeFrequencyHz = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") float GravelShakeFactor = 0.95f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") float GrassShakeFactor = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") float DirtShakeFactor = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") float RoofShakeFactor = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") float HoodShakeFrequencyFactor = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") float BumperShakeAmplitudeFactor = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") float BumperShakeFrequencyFactor = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") float SideSkirtShakeAmplitudeFactor = 0.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake") float SideSkirtShakeFrequencyFactor = 5.f;

	/** Camera yaw added by steering (degrees at full lock) and by braking (degrees at full brake). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input") float SteeringCameraAngleDeg = 3.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input") float BrakingYawDeg = -5.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input") float InputInterpSpeed = 10.f;
};

/**
 * Camera for a vehicle with the eleven modes of the original game: driver's eyes, dashboard, bonnet, bumper, roof, side skirt,
 * chase, fixed chase, far chase and GoPro. The chase camera follows the direction of the velocity (so it looks into the slide in a drift),
 * leans with the car's acceleration, is pushed back by speed and shakes with speed and surface.
 * Put it on the vehicle actor, give it Settings and Mounts, and feed it a state (SetState) or let it read the actor's velocity.
 */
UCLASS(ClassGroup = (Vehicle), meta = (BlueprintSpawnableComponent))
class DVKPRESENTATION_API UDVKCameraRig : public UCameraComponent
{
	GENERATED_BODY()

public:
	UDVKCameraRig();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") TObjectPtr<UDVKCameraSettings> Settings;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") FDVKCameraMounts Mounts;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") EDVKCameraMode Mode = EDVKCameraMode::Back;
	/** Use the 'dynamic movement' block of the settings (open-world camera) instead of the classic one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") bool bDynamicMovement = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") bool bShakeEnabled = true;
	/** Vehicle axes: the car's forward axis in its actor space (X for Unreal vehicles). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") FVector VehicleForward = FVector::ForwardVector;

	UFUNCTION(BlueprintCallable, Category = "Camera") void SetState(const FDVKPresentationState& InState) { State = InState; }
	UFUNCTION(BlueprintCallable, Category = "Camera") void SetMode(EDVKCameraMode NewMode);
	UFUNCTION(BlueprintCallable, Category = "Camera") void NextMode();
	/** Reads one row of a data table made from cameras_par_voiture.csv (row type FDVKCameraMounts). Returns false when the row is missing. */
	UFUNCTION(BlueprintCallable, Category = "Camera") bool LoadMountsFromTable(UDataTable* Table, FName RowName);
	UFUNCTION(BlueprintPure, Category = "Camera") bool IsCockpitMode() const;
	UFUNCTION(BlueprintPure, Category = "Camera") bool IsChaseMode() const;

	/** The camera pose the rig computed (also applied to the component). */
	UFUNCTION(BlueprintPure, Category = "Camera") FTransform GetRigTransform() const { return RigTransform; }

	/** One update step (called by the tick; callable by hand for tests). */
	UFUNCTION(BlueprintCallable, Category = "Camera") void Step(float DeltaTime);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void BeginPlay() override;

private:
	FDVKPresentationState State;
	FVector PrevVelocity = FVector::ZeroVector;
	bool bHavePrevVelocity = false;
	FVector SmoothedLocalAccel = FVector::ZeroVector;     // m/s^2, car axes
	float SmoothedVelocityYaw = 0.f;                      // degrees, world
	bool bYawInit = false;
	float SmoothedSteer = 0.f;
	float SmoothedBrake = 0.f;
	float ShakeTime = 0.f;
	float PitchLean = 0.f;
	float RollLean = 0.f;
	FTransform RigTransform;

	float ShakeAmount(float SpeedKph, bool bCockpit) const;
	FVector ShakeOffset(float Amount) const;
};
