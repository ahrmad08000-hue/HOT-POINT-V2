#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DVKTypes.h"
#include "DVKDriftScoreComponent.generated.h"

class UDVKVehicleComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDVKOnDriftChanged, float, ChainScore, float, Multiplier);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDVKOnDriftBanked, float, BankedScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDVKOnDriftLost);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDVKOnDriftBonus, EDVKDriftBonus, Bonus, float, Score);

UCLASS(ClassGroup = (Vehicle), meta = (BlueprintSpawnableComponent))
class DRIFTVEHICLEKIT_API UDVKDriftScoreComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDVKDriftScoreComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift")
	TObjectPtr<UDVKVehicleComponent> Vehicle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift")
	bool bOverrideSettings = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift", meta = (EditCondition = "bOverrideSettings"))
	FDVKDriftScoreSettings Settings;

	UPROPERTY(BlueprintAssignable, Category = "Drift") FDVKOnDriftChanged OnChainChanged;
	UPROPERTY(BlueprintAssignable, Category = "Drift") FDVKOnDriftBanked OnBanked;
	UPROPERTY(BlueprintAssignable, Category = "Drift") FDVKOnDriftLost OnLost;
	UPROPERTY(BlueprintAssignable, Category = "Drift") FDVKOnDriftBonus OnBonus;

	UFUNCTION(BlueprintPure, Category = "Drift") float GetChainScore() const { return ChainScore; }
	UFUNCTION(BlueprintPure, Category = "Drift") float GetMultiplier() const { return Multiplier; }
	UFUNCTION(BlueprintPure, Category = "Drift") float GetMultiplierBar() const { return MultiplierBar; }
	UFUNCTION(BlueprintPure, Category = "Drift") float GetTotalScore() const { return TotalScore; }
	UFUNCTION(BlueprintPure, Category = "Drift") float GetReputation() const { return Reputation; }
	UFUNCTION(BlueprintPure, Category = "Drift") bool IsDrifting() const { return bInDrift; }

	UFUNCTION(BlueprintCallable, Category = "Drift") void BreakChain();

	/**
	 * POINT CHAUD (01/11, T02s): throws the running chain away, nothing banked (BreakChain now banks it). OnLost is broadcast when a
	 * chain existed. For a reset of the car (back to the start, teleport, change of car or of driving mode).
	 */
	UFUNCTION(BlueprintCallable, Category = "Drift") void LoseChain();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void Bank();
	void ResetDrift();
	void AwardBonus(EDVKDriftBonus Bonus, float BonusScore);

	float ChainScore = 0.f;
	float Multiplier = 1.f;
	float MultiplierBar = 0.f;
	float TotalScore = 0.f;
	float Reputation = 0.f;
	float OutsideTime = 0.f;
	float QualifyTimer = 0.f;
	float DriftTime = 0.f;
	bool bInDrift = false;

	bool bHighSpeedAwarded = false;
	bool bLongDriftAwarded = false;
	bool bVeryLongDriftAwarded = false;
	bool bExtremeLongDriftAwarded = false;

	float AngleBonusTimers[3] = {};
	float AirTimer = 0.f;
	bool bAirBonusGiven = false;
};
