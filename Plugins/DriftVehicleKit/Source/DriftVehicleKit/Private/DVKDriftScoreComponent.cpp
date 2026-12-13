#include "DVKDriftScoreComponent.h"
#include "DVKVehicleComponent.h"
#include "DVKVehicleDataAsset.h"
#include "GameFramework/Actor.h"

UDVKDriftScoreComponent::UDVKDriftScoreComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UDVKDriftScoreComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!Vehicle && GetOwner())
	{
		Vehicle = GetOwner()->FindComponentByClass<UDVKVehicleComponent>();
	}
}

void UDVKDriftScoreComponent::AwardBonus(EDVKDriftBonus Bonus, float BonusScore)
{
	ChainScore += BonusScore;
	if (Vehicle && Vehicle->VehicleData)
	{
		Vehicle->AddNitroPercent(Vehicle->VehicleData->NitroRecharge.ForBonus(Bonus));
	}
	OnBonus.Broadcast(Bonus, BonusScore);
}

void UDVKDriftScoreComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Vehicle) return;

	const FDVKDriftScoreSettings* Active = &Settings;
	if (!bOverrideSettings && Vehicle->VehicleData)
	{
		Active = &Vehicle->VehicleData->DriftScore;
	}
	const FDVKDriftScoreSettings& S = *Active;

	const FDVKTelemetry& T = Vehicle->GetTelemetry();
	const float AngleDeg = FMath::Abs(T.RearAxleDriftAngleDeg);
	const float AngleRad = FMath::DegreesToRadians(AngleDeg);

	// Rating: n = 2 * sum(|v_lat| rear wheels) + 0.5 * |angle_rad|; 0 below threshold or above 90 deg
	float Rating = 0.f;
	if (AngleRad >= S.MinAngleRad && AngleDeg < 90.f)
	{
		Rating = 2.f * T.RearWheelLateralSpeedSum + 0.5f * AngleRad;
		if (Rating < 1.f) Rating = 0.f;
	}

	const bool bQualifies = Rating > 0.f && T.SpeedKph >= S.MinSpeedKph;

	if (bQualifies)
	{
		QualifyTimer += DeltaTime;
	}
	else
	{
		QualifyTimer = 0.f;
	}

	if (!bInDrift && QualifyTimer >= S.TimeToStartDrift)
	{
		bInDrift = true;
		ChainScore = S.StartingScore;
		Multiplier = 1.f;
		MultiplierBar = 0.f;
		DriftTime = 0.f;
		OutsideTime = 0.f;
		bHighSpeedAwarded = false;
		bLongDriftAwarded = false;
		bVeryLongDriftAwarded = false;
		bExtremeLongDriftAwarded = false;
		FMemory::Memzero(AngleBonusTimers, sizeof(AngleBonusTimers));
		AirTimer = 0.f;
		bAirBonusGiven = false;
	}

	if (!bInDrift) return;

	if (AngleDeg >= 90.f)
	{
		Multiplier = 1.f;
		MultiplierBar = 0.f;
	}

	if (bQualifies)
	{
		OutsideTime = 0.f;
		DriftTime += DeltaTime;

		ChainScore += Rating * DeltaTime;

		const float R = FMath::Clamp(0.6f * Rating, 15.f, 75.f);
		MultiplierBar += R * S.MultiplierGrowModifier / Multiplier * DeltaTime;
		while (MultiplierBar >= 0.15f && Multiplier < S.MaxMultiplier)
		{
			MultiplierBar -= 0.15f;
			Multiplier = FMath::Min(Multiplier + S.MultiplierGrowthStep, S.MaxMultiplier);
		}

		if (T.SpeedKph >= S.HighSpeedThresholdKph && !bHighSpeedAwarded)
		{
			AwardBonus(EDVKDriftBonus::HighSpeed, S.HighSpeedScore);
			bHighSpeedAwarded = true;
		}
		else if (T.SpeedKph < S.HighSpeedRearmKph)
		{
			bHighSpeedAwarded = false;
		}

		if (!bLongDriftAwarded && DriftTime >= S.LongDriftSec)
		{
			AwardBonus(EDVKDriftBonus::LongDrift, S.LongDriftScore);
			bLongDriftAwarded = true;
		}
		if (!bVeryLongDriftAwarded && DriftTime >= S.VeryLongDriftSec)
		{
			AwardBonus(EDVKDriftBonus::VeryLongDrift, S.VeryLongDriftScore);
			bVeryLongDriftAwarded = true;
		}
		if (!bExtremeLongDriftAwarded && DriftTime >= S.ExtremeLongDriftSec)
		{
			AwardBonus(EDVKDriftBonus::ExtremeLongDrift, S.ExtremeLongDriftScore);
			bExtremeLongDriftAwarded = true;
		}

		const struct { FVector2D Range; float Score; EDVKDriftBonus Bonus; } AngleBonuses[3] = {
			{S.GoodAngleRange, S.GoodAngleScore, EDVKDriftBonus::GoodAngle},
			{S.GreatAngleRange, S.GreatAngleScore, EDVKDriftBonus::GreatAngle},
			{S.ExtremeAngleRange, S.ExtremeAngleScore, EDVKDriftBonus::ExtremeAngle},
		};
		for (int32 i = 0; i < 3; ++i)
		{
			if (AngleDeg >= AngleBonuses[i].Range.X && AngleDeg <= AngleBonuses[i].Range.Y)
			{
				AngleBonusTimers[i] += DeltaTime;
				if (AngleBonusTimers[i] >= S.AngleBonusHoldSec)
				{
					AwardBonus(AngleBonuses[i].Bonus, AngleBonuses[i].Score);
					AngleBonusTimers[i] -= S.AngleBonusHoldSec;
				}
			}
			else
			{
				AngleBonusTimers[i] = 0.f;
			}
		}

		bool bAllAirborne = true;
		for (int32 i = 0; i < 4; ++i)
		{
			if (Vehicle->GetWheelState(i).bGrounded) { bAllAirborne = false; break; }
		}
		if (bAllAirborne)
		{
			AirTimer += DeltaTime;
			if (!bAirBonusGiven && AirTimer >= S.OnAirThresholdSec)
			{
				AwardBonus(EDVKDriftBonus::OnAir, S.OnAirScore);
				bAirBonusGiven = true;
			}
		}
		else
		{
			AirTimer = 0.f;
			bAirBonusGiven = false;
		}

		OnChainChanged.Broadcast(ChainScore, Multiplier);
	}
	else
	{
		OutsideTime += DeltaTime;
		if (OutsideTime >= S.TimeToEndDrift)
		{
			Bank();
		}
	}
}

void UDVKDriftScoreComponent::Bank()
{
	const FDVKDriftScoreSettings& S = (bOverrideSettings || !Vehicle || !Vehicle->VehicleData)
		? Settings : Vehicle->VehicleData->DriftScore;

	const float Payout = FMath::RoundToFloat(ChainScore * Multiplier);
	if (Payout >= S.MinBankScore)
	{
		TotalScore += Payout;
		Reputation += FMath::RoundToFloat(FMath::Sqrt(ChainScore * Multiplier));
		OnBanked.Broadcast(Payout);
	}
	else
	{
		OnLost.Broadcast();
	}
	ResetDrift();
}

void UDVKDriftScoreComponent::BreakChain()
{
	if (!bInDrift && ChainScore <= 0.f) return;

	const float Payout = FMath::RoundToFloat(ChainScore);
	if (Payout > 0.f)
	{
		TotalScore += Payout;
		Reputation += FMath::RoundToFloat(FMath::Sqrt(ChainScore));
		OnBanked.Broadcast(Payout);
	}
	else
	{
		OnLost.Broadcast();
	}
	ResetDrift();
}

void UDVKDriftScoreComponent::LoseChain()
{
	// POINT CHAUD (01/11, T02s): like BreakChain, without adding anything to TotalScore or Reputation
	if (bInDrift || ChainScore > 0.f)
	{
		OnLost.Broadcast();
	}
	ResetDrift();
}

void UDVKDriftScoreComponent::ResetDrift()
{
	ChainScore = 0.f;
	Multiplier = 1.f;
	MultiplierBar = 0.f;
	OutsideTime = 0.f;
	QualifyTimer = 0.f;
	DriftTime = 0.f;
	bInDrift = false;
	bHighSpeedAwarded = false;
	bLongDriftAwarded = false;
	bVeryLongDriftAwarded = false;
	bExtremeLongDriftAwarded = false;
	FMemory::Memzero(AngleBonusTimers, sizeof(AngleBonusTimers));
	AirTimer = 0.f;
	bAirBonusGiven = false;
}
