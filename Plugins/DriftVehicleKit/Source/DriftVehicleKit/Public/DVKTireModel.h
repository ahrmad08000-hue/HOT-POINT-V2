#pragma once

#include "CoreMinimal.h"
#include "DVKTypes.h"

struct DRIFTVEHICLEKIT_API FDVKTireForces
{
	float Fx = 0.f;            // N, along the wheel's rolling direction
	float Fy = 0.f;            // N, sideways
	float CombinedSlip = 0.f;  // normalised, 1 = at peak
};

/** Pure functions: no state, safe to call from any thread. */
class DRIFTVEHICLEKIT_API FDVKTireModel
{
public:
	/** Magic formula F(x) = D sin(C atan(Bx - E(Bx - atan Bx))). */
	static float Pacejka(const FDVKPacejkaParams& P, float X);

	/** Returns the slip value where the Pacejka curve peaks and the curve value there. */
	static void PacejkaPeak(const FDVKPacejkaParams& P, float& OutXPeak, float& OutYPeak);

	/**
	 * Normalised grip curve: input 1 = slip at peak force, output 1 = peak force.
	 * Beyond the peak the output follows the chosen model.
	 */
	static float NormalisedCurve(const FDVKTireSettings& S, const FDVKPacejkaParams& P, float XPeak, float YPeak, float SlipNormalised);

	/**
	 * Combined-slip tyre force.
	 * @param LoadN        vertical load
	 * @param SlipRatio    (wheel surface speed - ground speed) / max(|speed|), signed
	 * @param SlipAngleRad angle between wheel heading and contact velocity, signed
	 * @param CamberRad    wheel camber, positive = top out
	 * @param GripScale    external multiplier (temperature, surface, wet...)
	 */
	static FDVKTireForces Compute(const FDVKTireSettings& S, float LoadN, float SlipRatio, float SlipAngleRad,
		float CamberRad, float GripScale);

	/** Scan the curves of an Original tyre (peak, adhesion point, end of curve). Called once at start. */
	static void BuildOriginalCache(const FDVKTireSettings& S);

	/**
	 * The reference's Original tyre force model (curves, exponential combined-slip mixing, friction-ellipse shaping).
	 * @param SlipRatio    (wheel surface speed - ground speed) / ground speed (unnormalised below 1 m/s)
	 * @param SlipAngleDeg atan(lateral speed / |longitudinal speed|) in degrees
	 * Returns Fx (forward on the vehicle when the wheel is faster than the ground) and Fy carrying the sign of the slip angle.
	 */
	static FDVKTireForces ComputeOriginal(const FDVKTireSettings& S, float LoadN, float SlipRatio, float SlipAngleDeg,
		float CamberDeg, float GripScale);

	/** Maps tyre temperature to a state and a grip multiplier. */
	static EDVKTireTemperatureState TemperatureState(const FDVKTireThermalSettings& T, float TempC);
	static float TemperatureGripMultiplier(const FDVKTireThermalSettings& T, float TempC);
};
