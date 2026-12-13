#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "DVKPresentationTypes.generated.h"

UENUM(BlueprintType)
enum class EDVKSurfaceKind : uint8
{
	Asphalt,
	Wet,
	Grass,
	Dirt,
	Gravel,
	RumbleStrip
};

/** The eleven camera modes of the original game (the 'Dashboard' view is merged with 'Eyes' by its offset). */
UENUM(BlueprintType)
enum class EDVKCameraMode : uint8
{
	Eyes,
	Dashboard,
	Hood,
	Bumper,
	Roof,
	SideSkirt,
	Back,
	BackStatic,
	FarBack,
	GoPro
};

/**
 * Everything the camera, the force feedback and the audio need from the vehicle, in one struct.
 * Fill it each frame from the vehicle simulation (for DriftVehicleKit: FDVKTelemetry + the tyre states) with one Blueprint node or a few lines of C++.
 */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKPresentationState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpeedKph = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EngineRpm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RevLimitRpm = 7500.f;
	/** Engine load / demanded torque, 0..1 (the 'load' parameter of the reference's sound events). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Load = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Throttle = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Brake = 0.f;
	/** Turbo / supercharger boost pressure, 0..1 ('boost_load'). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoostLoad = 0.f;
	/** Steering input, -1 (left) .. 1 (right). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Steering = 0.f;
	/** Steering feedback of the simulation, -1..1 (DriftVehicleKit: FDVKTelemetry::SteeringFeedback). Negative in a right turn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteeringFeedback = 0.f;
	/** Longitudinal tyre slip (spin / lock-up) 0..1 ('longitudinal_skid_load'). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LongSkid = 0.f;
	/** Lateral tyre slip (squeal) 0..1 ('lateral_skid_load'). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LatSkid = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriftAngleDeg = 0.f;
	/** Acceleration of the car in its own axes, m/s^2: X forward, Y right. Filled automatically from the velocity when left at zero. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LongAccel = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LatAccel = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Gear = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bRevLimiter = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bABSActive = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bGrounded = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDVKSurfaceKind Surface = EDVKSurfaceKind::Asphalt;
	/** Set to a positive value for one frame when the car hits something (0..100, the 'impact_energy' of the reference's events). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ImpactEnergy = 0.f;
};

/** Camera supports of one car (centimetres, X forward, Y right, Z up, relative to the car). One row per car; see cameras_par_voiture.csv. */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKCameraMounts : public FTableRowBase
{
	GENERATED_BODY()

	/** Driver's eyes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EyeX = -18.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EyeY = 30.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EyeZ = 105.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EyePitch = -4.f;
	/** Moves the eyes toward the dashboard (Dashboard mode). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DashboardOffset = 15.f;
	/** Pivot of the chase boom on the car. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ChaseX = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ChaseZ = 130.f;
	/** Boom lengths: chase (and BackStatic), far chase, GoPro. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ArmBackStatic = 425.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ArmFar = 550.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ArmGoPro = 240.f;
	/** Height offset of the camera at the end of the GoPro / far boom. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GoProHeight = -4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FarHeight = 19.f;
	/** Bonnet camera, roof / bumper / side-skirt offsets. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HoodX = 140.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HoodZ = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RoofOffsetX = -150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RoofOffsetZ = 55.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BumperOffset = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SideSkirtOffset = 0.f;
};
