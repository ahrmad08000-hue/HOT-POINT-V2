#include "DVKVehicleDataAsset.h"
#include "Curves/CurveFloat.h"

namespace
{
	UCurveFloat* MakeCurve(UObject* Outer, const TArray<FVector4>& Keys)
	{
		UCurveFloat* Curve = NewObject<UCurveFloat>(Outer, NAME_None, RF_Public);
		for (const FVector4& K : Keys)
		{
			const FKeyHandle Handle = Curve->FloatCurve.AddKey(static_cast<float>(K.X), static_cast<float>(K.Y));
			FRichCurveKey& Key = Curve->FloatCurve.GetKey(Handle);
			Key.InterpMode = RCIM_Cubic;
			Key.TangentMode = RCTM_Break;
			Key.ArriveTangent = static_cast<float>(K.Z);
			Key.LeaveTangent = static_cast<float>(K.W);
		}
		return Curve;
	}

	// A field the reference's asset leaves out arrives as 0 and means "the model's own default": the data is merged component by
	// component (a slip reduction with only its steering part set must not get a camber factor of 0, which would remove all grip).
	FDVKSlipReduction MergeSlipReduction(const FVector4& V, const FDVKSlipReduction& Default)
	{
		return FDVKSlipReduction{ V.X != 0.0 ? (float)V.X : Default.Steering, V.Y != 0.0 ? (float)V.Y : Default.SteeringEQ,
			V.Z != 0.0 ? (float)V.Z : Default.CamberMin, V.W != 0.0 ? (float)V.W : Default.CamberMax };
	}

	FVector2D MergeVector2D(const FVector2D& V, const FVector2D& Default)
	{
		return FVector2D(V.X != 0.0 ? V.X : Default.X, V.Y != 0.0 ? V.Y : Default.Y);
	}
}

void UDVKVehicleDataAsset::ApplyOriginalPreset(const FDVKCarPresetRow& R)
{
	if (R.LongitudinalCurveKeys.Num() < 2 || R.LateralCurveKeys.Num() < 2)
	{
		return;
	}

	UCurveFloat* LonCurve = MakeCurve(this, R.LongitudinalCurveKeys);
	UCurveFloat* LatCurve = MakeCurve(this, R.LateralCurveKeys);
	UCurveFloat* LatArcade = R.LateralCurveArcadeKeys.Num() > 1 ? MakeCurve(this, R.LateralCurveArcadeKeys) : nullptr;

	for (FDVKTireSettings* T : { &FrontTire, &RearTire })
	{
		T->Model = EDVKTireModel::Original;
		T->LongitudinalMuCurve = LonCurve;
		T->LateralMuCurveDeg = LatCurve;
		T->LateralMuCurveArcadeDeg = LatArcade;

		static const FDVKTireSettings Defaults;
		T->AdherentPeakPart = MergeVector2D(R.AdherentPeakPart, Defaults.AdherentPeakPart);
		T->SlipAreaFactor = MergeVector2D(R.SlipAreaFactor, Defaults.SlipAreaFactor);
		T->SlipReductionArcadeSet = MergeSlipReduction(R.SlipReductionArcade, Defaults.SlipReductionArcadeSet);
		T->SlipReductionSimcadeSet = MergeSlipReduction(R.SlipReductionSimcade, Defaults.SlipReductionSimcadeSet);

		T->bLateralLongMixClamp = R.bLateralLongMixClamp;
		T->LateralExpMix = R.LateralExpMix;
		T->LateralExpMixAmount = R.LateralExpMixAmount;
		T->LongitudinalExpMix = R.LongitudinalExpMix;
		T->LongitudinalExpMixAmount = R.LongitudinalExpMixAmount;
		T->ContactCamberStiffness = R.ContactCamberStiffness;
		T->LateralLongMix = R.LateralLongMix > 0.f ? R.LateralLongMix : 0.5f;
		// In the reference a contact optimal load of 0 disables the load-based slip scaling.
		T->OptimalLoadN = R.OptimalLoadN;
		T->bPlayerMode = true;
		T->OriginalCache.bValid = false;
	}
}
