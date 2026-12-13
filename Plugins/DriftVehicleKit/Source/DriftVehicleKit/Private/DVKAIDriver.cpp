#include "DVKAIDriver.h"

#include "DVKTireModel.h"
#include "DVKVehicleComponent.h"
#include "DVKVehicleDataAsset.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SplineComponent.h"
#include "GameFramework/Actor.h"

namespace
{
	/** Radius (cm) of the circle through three points seen from above; very large when they are aligned. */
	float CircleRadius(const FVector& A, const FVector& B, const FVector& C)
	{
		const FVector2D AB(B.X - A.X, B.Y - A.Y), AC(C.X - A.X, C.Y - A.Y);
		const double Cross = FMath::Abs(AB.X * AC.Y - AB.Y * AC.X);
		if (Cross < 1.0) return 1e5f;
		const double Product = AB.Size() * FVector2D(C.X - B.X, C.Y - B.Y).Size() * AC.Size();
		return static_cast<float>(FMath::Clamp(Product / (2.0 * Cross), 100.0, 1e5));
	}

	float SignedAngleDeg(const FVector& From, const FVector& To)
	{
		const double Cross = From.X * To.Y - From.Y * To.X; // positive when To is to the right of From (Unreal: +Y is right)
		const double Dot = From.X * To.X + From.Y * To.Y;
		return static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Cross, Dot)));
	}
}

UDVKAIDriverComponent::UDVKAIDriverComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UDVKAIDriverComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!Vehicle && GetOwner()) Vehicle = GetOwner()->FindComponentByClass<UDVKVehicleComponent>();
	if (Vehicle)
	{
		// The driver commands a steering angle, not a stick: the pad steering aid would limit it.
		if (bApplyToVehicle) Vehicle->bSteeringWheelInput = true;
		if (Vehicle->VehicleData)
		{
			const FDVKTireSettings& Tyre = Vehicle->VehicleData->FrontTire;
			if (Tyre.Model == EDVKTireModel::Original)
			{
				if (!Tyre.OriginalCache.bValid) FDVKTireModel::BuildOriginalCache(Tyre);
				// The lateral friction at the peak of the tyre curve is 1.05 to 1.2; the whole car holds 0.86 to 0.92 g in a corner (load
				// transfer, combined slip, load sensitivity), measured with the cornering test of the plugin. Hence the 0.9 and the cap.
				if (Tyre.OriginalCache.LatPeak.Y > 0.3) Mu = 0.9f * FMath::Min(static_cast<float>(Tyre.OriginalCache.LatPeak.Y), 1.f);
			}
			else
			{
				Mu = 0.9f * FMath::Clamp(Tyre.PeakFriction, 0.5f, 1.f);
			}
		}
	}
}

void UDVKAIDriverComponent::SetPath(const TArray<FVector>& InPoints, bool bClosed, float StepCm)
{
	Points.Reset(); Cumulative.Reset(); Length = 0.f; bHavePos = false;
	bLoop = bClosed;
	if (InPoints.Num() < 2) return;
	StepCm = FMath::Max(StepCm, 20.f);

	// Resample the polyline every StepCm (the closing segment is part of it for a closed path).
	TArray<FVector> Poly = InPoints;
	if (bClosed) Poly.Add(InPoints[0]);
	float Total = 0.f;
	for (int32 i = 1; i < Poly.Num(); ++i) Total += FVector::Dist(Poly[i - 1], Poly[i]);
	const int32 Count = FMath::Max(4, FMath::RoundToInt(Total / StepCm));
	const float Step = Total / Count;
	int32 Seg = 1;
	float SegStart = 0.f;
	float SegLen = FVector::Dist(Poly[0], Poly[1]);
	const int32 Last = bClosed ? Count : Count + 1;
	for (int32 k = 0; k < Last; ++k)
	{
		const float Target = k * Step;
		while (Seg < Poly.Num() - 1 && Target > SegStart + SegLen)
		{
			SegStart += SegLen; ++Seg; SegLen = FVector::Dist(Poly[Seg - 1], Poly[Seg]);
		}
		const float T = SegLen > KINDA_SMALL_NUMBER ? FMath::Clamp((Target - SegStart) / SegLen, 0.f, 1.f) : 0.f;
		Points.Add(FMath::Lerp(Poly[Seg - 1], Poly[Seg], T));
		Cumulative.Add(Target);
	}
	Length = Total;
}

void UDVKAIDriverComponent::SetPathFromSpline(USplineComponent* Spline, float StepCm)
{
	if (!Spline) return;
	TArray<FVector> Pts;
	const float SplineLength = Spline->GetSplineLength();
	const int32 N = FMath::Max(4, FMath::CeilToInt(SplineLength / FMath::Max(StepCm, 20.f)));
	const bool bClosed = Spline->IsClosedLoop();
	for (int32 i = 0; i < (bClosed ? N : N + 1); ++i)
	{
		Pts.Add(Spline->GetLocationAtDistanceAlongSpline(SplineLength * i / N, ESplineCoordinateSpace::World));
	}
	SetPath(Pts, bClosed, StepCm);
}

float UDVKAIDriverComponent::Wrap(float S) const
{
	if (Length <= 0.f) return 0.f;
	if (bLoop)
	{
		S = FMath::Fmod(S, Length);
		return S < 0.f ? S + Length : S;
	}
	return FMath::Clamp(S, 0.f, Cumulative.Last());
}

FVector UDVKAIDriverComponent::PointAt(float S) const
{
	if (Points.Num() < 2) return FVector::ZeroVector;
	S = Wrap(S);
	const float Step = Length / (bLoop ? Points.Num() : Points.Num() - 1);
	const int32 I = FMath::Clamp(FMath::FloorToInt(S / Step), 0, Points.Num() - 1);
	const int32 J = bLoop ? (I + 1) % Points.Num() : FMath::Min(I + 1, Points.Num() - 1);
	const float T = FMath::Clamp((S - I * Step) / Step, 0.f, 1.f);
	return FMath::Lerp(Points[I], Points[J], T);
}

FVector UDVKAIDriverComponent::GetPathPoint(float PositionCm) const { return PointAt(PositionCm); }

FVector UDVKAIDriverComponent::TangentAt(float S) const
{
	const FVector D = PointAt(S + 60.f) - PointAt(S - 60.f);
	return D.GetSafeNormal();
}

float UDVKAIDriverComponent::LocalRadius(float S) const
{
	constexpr float Delta = 800.f; // wide enough to ignore the corners of a coarse polyline
	return CircleRadius(PointAt(S - Delta), PointAt(S), PointAt(S + Delta));
}

float UDVKAIDriverComponent::Nearest(const FVector& Pos, float Around, float Window) const
{
	const int32 N = Points.Num();
	const float Step = Length / (bLoop ? N : N - 1);
	int32 First = 0, Count = N;
	if (bHavePos)
	{
		const int32 Half = FMath::CeilToInt(Window / Step);
		First = FMath::FloorToInt(Around / Step) - Half;
		Count = 2 * Half + 1;
	}
	float BestDist = TNumericLimits<float>::Max(), BestS = Around;
	for (int32 k = 0; k < Count; ++k)
	{
		int32 I = First + k;
		if (bLoop) I = ((I % N) + N) % N; else if (I < 0 || I >= N) continue;
		const float D = FVector::DistSquared2D(Points[I], Pos);
		if (D < BestDist) { BestDist = D; BestS = I * Step; }
	}
	// Refine on the two segments around the best point.
	float RefinedS = BestS, RefinedDist = BestDist;
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		const float S0 = BestS, S1 = BestS + Side * Step;
		const FVector A = PointAt(S0), B = PointAt(S1);
		const FVector AB = B - A;
		const float Len2 = AB.SizeSquared2D();
		if (Len2 < KINDA_SMALL_NUMBER) continue;
		const float T = FMath::Clamp(((Pos.X - A.X) * AB.X + (Pos.Y - A.Y) * AB.Y) / Len2, 0.f, 1.f);
		const float D = FVector::DistSquared2D(A + AB * T, Pos);
		if (D < RefinedDist) { RefinedDist = D; RefinedS = S0 + Side * Step * T; }
	}
	return Wrap(RefinedS);
}

void UDVKAIDriverComponent::PlaceOnPath(float PositionCm, float HeightCm)
{
	AActor* Owner = GetOwner();
	if (!Owner || !HasPath()) return;
	const FVector P = PointAt(PositionCm) + FVector(0.f, 0.f, HeightCm);
	const FVector T = TangentAt(PositionCm);
	Owner->SetActorLocationAndRotation(P, FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(T.Y, T.X)), 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	if (UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Owner->GetRootComponent()))
	{
		Root->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Root->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	}
	PathPos = Wrap(PositionCm); bHavePos = true; PrevPathPos = PathPos;
	PrevThrottle = PrevBrake = 0.f; StuckTime = 0.f;
}

void UDVKAIDriverComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bActive || DeltaTime <= KINDA_SMALL_NUMBER) return;
	Step(FMath::Min(DeltaTime, 1.f / 20.f));
}

void UDVKAIDriverComponent::Step(float Dt)
{
	AActor* Owner = GetOwner();
	if (!Owner || !HasPath()) return;
	UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Owner->GetRootComponent());
	if (!Body) return;

	const FVector Pos = Owner->GetActorLocation();
	const FVector Fwd = Owner->GetActorForwardVector().GetSafeNormal2D();
	const float SpeedKph = FVector::DotProduct(Body->GetPhysicsLinearVelocity(), Fwd) * 0.036f; // signed, cm/s -> km/h
	const float Speed = FMath::Abs(SpeedKph);

	// Where the car is on the path, and how far it has gone (wrap-aware).
	const float S = Nearest(Pos, PathPos, FMath::Max(3000.f, Speed * 40.f));
	float Delta = S - PrevPathPos;
	if (bLoop) { if (Delta < -Length * 0.5f) Delta += Length; else if (Delta > Length * 0.5f) Delta -= Length; }
	DistanceDrivenCm += Delta;
	PathPos = S; PrevPathPos = S; bHavePos = true;

	const FVector Tangent = TangentAt(S);
	const FVector Right(-Tangent.Y, Tangent.X, 0.f);
	const float LateralError = FVector::DotProduct(Pos - PointAt(S), Right);

	// Look-ahead distance: the reference's L = 1.4 * Base * (1 + 2.8 * min(1, v / 200 km/h)).
	const float L = 1.4f * Settings.SteeringPredictionBaseCm * (1.f + 2.8f * FMath::Min(1.f, Speed / 200.f));

	// Target speed. The path is sampled from here to three look-ahead distances; a corner of radius R can be taken at
	// sqrt(a * R) (a = share of the lateral grip the driver uses), and the speed allowed here is the one from which the driver can still
	// brake down to that speed in the distance left. (The reference's formula is not physical, see FDVKAIDriverSettings::GripUsage.)
	const float LateralAccel = FMath::Max(0.1f, Settings.GripUsage) * Mu * 981.f;           // cm/s^2
	const float BrakeAccel = FMath::Max(0.1f, Settings.PlannedBrakingG) * 981.f;           // cm/s^2
	const float Horizon = FMath::Max(3.f * L, 4000.f);
	const float LimitCms = Settings.SpeedLimitKph / 0.036f;
	float AllowedCms = LimitCms;
	float RadiusMin = 1e5f;
	// Deceleration needed to be at the speed of each corner ahead when the car gets there (with 3 m to spare): the pedal that holds the
	// planned braking line. The proportional pedal below alone follows the line late by a constant over-speed, which at 150 km/h put the
	// cars into the first corner 15 % too fast.
	const float SpeedCms = Speed / 0.036f;
	float RequiredDecel = 0.f;
	// The scan reaches as far as the car needs to stop from its speed, not only three look-ahead distances.
	const float StopDistance = SpeedCms * SpeedCms / (2.f * BrakeAccel) * 1.2f + 2000.f;
	for (float D = 0.f; D <= FMath::Max(Horizon, StopDistance); D += 400.f)
	{
		const float R = LocalRadius(S + D);
		if (D <= 2.f * L) RadiusMin = FMath::Min(RadiusMin, R);
		const float CornerCms = FMath::Sqrt(LateralAccel * R);
		AllowedCms = FMath::Min(AllowedCms, FMath::Sqrt(CornerCms * CornerCms + 2.f * BrakeAccel * D));
		if (SpeedCms > CornerCms) RequiredDecel = FMath::Max(RequiredDecel, (SpeedCms * SpeedCms - CornerCms * CornerCms) / (2.f * FMath::Max(D - 300.f, 150.f)));
	}
	float TargetKph = FMath::Min(Settings.SpeedLimitKph, AllowedCms * 0.036f);
	// Drifting away from the line (the car understeers or the grip is lower than assumed): slow down until it comes back.
	TargetKph *= 1.f - 0.5f * FMath::Clamp((FMath::Abs(LateralError) - 150.f) / 400.f, 0.f, 1.f);

	// Pedals as in the reference: the brake follows the over-speed, the throttle is what the brake leaves.
	const float OverSpeed = TargetKph > 1.f ? Speed / TargetKph : 1.f;
	const float BrakeDemand = FMath::Clamp((OverSpeed - 1.f) * Settings.OverSpeedBrakeGain, 0.f, 1.f);
	const bool bInCorner = RadiusMin < 5500.f;
	// A pedal of 1 stops a car at about 1.1 times its lateral grip (measured: 0.95 to 1.05 g for grip 0.9).
	const float BrakeFeedForward = FMath::Clamp(RequiredDecel / (1.1f * FMath::Max(Mu, 0.3f) * 981.f), 0.f, 1.f);
	float Throttle = FMath::Clamp(FMath::Min(1.f - (bInCorner ? 1.5f : 1.2f) * BrakeDemand, 1.f - 3.f * BrakeFeedForward), 0.f, 1.f);
	float Brake = FMath::Max(BrakeDemand, BrakeFeedForward);
	// In a corner the throttle ramps down over the last 12 % below the target speed (the reference's pedal stays at full throttle up to the
	// target and then drops): the car that reaches its corner speed with the power on has no grip left for the lateral force and its
	// rear steps out (the powerful rear-drive cars spun at the exit of the first corner).
	if (TargetKph < 0.85f * Settings.SpeedLimitKph) Throttle = FMath::Min(Throttle, FMath::Clamp((TargetKph - Speed) / (0.12f * FMath::Max(TargetKph, 1.f)) + 0.12f, 0.f, 1.f));
	// A stopped car must not brake: the automatic gearbox would take it for the driver wanting reverse.
	if (Speed < 5.f) Brake = 0.f;
	// Sliding (body angle over 5 deg, e.g. the rear stepping out when the throttle goes back on at the exit of a corner): lift, as a driver
	// who does not want to spin would. Ours; the reference's grip driver has no such rule and relies on the stability control of the car.
	if (Vehicle)
	{
		const float Slide = FMath::Abs(Vehicle->GetTelemetry().DriftAngleDeg);
		Throttle *= 1.f - 0.8f * FMath::Clamp((Slide - 5.f) / 10.f, 0.f, 1.f);
	}
	if (Vehicle)
	{
		// Threshold braking: let go of the pedal when a wheel starts to lock (a car without ABS spins if its rear wheels lock), as the driver would.
		float WorstBrakeSlip = 0.f;
		for (int32 i = 0; i < 4; ++i)
		{
			const FDVKWheelState W = Vehicle->GetWheelState(i);
			if (W.bGrounded) WorstBrakeSlip = FMath::Max(WorstBrakeSlip, -W.SlipRatio);
		}
		Brake *= 1.f - FMath::Clamp((WorstBrakeSlip - 0.12f) / 0.12f, 0.f, 1.f);
	}

	// Steering: pursuit of two look-ahead points, their heading errors blended with more weight on the far one at speed.
	if (Settings.LineOffsetRangeCm > 0.f)
	{
		OffsetTimer -= Dt;
		if (OffsetTimer <= 0.f) { OffsetTimer = 0.1f; RandomOffset = FMath::FRandRange(-Settings.LineOffsetRangeCm, Settings.LineOffsetRangeCm); }
	}
	const float K = (RadiusMin < 1000.f ? 0.7f : 1.f) * (0.5f + FMath::Clamp((Speed - 20.f) / 130.f, 0.f, 1.f));
	auto HeadingError = [&](float Distance)
	{
		const float At = S + Distance;
		const FVector T2 = TangentAt(At);
		const FVector Target = PointAt(At) + FVector(-T2.Y, T2.X, 0.f) * RandomOffset;
		return SignedAngleDeg(Fwd, (Target - Pos).GetSafeNormal2D());
	};
	const float ErrNear = HeadingError(0.35f * L * K);
	const float ErrFar = HeadingError(L * K);
	const float W = 0.45f + 0.4f * FMath::Clamp((Speed - 50.f) / 100.f, 0.f, 1.f);
	const float Err = ErrNear + W * (ErrFar - ErrNear);
	const float LockDeg = (Vehicle && Vehicle->VehicleData) ? FMath::Max(Vehicle->VehicleData->Steering.MaxAngleDeg, 5.f) : 40.f;
	float Steer = FMath::Clamp(Err / LockDeg, -1.f, 1.f);
	if (SpeedKph < 0.f) Steer = 0.f;

	// The reference's first-order filter on the pedals (8 per second).
	const float Alpha = FMath::Min(1.f, 8.f * Dt);
	PrevThrottle += (Throttle - PrevThrottle) * Alpha;
	PrevBrake += (Brake - PrevBrake) * Alpha;

	// Stuck: a speed under 3 km/h for StuckTeleportSeconds puts the car back on the path. (Ours, not the reference's: so does a car that
	// has spun round and crawls with its nose more than 78 deg away from the path, which a driver would turn round, and the AI has no
	// reverse manoeuvre.)
	const bool bLost = FVector::DotProduct(Fwd, Tangent) < 0.2f && Speed < 30.f;
	StuckTime = (Speed < 3.f || bLost) ? StuckTime + Dt : 0.f;
	if (Settings.StuckTeleportSeconds > 0.f && StuckTime > Settings.StuckTeleportSeconds)
	{
		++StuckRecoveries;
		PlaceOnPath(S, 25.f + (Pos.Z - PointAt(S).Z));
	}

	Output.Throttle = PrevThrottle;
	Output.Brake = PrevBrake;
	Output.Steer = Steer;
	Output.TargetSpeedKph = TargetKph;
	Output.SpeedKph = SpeedKph;
	Output.CurveRadiusCm = RadiusMin;
	Output.LateralErrorCm = LateralError;
	Output.PathPositionCm = S;

	if (bApplyToVehicle && Vehicle)
	{
		Vehicle->SetThrottleInput(Output.Throttle);
		Vehicle->SetBrakeInput(Output.Brake);
		Vehicle->SetSteeringInput(Output.Steer);
		Vehicle->SetHandbrakeInput(0.f);
	}
}
