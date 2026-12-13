#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "DVKTypes.generated.h"

// ---------------------------------------------------------------------------------------------
// Enums
// ---------------------------------------------------------------------------------------------

UENUM(BlueprintType)
enum class EDVKTireModel : uint8
{
	Flat       UMETA(DisplayName = "Flat (constant grip)"),
	Linear     UMETA(DisplayName = "Linear"),
	Smooth     UMETA(DisplayName = "Smooth"),
	Parametric UMETA(DisplayName = "Parametric (peak + fall-off)"),
	Pacejka    UMETA(DisplayName = "Pacejka magic formula"),
	Drift      UMETA(DisplayName = "Drift (Pacejka + slide retention)"),
	Curve      UMETA(DisplayName = "Curve (friction coefficient vs slip)"),
	Original   UMETA(DisplayName = "Original (game model: curves + exponential mixing + friction ellipse)")
};

UENUM(BlueprintType)
enum class EDVKDriveLayout : uint8
{
	FrontWheelDrive,
	RearWheelDrive,
	AllWheelDrive
};

UENUM(BlueprintType)
enum class EDVKDifferentialType : uint8
{
	Open,
	LimitedSlip,
	Locked
};

UENUM(BlueprintType)
enum class EDVKTractionMode : uint8
{
	Off,
	Street,
	Sport,
	CustomSlip
};

UENUM(BlueprintType)
enum class EDVKSuspensionType : uint8
{
	Basic,
	MacPherson
};

UENUM(BlueprintType)
enum class EDVKTireTemperatureState : uint8
{
	Underheated,
	Low,
	Perfect,
	High,
	Overheated
};

UENUM(BlueprintType)
enum class EDVKShiftQuality : uint8
{
	None,
	Bad,
	Good,
	Perfect
};


/** Mirrors the setup categories of the original game; tuning modifiers target one of these. */
UENUM(BlueprintType)
enum class EDVKSetupCategory : uint8
{
	None, SuspRideHeightF, SuspRideHeightR, SuspSpringsF, SuspSpringsR, SuspSpringsReboundF, SuspSpringsReboundR,
	SuspDamperF, SuspDamperR, SuspCamberF, SuspCamberR, SuspCasterF, SuspCasterR, SuspToeF, SuspToeR,
	SuspStabilizerF, SuspStabilizerR, SteeringAngle, GearboxFinalRatio, GearboxRatio, GearboxShiftingTime,
	DiffPowerStiff, DiffCoastStiff, DiffSecondPowerStiff, DiffSecondCoastStiff, DiffCenterBalance, BrakeBias,
	BrakePreasure, HandbrakePreasure, EngineTorque, EngineTuneUp, EngineMaxTorqueRPM, EngineBoostPreasure,
	EngineRevLimiter, TireGrip, BodyDownforceF, BodyDownforceR, BodyBallastF, BodyBallastR, NitrousCapacity,
	NitrousMaximalPowerUp, NitrousMinimalPowerUp, NitrousMaximalRateOfConsumption, NitrousMinimalRateOfConsumption,
	NitrousTireGrip, FourWDToTwoWD, TwoWDFrontToBack
};

UENUM(BlueprintType)
enum class EDVKModifierType : uint8
{
	None,
	Unlocks,
	Percentage,
	Absolute,
	Override
};

UENUM(BlueprintType)
enum class EDVKDriftBonus : uint8
{
	HighSpeed, LongDrift, VeryLongDrift, ExtremeLongDrift, GoodAngle, GreatAngle, ExtremeAngle, OnAir
};

UENUM(BlueprintType)
enum class EDVKSteeringDevice : uint8
{
	Keyboard UMETA(DisplayName = "Keyboard"),
	Gamepad  UMETA(DisplayName = "Gamepad"),
	Wheel    UMETA(DisplayName = "Wheel"),
	WheelAdvanced UMETA(DisplayName = "Wheel (advanced)"),
	Custom   UMETA(DisplayName = "Custom")
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKPlayerOptions
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bABS = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bTCS = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bESC = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSteeringAid = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 AutoShift = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bGamemix = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bArcade = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDVKSteeringDevice SteeringDevice = EDVKSteeringDevice::Gamepad;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAutoReverse = false;

	bool IsWheelInput() const { return SteeringDevice >= EDVKSteeringDevice::Wheel; }
};

// ---------------------------------------------------------------------------------------------
// Settings structs (all SI units unless noted; distances in Unreal units = cm where they are
// positions/lengths used by the engine, in metres where noted)
// ---------------------------------------------------------------------------------------------

/** Magic-formula coefficients: F = D * sin(C * atan(B*x - E*(B*x - atan(B*x)))) */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKPacejkaParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float B_Stiffness = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float C_Shape = 1.9f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float D_Peak = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float E_Curvature = 0.97f;
};

/** Slip reduction applied by the Original model near the grip limit. */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKSlipReduction
{
	GENERATED_BODY()

	/** Scales how strongly the combined-slip shaping is applied. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Steering = 0.75f;
	/** Blends the slip direction components toward 1 (1 = no shaping). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteeringEQ = 0.9f;
	/** Force factor at 90 degrees of camber effect / at zero camber (see camber stiffness). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CamberMin = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CamberMax = 0.85f;
};

/** Reference points scanned from the friction curves (not serialised). */
struct FDVKOriginalCurveCache
{
	bool bValid = false;
	FVector2D LonAdhesion = FVector2D::ZeroVector, LonPeak = FVector2D::ZeroVector, LonEnd = FVector2D::ZeroVector;
	FVector2D LatAdhesion = FVector2D::ZeroVector, LatPeak = FVector2D::ZeroVector, LatEnd = FVector2D::ZeroVector;
	FVector2D LatArcadeAdhesion = FVector2D::ZeroVector, LatArcadePeak = FVector2D::ZeroVector, LatArcadeEnd = FVector2D::ZeroVector;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKTireSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDVKTireModel Model = EDVKTireModel::Drift;

	/** Longitudinal and lateral curve shapes (used by Pacejka and Drift models). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FDVKPacejkaParams LongitudinalCurve;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FDVKPacejkaParams LateralCurve;

	/**
	 * Curve model: friction coefficient (mu) as a function of slip.
	 * Longitudinal: X = slip ratio (0..1). Lateral: X = slip angle in degrees.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UCurveFloat> LongitudinalMuCurve = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UCurveFloat> LateralMuCurveDeg = nullptr;

	/** Friction coefficient at the optimal load. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.1")) float PeakFriction = 1.2f;
	/** Vertical load (N) at which the tyre gives PeakFriction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "100")) float OptimalLoadN = 4000.f;
	/** 0 = grip proportional to load, >0 = grip coefficient falls as load rises. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "0.8")) float LoadSensitivity = 0.15f;

	/** Slip angle (deg) and slip ratio at which the peak force is reached, for the non-Pacejka models. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PeakSlipAngleDeg = 8.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PeakSlipRatio = 0.12f;

	/** Force fraction kept beyond the peak (Parametric/Drift). 1 = never loses grip, 0 = falls to zero. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "1")) float PostPeakGrip = 0.82f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PostPeakFalloffRate = 2.0f;

	/** Extra lateral force per radian of camber, as a fraction of load. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CamberThrust = 0.6f;

	/** 0 = simulation, 1 = arcade. Arcade scales slips down so the car feels more forgiving. */
	/** Global grip multiplier (tyre upgrades raise this). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GripMultiplier = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "1")) float ArcadeBlend = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "0.9")) float SlipReductionArcade = 0.35f;
	/** Lateral and longitudinal share of the combined-slip friction ellipse (1 = full coupling). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "1")) float LateralLongMix = 1.0f;

	// ---- Original model (reproduces the reference's tyre force model; all values default to the reference's defaults) ----
	/** Lateral friction curve for arcade mode (X = slip angle deg, Y = mu). Falls back to LateralMuCurveDeg. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") TObjectPtr<UCurveFloat> LateralMuCurveArcadeDeg = nullptr;
	/** X = lateral, Y = longitudinal: where on the curve the adhesion point sits, as a fraction of the peak slip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") FVector2D AdherentPeakPart = FVector2D(0.65, 0.65);
	/** X = lateral, Y = longitudinal: normalising slip, 0 = peak slip, 1 = end of the curve. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") FVector2D SlipAreaFactor = FVector2D(0.5, 0.5);
	/** Enables the combined-slip path (exponential mixing + friction ellipse). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") bool bLateralLongMixClamp = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") float LateralExpMix = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") float LateralExpMixAmount = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") float LongitudinalExpMix = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") float LongitudinalExpMixAmount = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") float ContactCamberStiffness = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") FDVKSlipReduction SlipReductionArcadeSet = FDVKSlipReduction{ 0.75f, 0.9f, 1.0f, 0.85f };
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") FDVKSlipReduction SlipReductionSimcadeSet = FDVKSlipReduction{ 0.875f, 0.8f, 0.9f, 0.9f };
	/** Multiplies both slips before the force is computed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") float SlipScale = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") bool bPlayerMode = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") bool bArcadeMode = false;
	/** "Small slip load fix": lateral stiffness multiplier applied only at very small slips (1 = off). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Original") float SmallSlipStiffnessRatio = 1.0f;

	mutable FDVKOriginalCurveCache OriginalCache;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKTireThermalSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AmbientC = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxTemperatureC = 160.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float UnderheatedBelowC = 45.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LowBelowC = 70.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PerfectBelowC = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HighBelowC = 120.f;

	/** Grip multiplier for each temperature state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float UnderheatedBonus = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LowBonus = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PerfectBonus = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HighBonus = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OverheatedBonus = 1.0f;

	/** Heat produced per Watt of sliding friction power, in degrees C per Joule. 0 = no thermal effect. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HeatPerJoule = 0.f;
	/** Cooling coefficient (1/s) at standstill; grows with speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CoolRate = 0.03f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CoolRatePerMps = 0.002f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKEngineSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float IdleRpm = 900.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BaseRpm = 3200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PlateauEndRpm = 6200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LimitRpm = 7600.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PeakTorqueNm = 380.f;
	/** Torque at LimitRpm as a fraction of PeakTorqueNm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LimitTorqueFraction = 0.65f;
	/** Optional normalised torque curve (X = rpm, Y = 0..1). Overrides the parametric curve if set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UCurveFloat> TorqueCurve = nullptr;
	/** If true the TorqueCurve gives torque in Nm directly (X = rpm); PeakTorqueNm is then only used for normalisation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bTorqueCurveIsAbsoluteNm = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float InertiaKgM2 = 0.18f;
	/** Global torque multiplier (tuning parts raise this). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TorqueMultiplier = 1.f;
	/**
	 * Internal friction of the engine, which is also its engine braking. The reference computes it as
	 * F(w) = EngineBrakingNm + EngineRotationalFriction * w + EngineViscousFriction^2 * w^2 (w in rad/s); the reference's defaults are 20 / 0.1 / 0.01.
	 * The torque curve is the net torque at full throttle; at a throttle a the engine delivers a * M * (curve + F) - F.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EngineBrakingNm = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EngineRotationalFriction = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EngineViscousFriction = 0.01f;

	/**
	 * Turbo, as in the reference: a pressure p follows the throttle (first order, TurboFilterRate per second, 2 = 0.5 s) whatever the
	 * engine speed, and the torque is multiplied by M = 1 + TurboTorqueGain * p. TurboTorqueGain is the reference's maxTurboBoost
	 * (TurboBaseBoost) plus the boost pressure of the installation (the tuning part "EngineBoostPreasure").
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bTurbo = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TurboBaseBoost = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TurboTorqueGain = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TurboFilterRate = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NitroTorqueGain = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NitroCapacitySec = 6.f;
	/** If > 0 the nitro adds this much power (metric horsepower) instead of a torque fraction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NitroPowerUpPS = 0.f;
	/** Tyre grip multiplier while the nitro burns. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NitroTireGripMultiplier = 1.f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKGearboxSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> GearRatios = { 3.6f, 2.2f, 1.55f, 1.15f, 0.92f, 0.76f };
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ReverseRatio = 3.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FinalDrive = 3.9f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Efficiency = 1.0f;
	/** Largest engine torque the clutch can pass on, Nm. 0 = no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClutchMaxTorqueNm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ShiftTimeSec = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AutoUpshiftRpm = 7000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AutoDownshiftRpm = 3000.f;

	/** Manual shift timing game: the RPM window around PerfectShiftRpm that counts as a perfect shift. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PerfectShiftRpm = 7000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PerfectWindowRpm = 350.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GoodWindowRpm = 900.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PerfectShiftTorqueBonus = 0.12f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GoodShiftTorqueBonus = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BadShiftTorquePenalty = 0.10f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ShiftBonusDurationSec = 1.5f;

	/** Speed (km/h) above which the clutch is fully engaged. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClutchFullLockKph = 18.f;
	/** Automatic clutch, launch from a standstill: the engine is held between idle and ClutchEngageStartRpm + ClutchEngageWidthRpm (full throttle) while the clutch slips. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClutchEngageStartRpm = 2300.f;
	/** Automatic gearbox, pause after the last change before the next one (game: autoShiftUpInterval 1.0 / autoShiftDownInterval 0.3, plus the shift time). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AutoUpshiftIntervalSec = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AutoDownshiftIntervalSec = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClutchEngageWidthRpm = 1600.f;
	/** After a gear change the clutch closes over this time, to avoid a jerk. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClutchReengageSec = 0.1f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKDifferentialSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDVKDifferentialType Type = EDVKDifferentialType::LimitedSlip;
	/** Constant locking torque (Nm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PreloadNm = 80.f;
	/** Additional locking proportional to input torque (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LockRatio = 0.35f;
	/** Same, when the drivetrain brakes the car (engine braking). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CoastLockRatio = 0.35f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKDrivelineSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDVKDriveLayout Layout = EDVKDriveLayout::RearWheelDrive;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FDVKDifferentialSettings FrontDifferential;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FDVKDifferentialSettings RearDifferential;
	/** Fraction of drive torque sent to the front axle when AllWheelDrive. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "1")) float CenterFrontSplit = 0.35f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKBrakeSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxBrakeTorqueNm = 3200.f; // per axle pair, total
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "1")) float FrontBias = 0.62f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HandbrakeTorqueNm = 3200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HandbrakeMinSpeedKph = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bABS = true;
	/**
	 * ABS as in the reference ("Simple" mode, every car): a wheel whose braking slip passes (slip of the friction peak + ABSMinSlipRatio)
	 * gets only ABSPressureRatio of its brake pressure (times the grip of the surface). ABSMinSlipRatio is the reference's minSlipOffset
	 * (0 to 0.1; the reference's maxSlipOffset has no effect in this mode and is not kept).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ABSMinSlipRatio = 0.02f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ABSPressureRatio = 0.25f;
};

/**
 * Steering feedback (force-feedback wheel, pad). The scale and filter values marked "reference" are those of the reference's
 * FfbBalanceDataAsset; how they are combined is our own: the reference's FFB code was not read.
 */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKFeedbackSettings
{
	GENERATED_BODY()

	/** game: AdditionalSeflAligningScale */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SelfAligningScale = 1.2f;
	/** game: ForceAdditionalScale */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ForceScale = 1.2f;
	/** game: LowPassFilterForceCutoffHz */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ForceCutoffHz = 100.f;
	/** Self-aligning torque at the steering axes (both front wheels together) that gives a feedback of 1 before the scales, Nm, for a 1250 kg car; scaled with the mass of the car. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FullScaleNm = 320.f;
	/** Pneumatic trail of the tyre at small slip angles (m), fading to 0 at PneumaticSaturationDeg. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PneumaticTrailM = 0.03f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PneumaticSaturationDeg = 10.f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKSteeringSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxAngleDeg = 42.f;
	/** Steering lock is reduced to this fraction at FalloffSpeedKph and above. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MinAngleFraction = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FalloffSpeedKph = 160.f;
	/** Time constants (s) for steering in and steering back to centre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteerInTime = 0.10f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteerOutTime = 0.06f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DeadZone = 0.02f;
	/** 0 = parallel wheels, 1 = full Ackermann. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Ackermann = 0.5f;
	/** Caster angle (game: CasterAngleDeg): its mechanical trail adds to the pneumatic one in the self-aligning torque. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CasterAngleDeg = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FDVKFeedbackSettings Feedback;

	/**
	 * Steering aid for gamepad and keyboard input (game: VPSteeringAidsSettings, read in the reference's code, see
	 * Core/VPF_AIDES_DIRECTION.md). It keeps the front wheels within AidLimitRatio times the tyre's optimal slip angle
	 * on each side of the direction the front axle is really travelling in, with a minimum of one optimal angle either side
	 * of the car's axis, and the limit opens to the full lock below 6 m/s. It is not applied to a steering wheel input
	 * (UDVKVehicleComponent::bSteeringWheelInput). The reference never looks at the `enabled` flag of its own data on this path;
	 * bAid is the switch here. The branch of the reference for 5 small cars (type AngleBased) and its feedbackForceRatio term are
	 * not reproduced: every car uses the SlipBased branch.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAid = true;
	/** game: limitRatio (default 0.6; the cars use 0.7 to 1.5). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AidLimitRatio = 0.6f;
	/** game: limitProportionality (default 0.75; the cars use 0.65 or 0.75). 0 clamps the command, 1 only scales it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AidLimitProportionality = 0.75f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKAxleSuspensionSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDVKSuspensionType Type = EDVKSuspensionType::MacPherson;
	/** N/m */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpringRate = 52000.f;
	/** N*s/m */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DamperRate = 4200.f;
	/** N per metre of left/right compression difference. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AntiRollBarRate = 14000.f;
	/** Free length of travel below the rest position, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TravelCm = 14.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CamberDeg = -1.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ToeDeg = 0.f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKAeroSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DragCd = 0.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DragAreaM2 = 2.5f;
	/** Downforce as a ratio of drag force, applied along -Z local. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontDownforceRatio = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearDownforceRatio = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AirDensity = 1.25f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKAidsSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDVKTractionMode TractionMode = EDVKTractionMode::Sport;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StreetSlipRatio = 0.10f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SportSlipRatio = 0.22f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CustomSlipRatio = 0.30f;
	/** Below this speed the traction control is off. 0: it works from a standstill (the slip ratio is stable at low speed, see LowSpeedSlipVelocity). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TractionControlMinSpeedKph = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TractionControlGain = 3.0f;

	/** Stability control: yaw-rate error bands (rad/s) before intervening. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bStabilityControl = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OversteerMinRate = 0.20f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OversteerMaxRate = 0.80f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float UndersteerMinRate = 0.20f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float UndersteerMaxRate = 0.80f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StabilityMaxCorrectionTorqueNm = 2500.f;

	/**
	 * Stability control of the original game (POINT CHAUD, 30/10 ; PACK_CONDUITE DrivingData/analyses/physique_specs.md P22b,
	 * docs/VPP_SOLVEUR.md 6.2). Mean slip angle of each axle (degrees, from the previous step): past the oversteer band of the rear axle
	 * it brakes the front outer wheel, past the understeer band of the front axle the rear inner wheel, up to the full brake; the strongest
	 * of the four cuts the throttle and opens the clutch by as much. Above GameEscMinSpeedMps only. Off by default: the plugin as it comes.
	 * Bands: the data of the 37 cars of the game that have them (degrees, the word "Rate" of the game is misleading).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bGameEsc = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GameEscOversteerMinDeg = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GameEscOversteerMaxDeg = 8.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GameEscUndersteerMinDeg = 8.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GameEscUndersteerMaxDeg = 12.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GameEscMinSpeedMps = 6.f;

	/** Steering/drift assists (0 = off). These yaw-torque aids do NOT exist in the reference game.
	 *  The reference achieves drift through the tyre model, handbrake+clutch, counter-steer aid
	 *  (on the steering column, not a body torque), and the Locked differential. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteeringAssistGain = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriftAssistGain = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlipAssistGain = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxSlipAngleDeg = 55.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AntiSpinGain = 0.f;
	/** Upper bound of the corrective yaw torque used by the drift/anti-spin assists, Nm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AssistMaxTorqueNm = 2500.f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKWheelSetup
{
	GENERATED_BODY()

	/** Mount point relative to the body's origin, cm. Z is the suspension top mount. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Location = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RadiusCm = 33.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WidthCm = 24.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MassKg = 18.f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKDriftScoreSettings
{
	GENERATED_BODY()

	/** A drift ends this long (s) after the conditions stop being met; the chain is then banked. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TimeToEndDrift = 1.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MinSpeedKph = 15.f;
	/** Minimum rear-axle angle to count as drifting (radians). The reference uses 0.2 rad = 11.46 deg. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MinAngleRad = 0.2f;
	/** How long (seconds) the drift conditions must hold before a drift officially starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TimeToStartDrift = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StartingScore = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxMultiplier = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MinBankScore = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MultiplierGrowthStep = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MultiplierGrowModifier = 0.01f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HighSpeedThresholdKph = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HighSpeedRearmKph = 70.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HighSpeedScore = 550.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LongDriftSec = 9.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LongDriftScore = 250.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float VeryLongDriftSec = 14.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float VeryLongDriftScore = 500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ExtremeLongDriftSec = 25.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ExtremeLongDriftScore = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D GoodAngleRange = FVector2D(32.f, 45.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GoodAngleScore = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D GreatAngleRange = FVector2D(46.f, 56.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GreatAngleScore = 250.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D ExtremeAngleRange = FVector2D(57.f, 90.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ExtremeAngleScore = 550.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AngleBonusHoldSec = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OnAirScore = 250.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OnAirThresholdSec = 1.0f;
};

/** Nitro recharge rules: all values are percent of the tank. The original game ships three stages. */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKNitroRechargeSettings
{
	GENERATED_BODY()

	/** Percent per second, always. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OverTimeRecharge = 1.75f;
	/** Percent per second while drifting, by drift angle in degrees (X = angle, Y = rate). Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UCurveFloat> DriftingRechargeCurve = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HighSpeedDrift = 2.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LongDrift = 1.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float VeryLongDrift = 2.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ExtremeLongDrift = 2.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GoodAngle = 1.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GreatAngle = 2.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ExtremeAngle = 2.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OnAir = 1.4f;

	float ForBonus(EDVKDriftBonus Bonus) const
	{
		switch (Bonus)
		{
		case EDVKDriftBonus::HighSpeed: return HighSpeedDrift;
		case EDVKDriftBonus::LongDrift: return LongDrift;
		case EDVKDriftBonus::VeryLongDrift: return VeryLongDrift;
		case EDVKDriftBonus::ExtremeLongDrift: return ExtremeLongDrift;
		case EDVKDriftBonus::GoodAngle: return GoodAngle;
		case EDVKDriftBonus::GreatAngle: return GreatAngle;
		case EDVKDriftBonus::OnAir: return OnAir;
		default: return ExtremeAngle;
		}
	}
};

/** Global handling balance (from the original game's physics balance asset). */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKBalanceSettings
{
	GENERATED_BODY()

	/** When no wheel touches the ground, push the car down so jumps do not feel floaty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bNotGroundedDownforce = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NotGroundedForceFrontN = 1860.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NotGroundedForceRearN = 552.f;
	/** Multiplier on the anti-roll bar force. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AntiRollMultiplier = 0.665f;
	/** Optional ramp of the airborne downforce over time in the air (X = seconds, Y = 0..1). Empty = linear over 1 s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UCurveFloat> AirDownforceRampCurve = nullptr;
	/** Arcade mode: enables the GripVsDriftAngle and GripVsBraking balance curves. The reference defaults to Simcade (off). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bArcadeMode = false;
	/** Additive grip change versus rear-axle drift angle (radians, 0.2..1.0 range, below 70 km/h). Arcade only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UCurveFloat> GripVsDriftAngleCurve = nullptr;
};

/** One tuning effect: a part usually carries several of these. */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKTuningModifier
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDVKSetupCategory Category = EDVKSetupCategory::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDVKModifierType Type = EDVKModifierType::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Value = 0.f;
};

// ---------------------------------------------------------------------------------------------
// Runtime data
// ---------------------------------------------------------------------------------------------

/** Tyre grip multiplier of a ground material, dry and fully wet (the original game's physical-material friction). */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKSurfaceGrip
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Dry = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Wet = 1.f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKWheelState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) bool bGrounded = false;
	UPROPERTY(BlueprintReadOnly) float Compression = 0.f;      // m
	UPROPERTY(BlueprintReadOnly) float LoadN = 0.f;
	UPROPERTY(BlueprintReadOnly) float AngularVelocity = 0.f;  // rad/s
	UPROPERTY(BlueprintReadOnly) float SteerAngleRad = 0.f;
	UPROPERTY(BlueprintReadOnly) float SlipRatio = 0.f;
	UPROPERTY(BlueprintReadOnly) float SlipAngleRad = 0.f;
	UPROPERTY(BlueprintReadOnly) float Fx = 0.f;               // N
	UPROPERTY(BlueprintReadOnly) float Fy = 0.f;               // N
	UPROPERTY(BlueprintReadOnly) float TemperatureC = 20.f;
	UPROPERTY(BlueprintReadOnly) EDVKTireTemperatureState TemperatureState = EDVKTireTemperatureState::Underheated;
	UPROPERTY(BlueprintReadOnly) FVector ContactPoint = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly) FVector ContactNormal = FVector::UpVector;
	/** Grip multiplier of the ground material under this wheel (1 = tarmac). */
	UPROPERTY(BlueprintReadOnly) float SurfaceGrip = 1.f;
	/** Brake torque this wheel is applied now, Nm (after the ABS). */
	UPROPERTY(BlueprintReadOnly) float BrakeTorqueNm = 0.f;
	/** Share of the brake released by the ABS (0 = none, 1 = fully released). */
	UPROPERTY(BlueprintReadOnly) float AbsRelease = 0.f;
};

USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKTelemetry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) float SpeedKph = 0.f;
	UPROPERTY(BlueprintReadOnly) float EngineRpm = 0.f;
	UPROPERTY(BlueprintReadOnly) float EngineTorqueNm = 0.f;
	UPROPERTY(BlueprintReadOnly) float PowerKw = 0.f;
	/** Torque the clutch passes to the gearbox (Nm) and how closed it is (0..1). */
	UPROPERTY(BlueprintReadOnly) float ClutchTorqueNm = 0.f;
	UPROPERTY(BlueprintReadOnly) float ClutchEngagement = 0.f;
	/** Self-aligning torque of the front tyres about the steering axes, Nm. Negative in a right turn: the road pulls the wheels back toward the centre. */
	UPROPERTY(BlueprintReadOnly) float SelfAligningTorqueNm = 0.f;
	/** Steering command (-1..1) after the steering aid, before the lock and the smoothing. */
	UPROPERTY(BlueprintReadOnly) float SteeringCommand = 0.f;
	/** Steering feedback for a force-feedback wheel or a pad, -1..1, same sign convention as SelfAligningTorqueNm. */
	UPROPERTY(BlueprintReadOnly) float SteeringFeedback = 0.f;
	UPROPERTY(BlueprintReadOnly) float TurboBoost = 0.f;       // 0..1
	UPROPERTY(BlueprintReadOnly) float NitroRemaining = 0.f;   // 0..1
	UPROPERTY(BlueprintReadOnly) int32 Gear = 0;               // -1 R, 0 N, 1..n
	UPROPERTY(BlueprintReadOnly) float DriftAngleDeg = 0.f;
	UPROPERTY(BlueprintReadOnly) float RearAxleDriftAngleDeg = 0.f;
	UPROPERTY(BlueprintReadOnly) float RearWheelLateralSpeedSum = 0.f;
	UPROPERTY(BlueprintReadOnly) float YawRate = 0.f;          // rad/s
	UPROPERTY(BlueprintReadOnly) bool bTractionControlActive = false;
	UPROPERTY(BlueprintReadOnly) bool bABSActive = false;
	/** Strongest brake pressure of the game's stability control this step, 0..1 (bGameEsc). */
	UPROPERTY(BlueprintReadOnly) float GameEscActivity = 0.f;
	UPROPERTY(BlueprintReadOnly) EDVKShiftQuality LastShiftQuality = EDVKShiftQuality::None;
};
