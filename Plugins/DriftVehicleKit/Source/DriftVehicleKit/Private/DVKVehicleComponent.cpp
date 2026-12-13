#include "DVKVehicleComponent.h"
#include "DVKTireModel.h"
#include "DVKVehicleDataAsset.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "DrawDebugHelpers.h"

namespace
{
	constexpr float NmToUE = 10000.f;   // N*m -> kg*cm^2/s^2
	constexpr float NToUE = 100.f;      // N   -> kg*cm/s^2
	constexpr float Gravity = 9.81f;

	float ExpAlpha(float Dt, float Tau)
	{
		return Tau <= KINDA_SMALL_NUMBER ? 1.f : 1.f - FMath::Exp(-Dt / Tau);
	}

	float Saturate(float V) { return FMath::Clamp(V, 0.f, 1.f); }

	/** The root primitive on the game thread (the component's own tick). */
	struct FDVKPrimitiveBodyAccess final : FDVKBodyAccess
	{
		UPrimitiveComponent& Body;
		explicit FDVKPrimitiveBodyAccess(UPrimitiveComponent& InBody) : Body(InBody) {}
		virtual FTransform GetComponentTransform() const override { return Body.GetComponentTransform(); }
		virtual FVector GetPhysicsLinearVelocity() const override { return Body.GetPhysicsLinearVelocity(); }
		virtual FVector GetPhysicsAngularVelocityInRadians() const override { return Body.GetPhysicsAngularVelocityInRadians(); }
		virtual FVector GetPhysicsLinearVelocityAtPoint(const FVector& Point) const override { return Body.GetPhysicsLinearVelocityAtPoint(Point); }
		virtual void AddForce(const FVector& Force) override { Body.AddForce(Force); }
		virtual void AddForceAtLocation(const FVector& Force, const FVector& Location) override { Body.AddForceAtLocation(Force, Location); }
		virtual void AddTorqueInRadians(const FVector& Torque) override { Body.AddTorqueInRadians(Torque); }
		virtual bool TraceSuspension(FHitResult& OutHit, const FVector& Start, const FVector& End, ECollisionChannel Channel, const FCollisionQueryParams& Params) const override
		{
			const UWorld* World = Body.GetWorld();
			return World && World->LineTraceSingleByChannel(OutHit, Start, End, Channel, Params);
		}
	};
}

UDVKVehicleComponent::UDVKVehicleComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;

	// Ground-material grip of the original game (physical materials: dry / wet friction).
	auto Add = [this](const TCHAR* Name, float Dry, float Wet) { GripByMaterialName.Add(FName(Name), FDVKSurfaceGrip{ Dry, Wet }); };
	Add(TEXT("PhysicalMaterial_Tarmac"), 1.0f, 0.98f);
	Add(TEXT("PhysicalMaterial_Curb"), 1.0f, 0.9f);
	Add(TEXT("PhysicalMaterial_Grass"), 0.925f, 0.9f);
	Add(TEXT("PhysicalMaterial_Gravel"), 0.93f, 0.9f);
	Add(TEXT("PhysicalMaterial_GravelOffroad"), 0.93f, 0.9f);
	Add(TEXT("PhysicalMaterial_GravelWhite"), 0.93f, 0.9f);
	Add(TEXT("PhysicalMaterial_Dirt"), 0.85f, 0.8f);
	Add(TEXT("PhysicalMaterial_DirtRocks"), 0.85f, 0.8f);
	Add(TEXT("PhysicalMaterial_Sand"), 0.85f, 0.8f);
	Add(TEXT("PhysicalMaterial_Rock"), 0.7f, 0.5f);
	Add(TEXT("PhysicalMaterial_RockGravel"), 0.7f, 0.5f);
	Add(TEXT("PhysicalMaterial_Wood"), 0.7f, 0.5f);
}

void UDVKVehicleComponent::SetPlayerOptions(const FDVKPlayerOptions& NewOptions)
{
	PlayerOptions = NewOptions;
	bSteeringWheelInput = PlayerOptions.IsWheelInput();
}

void UDVKVehicleComponent::BeginPlay()
{
	Super::BeginPlay();
	ApplyVehicleDataToBody();
}

void UDVKVehicleComponent::ApplyVehicleDataToBody()
{
	BodyComponent = Cast<UPrimitiveComponent>(GetOwner() ? GetOwner()->GetRootComponent() : nullptr);
	if (UPrimitiveComponent* Body = BodyComponent.Get())
	{
		if (VehicleData)
		{
			Body->SetMassOverrideInKg(NAME_None, VehicleData->MassKg, true);
			Body->SetCenterOfMass(VehicleData->CenterOfMassOffset);

			// Inertia: either the reference's scale on the shape-derived tensor, or a scale chosen to hit a target tensor.
			FVector InertiaScale = VehicleData->InertiaTensorScale;
			if (VehicleData->bMatchTargetInertia && VehicleData->TargetInertiaKgM2.GetMin() > 0.f)
			{
				Body->BodyInstance.InertiaTensorScale = FVector::OneVector;
				Body->BodyInstance.UpdateMassProperties();
				const FVector Current = Body->GetInertiaTensor() * 1.0e-4; // kg*cm^2 -> kg*m^2
				if (Current.GetMin() > KINDA_SMALL_NUMBER)
				{
					InertiaScale = FVector(
						FMath::Clamp(VehicleData->TargetInertiaKgM2.X / Current.X, 0.25, 4.0),
						FMath::Clamp(VehicleData->TargetInertiaKgM2.Y / Current.Y, 0.25, 4.0),
						FMath::Clamp(VehicleData->TargetInertiaKgM2.Z / Current.Z, 0.25, 4.0));
				}
			}
			Body->BodyInstance.InertiaTensorScale = InertiaScale;
			Body->BodyInstance.UpdateMassProperties();
			Body->SetLinearDamping(VehicleData->LinearDamping);
			Body->SetAngularDamping(VehicleData->AngularDamping);
			FDVKTireModel::BuildOriginalCache(VehicleData->FrontTire);
			FDVKTireModel::BuildOriginalCache(VehicleData->RearTire);
			EngineRpm = VehicleData->Engine.IdleRpm;
			NitroPercent = 100.f;
			for (FDVKWheelState& W : Wheels)
			{
				W.TemperatureC = VehicleData->TireThermal.AmbientC;
			}
		}
		bInitialised = true;
	}
}

void UDVKVehicleComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	++TickCount;

	UPrimitiveComponent* Body = BodyComponent.Get();
	if (!bInitialised || !VehicleData || !Body || !Body->IsSimulatingPhysics())
	{
		return;
	}
	const float Dt = FMath::Min(DeltaTime, 1.f / 30.f);
	if (Dt <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	FDVKPrimitiveBodyAccess Access(*Body);
	Step(Dt, Access, false);
}

void UDVKVehicleComponent::SimulateStep(float Dt, FDVKBodyAccess& Body, bool bSuspensionOnly)
{
	if (!bInitialised || !VehicleData || Dt <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	Step(FMath::Min(Dt, 1.f / 30.f), Body, bSuspensionOnly);
}

FDVKWheelState UDVKVehicleComponent::GetWheelState(int32 WheelIndex) const
{
	return Wheels[FMath::Clamp(WheelIndex, 0, 3)];
}

float UDVKVehicleComponent::CurrentTotalRatio() const
{
	if (!VehicleData) return 0.f;
	const FDVKGearboxSettings& G = VehicleData->Gearbox;
	if (Gear > 0 && G.GearRatios.IsValidIndex(Gear - 1))
	{
		return G.GearRatios[Gear - 1] * G.FinalDrive;
	}
	if (Gear < 0)
	{
		return -G.ReverseRatio * G.FinalDrive;
	}
	return 0.f;
}

float UDVKVehicleComponent::EngineTorqueCurve(float Rpm) const
{
	const FDVKEngineSettings& E = VehicleData->Engine;
	if (E.TorqueCurve)
	{
		const float V = FMath::Max(E.TorqueCurve->GetFloatValue(Rpm), 0.f);
		return E.bTorqueCurveIsAbsoluteNm ? V / FMath::Max(E.PeakTorqueNm, 1.f) : V;
	}
	if (Rpm >= E.LimitRpm)
	{
		return 0.f;
	}
	if (Rpm < E.IdleRpm)
	{
		return 0.4f;
	}
	if (Rpm < E.BaseRpm)
	{
		return FMath::Lerp(0.55f, 1.f, FMath::SmoothStep(0.f, 1.f, (Rpm - E.IdleRpm) / FMath::Max(E.BaseRpm - E.IdleRpm, 1.f)));
	}
	if (Rpm < E.PlateauEndRpm)
	{
		return 1.f;
	}
	return FMath::Lerp(1.f, E.LimitTorqueFraction, FMath::SmoothStep(0.f, 1.f, (Rpm - E.PlateauEndRpm) / FMath::Max(E.LimitRpm - E.PlateauEndRpm, 1.f)));
}

float UDVKVehicleComponent::EngineFrictionNm(float Rpm) const
{
	const FDVKEngineSettings& E = VehicleData->Engine;
	const float Omega = FMath::Abs(Rpm) * (2.f * PI / 60.f);
	return E.EngineBrakingNm + E.EngineRotationalFriction * Omega + FMath::Square(E.EngineViscousFriction) * Omega * Omega;
}

void UDVKVehicleComponent::ShiftTo(int32 NewGear, EDVKShiftQuality Quality)
{
	const FDVKGearboxSettings& G = VehicleData->Gearbox;
	Gear = NewGear;
	TimeSinceShift = 0.f;
	ShiftTimer = G.ShiftTimeSec;
	Telemetry.LastShiftQuality = Quality;

	switch (Quality)
	{
	case EDVKShiftQuality::Perfect: ShiftBonusValue = G.PerfectShiftTorqueBonus; break;
	case EDVKShiftQuality::Good:    ShiftBonusValue = G.GoodShiftTorqueBonus; break;
	case EDVKShiftQuality::Bad:     ShiftBonusValue = -G.BadShiftTorquePenalty; break;
	default:                        ShiftBonusValue = 0.f; break;
	}
	ShiftBonusTimer = (Quality == EDVKShiftQuality::None) ? 0.f : G.ShiftBonusDurationSec;
	OnShift.Broadcast(Quality, Gear);
}

void UDVKVehicleComponent::ShiftUp()
{
	if (!VehicleData || ShiftTimer > 0.f) return;
	const FDVKGearboxSettings& G = VehicleData->Gearbox;
	if (Gear < G.GearRatios.Num())
	{
		const float Delta = FMath::Abs(EngineRpm - G.PerfectShiftRpm);
		EDVKShiftQuality Q = EDVKShiftQuality::Bad;
		if (Delta <= G.PerfectWindowRpm) Q = EDVKShiftQuality::Perfect;
		else if (Delta <= G.GoodWindowRpm) Q = EDVKShiftQuality::Good;
		ShiftTo(Gear + 1, (ThrottleInput > 0.5f) ? Q : EDVKShiftQuality::None);
	}
}

void UDVKVehicleComponent::ShiftDown()
{
	if (!VehicleData || ShiftTimer > 0.f) return;
	if (Gear > 1 || Gear == 0)
	{
		ShiftTo(FMath::Max(Gear - 1, 1), EDVKShiftQuality::None);
	}
	else if (Gear == 1)
	{
		ShiftTo(-1, EDVKShiftQuality::None);
	}
}

void UDVKVehicleComponent::SetTireTemperatureC(float TemperatureC)
{
	if (!VehicleData) return;
	for (FDVKWheelState& W : Wheels)
	{
		W.TemperatureC = FMath::Clamp(TemperatureC, VehicleData->TireThermal.AmbientC, VehicleData->TireThermal.MaxTemperatureC);
		W.TemperatureState = FDVKTireModel::TemperatureState(VehicleData->TireThermal, W.TemperatureC);
	}
}

void UDVKVehicleComponent::SetInitialSpeedKph(float SpeedKph)
{
	UPrimitiveComponent* Body = BodyComponent.Get();
	if (!Body || !VehicleData) return;
	const float V = FMath::Max(SpeedKph, 0.f) / 3.6f;
	Body->SetPhysicsLinearVelocity(Body->GetComponentTransform().GetUnitAxis(EAxis::X) * V * 100.f);
	for (int32 i = 0; i < 4; ++i)
	{
		Wheels[i].AngularVelocity = V / FMath::Max(VehicleData->GetWheel(i).RadiusCm / 100.f, 0.1f);
	}
	if (V > 1.f)
	{
		const FDVKGearboxSettings& Gb = VehicleData->Gearbox;
		const float WheelRpm = V / FMath::Max(VehicleData->GetWheel(2).RadiusCm / 100.f, 0.1f) * 60.f / (2.f * PI);
		int32 Best = 1;
		for (int32 g = 1; g <= Gb.GearRatios.Num(); ++g)
		{
			const float Rpm = WheelRpm * Gb.GearRatios[g - 1] * Gb.FinalDrive;
			if (Rpm >= Gb.AutoDownshiftRpm * 1.15f && Rpm <= Gb.AutoUpshiftRpm * 0.95f) Best = g;
		}
		Gear = Best;
		EngineRpm = FMath::Clamp(WheelRpm * Gb.GearRatios[Best - 1] * Gb.FinalDrive, VehicleData->Engine.IdleRpm, VehicleData->Engine.LimitRpm);
	}
}

void UDVKVehicleComponent::AddNitroPercent(float Percent)
{
	NitroPercent = FMath::Clamp(NitroPercent + Percent, 0.f, 100.f);
}

void UDVKVehicleComponent::SetGear(int32 NewGear)
{
	if (!VehicleData) return;
	ShiftTo(FMath::Clamp(NewGear, -1, VehicleData->Gearbox.GearRatios.Num()), EDVKShiftQuality::None);
}

void UDVKVehicleComponent::Step(float Dt, FDVKBodyAccess& Body, bool bSuspensionOnly)
{
	const UDVKVehicleDataAsset& D = *VehicleData;
	UWorld* World = GetWorld();
	if (!World) return;

	const FTransform BodyTM = Body.GetComponentTransform();
	const FVector Fwd = BodyTM.GetUnitAxis(EAxis::X);
	const FVector Up = BodyTM.GetUnitAxis(EAxis::Z);
	const FVector VelCm = Body.GetPhysicsLinearVelocity();
	const FVector VelMps = VelCm / 100.f;
	const float SpeedMps = VelMps.Size();
	const float SpeedKph = SpeedMps * 3.6f;
	const float ForwardSpeed = FVector::DotProduct(VelMps, Fwd);
	const FVector BodyRight = FVector::CrossProduct(Up, Fwd);
	const float LateralSpeed = FVector::DotProduct(VelMps, BodyRight);
	const float YawRate = Body.GetPhysicsAngularVelocityInRadians().Z;

	// Body slip angle (angle between heading and velocity), positive when velocity points to the right of the nose.
	float BodySlipRad = 0.f;
	if (SpeedMps > 3.f)
	{
		BodySlipRad = FMath::Atan2(LateralSpeed, FMath::Max(FMath::Abs(ForwardSpeed), 0.5f));
		if (ForwardSpeed < 0.f) BodySlipRad = 0.f; // reversing: no drift angle
	}

	float RearAxleSlipRad = 0.f;
	float RearWheelLateralSpeedSum = 0.f;
	if (SpeedMps > 3.f)
	{
		FVector RearAxleVel = FVector::ZeroVector;
		for (int32 i = 2; i < 4; ++i)
		{
			const FVector Pt = BodyTM.TransformPosition(D.GetWheel(i).Location);
			const FVector V = Body.GetPhysicsLinearVelocityAtPoint(Pt) / 100.f;
			RearAxleVel += V;
			RearWheelLateralSpeedSum += FMath::Abs(FVector::DotProduct(V, BodyRight));
		}
		RearAxleVel *= 0.5f;
		const float RearFwd = FVector::DotProduct(RearAxleVel, Fwd);
		const float RearLat = FVector::DotProduct(RearAxleVel, BodyRight);
		RearAxleSlipRad = FMath::Atan2(RearLat, FMath::Max(FMath::Abs(RearFwd), 0.5f));
		if (RearFwd < 0.f) RearAxleSlipRad = 0.f;
	}

	const float MaxSlipRad = FMath::DegreesToRadians(D.Aids.MaxSlipAngleDeg);

	// ------------------------------------------------------------------------------------------
	// Inputs / gear logic
	// ------------------------------------------------------------------------------------------
	ShiftTimer = FMath::Max(ShiftTimer - Dt, 0.f);
	TimeSinceShift += Dt;
	ShiftBonusTimer = FMath::Max(ShiftBonusTimer - Dt, 0.f);
	const float ShiftBonus = ShiftBonusTimer > 0.f ? ShiftBonusValue : 0.f;

	float Throttle = ThrottleInput;
	float Brake = BrakeInput;

	const FDVKGearboxSettings& G = D.Gearbox;
	if (bAutoGearbox && ShiftTimer <= 0.f)
	{
		if (Gear == 0 && (ThrottleInput > 0.05f))
		{
			ShiftTo(1, EDVKShiftQuality::None);
		}
		else if (Gear > 0)
		{
			// Decide from the road speed, not the engine speed: wheelspin or a slipping clutch would otherwise fake a
			// high or low engine speed and make the box hunt between two gears (the clutch opens at every change).
			const float RearRadiusM = FMath::Max(D.GetWheel(2).RadiusCm / 100.f, 0.1f);
			const float RoadRpmPerRatio = FMath::Abs(ForwardSpeed) / RearRadiusM * 60.f / (2.f * PI) * G.FinalDrive;
			const float RoadRpmNow = RoadRpmPerRatio * G.GearRatios[FMath::Clamp(Gear - 1, 0, G.GearRatios.Num() - 1)];
			// Rules of the reference's automatic gearbox (VPF_SOLVEUR.md section 3.2): it compares the speed of the input shaft, which follows
			// the wheels, with the shift speeds; the downshift speed drops by 1000 rpm at full throttle; a change needs a pause since the
			// last one (1.0 s up, 0.3 s down, plus the shift time); below 8 m/s it goes straight down to first, never from second to
			// first above that speed, and a change up may skip gears when the road speed allows it.
			const bool bUpAllowed = TimeSinceShift > G.AutoUpshiftIntervalSec + G.ShiftTimeSec;
			const bool bDownAllowed = TimeSinceShift > G.AutoDownshiftIntervalSec + G.ShiftTimeSec;
			const float DownRpm = G.AutoDownshiftRpm - 1000.f * ThrottleInput;
			// Also shift up when the engine sits on its limiter and the road speed is close to the shift speed (wheel slip keeps the
			// engine above the road speed, so a car with a shift speed just below the limit could otherwise bounce on the limiter
			// in a low gear). Not during a wheelspin launch, where the road speed is still far from it.
			const bool bOnLimiter = EngineRpm >= D.Engine.LimitRpm * 0.98f && RoadRpmNow > 0.9f * G.AutoUpshiftRpm;
			const bool bRearSliding = FMath::Abs(RearAxleSlipRad) > 0.15f
				|| FMath::Max(FMath::Abs(Wheels[2].SlipRatio), FMath::Abs(Wheels[3].SlipRatio)) > 0.75f;
			if (bUpAllowed && !bRearSliding && (RoadRpmNow > G.AutoUpshiftRpm || bOnLimiter) && Gear < G.GearRatios.Num() && ThrottleInput > 0.1f)
			{
				int32 NewGear = Gear + 1;
				while (NewGear < G.GearRatios.Num() && RoadRpmPerRatio * G.GearRatios[NewGear - 1] > G.AutoUpshiftRpm) ++NewGear;
				ShiftTo(NewGear, EDVKShiftQuality::None);
			}
			else if (bDownAllowed && RoadRpmNow < DownRpm && Gear > 1 && (SpeedMps < 8.f || Gear > 2))
			{
				ShiftTo(SpeedMps < 8.f ? 1 : Gear - 1, EDVKShiftQuality::None);
			}
			else if (SpeedMps < 1.f && BrakeInput > 0.2f && ThrottleInput < 0.05f)
			{
				ShiftTo(-1, EDVKShiftQuality::None);
			}
		}
		else if (Gear < 0 && SpeedMps < 1.f && ThrottleInput > 0.2f && BrakeInput < 0.05f)
		{
			ShiftTo(1, EDVKShiftQuality::None);
		}
	}
	if (Gear < 0)
	{
		// In reverse the brake pedal drives, the throttle pedal brakes.
		Throttle = BrakeInput;
		Brake = ThrottleInput;
	}

	// ------------------------------------------------------------------------------------------
	// Steering (with speed fall-off, smoothing and counter-steer assist)
	// ------------------------------------------------------------------------------------------
	const FDVKSteeringSettings& St = D.Steering;
	float SteerIn = SteeringInput;
	if (FMath::Abs(SteerIn) < St.DeadZone) SteerIn = 0.f;

	// Steering aid of the reference for gamepad and keyboard input. L± are the limits of the front wheel angle (degrees) on each
	// side: r times the tyre's optimal slip angle P around the direction of travel of the front axle (Beta), at least P either
	// side of the car's axis; they open to the full lock at standstill and below 6 m/s. The command is then a blend of clamped
	// (weight 1-p) and rescaled (weight p) to those limits.
	const bool bSteeringAid = St.bAid && PlayerOptions.bSteeringAid && !bSteeringWheelInput && St.AidLimitRatio > 0.f && St.MaxAngleDeg > 1.f;
	if (bSteeringAid)
	{
		const FDVKTireSettings& FrontTyre = D.GetTireForWheel(0);
		float PeakSlipDeg = 8.f; // peak of the lateral curve; a default for the tyre models without a measured curve
		if (FrontTyre.Model == EDVKTireModel::Original)
		{
			if (!FrontTyre.OriginalCache.bValid) FDVKTireModel::BuildOriginalCache(FrontTyre);
			if (FrontTyre.OriginalCache.LatPeak.X > 0.5) PeakSlipDeg = static_cast<float>(FrontTyre.OriginalCache.LatPeak.X);
		}
		FVector FrontAxleVelocity = FVector::ZeroVector; // sum of the velocities of the contact points of the front wheels
		for (int32 i = 0; i < 2; ++i)
		{
			if (Wheels[i].bGrounded) FrontAxleVelocity += Body.GetPhysicsLinearVelocityAtPoint(Wheels[i].ContactPoint) / 100.f;
		}
		const float BetaDeg = FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(FrontAxleVelocity, BodyRight), FVector::DotProduct(FrontAxleVelocity, Fwd)));
		const float Lock = St.MaxAngleDeg;
		const float Fade = Saturate(ForwardSpeed / 6.f);
		const float R = St.AidLimitRatio, Pr = Saturate(St.AidLimitProportionality);
		const float LimitPos = Lock + Fade * (FMath::Max(BetaDeg + R * PeakSlipDeg, PeakSlipDeg) - Lock);
		const float LimitNeg = -Lock + Fade * (FMath::Min(BetaDeg - R * PeakSlipDeg, -PeakSlipDeg) + Lock);
		const float A = FMath::Min(LimitPos, Lock) / Lock;   // >= 0
		const float B = FMath::Max(LimitNeg, -Lock) / Lock;  // <= 0
		const float Clamped = FMath::Clamp(SteerIn, B, A);
		const float Scaled = SteerIn >= 0.f ? SteerIn * A : SteerIn * -B;
		SteerIn = Clamped + Pr * (Scaled - Clamped);
	}
	Telemetry.SteeringCommand = SteerIn;

	// The speed fall-off of the lock is this plugin's own; with the aid (which does the same job in the reference) it is left out.
	const float SpeedFactor = bSteeringAid ? 1.f : FMath::Lerp(1.f, St.MinAngleFraction, Saturate(SpeedKph / FMath::Max(St.FalloffSpeedKph, 1.f)));
	float SteerTarget = SteerIn * FMath::DegreesToRadians(St.MaxAngleDeg) * SpeedFactor;
	if (SpeedMps > 5.f && D.Aids.SteeringAssistGain > 0.f)
	{
		const float Assist = FMath::Clamp(BodySlipRad, -MaxSlipRad, MaxSlipRad) * D.Aids.SteeringAssistGain * (1.f - 0.5f * FMath::Abs(SteerIn));
		SteerTarget += Assist;
	}
	SteerTarget = FMath::Clamp(SteerTarget, -FMath::DegreesToRadians(St.MaxAngleDeg), FMath::DegreesToRadians(St.MaxAngleDeg));
	const bool bSteeringIn = FMath::Abs(SteerTarget) > FMath::Abs(SteerAngleRad);
	SteerAngleRad += (SteerTarget - SteerAngleRad) * ExpAlpha(Dt, bSteeringIn ? St.SteerInTime : St.SteerOutTime);

	// ------------------------------------------------------------------------------------------
	// Aerodynamics
	// ------------------------------------------------------------------------------------------
	const FDVKAeroSettings& A = D.Aerodynamics;
	const float VlongMps = FMath::Max(ForwardSpeed, 0.f);
	const float DragForceN = 0.5f * A.AirDensity * A.DragCd * A.DragAreaM2 * VlongMps * VlongMps;
	const float FrontDownforce = A.FrontDownforceRatio * DragForceN;
	const float RearDownforce = A.RearDownforceRatio * DragForceN;
	if (SpeedMps > 0.5f && DragForceN > 0.f)
	{
		const FVector DragDir = -VelMps / SpeedMps;
		Body.AddForce(DragDir * DragForceN * NToUE);
	}
	const float WheelbaseM = FMath::Abs(D.FrontLeft.Location.X - D.RearLeft.Location.X) / 100.f;
	const FVector FrontAxlePoint = BodyTM.TransformPosition((D.FrontLeft.Location + D.FrontRight.Location) * 0.5f);
	const FVector RearAxlePoint = BodyTM.TransformPosition((D.RearLeft.Location + D.RearRight.Location) * 0.5f);
	Body.AddForceAtLocation(-Up * FrontDownforce * NToUE, FrontAxlePoint);
	Body.AddForceAtLocation(-Up * RearDownforce * NToUE, RearAxlePoint);

	// ------------------------------------------------------------------------------------------
	// Suspension: ray casts, spring/damper, anti-roll bar
	// ------------------------------------------------------------------------------------------
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(DVKSuspension), false, GetOwner());
	QueryParams.bReturnPhysicalMaterial = true;
	float Compression[4] = { 0, 0, 0, 0 };
	float SuspForce[4] = { 0, 0, 0, 0 };
	FVector Mount[4];

	for (int32 i = 0; i < 4; ++i)
	{
		const FDVKWheelSetup& WS = D.GetWheel(i);
		const FDVKAxleSuspensionSettings& Susp = D.GetSuspensionForWheel(i);
		FDVKWheelState& W = Wheels[i];

		Mount[i] = BodyTM.TransformPosition(WS.Location);
		const float Length = Susp.TravelCm + WS.RadiusCm;
		const FVector Start = Mount[i];
		const FVector End = Start - Up * Length;
		FHitResult Hit;
		const bool bHit = Body.TraceSuspension(Hit, Start, End, SuspensionTraceChannel, QueryParams);

		W.bGrounded = bHit;
		if (bHit)
		{
			Compression[i] = FMath::Max(Length - Hit.Distance, 0.f) / 100.f;
			W.ContactPoint = Hit.ImpactPoint;
			W.ContactNormal = Hit.ImpactNormal;
			// POINT CHAUD (01/11, T02s): no material and unknown material both take UnknownMaterialGrip (package: 0.9 and 0.7 / 0.5)
			W.SurfaceGrip = UnknownMaterialGrip;
			if (const UPhysicalMaterial* PM = Hit.PhysMaterial.Get())
			{
				const FDVKSurfaceGrip* Surf = GripByMaterialName.Find(PM->GetFName());
				const FDVKSurfaceGrip DefaultSurf{ UnknownMaterialGrip, UnknownMaterialGrip };
				if (!Surf) Surf = &DefaultSurf;
				W.SurfaceGrip = FMath::Lerp(Surf->Dry, Surf->Wet, Wetness);
			}
		}
		else
		{
			Compression[i] = 0.f;
		}
	}

	// Anti-roll bar couples the two wheels of an axle.
	for (int32 Axle = 0; Axle < 2; ++Axle)
	{
		const int32 L = Axle * 2;
		const int32 R = L + 1;
		const FDVKAxleSuspensionSettings& Susp = D.GetSuspensionForWheel(L);
		const float Diff = Compression[L] - Compression[R];
		const float Arb = (Wheels[L].bGrounded && Wheels[R].bGrounded) ? 0.5f * Susp.AntiRollBarRate * Diff * D.Balance.AntiRollMultiplier : 0.f;
		SuspForce[L] += Arb;
		SuspForce[R] -= Arb;
	}

	for (int32 i = 0; i < 4; ++i)
	{
		FDVKWheelState& W = Wheels[i];
		const FDVKAxleSuspensionSettings& Susp = D.GetSuspensionForWheel(i);
		if (!W.bGrounded)
		{
			W.LoadN = 0.f;
			W.Compression = 0.f;
			PrevCompression[i] = 0.f;
			continue;
		}
		const float CompVel = (Compression[i] - PrevCompression[i]) / Dt;
		PrevCompression[i] = Compression[i];

		float F = Susp.SpringRate * Compression[i] + Susp.DamperRate * CompVel + SuspForce[i];
		// Bump stop: very stiff beyond the end of travel.
		const float TravelM = Susp.TravelCm / 100.f;
		if (Compression[i] > TravelM)
		{
			F += Susp.SpringRate * 6.f * (Compression[i] - TravelM);
		}
		F = FMath::Max(F, 0.f);
		F += (i < 2 ? FrontDownforce : RearDownforce) * 0.5f;

		W.Compression = Compression[i];
		W.LoadN = F;
		Body.AddForceAtLocation(W.ContactNormal * F * NToUE, W.ContactPoint);
	}

	// Airborne downforce: if no wheel touches the ground, ramp a downward push so jumps do not float.
	{
		bool bAnyGrounded = false;
		for (int32 i = 0; i < 4; ++i) bAnyGrounded |= Wheels[i].bGrounded;
		if (bAnyGrounded) { AirTime = 0.f; }
		else if (D.Balance.bNotGroundedDownforce)
		{
			AirTime += Dt;
			const float Ramp = D.Balance.AirDownforceRampCurve ? Saturate(D.Balance.AirDownforceRampCurve->GetFloatValue(AirTime)) : Saturate(AirTime);
			Body.AddForceAtLocation(-Up * D.Balance.NotGroundedForceFrontN * Ramp * NToUE, FrontAxlePoint);
			Body.AddForceAtLocation(-Up * D.Balance.NotGroundedForceRearN * Ramp * NToUE, RearAxlePoint);
		}
	}
	if (bSuspensionOnly)
	{
		return;
	}

	// ------------------------------------------------------------------------------------------
	// Powertrain
	// ------------------------------------------------------------------------------------------
	const FDVKEngineSettings& E = D.Engine;
	const EDVKDriveLayout Layout = D.Driveline.Layout;
	const bool bFrontDriven = (Layout != EDVKDriveLayout::RearWheelDrive);
	const bool bRearDriven = (Layout != EDVKDriveLayout::FrontWheelDrive);
	const float FrontShare = Layout == EDVKDriveLayout::FrontWheelDrive ? 1.f
		: Layout == EDVKDriveLayout::RearWheelDrive ? 0.f : D.Driveline.CenterFrontSplit;

	// Traction control: scale throttle back when a driven wheel spins past the allowed slip ratio.
	bool bTcsActive = false;
	{
		float TargetSlip = 10.f;
		switch (D.Aids.TractionMode)
		{
		case EDVKTractionMode::Street: TargetSlip = D.Aids.StreetSlipRatio; break;
		case EDVKTractionMode::Sport: TargetSlip = D.Aids.SportSlipRatio; break;
		case EDVKTractionMode::CustomSlip: TargetSlip = D.Aids.CustomSlipRatio; break;
		default: break;
		}
		float MaxSlip = 0.f;
		for (int32 i = 0; i < 4; ++i)
		{
			const bool bDriven = (i < 2) ? bFrontDriven : bRearDriven;
			if (bDriven && Wheels[i].bGrounded) MaxSlip = FMath::Max(MaxSlip, Wheels[i].SlipRatio);
		}
		float Wanted = 1.f;
		if (PlayerOptions.bTCS && TargetSlip < 5.f && SpeedKph > D.Aids.TractionControlMinSpeedKph && MaxSlip > TargetSlip)
		{
			Wanted = FMath::Clamp(1.f - (MaxSlip - TargetSlip) * D.Aids.TractionControlGain, 0.15f, 1.f);
			bTcsActive = true;
		}
		TractionScale += (Wanted - TractionScale) * ExpAlpha(Dt, bTcsActive ? 0.04f : 0.15f);
	}

	// Assist: anti-spin throttle cut when the slide exceeds the allowed angle.
	float SpinCut = 1.f;
	if (D.Aids.AntiSpinGain > 0.f && FMath::Abs(BodySlipRad) > MaxSlipRad)
	{
		SpinCut = FMath::Clamp(1.f - D.Aids.AntiSpinGain * (FMath::Abs(BodySlipRad) - MaxSlipRad) / FMath::DegreesToRadians(10.f), 0.1f, 1.f);
	}

	// Stability control of the original game (POINT CHAUD, bGameEsc): mean slip angle of each axle at the previous step, positive when
	// the axle moves to the right of its wheels. Rear axle out to the left (R < 0: oversteer in a right turn) brakes the front left
	// wheel, out to the right the front right; front axle out to the right (F > 0: understeer in a left turn) brakes the rear left
	// wheel, out to the left the rear right. The strongest pressure cuts the throttle and opens the clutch.
	float EscPressure[4] = { 0.f, 0.f, 0.f, 0.f };
	float EscMax = 0.f;
	if (D.Aids.bGameEsc && SpeedMps >= D.Aids.GameEscMinSpeedMps)
	{
		auto Ramp = [](float X, float Min, float Max) { return Saturate((X - Min) / FMath::Max(Max - Min, 0.01f)); };
		const float FrontDeg = FMath::RadiansToDegrees(0.5f * (Wheels[0].SlipAngleRad + Wheels[1].SlipAngleRad));
		const float RearDeg = FMath::RadiansToDegrees(0.5f * (Wheels[2].SlipAngleRad + Wheels[3].SlipAngleRad));
		EscPressure[0] = Ramp(FMath::Max(-RearDeg, 0.f), D.Aids.GameEscOversteerMinDeg, D.Aids.GameEscOversteerMaxDeg);
		EscPressure[1] = Ramp(FMath::Max(RearDeg, 0.f), D.Aids.GameEscOversteerMinDeg, D.Aids.GameEscOversteerMaxDeg);
		EscPressure[2] = Ramp(FMath::Max(FrontDeg, 0.f), D.Aids.GameEscUndersteerMinDeg, D.Aids.GameEscUndersteerMaxDeg);
		EscPressure[3] = Ramp(FMath::Max(-FrontDeg, 0.f), D.Aids.GameEscUndersteerMinDeg, D.Aids.GameEscUndersteerMaxDeg);
		EscMax = FMath::Max(FMath::Max(EscPressure[0], EscPressure[1]), FMath::Max(EscPressure[2], EscPressure[3]));
	}
	const float EffThrottle = Throttle * TractionScale * SpinCut * (1.f - EscMax);

	// Engine speed: coupled to the wheels when the clutch is locked, free-revving otherwise.
	float DrivenOmega = 0.f;
	{
		float Sum = 0.f;
		int32 Count = 0;
		for (int32 i = 0; i < 4; ++i)
		{
			const bool bDriven = (i < 2) ? bFrontDriven : bRearDriven;
			if (bDriven) { Sum += Wheels[i].AngularVelocity; ++Count; }
		}
		DrivenOmega = Count > 0 ? Sum / Count : 0.f;
	}
	const float Ratio = CurrentTotalRatio();
	// Automatic clutch. It follows the gear changes (open during a change, then closing over ClutchReengageSec) and the
	// driver's pedal. From a standstill the engine is held at a launch speed, higher with more throttle (it reaches
	// ClutchEngageStartRpm + ClutchEngageWidthRpm at full throttle), while the clutch slips and until the wheels catch up.
	float ClutchLock = 1.f - FMath::Max(ClutchInput, EscMax);
	ClutchLock *= Saturate((TimeSinceShift - G.ShiftTimeSec) / FMath::Max(G.ClutchReengageSec, 0.01f));
	if (ShiftTimer > 0.f || Gear == 0) ClutchLock = 0.f;
	if (bRearDriven && HandbrakeInput > 0.f)
	{
		ClutchLock *= (1.f - HandbrakeInput);
	}
	const float WheelCoupledRpm = FMath::Abs(DrivenOmega * Ratio) * 60.f / (2.f * PI);
	const float LaunchRpm = FMath::Lerp(E.IdleRpm, G.ClutchEngageStartRpm + G.ClutchEngageWidthRpm, EffThrottle);
	const float EngagedRpm = FMath::Lerp(FMath::Max(WheelCoupledRpm, LaunchRpm), WheelCoupledRpm,
		Saturate((SpeedKph - G.ClutchFullLockKph) / FMath::Max(G.ClutchFullLockKph, 1.f)));
	const float FreeRpmTarget = E.IdleRpm + EffThrottle * (E.LimitRpm - E.IdleRpm) * 0.85f;
	const float FreeRpm = EngineRpm + (FreeRpmTarget - EngineRpm) * Saturate(Dt * 6.f);
	const float RawEngineRpm = FMath::Lerp(FreeRpm, FMath::Max(EngagedRpm, E.IdleRpm), ClutchLock);
	EngineRpm = FMath::Clamp(RawEngineRpm, E.IdleRpm * 0.8f, E.LimitRpm);

	// Rev limiter. The reference cuts the throttle completely for a short time when the engine passes its limit. With the clutch closed the
	// wheels cannot turn the engine past its limit: the fuel is cut a little below it (a ramp, not an on/off, to keep the force smooth
	// from frame to frame) and the engine brakes instead of pushing. Without this a powerful car, whose torque stays above what the
	// tyres hold at the limit, spun its wheels up without bound (the engine speed alone was clamped, the torque kept coming).
	const float OverRev = Saturate((RawEngineRpm - E.LimitRpm * 0.985f) / FMath::Max(E.LimitRpm * 0.02f, 1.f));
	const float EffectiveThrottle = EffThrottle * (1.f - OverRev);

	// Turbo and nitro. The reference's turbo pressure is the throttle (after the limiter) through a first-order filter, whatever the engine speed.
	if (E.bTurbo)
	{
		TurboBoost += (EffectiveThrottle - TurboBoost) * Saturate(Dt * E.TurboFilterRate);
	}
	else
	{
		TurboBoost = 0.f;
	}
	bool bNitroActive = false;
	if (bNitroInput && NitroPercent >= 10.f)
	{
		NitroPercent = FMath::Max(NitroPercent - 100.f / FMath::Max(E.NitroCapacitySec, 0.1f) * Dt, 0.f);
		bNitroActive = true;
		NitroLockoutSec = 1.f;
	}
	else
	{
		NitroLockoutSec = FMath::Max(NitroLockoutSec - Dt, 0.f);
		if (NitroLockoutSec <= 0.f)
			NitroPercent = FMath::Min(NitroPercent + D.NitroRecharge.OverTimeRecharge * Dt, 100.f);
		if (D.NitroRecharge.DriftingRechargeCurve && RearAxleSlipRad != 0.f)
		{
			const float Rate = D.NitroRecharge.DriftingRechargeCurve->GetFloatValue(FMath::Abs(FMath::RadiansToDegrees(RearAxleSlipRad)));
			NitroPercent = FMath::Min(NitroPercent + FMath::Max(Rate, 0.f) * Dt, 100.f);
		}
	}

	// Engine torque, formula of the reference: the curve is the net torque at full throttle without turbo; the engine adds its internal
	// friction F(rpm) to it, multiplies by the turbo M = 1 + gain * pressure and the throttle, then loses F again:
	//   T = throttle * M * (curve + F) - F        (full throttle, no turbo: T = curve; throttle closed: T = -F, the engine braking)
	// F fades out toward a standstill, so that the car does not creep backward with the throttle released (the reference regulates the idle).
	const float FrictionFade = Saturate(SpeedKph / FMath::Max(G.ClutchFullLockKph, 1.f));
	const float EngineFriction = EngineFrictionNm(EngineRpm) * FrictionFade;
	const float CurveTorque = E.PeakTorqueNm * EngineTorqueCurve(EngineRpm) * E.TorqueMultiplier;
	const float TurboMultiplier = 1.f + (E.bTurbo ? E.TurboTorqueGain * TurboBoost : 0.f);
	float NitroPower = 0.f;
	if (bNitroActive)
	{
		const float Omega = FMath::Max(EngineRpm * 2.f * PI / 60.f, 100.f);
		NitroPower = (E.NitroPowerUpPS > 0.f)
			? FMath::Min(E.NitroPowerUpPS * 735.5f / Omega, E.PeakTorqueNm * 1.5f)
			: E.NitroTorqueGain * (CurveTorque + EngineFriction);
	}
	// HotPoint (04/11): F opposes the way the wheels turn the gearbox, s = sign(DrivenOmega * Ratio), so T = throttle * (M * (curve + s F)
	// + nitro) - s F (full throttle, no turbo: still T = curve). In a forward gear with the car rolling backward (or in reverse rolling
	// forward), the reference's -F pushed with the roll: a car left in gear after reversing sped up backward on its own, the friction
	// growing with the engine speed the wheels gave it (Thunderbolt_T40 at 15 Nm: -0.7 to -70 km/h in 30 s on flat ground). The sign is
	// smoothed (tanh, as for the differentials) so that it does not flip from one step to the next when the driven wheels nearly stop.
	const float EngineBrakeSign = FMath::Tanh(DrivenOmega * Ratio * 0.5f);
	float EngineTorque = EffectiveThrottle * ((TurboMultiplier + ShiftBonus) * (CurveTorque + EngineFriction * EngineBrakeSign) + NitroPower) - EngineFriction * EngineBrakeSign;

	// The clutch cannot pass more than its capacity.
	const float ClutchTorque = G.ClutchMaxTorqueNm > 0.f ? FMath::Clamp(EngineTorque, -G.ClutchMaxTorqueNm, G.ClutchMaxTorqueNm) * ClutchLock : EngineTorque * ClutchLock;
	const float DriveTorqueTotal = ClutchTorque * Ratio * G.Efficiency;

	// Split between axles then across each differential. The coupling of the differential is recomputed at every wheel
	// substep (it depends on the wheel speeds); the split at the start of the frame is what a wheel in the air gets.
	float WheelDriveTorque[4] = { 0, 0, 0, 0 };
	float AxleTorque[2] = { 0, 0 };
	float AxleCouplingMagnitude[2] = { 0, 0 }; // locking torque at full speed difference, Nm
	float AxleCouplingLimit[2] = { 0, 0 };     // most torque the differential can move from one wheel to the other, Nm
	for (int32 Axle = 0; Axle < 2; ++Axle)
	{
		const float Share = Axle == 0 ? FrontShare : 1.f - FrontShare;
		const float T = DriveTorqueTotal * Share;
		if (FMath::IsNearlyZero(T)) continue;
		const int32 L = Axle * 2;
		const int32 R = L + 1;
		const FDVKDifferentialSettings& Diff = Axle == 0 ? D.Driveline.FrontDifferential : D.Driveline.RearDifferential;

		float Magnitude = 0.f;
		switch (Diff.Type)
		{
		case EDVKDifferentialType::Open:
			break;
		case EDVKDifferentialType::LimitedSlip:
			Magnitude = Diff.PreloadNm + (T >= 0.f ? Diff.LockRatio : Diff.CoastLockRatio) * FMath::Abs(T);
			break;
		case EDVKDifferentialType::Locked:
			Magnitude = Diff.PreloadNm + FMath::Abs(T);
			break;
		}
		AxleTorque[Axle] = T;
		AxleCouplingMagnitude[Axle] = Magnitude;
		AxleCouplingLimit[Axle] = FMath::Abs(T) * 0.5f + Diff.PreloadNm;
		const float Coupling = FMath::Clamp(FMath::Tanh((Wheels[L].AngularVelocity - Wheels[R].AngularVelocity) * 0.5f) * Magnitude,
			-AxleCouplingLimit[Axle], AxleCouplingLimit[Axle]);
		// The faster wheel gives up torque to the slower one.
		WheelDriveTorque[L] = T * 0.5f - Coupling;
		WheelDriveTorque[R] = T * 0.5f + Coupling;
	}

	// ------------------------------------------------------------------------------------------
	// Tyres, wheel spin, thermal model
	// ------------------------------------------------------------------------------------------
	bool bAbsActive = false;
	const FDVKBrakeSettings& Br = D.Brakes;
	const FDVKTireThermalSettings& Th = D.TireThermal;

	struct FWheelWork
	{
		bool bActive = false; // grounded: the tyre is evaluated
		float Radius = 0.3f, Inertia = 1.f, BrakeTorque = 0.f, HandbrakeTorqueOnly = 0.f;
		FVector WheelFwd = FVector::ForwardVector, WheelRight = FVector::RightVector;
		float Vlong = 0.f, Vlat = 0.f, GripScale = 1.f;
		float Omega = 0.f;                       // wheel speed, advanced substep by substep
		float SumFx = 0.f, SumFy = 0.f;          // tyre forces added up over the substeps
		float SlipRatioEnd = 0.f, SlipAngleEnd = 0.f;
	};
	FWheelWork WW[4];

	// Tyre forces of wheel i for a given wheel speed (the body velocity at the contact patch is fixed for the step).
	auto EvalTyre = [&](int32 i, float WheelOmega, float& OutSlipRatio, float& OutSlipAngleRad) -> FDVKTireForces
	{
		const FDVKTireSettings& Ts = D.GetTireForWheel(i);
		const FDVKAxleSuspensionSettings& Susp = D.GetSuspensionForWheel(i);
		const FWheelWork& K = WW[i];
		const float SurfaceSpeed = WheelOmega * K.Radius;
		const float SlipRatioDen = FMath::Max(FMath::Abs(K.Vlong), LowSpeedSlipVelocity);
		if (Ts.Model == EDVKTireModel::Original)
		{
			// Slip definitions of the reference: the reference speed is floored at 1 m/s. For the slip ratio it is floored at
			// LowSpeedSlipVelocity here (see the property) so that a nearly stopped car does not make the wheels oscillate.
			const float SlipAngleDen = FMath::Max(FMath::Abs(K.Vlong), 1.f);
			const float SlipAngleDeg = FMath::RadiansToDegrees(FMath::Atan(K.Vlat / SlipAngleDen));
			const float SlipRatioOriginal = (SurfaceSpeed - K.Vlong) / SlipRatioDen;
			OutSlipRatio = FMath::Clamp(SlipRatioOriginal, -3.f, 3.f);
			OutSlipAngleRad = FMath::DegreesToRadians(SlipAngleDeg);
			return FDVKTireModel::ComputeOriginal(Ts, Wheels[i].LoadN, SlipRatioOriginal, SlipAngleDeg, Susp.CamberDeg, K.GripScale);
		}
		OutSlipRatio = FMath::Clamp((SurfaceSpeed - K.Vlong) / SlipRatioDen, -1.5f, 1.5f);
		OutSlipAngleRad = FMath::Atan2(K.Vlat, SlipRatioDen);
		return FDVKTireModel::Compute(Ts, Wheels[i].LoadN, OutSlipRatio, OutSlipAngleRad, 0.f, K.GripScale);
	};

	// Pass 1: steering, brakes, contact velocities.
	for (int32 i = 0; i < 4; ++i)
	{
		const FDVKWheelSetup& WS = D.GetWheel(i);
		const FDVKAxleSuspensionSettings& Susp = D.GetSuspensionForWheel(i);
		FDVKWheelState& W = Wheels[i];
		FWheelWork& K = WW[i];
		K.Radius = WS.RadiusCm / 100.f;
		K.Inertia = FMath::Max(0.5f * WS.MassKg * K.Radius * K.Radius * 1.6f, 0.2f);
		// With the clutch closed the engine turns with the wheels (its speed is the wheel speed times the gear ratio, see above), and the
		// game integrates its inertia in the same chain (dL/dt = engine torque - clutch torque): reflected through the gearbox it is added to
		// the driven wheels. Without it the wheels answered a change of engine torque 10 to 20 times too fast in the low gears, and the rev
		// limiter cut made the wheel speed bounce from one frame to the next, at a rate that depended on the frame time.
		if ((i < 2) ? bFrontDriven : bRearDriven)
		{
			const int32 DrivenWheels = (bFrontDriven ? 2 : 0) + (bRearDriven ? 2 : 0);
			const float EngineLock = Saturate((SpeedKph - G.ClutchFullLockKph) / FMath::Max(G.ClutchFullLockKph, 1.f));
			K.Inertia += E.InertiaKgM2 * Ratio * Ratio * G.Efficiency * ClutchLock * EngineLock / FMath::Max(DrivenWheels, 1);
		}

		// Brake torque for this wheel
		const float AxleBias = (i < 2) ? Br.FrontBias : (1.f - Br.FrontBias);
		K.BrakeTorque = FMath::Max(Brake, EscPressure[i]) * Br.MaxBrakeTorqueNm * AxleBias * 0.5f;
		if (i >= 2 && HandbrakeInput > 0.f)
		{
			K.HandbrakeTorqueOnly = HandbrakeInput * Br.HandbrakeTorqueNm;
		}

		// Steering of the front wheels (with a little Ackermann)
		float Steer = 0.f;
		if (i < 2)
		{
			const float Sign = (i == 0) ? -1.f : 1.f; // left wheel is the inner one when steering left
			const float Ack = 1.f + Sign * FMath::Sign(SteerAngleRad) * St.Ackermann * 0.15f * FMath::Abs(SteerAngleRad);
			Steer = SteerAngleRad * Ack + FMath::DegreesToRadians(Susp.ToeDeg) * (i == 0 ? 1.f : -1.f);
		}
		else
		{
			Steer = FMath::DegreesToRadians(Susp.ToeDeg) * (i == 2 ? 1.f : -1.f);
		}
		W.SteerAngleRad = Steer;

		if (!W.bGrounded)
		{
			// Free spinning in the air
			float Omega = W.AngularVelocity + WheelDriveTorque[i] / K.Inertia * Dt;
			const float Dec = K.BrakeTorque / K.Inertia * Dt;
			Omega = FMath::Abs(Omega) <= Dec ? 0.f : Omega - FMath::Sign(Omega) * Dec;
			W.AngularVelocity = Omega * (1.f - 0.2f * Dt);
			AbsScale[i] = 1.f;
			W.SlipRatio = 0.f;
			W.SlipAngleRad = 0.f;
			W.Fx = W.Fy = 0.f;
			W.TemperatureC = FMath::Max(Th.AmbientC, W.TemperatureC - (W.TemperatureC - Th.AmbientC) * Th.CoolRate * Dt);
			W.TemperatureState = FDVKTireModel::TemperatureState(Th, W.TemperatureC);
			continue;
		}

		K.bActive = true;
		K.WheelFwd = Fwd.RotateAngleAxis(FMath::RadiansToDegrees(Steer), Up);
		K.WheelRight = FVector::CrossProduct(Up, K.WheelFwd);
		const FVector ContactVel = Body.GetPhysicsLinearVelocityAtPoint(W.ContactPoint) / 100.f;
		K.Vlong = FVector::DotProduct(ContactVel, K.WheelFwd);
		K.Vlat = FVector::DotProduct(ContactVel, K.WheelRight);

		// ABS ("Simple" mode of the reference): when the braking slip of a wheel passes the slip of the friction peak plus the offset of the
		// car (the reference's minSlipOffset), the pedal pressure of THAT wheel drops to ABSPressureRatio (0.25) times the grip of the surface
		// (0.9 when there is none). The reference switches on and off at every physics step; the slip it reacts to is from the previous step,
		// so here the switch goes through a first-order filter whose rate is limited to keep the loop (brake torque -> wheel speed ->
		// slip -> brake torque) below a gain of 0.4 whatever the frame time. Without the limit the force chattered with the frame rate.
		{
			const FDVKTireSettings& AbsTyre = D.GetTireForWheel(i);
			float PeakSlip = AbsTyre.PeakSlipRatio, AdhesionSlip = 0.f;
			if (AbsTyre.Model == EDVKTireModel::Original && AbsTyre.OriginalCache.bValid)
			{
				PeakSlip = static_cast<float>(AbsTyre.OriginalCache.LonPeak.X);
				AdhesionSlip = static_cast<float>(AbsTyre.OriginalCache.LonAdhesion.X);
			}
			const float Threshold = FMath::Max(AdhesionSlip, PeakSlip + Br.ABSMinSlipRatio);
			const float Band = FMath::Max(0.25f * Threshold, 0.01f);
			float AbsTarget = 1.f, FilterRate = 1.f;
			if (Br.bABS && PlayerOptions.bABS && Brake > 0.1f && K.BrakeTorque > 0.f)
			{
				const float Released = Br.ABSPressureRatio * 0.9f * FMath::Max(W.SurfaceGrip, 0.1f);
				AbsTarget = 1.f - (1.f - Released) * Saturate((-W.SlipRatio - Threshold) / Band + 0.5f);
				const float LoopGain = K.BrakeTorque * K.Radius * Dt / (FMath::Max(FMath::Abs(K.Vlong), LowSpeedSlipVelocity) * Band * K.Inertia);
				FilterRate = FMath::Min(Dt * 15.f, 0.4f / FMath::Max(LoopGain, KINDA_SMALL_NUMBER));
			}
			AbsScale[i] += (AbsTarget - AbsScale[i]) * Saturate(FilterRate);
			K.BrakeTorque *= AbsScale[i];
			K.BrakeTorque += K.HandbrakeTorqueOnly;
			W.BrakeTorqueNm = K.BrakeTorque;
			W.AbsRelease = 1.f - AbsScale[i];
			bAbsActive |= AbsScale[i] < 0.9f;
		}

		K.GripScale = FDVKTireModel::TemperatureGripMultiplier(Th, W.TemperatureC) * W.SurfaceGrip;
		K.GripScale *= D.GetTireForWheel(i).GripMultiplier;
		const float TireWidthM = WS.WidthCm / 100.f;
		if (TireWidthM > 0.2f) K.GripScale *= FMath::Clamp(5.f * TireWidthM, 1.f, 1.5f);
		if (bNitroActive) K.GripScale += 0.1f;
		if (D.Balance.bArcadeMode && D.Balance.GripVsDriftAngleCurve && SpeedKph < 70.f)
		{
			const float AngleNorm = Saturate((FMath::Abs(RearAxleSlipRad) - 0.2f) / 0.8f);
			K.GripScale *= FMath::Max(0.2f, 1.f + D.Balance.GripVsDriftAngleCurve->GetFloatValue(AngleNorm));
		}
		K.Omega = W.AngularVelocity;
	}

	// Pass 2: wheel speeds. A tyre is stiff (the longitudinal force goes from zero to its peak within a few percent of slip),
	// a limited-slip differential is stiff too, and the wheel is light: an explicit step of one frame overshoots, so wheel
	// speed and force (or the two wheels of an axle) alternate every frame and the net traction collapses. Each substep
	// (at most 1/240 s) linearises the tyre force and the differential coupling around the current speeds and solves the
	// torque balance of both wheels of an axle for the end of the substep, which is stable for any length; the substeps
	// follow the tyre curve closely enough that a wheel does not jump over its stiff region.
	const int32 SubSteps = FMath::Clamp(FMath::CeilToInt(Dt * 240.f), 1, 8);
	const float SubDt = Dt / SubSteps;
	for (int32 Sub = 0; Sub < SubSteps; ++Sub)
	{
		float TyreForce[4] = { 0, 0, 0, 0 };  // longitudinal force at the start of the substep
		float TyreTorqueSlope[4] = { 0, 0, 0, 0 }; // d(tyre torque)/d(wheel speed), Nm per rad/s
		for (int32 i = 0; i < 4; ++i)
		{
			if (!WW[i].bActive) continue;
			float SlipScratch = 0.f, AngleScratch = 0.f;
			const float ProbeOmega = 1.f; // rad/s
			TyreForce[i] = EvalTyre(i, WW[i].Omega, SlipScratch, AngleScratch).Fx;
			const float Slope = (EvalTyre(i, WW[i].Omega + ProbeOmega, SlipScratch, AngleScratch).Fx - TyreForce[i]) / ProbeOmega; // N per rad/s
			TyreTorqueSlope[i] = FMath::Max(Slope, 0.f) * WW[i].Radius;
		}

		for (int32 Axle = 0; Axle < 2; ++Axle)
		{
			const int32 L = Axle * 2, R = L + 1;
			FWheelWork& KL = WW[L];
			FWheelWork& KR = WW[R];
			const float aL = KL.Inertia / SubDt, aR = KR.Inertia / SubDt;
			float DeltaL = 0.f, DeltaR = 0.f;

			// Differential coupling at the current speeds, and its slope.
			float Coupling = 0.f, CouplingSlope = 0.f;
			if (AxleCouplingMagnitude[Axle] > 0.f)
			{
				const float Direction = FMath::Tanh((KL.Omega - KR.Omega) * 0.5f); // smooth sign
				const float Raw = Direction * AxleCouplingMagnitude[Axle];
				Coupling = FMath::Clamp(Raw, -AxleCouplingLimit[Axle], AxleCouplingLimit[Axle]);
				CouplingSlope = FMath::Abs(Raw) < AxleCouplingLimit[Axle] ? 0.5f * (1.f - Direction * Direction) * AxleCouplingMagnitude[Axle] : 0.f;
			}
			const float DriveL = AxleTorque[Axle] * 0.5f - Coupling;
			const float DriveR = AxleTorque[Axle] * 0.5f + Coupling;

			if (KL.bActive && KR.bActive)
			{
				const float sL = aL + TyreTorqueSlope[L], sR = aR + TyreTorqueSlope[R];
				const float bL = DriveL - TyreForce[L] * KL.Radius;
				const float bR = DriveR - TyreForce[R] * KR.Radius;
				const float Det = sL * sR + CouplingSlope * (sL + sR);
				DeltaL = (bL * (sR + CouplingSlope) + CouplingSlope * bR) / Det;
				DeltaR = (bR * (sL + CouplingSlope) + CouplingSlope * bL) / Det;
			}
			else
			{
				if (KL.bActive) DeltaL = (DriveL - TyreForce[L] * KL.Radius) / (aL + TyreTorqueSlope[L]);
				if (KR.bActive) DeltaR = (DriveR - TyreForce[R] * KR.Radius) / (aR + TyreTorqueSlope[R]);
			}
			for (int32 k = 0; k < 2; ++k)
			{
				FWheelWork& K = WW[L + k];
				if (!K.bActive) continue;
				float OmegaNext = K.Omega + (k == 0 ? DeltaL : DeltaR);
				const float BrakeDecel = K.BrakeTorque / K.Inertia * SubDt;
				K.Omega = FMath::Abs(OmegaNext) <= BrakeDecel ? 0.f : OmegaNext - FMath::Sign(OmegaNext) * BrakeDecel;
			}
		}

		// The force on the body is the one at the end of each substep, averaged over the frame.
		for (int32 i = 0; i < 4; ++i)
		{
			FWheelWork& K = WW[i];
			if (!K.bActive) continue;
			const FDVKTireForces TF = EvalTyre(i, K.Omega, K.SlipRatioEnd, K.SlipAngleEnd);
			K.SumFx += TF.Fx;
			K.SumFy += TF.Fy;
		}
	}

	// Pass 3: apply the forces to the body, heat the tyres.
	for (int32 i = 0; i < 4; ++i)
	{
		FWheelWork& K = WW[i];
		if (!K.bActive) continue;
		const FDVKTireSettings& Ts = D.GetTireForWheel(i);
		const FDVKAxleSuspensionSettings& Susp = D.GetSuspensionForWheel(i);
		FDVKWheelState& W = Wheels[i];

		W.SlipRatio = K.SlipRatioEnd;
		W.SlipAngleRad = K.SlipAngleEnd;
		W.Fx = K.SumFx / SubSteps;
		W.Fy = -K.SumFy / SubSteps; // lateral force opposes the sideways velocity

		// Camber thrust toward the inside of the turn for negative camber.
		const float CamberRad = FMath::DegreesToRadians(Susp.CamberDeg);
		const float SideToCentre = (i % 2 == 0) ? 1.f : -1.f; // left wheel pushes toward +Right
		if (Ts.Model != EDVKTireModel::Original) // the Original model applies its own camber factor
		{
			W.Fy += W.LoadN * Ts.CamberThrust * (-CamberRad) * SideToCentre * K.GripScale * 0.15f;
		}

		FVector Force = K.WheelFwd * W.Fx + K.WheelRight * W.Fy;
		Force -= FVector::DotProduct(Force, W.ContactNormal) * W.ContactNormal;
		const FVector ApplyPoint = FMath::Lerp(W.ContactPoint, Mount[i], ForceApplicationHeight);
		Body.AddForceAtLocation(Force * NToUE, ApplyPoint);

		W.AngularVelocity = K.Omega;

		// Tyre temperature: heat from sliding power, cooling with speed.
		const float SlidePower = FMath::Abs(W.Fx * (K.Omega * K.Radius - K.Vlong)) + FMath::Abs(W.Fy * K.Vlat);
		const float Heat = SlidePower * Th.HeatPerJoule * Dt;
		const float Cool = (W.TemperatureC - Th.AmbientC) * (Th.CoolRate + Th.CoolRatePerMps * SpeedMps) * Dt;
		W.TemperatureC = FMath::Clamp(W.TemperatureC + Heat - Cool, Th.AmbientC, Th.MaxTemperatureC);
		W.TemperatureState = FDVKTireModel::TemperatureState(Th, W.TemperatureC);

		if (bDebugDraw)
		{
			DrawDebugLine(World, W.ContactPoint, W.ContactPoint + Force * 0.005f, FColor::Yellow, false, 0.f, 0, 2.f);
			DrawDebugPoint(World, W.ContactPoint, 8.f, FColor::Green, false, 0.f);
		}
	}

	// ------------------------------------------------------------------------------------------
	// Steering feedback: self-aligning torque of the front tyres about their steering axes. The lateral force acts behind the
	// wheel centre by the trail (mechanical, from the caster, plus pneumatic, which fades as the tyre saturates), so it
	// pulls the wheels back toward the centre, and lightens at the limit of grip.
	// ------------------------------------------------------------------------------------------
	{
		const FDVKFeedbackSettings& Fb = St.Feedback;
		float SelfAligning = 0.f;
		for (int32 i = 0; i < 2; ++i)
		{
			const FDVKWheelState& W = Wheels[i];
			if (!W.bGrounded) continue;
			const float AlphaDeg = FMath::Abs(FMath::RadiansToDegrees(W.SlipAngleRad));
			const float Trail = D.GetWheel(i).RadiusCm / 100.f * FMath::Tan(FMath::DegreesToRadians(St.CasterAngleDeg))
				+ Fb.PneumaticTrailM * Saturate(1.f - AlphaDeg / FMath::Max(Fb.PneumaticSaturationDeg, 1.f));
			SelfAligning -= W.Fy * Trail;
		}
		FeedbackFiltered += (SelfAligning - FeedbackFiltered) * (1.f - FMath::Exp(-2.f * PI * Fb.ForceCutoffHz * Dt));
		Telemetry.SelfAligningTorqueNm = FeedbackFiltered;
		Telemetry.SteeringFeedback = FMath::Clamp(FeedbackFiltered * Fb.SelfAligningScale * Fb.ForceScale / FMath::Max(Fb.FullScaleNm * D.MassKg / 1250.f, 1.f), -1.f, 1.f);
	}

	// ------------------------------------------------------------------------------------------
	// Yaw assists
	// ------------------------------------------------------------------------------------------
	float YawTorqueNm = 0.f;
	if (D.Aids.DriftAssistGain > 0.f && SpeedMps > 6.f && Throttle > 0.2f)
	{
		const float Mag = FMath::Abs(BodySlipRad);
		const float In = Saturate((Mag - FMath::DegreesToRadians(8.f)) / FMath::DegreesToRadians(12.f));
		const float Out = 1.f - Saturate((Mag - (MaxSlipRad - FMath::DegreesToRadians(15.f))) / FMath::DegreesToRadians(15.f));
		YawTorqueNm += -FMath::Sign(BodySlipRad) * D.Aids.DriftAssistGain * Throttle * In * Out * D.Aids.AssistMaxTorqueNm;
	}
	if (D.Aids.SlipAssistGain > 0.f && FMath::Abs(BodySlipRad) > MaxSlipRad)
	{
		YawTorqueNm += FMath::Sign(BodySlipRad) * D.Aids.SlipAssistGain * D.Aids.AssistMaxTorqueNm
			* Saturate((FMath::Abs(BodySlipRad) - MaxSlipRad) / FMath::DegreesToRadians(10.f));
	}
	if (D.Aids.bStabilityControl && SpeedMps > 8.f)
	{
		const float Desired = ForwardSpeed * SteerAngleRad / FMath::Max(WheelbaseM, 0.5f);
		const bool bSameDir = Desired * YawRate > 0.f;
		const float Over = FMath::Abs(YawRate) - FMath::Abs(Desired);
		if (bSameDir && Over > D.Aids.OversteerMinRate)
		{
			YawTorqueNm -= FMath::Sign(YawRate) * D.Aids.StabilityMaxCorrectionTorqueNm
				* Saturate((Over - D.Aids.OversteerMinRate) / FMath::Max(D.Aids.OversteerMaxRate - D.Aids.OversteerMinRate, 0.01f));
		}
		else if (-Over > D.Aids.UndersteerMinRate)
		{
			YawTorqueNm += FMath::Sign(Desired) * D.Aids.StabilityMaxCorrectionTorqueNm * 0.5f
				* Saturate((-Over - D.Aids.UndersteerMinRate) / FMath::Max(D.Aids.UndersteerMaxRate - D.Aids.UndersteerMinRate, 0.01f));
		}
	}
	if (!FMath::IsNearlyZero(YawTorqueNm))
	{
		Body.AddTorqueInRadians(Up * YawTorqueNm * NmToUE);
	}

	// ------------------------------------------------------------------------------------------
	// Telemetry
	// ------------------------------------------------------------------------------------------
	Telemetry.SpeedKph = SpeedKph;
	Telemetry.EngineRpm = EngineRpm;
	Telemetry.EngineTorqueNm = EngineTorque;
	Telemetry.ClutchTorqueNm = ClutchTorque;
	Telemetry.ClutchEngagement = ClutchLock;
	Telemetry.PowerKw = EngineTorque * (EngineRpm * 2.f * PI / 60.f) / 1000.f;
	Telemetry.TurboBoost = TurboBoost;
	Telemetry.NitroRemaining = NitroPercent / 100.f;
	Telemetry.Gear = Gear;
	Telemetry.DriftAngleDeg = FMath::RadiansToDegrees(BodySlipRad);
	Telemetry.RearAxleDriftAngleDeg = FMath::RadiansToDegrees(RearAxleSlipRad);
	Telemetry.RearWheelLateralSpeedSum = RearWheelLateralSpeedSum;
	Telemetry.YawRate = YawRate;
	Telemetry.bTractionControlActive = bTcsActive;
	Telemetry.bABSActive = bAbsActive;
	Telemetry.GameEscActivity = EscMax;
}
