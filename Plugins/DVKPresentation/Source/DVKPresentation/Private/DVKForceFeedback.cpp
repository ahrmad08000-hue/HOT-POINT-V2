#include "DVKForceFeedback.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/ForceFeedbackEffect.h"
#include "Engine/LatentActionManager.h"

UDVKForceFeedbackComponent::UDVKForceFeedbackComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UDVKForceFeedbackComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!Settings) Settings = NewObject<UDVKForceFeedbackSettings>(this);
}

float UDVKForceFeedbackComponent::LowPassAlpha(float CutoffHz, float Dt)
{
	if (CutoffHz <= 0.f) return 1.f;
	return 1.f - FMath::Exp(-2.f * PI * CutoffHz * Dt);
}

/** Biquad notch (RBJ cookbook), gain in dB at the centre frequency (the reference's -60 dB makes it a real notch). */
float UDVKForceFeedbackComponent::Notch(float X, float Dt)
{
	const FDVKWheelFeedbackSettings& W = Settings->Wheel;
	const float Fs = 1.f / FMath::Max(Dt, 1e-4f);
	const float F0 = FMath::Clamp(W.NotchCenterHz, 0.1f, Fs * 0.45f);
	const float Q = FMath::Max(W.NotchQ, 0.1f);
	const float A = FMath::Pow(10.f, W.NotchGainDB / 40.f);
	const float W0 = 2.f * PI * F0 / Fs;
	const float Alpha = FMath::Sin(W0) / (2.f * Q);
	const float Cw = FMath::Cos(W0);
	const float B0 = 1.f + Alpha * A, B1 = -2.f * Cw, B2 = 1.f - Alpha * A;
	const float A0 = 1.f + Alpha / A, A1 = -2.f * Cw, A2 = 1.f - Alpha / A;
	const float Y = (B0 / A0) * X + (B1 / A0) * NotchX1 + (B2 / A0) * NotchX2 - (A1 / A0) * NotchY1 - (A2 / A0) * NotchY2;
	NotchX2 = NotchX1; NotchX1 = X; NotchY2 = NotchY1; NotchY1 = Y;
	return Y;
}

void UDVKForceFeedbackComponent::ComputeWheel(float Dt)
{
	const FDVKWheelFeedbackSettings& W = Settings->Wheel;
	// self-aligning feedback from the simulation (negative in a right turn), plus a drift assist that pulls the wheel toward counter-steer
	float Align = State.SteeringFeedback * W.AdditionalSelfAligningScale;
	const float DriftSign = FMath::Sign(State.DriftAngleDeg);
	Align += -DriftSign * FMath::Clamp(FMath::Abs(State.DriftAngleDeg) / 45.f, 0.f, 1.f) * W.DriftAssistGain * W.AdditionalLateralTorqueScale * 0.3f;
	Align += W.SteeringAssistGain * -State.Steering * 0.2f;

	// steering rate and damping (resists fast movements, more so at speed: DampingBiasFactor)
	SteerLP += LowPassAlpha(W.LowPassFilterSteeringCutoffHz, Dt) * (State.Steering - SteerLP);
	const float SteerRate = (SteerLP - PrevSteerLP) / FMath::Max(Dt, 1e-4f);
	PrevSteerLP = SteerLP;
	const float SpeedFactor = FMath::Clamp(State.SpeedKph / 100.f, 0.f, 1.f);
	float Damping = -SteerRate * W.DampingAdditionalScale * (0.3f + W.DampingBiasFactor * 0.1f * SpeedFactor);
	DampingLP += LowPassAlpha(W.LowPassFilterDampingCutoffHz, Dt) * (Damping - DampingLP);

	float Force = (Align + DampingLP) * W.ForceAdditionalScale;
	ForceLP += LowPassAlpha(W.LowPassFilterForceCutoffHz, Dt) * (Force - ForceLP);
	const float Out = Notch(ForceLP, Dt);
	WheelForce = FMath::Clamp(Out, -1.f, 1.f);
}

void UDVKForceFeedbackComponent::ComputePad(float Dt)
{
	const FDVKPadFeedbackSettings& P = Settings->Pad;
	float Large = 0.f, Small = 0.f;
	const float Scale = PadStrength * 0.01f;                          // the reference's scales are 50 on a 0..100 basis

	// drift: low rumble that grows with the angle, strong above the 'large vibration' angle, for DriftVibrationEffectTime after it starts
	const float Drift = FMath::Abs(State.DriftAngleDeg);
	if (Drift > P.MinimumDriftAngleToUseForceFeedback)
	{
		DriftTimer = P.DriftVibrationEffectTime;
		const float K = FMath::Clamp((Drift - P.MinimumDriftAngleToUseForceFeedback) / FMath::Max(1.f, P.LargeVibrationThresholdAngle - P.MinimumDriftAngleToUseForceFeedback), 0.f, 1.f);
		Large = FMath::Max(Large, K * P.CarEffectsGlobalScale * Scale * 1.6f);
	}
	else DriftTimer = FMath::Max(0.f, DriftTimer - Dt);

	// tyre slip: spin / lock-up (rubber burn) and squeal
	Small = FMath::Max(Small, State.LongSkid * P.RubberBurnFeedbackScale * Scale);
	Small = FMath::Max(Small, State.LatSkid * P.CarEffectsGlobalScale * Scale * 0.6f);

	// ABS: pulses every ABSImpulseDelay seconds above ABSMinSpeed
	if (State.bABSActive && State.SpeedKph > P.ABSMinSpeed)
	{
		AbsTimer += Dt;
		if (AbsTimer >= P.ABSImpulseDelay) { AbsTimer = 0.f; bAbsPulse = !bAbsPulse; }
		if (bAbsPulse) Small = FMath::Max(Small, FMath::Clamp(P.ABSMaxSensitivity * Scale * 1.6f, 0.f, 1.f));
	}
	else { AbsTimer = 0.f; bAbsPulse = false; }

	// surface: rumble strips and grass vibrate with speed
	const float Speed = State.SpeedKph;
	if (State.Surface == EDVKSurfaceKind::RumbleStrip)
		Large = FMath::Max(Large, FMath::Clamp(Speed / 150.f, 0.f, 1.f) * P.RumbleStripsMaxSpeedVibrationFactor * P.SurfaceEffectsGlobalScale * Scale * 0.05f);
	if (State.Surface == EDVKSurfaceKind::Grass || State.Surface == EDVKSurfaceKind::Dirt || State.Surface == EDVKSurfaceKind::Gravel)
		Small = FMath::Max(Small, FMath::Clamp(Speed / 150.f, 0.f, 1.f) * P.GrassMaxSpeedVibrationFactor * P.SurfaceEffectsGlobalScale * Scale * 0.04f);
	if (State.Surface == EDVKSurfaceKind::Wet && Speed > P.WaterMinSpeedRequired)
		Small = FMath::Max(Small, FMath::Clamp((FMath::Min(Speed, P.WaterMaxSpeedClamp) - P.WaterMinSpeedRequired) / FMath::Max(1.f, P.WaterMaxSpeedClamp - P.WaterMinSpeedRequired), 0.f, 1.f) * 0.25f);

	// engine at the rev limiter
	if (State.bRevLimiter) Small = FMath::Max(Small, 0.35f * PadStrength);

	// impacts: both motors, scaled by the energy (0..100)
	if (State.ImpactEnergy > 0.f && State.ImpactEnergy != PrevImpact)
	{
		const float K = FMath::Clamp(State.ImpactEnergy / 100.f, 0.f, 1.f);
		Large = FMath::Max(Large, K * P.CollisionsGlobalScale * Scale * 2.f);
		Small = FMath::Max(Small, K * P.CollisionsGlobalScale * Scale * 2.f);
	}
	PrevImpact = State.ImpactEnergy;

	LargeMotor = FMath::Clamp(Large, 0.f, 1.f);
	SmallMotor = FMath::Clamp(Small, 0.f, 1.f);
}

void UDVKForceFeedbackComponent::ApplyPad()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC) return;
	FLatentActionInfo Info; Info.UUID = 0x44564B31;   // 'DVK1': one dynamic effect, updated every frame
	// POINT CHAUD : sans propriétaire, l'action latente est jetée avant de démarrer (moteur 5.8 : LevelTick.cpp:1797, LatentActionManager.cpp:240-275, PlayerController.cpp:4335)
	Info.CallbackTarget = this;
	const float Intensity = FMath::Max(LargeMotor, SmallMotor);
	PC->PlayDynamicForceFeedback(Intensity, 0.1f, LargeMotor > 0.01f, SmallMotor > 0.01f, LargeMotor > 0.01f, SmallMotor > 0.01f,
		EDynamicForceFeedbackAction::Start, Info);
}

void UDVKForceFeedbackComponent::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(Dt, TickType, ThisTickFunction);
	Step(Dt);
}

void UDVKForceFeedbackComponent::Step(float Dt)
{
	if (!Settings && GetOwner()) Settings = NewObject<UDVKForceFeedbackSettings>(this);
	if (!Settings || Dt <= KINDA_SMALL_NUMBER) return;
	if (bWheelForce)
	{
		ComputeWheel(Dt);
		OnWheelForce.Broadcast(WheelForce);
	}
	if (bPadRumble)
	{
		ComputePad(Dt);
		ApplyPad();
	}
}
