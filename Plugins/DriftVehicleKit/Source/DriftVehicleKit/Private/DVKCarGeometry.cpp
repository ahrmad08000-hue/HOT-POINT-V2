#include "DVKCarGeometry.h"
#include "DVKVehicleDataAsset.h"

void UDVKGeometryLibrary::ApplyCarSetup(UDVKVehicleDataAsset* Asset, const FDVKCarPresetRow& Preset, const FDVKCarGeometryRow& Geometry)
{
	if (!Asset)
	{
		return;
	}
	Asset->ApplyPresetRow(Preset);
	ApplyGeometryRow(Asset, Geometry);
}

void UDVKGeometryLibrary::ApplyGeometryRow(UDVKVehicleDataAsset* Asset, const FDVKCarGeometryRow& R)
{
	if (!Asset)
	{
		return;
	}
	Asset->Modify();

	// The suspension top mount sits above the wheel centre by half the travel, so that at rest the wheel centre
	// ends up near WheelCenterZCm.
	const float FrontTravel = Asset->FrontSuspension.TravelCm;
	const float RearTravel = Asset->RearSuspension.TravelCm;

	if (R.FrontAxleXCm != 0.f || R.FrontTrackCm > 0.f)
	{
		const float Z = R.WheelCenterZCm + FrontTravel * 0.5f;
		Asset->FrontLeft.Location = FVector(R.FrontAxleXCm, -R.FrontTrackCm * 0.5f, Z);
		Asset->FrontRight.Location = FVector(R.FrontAxleXCm, R.FrontTrackCm * 0.5f, Z);
	}
	if (R.RearAxleXCm != 0.f || R.RearTrackCm > 0.f)
	{
		const float Z = R.WheelCenterZCm + RearTravel * 0.5f;
		Asset->RearLeft.Location = FVector(R.RearAxleXCm, -R.RearTrackCm * 0.5f, Z);
		Asset->RearRight.Location = FVector(R.RearAxleXCm, R.RearTrackCm * 0.5f, Z);
	}

	if (R.MassKg > 0.f)
	{
		Asset->MassKg = R.MassKg;
		// SetCenterOfMass() takes an offset from the centre the engine computes, i.e. the reference's COMNudge.
		// (Using the absolute position here would shift the centre of mass by its own height.)
		if (R.ComNudgeXCm != 0.f || R.ComNudgeYCm != 0.f || R.ComNudgeZCm != 0.f)
		{
			Asset->CenterOfMassOffset = FVector(R.ComNudgeXCm, R.ComNudgeYCm, R.ComNudgeZCm);
		}
	}
	if (R.InertiaScale > 0.f)
	{
		Asset->InertiaTensorScale = FVector(R.InertiaScale);
	}
	if (R.AngularDamping > 0.f) Asset->AngularDamping = R.AngularDamping;
	if (R.LinearDamping > 0.f) Asset->LinearDamping = R.LinearDamping;
	if (R.InertiaRollKgM2 > 0.f && R.InertiaPitchKgM2 > 0.f && R.InertiaYawKgM2 > 0.f)
	{
		Asset->TargetInertiaKgM2 = FVector(R.InertiaRollKgM2, R.InertiaPitchKgM2, R.InertiaYawKgM2);
		Asset->bMatchTargetInertia = true;
	}

	const EDVKSuspensionType Type = R.SuspensionType == 2 ? EDVKSuspensionType::MacPherson : EDVKSuspensionType::Basic;
	Asset->FrontSuspension.Type = Type;
	Asset->RearSuspension.Type = Type;
	Asset->MarkPackageDirty();
}
