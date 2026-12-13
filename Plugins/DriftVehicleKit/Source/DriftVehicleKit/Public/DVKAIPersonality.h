#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "DVKAIPersonality.generated.h"

/**
 * Driver personality values (aggressiveness, drift behaviour, obstacle handling) taken from the original game.
 * Data only. UDVKAIDriverComponent follows a path with the reference's "race" grip driver, which reads none of these values: the reference's
 * personality stack (traffic, drift, obstacle avoidance) is the only reader and is not reproduced. Import DVK_AIPersonalities.csv with this row type.
 * A value of 0 usually means "not set in the source asset".
 * Known differences with the reference's structure: it also has DistanceToResetStuckCounter (not stored here), ObstacleScanSize is a vector there
 * (a single float here), and SimulatedPointsRange / SimulatedTimeRange are 2D vectors there; Turns_*, SimulatedPointsRange,
 * SimulatedTimeRange and MaxRoadWidthUsed have no reader in the reference's code.
 */
USTRUCT(BlueprintType)
struct DRIFTVEHICLEKIT_API FDVKAIPersonalityRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AvoidDuration = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AvoidObstacleScanDistance = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AvoidThrottleMultiplier = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BackOffThrottleA = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BackOffThrottleB = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BonusScoreMultiplier = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ContinueDrift_AimAngleFactor = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ContinueDrift_MaxSlipThrottle = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ContinueDrift_VehicleSpeed = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Difficulty = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriftGriReduction = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriftScoreFactor = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Drift_CornerCenterAcceleration = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Drift_RearDriftAngle = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Drift_StepRadiusChange = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DurationOfLowSpeedToConsiderStuck = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxRoadWidthUsed = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MinTimeToCollisionToConsider = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NoDriftFor = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ObstacleAvoidanceDistanceA = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ObstacleAvoidanceDistanceB = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ObstacleScanSize = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OtherCarsMaxSpeedToAvoid = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OwnSpeedMaxToConsider = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SimulatedPointsRange = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SimulatedTimeRange = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlowDownBrakeForceFail = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlowDownBrakeForceNormal = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlowDownFailChance = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpeedDifferenceMinToConsider = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpeedDifferenceToSlowDown = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpeedOffRoadToConsiderStuck = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TimeStuckOffRoadToTeleport = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Turns_MinTurnAngle = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Turns_ScanDistance = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool Turns_SlowBeforeTurns = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bIsTraffic = false;
};
