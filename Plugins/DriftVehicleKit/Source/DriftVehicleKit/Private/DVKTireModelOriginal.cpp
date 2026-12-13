#include "DVKTireModel.h"
#include "Curves/CurveFloat.h"

// The reference's "Original" tyre force model, reconstructed from the shipped game's tyre-friction code.
// All formulas below follow the observed behaviour; names are descriptive, not the reference's.

namespace
{
	float SmoothStep01(float E0, float E1, float X)
	{
		if (X < E0) return 0.f;
		if (E1 <= X) return 1.f;
		const float T = (X - E0) / (E1 - E0);
		return (3.f - (T + T)) * T * T;
	}

	double SignOf(double V) { return V > 0.0 ? 1.0 : (V < 0.0 ? -1.0 : 0.0); }

	double SafeDiv(double A, double B) { return FMath::Abs(B) > 1e-9 ? A / B : 0.0; }

	/**
	 * Walk the curve from 0 and record: the peak (first sample that decreases, stored with the previous value),
	 * the adhesion point (a fraction of the peak slip) and the last sample reached once the curve has settled.
	 */
	void ScanCurve(const UCurveFloat* Curve, float Step, float XMax, double AdhesionFactor, bool bLongitudinal,
		FVector2D& Adhesion, FVector2D& Peak, FVector2D& End)
	{
		Adhesion = Peak = End = FVector2D::ZeroVector;
		if (!Curve) return;
		float X = 0.f, Prev = 0.f;
		for (;;)
		{
			const float Y = Curve->GetFloatValue(X);
			if (Peak.Y == 0.0 && Y < Prev)
			{
				Peak = FVector2D(X, Prev);
				const double AX = X * AdhesionFactor;
				Adhesion = FVector2D(AX, Curve->GetFloatValue(static_cast<float>(AX)));
			}
			End = FVector2D(X, Y);
			const bool bContinue = bLongitudinal
				? (Peak.Y <= 0.0 || X < 1.0f || FMath::Abs(Prev - Y) >= 0.0001f)
				: (Peak.Y <= 0.0 || X < Peak.X + Peak.X || FMath::Abs(Prev - Y) >= 0.0001f);
			if (!bContinue) break;
			X += Step; Prev = Y;
			if (!(X < XMax)) break;
		}
	}
}

void FDVKTireModel::BuildOriginalCache(const FDVKTireSettings& S)
{
	FDVKOriginalCurveCache& C = S.OriginalCache;
	C = FDVKOriginalCurveCache();
	ScanCurve(S.LongitudinalMuCurve, 0.005f, 2.f, S.AdherentPeakPart.Y, true, C.LonAdhesion, C.LonPeak, C.LonEnd);
	ScanCurve(S.LateralMuCurveDeg, 0.05f, 32.f, S.AdherentPeakPart.X, false, C.LatAdhesion, C.LatPeak, C.LatEnd);
	if (S.LateralMuCurveArcadeDeg)
	{
		ScanCurve(S.LateralMuCurveArcadeDeg, 0.05f, 32.f, S.AdherentPeakPart.X, false, C.LatArcadeAdhesion, C.LatArcadePeak, C.LatArcadeEnd);
	}
	else
	{
		C.LatArcadeAdhesion = C.LatAdhesion; C.LatArcadePeak = C.LatPeak; C.LatArcadeEnd = C.LatEnd;
	}
	C.bValid = true;
}

FDVKTireForces FDVKTireModel::ComputeOriginal(const FDVKTireSettings& S, float Fz, float SlipRatioIn, float SlipAngleDegIn,
	float CamberDeg, float GripScale)
{
	FDVKTireForces Out;
	if (Fz <= 0.f || !S.LongitudinalMuCurve || !S.LateralMuCurveDeg)
	{
		return Out;
	}
	if (!S.OriginalCache.bValid) BuildOriginalCache(S);
	const FDVKOriginalCurveCache& C = S.OriginalCache;

	const bool bArcadeCurve = (!S.bPlayerMode || S.bArcadeMode) && S.LateralMuCurveArcadeDeg;
	const UCurveFloat* LatCurve = bArcadeCurve ? S.LateralMuCurveArcadeDeg.Get() : S.LateralMuCurveDeg.Get();
	const FVector2D& LatPeak = bArcadeCurve ? C.LatArcadePeak : C.LatPeak;
	const FVector2D& LatEnd = bArcadeCurve ? C.LatArcadeEnd : C.LatEnd;

	const double Scale = S.SlipScale > 0.0001f ? S.SlipScale : 1.0;
	double P0 = SlipAngleDegIn * Scale;   // lateral slip (deg)
	double P1 = SlipRatioIn * Scale;      // longitudinal slip
	if (FMath::Max(FMath::Abs(P0), FMath::Abs(P1)) < 1e-4)
	{
		return Out;
	}

	const double F = static_cast<double>(Fz) * GripScale;

	// Raw forces from the curves, and the slips normalised to the area between the peak and the end of each curve.
	double Fx = S.LongitudinalMuCurve->GetFloatValue(static_cast<float>(FMath::Abs(P1))) * F * SignOf(P1);
	const double SLon = SafeDiv(FMath::Abs(P1), (C.LonEnd.X - C.LonPeak.X) * S.SlipAreaFactor.Y + C.LonPeak.X);
	double Fy = LatCurve->GetFloatValue(static_cast<float>(FMath::Abs(P0))) * F * SignOf(P0);
	const double SLat = SafeDiv(FMath::Abs(P0), (LatEnd.X - LatPeak.X) * S.SlipAreaFactor.X + LatPeak.X);

	if (S.bLateralLongMixClamp)
	{
		const double P0Pre = P0, P1Pre = P1;

		// Heavier loads shrink the effective slip, lighter loads grow it.
		if (S.OptimalLoadN > 1.f)
		{
			const double K = FMath::Clamp(2.0 - Fz / S.OptimalLoadN, 0.5, 1.5);
			P0 *= K; P1 *= K;
		}

		// "Small slip load fix": more lateral stiffness around straight-line driving only.
		double P0Local = P0;
		if (S.bPlayerMode && S.SmallSlipStiffnessRatio > 1.f)
		{
			const double S1 = SmoothStep01(0.05f, 0.15f, static_cast<float>(FMath::Abs(P1Pre)));
			const double S2 = SmoothStep01(0.5f, 4.0f, static_cast<float>(FMath::Abs(P0Pre)));
			P0Local *= (1.0 - S1) * (1.0 - S2) * (S.SmallSlipStiffnessRatio - 1.0) + 1.0;
		}

		// Lateral force fades toward a sliding value as the wheel spins or locks.
		if (S.LateralExpMix > 0.f)
		{
			const double TLon = FMath::Min(SLon, 1.0);
			const double E = FMath::Exp(-static_cast<double>(S.LateralExpMix) * FMath::Min(SLat, 1.0));
			const double LatVal = LatCurve->GetFloatValue(static_cast<float>(FMath::Abs(P0Local)));
			const double Target = (1.0 - E) * S.LateralExpMixAmount * LatEnd.Y;
			Fy = ((Target - LatVal) * TLon + LatVal) * F * SignOf(P0);
		}

		// Longitudinal force fades as the car slides sideways.
		if (S.LongitudinalExpMix > 0.f)
		{
			const double E2 = FMath::Exp(-static_cast<double>(S.LongitudinalExpMix) * FMath::Min(SLon, 1.0));
			const double LonVal = S.LongitudinalMuCurve->GetFloatValue(static_cast<float>(FMath::Abs(P1)));
			const double TLat = FMath::Min(SLat, 1.0);
			const double Target2 = (1.0 - E2) * S.LongitudinalExpMixAmount * C.LonEnd.Y;
			Fx = (TLat * (Target2 - LonVal) + LonVal) * F * SignOf(P1);
		}

		// Friction-ellipse shaping near the grip limit.
		double K = FMath::Min(FMath::Max(SafeDiv(FMath::Abs(P0), LatPeak.X), SafeDiv(FMath::Abs(P1), C.LonPeak.X)), 1.0);
		double UnitLon = SLon, UnitLat = SLat;
		const double N2 = UnitLon * UnitLon + UnitLat * UnitLat;
		if (N2 <= 1e-8) { UnitLon = 0.0; UnitLat = 0.0; }
		else { const double Inv = 1.0 / FMath::Sqrt(N2); UnitLon *= Inv; UnitLat *= Inv; }
		double ULat = FMath::Abs(UnitLat), ULon = FMath::Abs(UnitLon);

		if (S.bPlayerMode)
		{
			const FDVKSlipReduction& Pf = S.bArcadeMode ? S.SlipReductionArcadeSet : S.SlipReductionSimcadeSet;
			K *= Pf.Steering;
			ULat = (FMath::Abs(UnitLat) - 1.0) * Pf.SteeringEQ + 1.0;
			ULon = (FMath::Abs(UnitLon) - 1.0) * Pf.SteeringEQ + 1.0;
			if (S.ContactCamberStiffness > 0.f)
			{
				double X = FMath::Abs(CamberDeg) * (PI / 180.0) * S.ContactCamberStiffness;
				X = FMath::Min(X, static_cast<double>(HALF_PI));
				const double Cf = FMath::Cos(X) * (Pf.CamberMax - Pf.CamberMin) + Pf.CamberMin;
				Fy *= Cf; Fx *= Cf;
			}
		}
		Fy = Fy * K * ULat + Fy * (1.0 - K);
		Fx = Fx * K * ULon + Fx * (1.0 - K);
	}
	else
	{
		// Older path (no combined-slip flag): scale each force by its share of the slip vector.
		if (FMath::Max(SLon, SLat) > S.LateralLongMix)
		{
			const double N2 = SLon * SLon + SLat * SLat;
			double UL = 0.0, UT = 0.0;
			if (N2 > 1e-8) { const double Inv = 1.0 / FMath::Sqrt(N2); UL = SLon * Inv; UT = SLat * Inv; }
			Fy = FMath::Abs(UT) * Fy;
			Fx = Fx * FMath::Abs(UL);
			if (S.LateralExpMix > 0.f)
			{
				const double E = FMath::Exp(-static_cast<double>(S.LateralExpMix) * FMath::Min(SLon, 1.0));
				const double A = S.LateralExpMixAmount;
				Fy = E * A * Fy + (1.0 - A) * Fy;
			}
		}
	}

	// Camber reduces grip a little, never below half.
	if (S.ContactCamberStiffness > 0.f)
	{
		double X = FMath::Abs(CamberDeg) * (PI / 180.0) * S.ContactCamberStiffness;
		X = FMath::Min(X, static_cast<double>(HALF_PI));
		const double Cf = FMath::Max(FMath::Cos(X), 0.5);
		Fy *= Cf; Fx *= Cf;
	}

	Out.Fx = static_cast<float>(Fx);
	Out.Fy = static_cast<float>(Fy);
	Out.CombinedSlip = static_cast<float>(FMath::Max(SLat, SLon));
	return Out;
}
