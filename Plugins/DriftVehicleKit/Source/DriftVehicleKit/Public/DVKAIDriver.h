#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DVKAIDriver.generated.h"

class UDVKVehicleComponent;
class USplineComponent;

/**
 * Settings of the automatic driver. The names marked "reference" are the fields of the reference's AIInfoDataAsset (ai_race_info.csv) that its
 * grip driver (UDVKAIStateGripFollowSpline) reads; see Core/IA_CONDUITE.md for what the reference's code does and what is reproduced here.
 */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKAIDriverSettings
{
	GENERATED_BODY()

	/** game: AIRacingVehicleSteeringPredictionBase (cm; 100 to 2500, median 1000). Scales the look-ahead distance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteeringPredictionBaseCm = 1000.f;
	/**
	 * game: MaxSpeedPercentages (0.28 to 1, median 0.9). In the reference it scales a speed formula that is not physical (it saturates at
	 * 300 km/h for any radius above 9 m and the AI makes up for it with a 1.4 to 2.2 grip multiplier). Here it is the share of the
	 * lateral grip of the tyres the driver uses in a corner, which keeps the structure (three horizons, braking on over-speed) and the pace ranking.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GripUsage = 0.9f;
	/** Cap of the target speed on a straight, km/h. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpeedLimitKph = 300.f;
	/** Deceleration (g) the driver counts on to brake for a corner ahead. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PlannedBrakingG = 0.7f;
	/** game: over-speed brake gain K (5): the brake is (speed / target speed - 1) * K. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OverSpeedBrakeGain = 5.f;
	/** game: PerfecLineOffsetRange (cm): amplitude of a random lateral offset of the line, redrawn every 0.1 s. 0 = the exact line. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LineOffsetRangeCm = 0.f;
	/** game: TimeToReturnToRoad (s): below 3 km/h for this long, the car is put back on the path (+25 cm up). 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StuckTeleportSeconds = 5.f;
};

/** What the driver asks of the car this step. */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKAIDriverOutput
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) float Throttle = 0.f;
	UPROPERTY(BlueprintReadOnly) float Brake = 0.f;
	/** -1 (left) .. 1 (right), a fraction of the steering lock: it is an angle command, so it is meant for a car without the pad steering aid. */
	UPROPERTY(BlueprintReadOnly) float Steer = 0.f;
	UPROPERTY(BlueprintReadOnly) float TargetSpeedKph = 0.f;
	UPROPERTY(BlueprintReadOnly) float SpeedKph = 0.f;
	/** Smallest radius of the path over the three horizons, cm. */
	UPROPERTY(BlueprintReadOnly) float CurveRadiusCm = 0.f;
	/** Distance of the car from the path, cm (positive = to the right of the path direction). */
	UPROPERTY(BlueprintReadOnly) float LateralErrorCm = 0.f;
	UPROPERTY(BlueprintReadOnly) float PathPositionCm = 0.f;
};

/**
 * Automatic driver that follows a path (a closed circuit or an open road) the way the reference's grip AI does: it looks ahead by a distance
 * that grows with speed, measures the curvature of the path at three horizons to choose a target speed, brakes in proportion to the
 * over-speed, steers by pursuing two look-ahead points. Give it a path with SetPath / SetPathFromSpline; it finds the vehicle component on its owner.
 *
 * With bApplyToVehicle it drives the vehicle component itself (and switches the pad steering aid off, since it commands an angle). A Pawn
 * that mixes player and AI input leaves it off and reads GetOutput().
 */
UCLASS(ClassGroup = (Vehicle), meta = (BlueprintSpawnableComponent))
class DRIFTVEHICLEKIT_API UDVKAIDriverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDVKAIDriverComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI") FDVKAIDriverSettings Settings;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI") bool bActive = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI") bool bApplyToVehicle = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI") TObjectPtr<UDVKVehicleComponent> Vehicle;

	/** Path points (cm, world). The path is resampled every StepCm. A closed path joins its end to its start. */
	UFUNCTION(BlueprintCallable, Category = "AI") void SetPath(const TArray<FVector>& Points, bool bClosed, float StepCm = 100.f);
	UFUNCTION(BlueprintCallable, Category = "AI") void SetPathFromSpline(USplineComponent* Spline, float StepCm = 100.f);
	UFUNCTION(BlueprintPure, Category = "AI") bool HasPath() const { return Points.Num() > 3; }
	UFUNCTION(BlueprintPure, Category = "AI") float GetPathLengthCm() const { return Length; }
	UFUNCTION(BlueprintPure, Category = "AI") FVector GetPathPoint(float PositionCm) const;
	UFUNCTION(BlueprintPure, Category = "AI") const FDVKAIDriverOutput& GetOutput() const { return Output; }
	/** Number of times the car was put back on the path because it was stuck. */
	UPROPERTY(BlueprintReadOnly, Category = "AI") int32 StuckRecoveries = 0;
	/** Distance travelled along the path since the driver was started, cm (counts laps on a closed path). */
	UPROPERTY(BlueprintReadOnly, Category = "AI") float DistanceDrivenCm = 0.f;

	/** Put the car on the path at PositionCm, heading along it, and forget the driver's memory. */
	UFUNCTION(BlueprintCallable, Category = "AI") void PlaceOnPath(float PositionCm, float HeightCm = 60.f);

	/** One driving step (called by the tick; callable by hand). */
	UFUNCTION(BlueprintCallable, Category = "AI") void Step(float DeltaTime);

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	TArray<FVector> Points;
	TArray<float> Cumulative;
	float Length = 0.f;
	bool bLoop = false;

	FDVKAIDriverOutput Output;
	float PathPos = 0.f;
	bool bHavePos = false;
	float PrevThrottle = 0.f, PrevBrake = 0.f;
	float RadiusSmoothed = 1e5f;
	float StuckTime = 0.f;
	float OffsetTimer = 0.f, RandomOffset = 0.f;
	float PrevPathPos = 0.f;

	float Wrap(float S) const;
	FVector PointAt(float S) const;
	FVector TangentAt(float S) const;
	float Nearest(const FVector& Pos, float Around, float Window) const;
	float LocalRadius(float S) const;
	float Mu = 1.f; // peak lateral friction coefficient of the front tyres
};
