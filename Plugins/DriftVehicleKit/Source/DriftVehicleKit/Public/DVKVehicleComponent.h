#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DVKTypes.h"
#include "DVKVehicleComponent.generated.h"

class UDVKVehicleDataAsset;
class UPrimitiveComponent;
struct FHitResult;
struct FCollisionQueryParams;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDVKOnShift, EDVKShiftQuality, Quality, int32, NewGear);

/**
 * The simulated body as the vehicle step sees it (POINT CHAUD, 30/10): the component's own tick wraps the root primitive in it;
 * an owner that steps the car at the fixed physics step (its async physics tick, server) wraps its physics handle in it instead.
 * The names and units are those of UPrimitiveComponent (cm, kg, radians).
 */
struct DRIFTVEHICLEKIT_API FDVKBodyAccess
{
	virtual ~FDVKBodyAccess() = default;
	virtual FTransform GetComponentTransform() const = 0;
	virtual FVector GetPhysicsLinearVelocity() const = 0;
	virtual FVector GetPhysicsAngularVelocityInRadians() const = 0;
	virtual FVector GetPhysicsLinearVelocityAtPoint(const FVector& Point) const = 0;
	virtual void AddForce(const FVector& Force) = 0;
	virtual void AddForceAtLocation(const FVector& Force, const FVector& Location) = 0;
	virtual void AddTorqueInRadians(const FVector& Torque) = 0;
	/** The suspension ray of one wheel: the first blocking hit from Start to End. */
	virtual bool TraceSuspension(FHitResult& OutHit, const FVector& Start, const FVector& End, ECollisionChannel Channel, const FCollisionQueryParams& Params) const = 0;
};

/**
 * Drives a simulating-physics primitive (usually the actor's root mesh) like a car:
 * ray-cast suspension, combined-slip tyres, engine/gearbox/differentials, brakes, aids, aero and tyre temperature.
 * Forces are applied every frame before the physics step.
 */
UCLASS(ClassGroup = (Vehicle), meta = (BlueprintSpawnableComponent))
class DRIFTVEHICLEKIT_API UDVKVehicleComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDVKVehicleComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle")
	TObjectPtr<UDVKVehicleDataAsset> VehicleData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle")
	bool bAutoGearbox = true;

	/** True when the steering input comes from a steering wheel: the steering aid is then not applied (as in the reference). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Input")
	bool bSteeringWheelInput = false;

	/** Player-adjustable aids and input profile (DON §1 / P13): separate from the car data, which only configures
	 * what an aid would do (ABS slip target, TCS mode) ; this decides whether it is active. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Input")
	FDVKPlayerOptions PlayerOptions;

	/** Sets the player options and derives bSteeringWheelInput from the chosen device. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Input")
	void SetPlayerOptions(const FDVKPlayerOptions& NewOptions);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle")
	TEnumAsByte<ECollisionChannel> SuspensionTraceChannel = ECC_Visibility;

	/** 0 = tyre forces act at the ground contact, 1 = at the suspension mount. Higher values reduce body roll/pitch from tyre forces. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle", meta = (ClampMin = "0", ClampMax = "1"))
	float ForceApplicationHeight = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle")
	bool bDebugDraw = false;

	/**
	 * Speed (m/s) below which the slip ratio is computed against this value instead of the real ground speed.
	 * Without it the slip of a nearly stopped car is huge, the tyre force flips sign every frame and the wheels oscillate.
	 * The original game solves this with sub-stepping and a tyre relaxation model; here a coarser step needs this guard.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle", meta = (ClampMin = "0.5"))
	float LowSpeedSlipVelocity = 3.0f;

	UPROPERTY(BlueprintAssignable, Category = "Vehicle")
	FDVKOnShift OnShift;

	/** Grip by physical-material name (checked first), then by surface type. Defaults come from the original game. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Surface")
	TMap<FName, FDVKSurfaceGrip> GripByMaterialName;

	/**
	 * POINT CHAUD (01/11, T02s): grip of a wheel on ground with no physical material, or with a physical material missing from
	 * GripByMaterialName (DefaultPhysicalMaterial of the engine included), dry and wet alike. The package used 0.9 for "no material"
	 * but a hard-coded 0.7 / 0.5 for an unknown material (a silent 30 % loss); the owner sets it (Data/VoitureDVK.csv,
	 * adherence_sol_sans_matiere). Default 0.9 = the package's "no material" value (spec P10).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Surface", meta = (ClampMin = "0"))
	float UnknownMaterialGrip = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Surface")
	TMap<TEnumAsByte<EPhysicalSurface>, FDVKSurfaceGrip> GripBySurfaceType;

	/** 0 = dry, 1 = fully wet: blends each surface between its dry and wet grip. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Surface") void SetWetness(float Value) { Wetness = FMath::Clamp(Value, 0.f, 1.f); }

	// ---- Inputs (call every frame from your pawn/controller) ----
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Input") void SetThrottleInput(float Value) { ThrottleInput = FMath::Clamp(Value, 0.f, 1.f); }
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Input") void SetBrakeInput(float Value) { BrakeInput = FMath::Clamp(Value, 0.f, 1.f); }
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Input") void SetSteeringInput(float Value) { SteeringInput = FMath::Clamp(Value, -1.f, 1.f); }
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Input") void SetHandbrakeInput(float Value) { HandbrakeInput = FMath::Clamp(Value, 0.f, 1.f); }
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Input") void SetClutchInput(float Value) { ClutchInput = FMath::Clamp(Value, 0.f, 1.f); }
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Input") void SetNitroInput(bool bActive) { bNitroInput = bActive; }
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Input") void ShiftUp();
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Input") void ShiftDown();
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Input") void SetGear(int32 NewGear);

	/** Start rolling: sets the body velocity along its forward axis, spins the wheels to match and picks a gear. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Input") void SetInitialSpeedKph(float SpeedKph);

	/** Set the temperature of the four tyres (for example warmed up before a race). */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Surface") void SetTireTemperatureC(float TemperatureC);

	/** Add to the nitro tank (percent of capacity). Called by the drift score component. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Nitro") void AddNitroPercent(float Percent);

	// ---- Outputs ----
	UFUNCTION(BlueprintPure, Category = "Vehicle|Telemetry") const FDVKTelemetry& GetTelemetry() const { return Telemetry; }
	UFUNCTION(BlueprintPure, Category = "Vehicle|Telemetry") FDVKWheelState GetWheelState(int32 WheelIndex) const;
	UFUNCTION(BlueprintPure, Category = "Vehicle|Telemetry") float GetDriftAngleDeg() const { return Telemetry.DriftAngleDeg; }

	/** Number of times the component has been ticked (diagnostics). */
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle|Telemetry") int32 TickCount = 0;

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Mass, centre of mass, inertia and damping of VehicleData on the owner's root primitive; resets the engine and the tyres (BeginPlay, or after a change of VehicleData). */
	void ApplyVehicleDataToBody();

	/**
	 * One step of the car on Body (POINT CHAUD, 30/10), for an owner that steps the car itself (component tick disabled), for example from
	 * its async physics tick on the server. bSuspensionOnly: aerodynamics, suspension and the push in the air only, no tyre forces
	 * (a client copy that holds on its wheels while the server decides).
	 */
	void SimulateStep(float Dt, FDVKBodyAccess& Body, bool bSuspensionOnly = false);

private:
	void Step(float Dt, FDVKBodyAccess& Body, bool bSuspensionOnly);
	float EngineTorqueCurve(float Rpm) const;
	/** Internal friction of the engine (= engine braking with the throttle closed), Nm: F = f0 + f1 * w + f2^2 * w^2, as in the reference. */
	float EngineFrictionNm(float Rpm) const;
	void ShiftTo(int32 NewGear, EDVKShiftQuality Quality);
	float CurrentTotalRatio() const;

	TWeakObjectPtr<UPrimitiveComponent> BodyComponent;

	// inputs
	float ThrottleInput = 0.f;
	float BrakeInput = 0.f;
	float SteeringInput = 0.f;
	float HandbrakeInput = 0.f;
	float ClutchInput = 0.f;
	bool bNitroInput = false;

	// state
	FDVKWheelState Wheels[4];
	float PrevCompression[4] = { 0.f, 0.f, 0.f, 0.f };
	float SteerAngleRad = 0.f;
	float EngineRpm = 900.f;
	float TurboBoost = 0.f;
	float NitroPercent = 100.f;
	float NitroLockoutSec = 0.f;
	float AirTime = 0.f;
	float Wetness = 0.f;
	int32 Gear = 1;
	float ShiftTimer = 0.f;
	float TimeSinceShift = 10.f;
	float ShiftBonusTimer = 0.f;
	float ShiftBonusValue = 0.f;
	float TractionScale = 1.f;
	float FeedbackFiltered = 0.f; // low-passed self-aligning torque, Nm
	float AbsScale[4] = { 1.f, 1.f, 1.f, 1.f }; // brake torque fraction left by the ABS, per wheel
	bool bInitialised = false;

	FDVKTelemetry Telemetry;
};
