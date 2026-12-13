#include "DVKTireModel.h"

float FDVKTireModel::Pacejka(const FDVKPacejkaParams& P, float X)
{
	const float Bx = P.B_Stiffness * X;
	return P.D_Peak * FMath::Sin(P.C_Shape * FMath::Atan(Bx - P.E_Curvature * (Bx - FMath::Atan(Bx))));
}

void FDVKTireModel::PacejkaPeak(const FDVKPacejkaParams& P, float& OutXPeak, float& OutYPeak)
{
	float BestX = 0.01f;
	float BestY = 0.f;
	// Slip range covered: 0..1.5 (ratio) or rad. The peak of a sane parameter set is well below that.
	for (int32 i = 1; i <= 300; ++i)
	{
		const float X = i * 0.005f;
		const float Y = Pacejka(P, X);
		if (Y > BestY)
		{
			BestY = Y;
			BestX = X;
		}
	}
	OutXPeak = BestX;
	OutYPeak = FMath::Max(BestY, KINDA_SMALL_NUMBER);
}

float FDVKTireModel::NormalisedCurve(const FDVKTireSettings& S, const FDVKPacejkaParams& P, float XPeak, float YPeak, float S_N)
{
	const float Slip = FMath::Max(S_N, 0.f);
	switch (S.Model)
	{
	case EDVKTireModel::Flat:
		return 1.f;

	case EDVKTireModel::Linear:
		return FMath::Min(Slip, 1.f);

	case EDVKTireModel::Smooth:
		return Slip < 1.f ? Slip * (2.f - Slip) : 1.f;

	case EDVKTireModel::Parametric:
	{
		if (Slip <= 1.f)
		{
			return Slip * (2.f - Slip);
		}
		const float Fall = 1.f - FMath::Exp(-(Slip - 1.f) * S.PostPeakFalloffRate);
		return 1.f - (1.f - S.PostPeakGrip) * Fall;
	}

	case EDVKTireModel::Pacejka:
		return FMath::Max(Pacejka(P, Slip * XPeak) / YPeak, 0.f);

	case EDVKTireModel::Drift:
	default:
	{
		const float Y = Pacejka(P, Slip * XPeak) / YPeak;
		if (Slip <= 1.f)
		{
			return FMath::Max(Y, 0.f);
		}
		// Past the peak never drop below the retention floor, which makes long, controllable slides possible.
		return FMath::Max(Y, S.PostPeakGrip);
	}
	}
}

FDVKTireForces FDVKTireModel::Compute(const FDVKTireSettings& S, float LoadN, float SlipRatio, float SlipAngleRad,
	float CamberRad, float GripScale)
{
	FDVKTireForces Out;
	if (LoadN <= 0.f)
	{
		return Out;
	}

	// Load sensitivity: grip coefficient falls slightly as load goes above the optimal value.
	const float LoadRatio = LoadN / FMath::Max(S.OptimalLoadN, 1.f);
	const float MuLoad = FMath::Clamp(1.f - S.LoadSensitivity * (LoadRatio - 1.f), 0.4f, 1.4f);
	const float Peak = LoadN * S.PeakFriction * MuLoad * GripScale * S.GripMultiplier;

	if (S.Model == EDVKTireModel::Curve && S.LongitudinalMuCurve && S.LateralMuCurveDeg)
	{
		GripScale *= S.GripMultiplier;
		// Friction coefficient read straight from the curves, combined with a friction ellipse.
		const float SlipScaleC = 1.f - S.ArcadeBlend * S.SlipReductionArcade;
		const float Kappa = SlipRatio * SlipScaleC;
		const float AlphaDeg = FMath::RadiansToDegrees(SlipAngleRad) * SlipScaleC;
		float MinT = 0.f, MaxT = 0.f, MuPeakLong = 0.f, MuPeakLat = 0.f;
		S.LongitudinalMuCurve->GetTimeRange(MinT, MaxT); MuPeakLong = FMath::Max(S.LongitudinalMuCurve->GetFloatValue(MaxT * 0.12f), 0.01f);
		float PkMin = 0.f, PkMax = 0.f;
		S.LongitudinalMuCurve->GetValueRange(PkMin, PkMax); MuPeakLong = FMath::Max(PkMax, 0.01f);
		S.LateralMuCurveDeg->GetValueRange(PkMin, PkMax); MuPeakLat = FMath::Max(PkMax, 0.01f);
		const float MuX = S.LongitudinalMuCurve->GetFloatValue(FMath::Abs(Kappa)) * GripScale;
		const float MuY = S.LateralMuCurveDeg->GetFloatValue(FMath::Abs(AlphaDeg)) * GripScale;
		float Fx = LoadN * MuX * FMath::Sign(Kappa);
		float Fy = LoadN * MuY * FMath::Sign(AlphaDeg);
		const float Ux = Fx / (LoadN * MuPeakLong * GripScale);
		const float Uy = Fy / (LoadN * MuPeakLat * GripScale) * S.LateralLongMix;
		const float N = FMath::Sqrt(Ux * Ux + Uy * Uy);
		if (N > 1.f) { Fx /= N; Fy /= N; }
		Out.Fx = Fx;
		Out.Fy = Fy;
		Out.CombinedSlip = FMath::Max(FMath::Abs(Kappa) / FMath::Max(S.PeakSlipRatio, 0.01f), FMath::Abs(AlphaDeg) / FMath::Max(S.PeakSlipAngleDeg, 0.1f));
		return Out;
	}

	// Arcade blend reduces slips so the same input produces a calmer response.
	const float SlipScale = 1.f - S.ArcadeBlend * S.SlipReductionArcade;
	const float Kappa = SlipRatio * SlipScale;
	const float Alpha = SlipAngleRad * SlipScale;

	float XPeakLong = 1.f, YPeakLong = 1.f, XPeakLat = 1.f, YPeakLat = 1.f;
	if (S.Model == EDVKTireModel::Pacejka || S.Model == EDVKTireModel::Drift)
	{
		PacejkaPeak(S.LongitudinalCurve, XPeakLong, YPeakLong);
		PacejkaPeak(S.LateralCurve, XPeakLat, YPeakLat);
	}
	else
	{
		XPeakLong = S.PeakSlipRatio;
		XPeakLat = FMath::DegreesToRadians(S.PeakSlipAngleDeg);
	}

	const float Sx = Kappa / FMath::Max(XPeakLong, KINDA_SMALL_NUMBER);
	const float Sa = Alpha / FMath::Max(XPeakLat, KINDA_SMALL_NUMBER);
	const float Sa_Mixed = Sa * FMath::Lerp(0.f, 1.f, S.LateralLongMix);
	const float Combined = FMath::Sqrt(Sx * Sx + Sa_Mixed * Sa_Mixed);
	Out.CombinedSlip = Combined;

	if (Combined < KINDA_SMALL_NUMBER)
	{
		return Out;
	}

	const float CurveLong = NormalisedCurve(S, S.LongitudinalCurve, XPeakLong, YPeakLong, Combined);
	const float CurveLat = NormalisedCurve(S, S.LateralCurve, XPeakLat, YPeakLat, Combined);

	Out.Fx = Peak * CurveLong * (Sx / Combined);
	Out.Fy = Peak * CurveLat * (Sa_Mixed / Combined);

	// Camber thrust: a small constant sideways force toward the lean.
	Out.Fy += LoadN * S.CamberThrust * CamberRad * GripScale;
	return Out;
}

EDVKTireTemperatureState FDVKTireModel::TemperatureState(const FDVKTireThermalSettings& T, float TempC)
{
	if (TempC < T.UnderheatedBelowC) return EDVKTireTemperatureState::Underheated;
	if (TempC < T.LowBelowC) return EDVKTireTemperatureState::Low;
	if (TempC < T.PerfectBelowC) return EDVKTireTemperatureState::Perfect;
	if (TempC < T.HighBelowC) return EDVKTireTemperatureState::High;
	return EDVKTireTemperatureState::Overheated;
}

float FDVKTireModel::TemperatureGripMultiplier(const FDVKTireThermalSettings& T, float TempC)
{
	// Piecewise-linear blend between state midpoints so grip never jumps.
	struct FPoint { float Temp; float Mult; };
	const FPoint Points[] = {
		{ 0.f,                                              T.UnderheatedBonus },
		{ (T.UnderheatedBelowC + T.LowBelowC) * 0.5f,       T.LowBonus },
		{ (T.LowBelowC + T.PerfectBelowC) * 0.5f,           T.PerfectBonus },
		{ (T.PerfectBelowC + T.HighBelowC) * 0.5f,          T.HighBonus },
		{ T.HighBelowC + 10.f,                              T.OverheatedBonus },
		{ FMath::Max(T.MaxTemperatureC, T.HighBelowC + 11.f), T.OverheatedBonus }
	};
	const int32 N = UE_ARRAY_COUNT(Points);
	if (TempC <= Points[0].Temp) return Points[0].Mult;
	for (int32 i = 1; i < N; ++i)
	{
		if (TempC <= Points[i].Temp)
		{
			const float Span = FMath::Max(Points[i].Temp - Points[i - 1].Temp, KINDA_SMALL_NUMBER);
			return FMath::Lerp(Points[i - 1].Mult, Points[i].Mult, (TempC - Points[i - 1].Temp) / Span);
		}
	}
	return Points[N - 1].Mult;
}
