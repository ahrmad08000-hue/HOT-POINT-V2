#include "DVKCameraRig.h"
#include "GameFramework/Actor.h"
#include "Engine/DataTable.h"

UDVKCameraSettings::UDVKCameraSettings()
{
	// Values read from the reference's camera settings (see CAMERA_ET_SENSATIONS.md)
	Dynamic.DeltaAngleVehicleSpeedMultiplier = 0.0017f;
	Dynamic.FinalResultAngleMultiplier = 60.f;

	GoPro.AngularAimSpeed = 0.f; GoPro.AngularAimMin = 0.f; GoPro.AngularAimMax = 0.f;
	GoPro.SmoothLastVelAngleSpeed = 0.f; GoPro.SmoothLastVelAngleMinChangeValue = 0.f;
	GoPro.AccelerationPitchMinValue = 0.f; GoPro.AccelerationPitchMaxValue = 0.f; GoPro.AccelerationPitchFactor = 0.f;
	GoPro.AccelerationRollMinValue = -10.f; GoPro.AccelerationRollMaxValue = 10.f; GoPro.AccelerationRollFactor = 0.5f;
	GoPro.DeltaAngleMultiplier = 0.f; GoPro.DeltaAngleVehicleSpeedMultiplier = 0.f; GoPro.FinalResultAngleMultiplier = 0.f;

	AdditionalLengthBySpeed.EditorCurveData.AddKey(0.f, 0.f);
	AdditionalLengthBySpeed.EditorCurveData.AddKey(300.f, 75.f);
	IdleShakeBySpeed.EditorCurveData.AddKey(0.f, 1.f);
	IdleShakeBySpeed.EditorCurveData.AddKey(5.f, 0.f);
	RoadShakeBySpeed.EditorCurveData.AddKey(10.f, 0.f);
	RoadShakeBySpeed.EditorCurveData.AddKey(50.f, 1.f);
}

UDVKCameraRig::UDVKCameraRig()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UDVKCameraRig::BeginPlay()
{
	Super::BeginPlay();
	if (!Settings) Settings = NewObject<UDVKCameraSettings>(this);
	if (AActor* Owner = GetOwner())
	{
		PrevVelocity = Owner->GetVelocity();
		bHavePrevVelocity = true;
		SmoothedVelocityYaw = Owner->GetActorRotation().Yaw;
		bYawInit = true;
	}
}

void UDVKCameraRig::SetMode(EDVKCameraMode NewMode) { Mode = NewMode; }

void UDVKCameraRig::NextMode()
{
	const int32 Count = static_cast<int32>(EDVKCameraMode::GoPro) + 1;
	Mode = static_cast<EDVKCameraMode>((static_cast<int32>(Mode) + 1) % Count);
}

bool UDVKCameraRig::LoadMountsFromTable(UDataTable* Table, FName RowName)
{
	if (!Table) return false;
	if (const FDVKCameraMounts* Row = Table->FindRow<FDVKCameraMounts>(RowName, TEXT("DVKCameraRig")))
	{
		Mounts = *Row;
		return true;
	}
	return false;
}

bool UDVKCameraRig::IsCockpitMode() const { return Mode == EDVKCameraMode::Eyes || Mode == EDVKCameraMode::Dashboard; }

bool UDVKCameraRig::IsChaseMode() const
{
	return Mode == EDVKCameraMode::Back || Mode == EDVKCameraMode::BackStatic || Mode == EDVKCameraMode::FarBack || Mode == EDVKCameraMode::GoPro;
}

float UDVKCameraRig::ShakeAmount(float SpeedKph, bool bCockpit) const
{
	if (!bShakeEnabled || !Settings) return 0.f;
	float Amp = Settings->ShakeAmplitudeCm;
	float Factor = Settings->RoadShakeBySpeed.GetRichCurveConst()->Eval(SpeedKph);
	if (bCockpit) Factor += Settings->IdleShakeBySpeed.GetRichCurveConst()->Eval(SpeedKph);
	switch (State.Surface)
	{
	case EDVKSurfaceKind::Gravel: Factor *= Settings->GravelShakeFactor; break;
	case EDVKSurfaceKind::Grass: Factor *= Settings->GrassShakeFactor; break;
	case EDVKSurfaceKind::Dirt: Factor *= Settings->DirtShakeFactor; break;
	default: break;
	}
	switch (Mode)
	{
	case EDVKCameraMode::Roof: Amp *= Settings->RoofShakeFactor; break;
	case EDVKCameraMode::Bumper: Amp *= Settings->BumperShakeAmplitudeFactor; break;
	case EDVKCameraMode::SideSkirt: Amp *= Settings->SideSkirtShakeAmplitudeFactor; break;
	default: break;
	}
	if (IsChaseMode()) return 0.f;   // ChaseShakeFactorCurve is flat zero in the reference
	return Amp * Factor;
}

FVector UDVKCameraRig::ShakeOffset(float Amount) const
{
	if (Amount <= 0.f || !Settings) return FVector::ZeroVector;
	float Freq = Settings->ShakeFrequencyHz;
	switch (Mode)
	{
	case EDVKCameraMode::Hood: Freq *= Settings->HoodShakeFrequencyFactor; break;
	case EDVKCameraMode::Bumper: Freq *= Settings->BumperShakeFrequencyFactor; break;
	case EDVKCameraMode::SideSkirt: Freq *= Settings->SideSkirtShakeFrequencyFactor; break;
	default: Freq *= Settings->HoodShakeFrequencyFactor * 0.5f; break;
	}
	const float T = ShakeTime * Freq;
	return FVector(FMath::PerlinNoise1D(T), FMath::PerlinNoise1D(T + 37.1f), FMath::PerlinNoise1D(T + 91.7f)) * Amount;
}

void UDVKCameraRig::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(Dt, TickType, ThisTickFunction);
	Step(Dt);
}

void UDVKCameraRig::Step(float Dt)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Settings || Dt <= KINDA_SMALL_NUMBER) return;

	const FTransform VehTM = Owner->GetActorTransform();
	const FVector Vel = Owner->GetVelocity();                         // cm/s
	const float SpeedKph = State.SpeedKph > 0.f ? State.SpeedKph : Vel.Size() * 0.036f;
	const FDVKCameraMovement& Mv = (Mode == EDVKCameraMode::GoPro) ? Settings->GoPro : (bDynamicMovement ? Settings->Dynamic : Settings->Classic);
	ShakeTime += Dt;

	// acceleration in the car's axes (m/s^2)
	FVector LocalAcc(State.LongAccel, State.LatAccel, 0.f);
	if (State.LongAccel == 0.f && State.LatAccel == 0.f && bHavePrevVelocity)
		LocalAcc = VehTM.InverseTransformVectorNoScale((Vel - PrevVelocity) / Dt * 0.01f);
	PrevVelocity = Vel; bHavePrevVelocity = true;
	SmoothedLocalAccel = FMath::VInterpTo(SmoothedLocalAccel, LocalAcc, Dt, 6.f);
	PitchLean = FMath::FInterpTo(PitchLean, FMath::Clamp(SmoothedLocalAccel.X * Mv.AccelerationPitchFactor, Mv.AccelerationPitchMinValue, Mv.AccelerationPitchMaxValue), Dt, 4.f);
	RollLean = FMath::FInterpTo(RollLean, FMath::Clamp(-SmoothedLocalAccel.Y * Mv.AccelerationRollFactor, Mv.AccelerationRollMinValue, Mv.AccelerationRollMaxValue), Dt, 4.f);

	SmoothedSteer = FMath::FInterpTo(SmoothedSteer, State.Steering, Dt, Settings->InputInterpSpeed);
	SmoothedBrake = FMath::FInterpTo(SmoothedBrake, State.Brake, Dt, Settings->InputInterpSpeed * 0.5f);

	// the chase camera follows the direction of the velocity, smoothed (this is what makes it look into the slide)
	const float VehYaw = VehTM.Rotator().Yaw;
	if (!bYawInit) { SmoothedVelocityYaw = VehYaw; bYawInit = true; }
	float VelYaw = VehYaw;
	const FVector Fwd = VehTM.TransformVectorNoScale(VehicleForward);
	if (SpeedKph > 5.f && Vel.SizeSquared2D() > 1.f && FVector::DotProduct(Vel, Fwd) > 0.f)
		VelYaw = FMath::RadiansToDegrees(FMath::Atan2(Vel.Y, Vel.X));
	const float Delta = FMath::FindDeltaAngleDegrees(SmoothedVelocityYaw, VelYaw);
	if (FMath::Abs(Delta) > Mv.SmoothLastVelAngleMinChangeValue)
		SmoothedVelocityYaw += Delta * FMath::Clamp(Mv.SmoothLastVelAngleSpeed * Dt, 0.f, 1.f);
	const float Blend = FMath::Clamp(Mv.DeltaAngleMultiplier + Mv.DeltaAngleVehicleSpeedMultiplier * SpeedKph, 0.f, 1.f);
	float Rel = FMath::FindDeltaAngleDegrees(VehYaw, SmoothedVelocityYaw) * Blend;
	if (Mv.AngularAimMax > Mv.AngularAimMin) Rel = FMath::Clamp(Rel, Mv.AngularAimMin, Mv.AngularAimMax);
	float CamYaw = VehYaw + Rel + SmoothedSteer * Settings->SteeringCameraAngleDeg + SmoothedBrake * Settings->BrakingYawDeg;

	const bool bCockpit = IsCockpitMode();
	FVector WorldLoc; FRotator WorldRot;
	const FDVKCameraMounts& M = Mounts;
	switch (Mode)
	{
	case EDVKCameraMode::Eyes:
	case EDVKCameraMode::Dashboard:
	{
		const float Dash = (Mode == EDVKCameraMode::Dashboard) ? M.DashboardOffset : 0.f;
		WorldLoc = VehTM.TransformPosition(FVector(M.EyeX + Dash, M.EyeY, M.EyeZ));
		WorldRot = (VehTM.GetRotation() * FRotator(M.EyePitch + PitchLean, SmoothedSteer * Settings->SteeringCameraAngleDeg, RollLean).Quaternion()).Rotator();
		break;
	}
	case EDVKCameraMode::Hood:
	case EDVKCameraMode::Bumper:
	case EDVKCameraMode::Roof:
	case EDVKCameraMode::SideSkirt:
	{
		FVector Local(M.HoodX, 0.f, M.HoodZ);
		if (Mode == EDVKCameraMode::Bumper) Local += FVector(M.BumperOffset + 55.f, 0.f, -45.f);
		if (Mode == EDVKCameraMode::Roof) Local += FVector(M.RoofOffsetX, 0.f, M.RoofOffsetZ);
		if (Mode == EDVKCameraMode::SideSkirt) Local += FVector(M.SideSkirtOffset, 0.f, -M.HoodZ + 18.f);
		WorldLoc = VehTM.TransformPosition(Local);
		WorldRot = (VehTM.GetRotation() * FRotator(PitchLean, SmoothedSteer * Settings->SteeringCameraAngleDeg, RollLean).Quaternion()).Rotator();
		break;
	}
	default:   // chase family
	{
		const bool bFollowVelocity = (Mode != EDVKCameraMode::BackStatic);
		const float Yaw = bFollowVelocity ? CamYaw : VehYaw;
		float Arm = M.ArmBackStatic, Height = 0.f;
		if (Mode == EDVKCameraMode::FarBack) { Arm = M.ArmFar; Height = M.FarHeight; }
		if (Mode == EDVKCameraMode::GoPro) { Arm = M.ArmGoPro; Height = M.GoProHeight; }
		if (bFollowVelocity) Arm += Settings->AdditionalLengthBySpeed.GetRichCurveConst()->Eval(SpeedKph);
		const FVector Pivot = VehTM.TransformPosition(FVector(M.ChaseX, 0.f, M.ChaseZ));
		const FVector Boom = FRotator(0.f, Yaw, 0.f).Vector();
		WorldLoc = Pivot - Boom * Arm + FVector(0.f, 0.f, Height);
		const FRotator Look = (Pivot - WorldLoc).Rotation();
		WorldRot = FRotator(Look.Pitch + PitchLean, Look.Yaw, RollLean);
		break;
	}
	}

	WorldLoc += WorldRot.RotateVector(ShakeOffset(ShakeAmount(SpeedKph, bCockpit)));
	RigTransform = FTransform(WorldRot, WorldLoc);
	SetWorldLocationAndRotation(WorldLoc, WorldRot);

	if (Mode == EDVKCameraMode::GoPro) FieldOfView = Settings->GoProFov;
	else if (bCockpit) FieldOfView = Settings->CockpitFov;
	else if (IsChaseMode()) FieldOfView = Settings->ChaseFov;
	else FieldOfView = Settings->ExteriorFov;
}
