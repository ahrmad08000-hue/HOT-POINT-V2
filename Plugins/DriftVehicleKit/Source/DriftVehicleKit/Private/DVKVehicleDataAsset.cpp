#include "DVKVehicleDataAsset.h"
#include "Curves/CurveFloat.h"

UDVKVehicleDataAsset::UDVKVehicleDataAsset()
{
	// Default layout: a ~2.6 m wheelbase, 1.5 m track coupe (values in cm, X forward, Y right, Z up).
	FrontLeft.Location = FVector(130.f, -75.f, 0.f);
	FrontRight.Location = FVector(130.f, 75.f, 0.f);
	RearLeft.Location = FVector(-130.f, -77.f, 0.f);
	RearRight.Location = FVector(-130.f, 77.f, 0.f);

	// Rear tyres slightly wider and a touch more grip than the front for a drift-friendly default.
	RearTire.PeakFriction = 1.15f;
	RearTire.PostPeakGrip = 0.78f;
	RearSuspension.SpringRate = 56000.f;
	RearSuspension.DamperRate = 4400.f;
	RearSuspension.CamberDeg = -1.0f;
	FrontSuspension.CamberDeg = -2.5f;

	// Sensible lateral curve defaults (peak around 8-10 deg slip angle).
	FrontTire.LateralCurve = FDVKPacejkaParams{ 8.0f, 1.45f, 1.0f, 0.5f };
	RearTire.LateralCurve = FDVKPacejkaParams{ 8.0f, 1.45f, 1.0f, 0.5f };
	FrontTire.LongitudinalCurve = FDVKPacejkaParams{ 11.0f, 1.65f, 1.0f, 0.3f };
	RearTire.LongitudinalCurve = FDVKPacejkaParams{ 11.0f, 1.65f, 1.0f, 0.3f };
}

const FDVKWheelSetup& UDVKVehicleDataAsset::GetWheel(int32 Index) const
{
	switch (Index)
	{
	case 0: return FrontLeft;
	case 1: return FrontRight;
	case 2: return RearLeft;
	default: return RearRight;
	}
}

void UDVKVehicleDataAsset::ApplyPresetRow(const FDVKCarPresetRow& R)
{
	auto Set = [](float& Dst, float Src) { if (Src > 0.f) Dst = Src; };

	Set(MassKg, R.MassKg);
	Driveline.Layout = R.DriveLayout == 0 ? EDVKDriveLayout::FrontWheelDrive
		: R.DriveLayout == 2 ? EDVKDriveLayout::AllWheelDrive : EDVKDriveLayout::RearWheelDrive;

	if (R.GearRatios.Num() > 0) Gearbox.GearRatios = R.GearRatios;
	Set(Gearbox.FinalDrive, R.FinalDrive);
	Set(Gearbox.AutoUpshiftRpm, R.AutoUpshiftRpm);
	Set(Gearbox.AutoDownshiftRpm, R.AutoDownshiftRpm);
	Set(Gearbox.ShiftTimeSec, R.ShiftTimeSec);
	if (R.AutoUpshiftRpm > 0.f) Gearbox.PerfectShiftRpm = R.AutoUpshiftRpm;

	Set(Engine.LimitRpm, R.RpmLimit);
	// The reference leaves the automatic shift speeds out for some vehicles (vans, buses): derive them from the rev limit. They
	// must stay below it in any case, otherwise the box never changes up and the vehicle is stuck in first gear.
	if (R.AutoUpshiftRpm <= 0.f) { Gearbox.AutoUpshiftRpm = Engine.LimitRpm * 0.92f; Gearbox.PerfectShiftRpm = Gearbox.AutoUpshiftRpm; }
	if (R.AutoDownshiftRpm <= 0.f) Gearbox.AutoDownshiftRpm = Engine.LimitRpm * 0.4f;
	Gearbox.AutoUpshiftRpm = FMath::Min(Gearbox.AutoUpshiftRpm, Engine.LimitRpm * 0.98f);
	Gearbox.AutoDownshiftRpm = FMath::Min(Gearbox.AutoDownshiftRpm, Gearbox.AutoUpshiftRpm * 0.6f);
	Set(Engine.InertiaKgM2, R.EngineInertia);
	// Turbo: a car whose data has no boost is naturally aspirated (the Data Asset default is a turbo, which gave those cars +45 %
	// torque). In the reference the torque is multiplied by 1 + (maxTurboBoost + boost pressure of the installation) * p, p being the filtered
	// throttle (VPF_SOLVEUR.md section 2.4): maxTurboBoost is the stock coefficient, the tuning part adds the pressure on top of it.
	Engine.TurboBaseBoost = FMath::Max(R.MaxTurboBoost, 0.f);
	Engine.TurboTorqueGain = Engine.TurboBaseBoost;
	Engine.bTurbo = Engine.TurboBaseBoost > 0.f;
	if (R.TorqueCurveRpmNm.Num() > 1)
	{
		UCurveFloat* Curve = NewObject<UCurveFloat>(this, NAME_None, RF_Public);
		float Peak = 0.f, PeakRpm = 0.f;
		for (const FVector2D& P : R.TorqueCurveRpmNm)
		{
			Curve->FloatCurve.AddKey(static_cast<float>(P.X), static_cast<float>(P.Y));
			if (P.Y > Peak) { Peak = static_cast<float>(P.Y); PeakRpm = static_cast<float>(P.X); }
		}
		Engine.TorqueCurve = Curve;
		Engine.bTorqueCurveIsAbsoluteNm = true;
		Engine.PeakTorqueNm = Peak;
		Engine.BaseRpm = PeakRpm * 0.6f;
		Engine.PlateauEndRpm = PeakRpm;
	}

	// The reference value is understood as the per-wheel torque of the strongest wheel; the total used here is twice that.
	if (R.BrakeTorqueNm > 0.f) Brakes.MaxBrakeTorqueNm = R.BrakeTorqueNm * 2.f;
	if (R.BrakeBias > 0.f) Brakes.FrontBias = FMath::Clamp(R.BrakeBias, 0.2f, 0.9f);
	Set(Brakes.HandbrakeTorqueNm, R.HandbrakeTorqueNm);
	Set(Steering.MaxAngleDeg, R.MaxSteerDeg);
	Set(Steering.CasterAngleDeg, R.CasterAngleDeg);
	Set(Steering.AidLimitRatio, R.SteeringAidLimitRatio);
	Set(Steering.AidLimitProportionality, R.SteeringAidLimitProportionality);

	if (R.FrontWheelRadiusM > 0.f) { FrontLeft.RadiusCm = FrontRight.RadiusCm = R.FrontWheelRadiusM * 100.f; }
	if (R.RearWheelRadiusM > 0.f) { RearLeft.RadiusCm = RearRight.RadiusCm = R.RearWheelRadiusM * 100.f; }
	Set(FrontSuspension.SpringRate, R.FrontSpring);
	Set(FrontSuspension.DamperRate, R.FrontDamper);
	Set(RearSuspension.SpringRate, R.RearSpring);
	Set(RearSuspension.DamperRate, R.RearDamper);
	Set(FrontSuspension.AntiRollBarRate, R.FrontAntiRoll);
	Set(RearSuspension.AntiRollBarRate, R.RearAntiRoll);
	if (R.FrontCamberDeg != 0.f) FrontSuspension.CamberDeg = R.FrontCamberDeg;
	if (R.RearCamberDeg != 0.f) RearSuspension.CamberDeg = R.RearCamberDeg;
	if (R.FrontToeDeg != 0.f) FrontSuspension.ToeDeg = R.FrontToeDeg;
	if (R.RearToeDeg != 0.f) RearSuspension.ToeDeg = R.RearToeDeg;
	if (R.FrontWheelWidthM > 0.f) { FrontLeft.WidthCm = FrontRight.WidthCm = R.FrontWheelWidthM * 100.f; }
	if (R.RearWheelWidthM > 0.f) { RearLeft.WidthCm = RearRight.WidthCm = R.RearWheelWidthM * 100.f; }

	// Aero: separate Cd and area; downforce as ratios of drag force (reference's convention).
	Aerodynamics.DragCd = R.DragCoefficient > 0.f ? R.DragCoefficient : 0.25f;
	Aerodynamics.DragAreaM2 = R.DragAreaM2 > 0.f ? R.DragAreaM2 : 2.5f;
	Aerodynamics.FrontDownforceRatio = R.FrontDownforce > 0.f ? R.FrontDownforce : 0.1f;
	Aerodynamics.RearDownforceRatio = R.RearDownforce > 0.f ? R.RearDownforce : 0.1f;

	// Engine friction (engine braking), idle speed and clutch capacity
	// frictionTorque of the reference's engine; 20 Nm when the car does not store it (rotational 0.1 and viscous 0.01 are the reference's defaults).
	Engine.EngineBrakingNm = R.EngineFrictionTorqueNm > 0.f ? R.EngineFrictionTorqueNm : 20.f;
	Set(Engine.IdleRpm, R.IdleRpm);
	Set(Gearbox.ClutchMaxTorqueNm, R.ClutchMaxTorqueNm);
	if (R.ClutchLockRpm > 0.f) Gearbox.ClutchEngageStartRpm = R.ClutchLockRpm + 350.f; // the reference's lock speed marks where the clutch starts to grab

	// Differentials: the reference's power/coast stiffness (0..1) is read as the share of torque the diff can lock.
	// The preload is stored as a ratio below 1 and as a torque above; it is converted to Nm here.
	{
		const float PreloadNm = R.DiffPreload > 0.f ? (R.DiffPreload <= 1.f ? R.DiffPreload * 100.f : R.DiffPreload) : 0.f;
		auto ConfigureDiff = [&](FDVKDifferentialSettings& Dif, float Power, float Coast)
		{
			if (Power <= 0.f && Coast <= 0.f && PreloadNm <= 0.f) return;
			Dif.Type = (Power >= 1.f && Coast >= 1.f) ? EDVKDifferentialType::Locked : EDVKDifferentialType::LimitedSlip;
			if (Power > 0.f) Dif.LockRatio = Power;
			if (Coast > 0.f) Dif.CoastLockRatio = Coast;
			if (PreloadNm > 0.f) Dif.PreloadNm = PreloadNm;
		};
		if (Driveline.Layout != EDVKDriveLayout::FrontWheelDrive) ConfigureDiff(Driveline.RearDifferential, R.DiffPowerStiffness, R.DiffCoastStiffness);
		if (Driveline.Layout != EDVKDriveLayout::RearWheelDrive) ConfigureDiff(Driveline.FrontDifferential, R.DiffPowerStiffness, R.DiffCoastStiffness);
	}

	// P13: the row still configures WHICH aid a car would use (ABS slip target, TCS mode / custom slip) ; whether
	// the aid is actually active is a player option (FDVKVehicleComponent::PlayerOptions), not car data. ABS is
	// equipped on every car ; TCS mode defaults to Street when the car stores none.
	Brakes.bABS = true;
	if (R.AbsMinSlip > 0.f || R.AbsMaxSlip > 0.f) Brakes.ABSMinSlipRatio = R.AbsMinSlip;
	if (R.TcsMode == 2) { Aids.TractionMode = EDVKTractionMode::CustomSlip; if (R.TcsCustomSlip > 0.f) Aids.CustomSlipRatio = R.TcsCustomSlip; }
	else Aids.TractionMode = R.TcsMode == 1 ? EDVKTractionMode::Sport : EDVKTractionMode::Street;

	// Tyres from the summarised friction curves
	for (FDVKTireSettings* T : { &FrontTire, &RearTire })
	{
		T->Model = EDVKTireModel::Parametric;
		Set(T->PeakFriction, FMath::Max(R.LatPeakMu, R.LongPeakMu));
		Set(T->PeakSlipRatio, R.LongPeakSlip);
		Set(T->PeakSlipAngleDeg, R.LatPeakAngleDeg);
		if (R.LatPeakMu > 0.f && R.LatEndMu > 0.f) T->PostPeakGrip = FMath::Clamp(R.LatEndMu / R.LatPeakMu, 0.4f, 1.f);
		if (R.LateralLongMix > 0.f) T->LateralLongMix = FMath::Clamp(R.LateralLongMix, 0.f, 1.f);
		Set(T->OptimalLoadN, R.OptimalLoadN);
	}
}

void UDVKVehicleDataAsset::ApplyNitroStage(int32 Stage)
{
	FDVKNitroRechargeSettings& N = NitroRecharge;
	switch (FMath::Clamp(Stage, 1, 3))
	{
	case 1: N.OverTimeRecharge = 1.75f; N.HighSpeedDrift = 2.1f; N.LongDrift = 1.4f; N.VeryLongDrift = 2.1f; N.ExtremeLongDrift = 2.8f; N.GoodAngle = 1.4f; N.GreatAngle = 2.1f; N.ExtremeAngle = 2.8f; break;
	case 2: N.OverTimeRecharge = 2.0f;  N.HighSpeedDrift = 2.4f; N.LongDrift = 1.6f; N.VeryLongDrift = 2.4f; N.ExtremeLongDrift = 3.2f; N.GoodAngle = 1.6f; N.GreatAngle = 2.4f; N.ExtremeAngle = 3.2f; break;
	default: N.OverTimeRecharge = 2.5f; N.HighSpeedDrift = 3.0f; N.LongDrift = 2.0f; N.VeryLongDrift = 3.0f; N.ExtremeLongDrift = 4.0f; N.GoodAngle = 2.0f; N.GreatAngle = 3.0f; N.ExtremeAngle = 4.0f; break;
	}
}

void UDVKVehicleDataAsset::ApplyTuningModifiers(const TArray<FDVKTuningModifier>& Modifiers)
{
	for (const FDVKTuningModifier& M : Modifiers)
	{
		auto Apply = [&M](float& V)
		{
			switch (M.Type)
			{
			case EDVKModifierType::Percentage: V *= (1.f + M.Value); break;
			case EDVKModifierType::Absolute: V += M.Value; break;
			case EDVKModifierType::Override: V = M.Value; break;
			default: break; // None / Unlocks: no numeric effect
			}
		};
		switch (M.Category)
		{
		case EDVKSetupCategory::SuspSpringsF: Apply(FrontSuspension.SpringRate); break;
		case EDVKSetupCategory::SuspSpringsR: Apply(RearSuspension.SpringRate); break;
		case EDVKSetupCategory::SuspDamperF: Apply(FrontSuspension.DamperRate); break;
		case EDVKSetupCategory::SuspDamperR: Apply(RearSuspension.DamperRate); break;
		case EDVKSetupCategory::SuspStabilizerF: Apply(FrontSuspension.AntiRollBarRate); break;
		case EDVKSetupCategory::SuspStabilizerR: Apply(RearSuspension.AntiRollBarRate); break;
		case EDVKSetupCategory::SuspCamberF: Apply(FrontSuspension.CamberDeg); break;
		case EDVKSetupCategory::SuspCamberR: Apply(RearSuspension.CamberDeg); break;
		case EDVKSetupCategory::SuspToeF: Apply(FrontSuspension.ToeDeg); break;
		case EDVKSetupCategory::SuspToeR: Apply(RearSuspension.ToeDeg); break;
		case EDVKSetupCategory::SteeringAngle: Apply(Steering.MaxAngleDeg); break;
		case EDVKSetupCategory::GearboxFinalRatio: Apply(Gearbox.FinalDrive); break;
		case EDVKSetupCategory::GearboxShiftingTime: Apply(Gearbox.ShiftTimeSec); break;
		case EDVKSetupCategory::DiffPowerStiff:
			Apply(Driveline.RearDifferential.LockRatio);
			Apply(Driveline.FrontDifferential.LockRatio);
			break;
		case EDVKSetupCategory::BrakePreasure: Apply(Brakes.MaxBrakeTorqueNm); break;
		case EDVKSetupCategory::BrakeBias: Apply(Brakes.FrontBias); break;
		case EDVKSetupCategory::HandbrakePreasure: Apply(Brakes.HandbrakeTorqueNm); break;
		case EDVKSetupCategory::EngineTorque:
			if (M.Type == EDVKModifierType::Percentage) Engine.TorqueMultiplier += M.Value;
			else Apply(Engine.PeakTorqueNm);
			break;
		case EDVKSetupCategory::EngineRevLimiter: Apply(Engine.LimitRpm); break;
		case EDVKSetupCategory::EngineBoostPreasure:
			if (M.Type == EDVKModifierType::Override || M.Type == EDVKModifierType::Absolute)
			{
				// Spec: TurboTorqueGain = pressure alone, never TurboBaseBoost + pressure -- the part replaces the
				// car's stock boost rather than stacking on it, for either modifier type.
				Engine.bTurbo = true;
				Engine.TurboTorqueGain = FMath::Max(M.Value, 0.f);
			}
			break;
		case EDVKSetupCategory::TireGrip:
			if (M.Type == EDVKModifierType::Percentage) { FrontTire.GripMultiplier *= (1.f + M.Value); RearTire.GripMultiplier *= (1.f + M.Value); }
			break;
		case EDVKSetupCategory::BodyDownforceF: Apply(Aerodynamics.FrontDownforceRatio); break;
		case EDVKSetupCategory::BodyDownforceR: Apply(Aerodynamics.RearDownforceRatio); break;
		case EDVKSetupCategory::NitrousMaximalPowerUp: Apply(Engine.NitroPowerUpPS); break;
		case EDVKSetupCategory::NitrousTireGrip:
			if (M.Type == EDVKModifierType::Percentage) Engine.NitroTireGripMultiplier *= (1.f + M.Value);
			else Apply(Engine.NitroTireGripMultiplier);
			break;
		case EDVKSetupCategory::TwoWDFrontToBack:
			if (Driveline.Layout == EDVKDriveLayout::FrontWheelDrive) Driveline.Layout = EDVKDriveLayout::RearWheelDrive;
			break;
		case EDVKSetupCategory::FourWDToTwoWD:
			if (Driveline.Layout == EDVKDriveLayout::AllWheelDrive) Driveline.Layout = EDVKDriveLayout::RearWheelDrive;
			break;
		default: break; // other categories are player-adjustable settings with no direct numeric effect here
		}
	}
}
