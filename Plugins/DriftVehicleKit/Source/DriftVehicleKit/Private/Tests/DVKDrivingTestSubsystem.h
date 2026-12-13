#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "DVKDrivingTestSubsystem.generated.h"

class AActor;
class UBoxComponent;
class UDVKVehicleComponent;
class UDVKDriftScoreComponent;
class UDVKAIDriverComponent;
class UDVKVehicleDataAsset;
class UDataTable;

/**
 * Headless driving test, run inside a real (windowless) game session:
 *
 *   UnrealEditor.exe <project> /Engine/Maps/Entry -game -nullrhi -nosound -unattended -DVKTest
 *       -DVKCars=car_046,car_002 -DVKOut=<report.txt> -UseFixedTimeStep -FixedFrameRate=60
 *
 * It only exists when -DVKTest is on the command line. It imports the CSV tables, builds each car from the reference's
 * data, drives it on a flat floor (0-100 km/h, braking, cornering, drift) and writes a report, then quits.
 */
UCLASS()
class UDVKDrivingTestSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return !bFinished; }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDVKDrivingTestSubsystem, STATGROUP_Tickables); }
	virtual ETickableTickType GetTickableTickType() const override { return ETickableTickType::Always; }

private:
	struct FCar
	{
		AActor* Actor = nullptr;
		UBoxComponent* Body = nullptr;
		UDVKVehicleComponent* Veh = nullptr;
		UDVKDriftScoreComponent* Drift = nullptr;
		UDVKAIDriverComponent* AI = nullptr;
	};

	enum class EPhase : uint8 { WaitWorld, Run, Done };
	enum class EScenario : uint8 { Rest, Accel, Brake, Corner, Drift, Slide, Lap, Count };

	void Add(const FString& Line);
	void Warn(const FString& Line);
	void Check(bool bOk, const FString& What, const FString& Value);
	UDataTable* LoadTable(UScriptStruct* RowStruct, const FString& Path);
	void StartRun();
	void BeginCar();
	void BeginScenario();
	bool UpdateScenario(float Dt);
	void EndScenario();
	void Finish();
	FCar SpawnCar(const FVector& Where);

	EPhase Phase = EPhase::WaitWorld;
	bool bFinished = false;
	bool bQuiet = false; // -DVKQuiet: leave out the indented trace lines of the report

	TArray<FString> Lines;
	int32 Warnings = 0;
	FString OutPath;
	TArray<FString> CarNames;
	int32 CarIndex = -1;
	EScenario Scenario = EScenario::Count;

	// Referenced by UPROPERTY so that a garbage collection during the long runs does not free them.
	UPROPERTY() TObjectPtr<UDataTable> Presets;
	UPROPERTY() TObjectPtr<UDataTable> Geometry;
	UPROPERTY() TObjectPtr<UDataTable> Tuning;
	bool bWheel = false; // -DVKWheel: steering wheel input, the steering aid is not applied
	bool bTcs = false; // -DVKTcs: switch the traction control on from a standstill (to see how much of the 0-100 gap is wheelspin)
	bool bTuned = false; // -DVKTuned: fit each car with the highest stage of every performance part the reference has for it
	UPROPERTY() TObjectPtr<UDVKVehicleDataAsset> Asset;	const struct FDVKCarPresetRow* Preset = nullptr;

	FCar Car;
	float Elapsed = 0.f;
	float DtSum = 0.f;
	int32 DtCount = 0;
	TWeakObjectPtr<AActor> Floor;

	// per-scenario state
	bool bStarted = false;
	FVector StartLoc = FVector::ZeroVector;
	float T100 = -1.f, T200 = -1.f, V10 = 0.f, MaxRpm = 0.f, AccSum = 0.f, RadiusSum = 0.f, MaxAngle = 0.f, MinSpeed = 999.f;
	int32 MaxGear = 0, AccN = 0;
	TArray<FVector> LapPath;
	float LapLength = 0.f, LapMaxError = 0.f, LapMaxSpeed = 0.f, LapSpeedSum = 0.f;
	int32 LapSamples = 0;
	float AccIntegral = 0.f, AySmooth = 0.f, PeakAy = 0.f, PeakAySteer = 0.f, PeakAySpeed = 0.f, HoldTime = 0.f, NextLogT = 0.f, LastLogSpeed = 0.f, LastLogT = 0.f, PeakTorqueSeen = 0.f, PeakPowerKw = 0.f;
	bool bBad = false;
};
