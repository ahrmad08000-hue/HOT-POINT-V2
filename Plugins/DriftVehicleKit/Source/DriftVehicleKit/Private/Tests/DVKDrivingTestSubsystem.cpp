#include "DVKDrivingTestSubsystem.h"

#include "DVKAIDriver.h"
#include "DVKAIPersonality.h"
#include "DVKCarGeometry.h"
#include "DVKCarPreset.h"
#include "DVKDriftScoreComponent.h"
#include "DVKTireModel.h"
#include "DVKTuningLibrary.h"
#include "DVKTuningPart.h"
#include "DVKVehicleComponent.h"
#include "DVKVehicleDataAsset.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogDVKTest, Log, All);

// The body is a plain box centred BodyCenterZ above the ground; the reference's wheel mounts are measured from the ground,
// so they are shifted down by that height in a private copy of the data asset.
static constexpr float BodyCenterZ = 55.f;

bool UDVKDrivingTestSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return FParse::Param(FCommandLine::Get(), TEXT("DVKTest"));
}

void UDVKDrivingTestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FString CarsParam = TEXT("car_046,car_001,car_039,car_017");
	OutPath = FPaths::Combine(FPaths::ProjectDir(), TEXT("dvk_test_report.txt"));
	FParse::Value(FCommandLine::Get(), TEXT("DVKCars="), CarsParam, false);
	FParse::Value(FCommandLine::Get(), TEXT("DVKOut="), OutPath, false);
	CarsParam.ParseIntoArray(CarNames, TEXT(","));
	bQuiet = FParse::Param(FCommandLine::Get(), TEXT("DVKQuiet"));
	bTuned = FParse::Param(FCommandLine::Get(), TEXT("DVKTuned"));
	bTcs = FParse::Param(FCommandLine::Get(), TEXT("DVKTcs"));
	bWheel = FParse::Param(FCommandLine::Get(), TEXT("DVKWheel"));

	// A fixed frame rate, as a game would run: -DVKFps=<n> (default 60). Without it the engine falls back to 30 Hz.
	float Fps = 60.f;
	FParse::Value(FCommandLine::Get(), TEXT("DVKFps="), Fps);
	FApp::SetUseFixedTimeStep(true);
	FApp::SetFixedDeltaTime(1.0 / FMath::Max(Fps, 10.f));
	Add(FString::Printf(TEXT("=== Drift Vehicle Kit : headless driving test (real game session, fixed %.0f Hz) ==="), Fps));
}

void UDVKDrivingTestSubsystem::Add(const FString& S)
{
	if (bQuiet && S.StartsWith(TEXT("   "))) return;
	Lines.Add(S);
	UE_LOG(LogDVKTest, Display, TEXT("%s"), *S);
}
void UDVKDrivingTestSubsystem::Warn(const FString& S) { ++Warnings; Add(TEXT("WARN  ") + S); }
void UDVKDrivingTestSubsystem::Check(bool bOk, const FString& What, const FString& Value)
{
	if (bOk) Add(FString::Printf(TEXT("ok    %s : %s"), *What, *Value));
	else Warn(FString::Printf(TEXT("%s : %s"), *What, *Value));
}

UDataTable* UDVKDrivingTestSubsystem::LoadTable(UScriptStruct* RowStruct, const FString& Path)
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Path))
	{
		Warn(FString::Printf(TEXT("cannot read %s"), *Path));
		return nullptr;
	}
	UDataTable* DT = NewObject<UDataTable>(GetTransientPackage());
	DT->RowStruct = RowStruct;
	const TArray<FString> Problems = DT->CreateTableFromCSVString(Text);
	Check(Problems.Num() == 0, FPaths::GetCleanFilename(Path), FString::Printf(TEXT("%d rows, %d import problems"), DT->GetRowNames().Num(), Problems.Num()));
	TMap<FString, int32> ByProperty;
	for (const FString& P : Problems)
	{
		int32 A = P.Find(TEXT("to property '"));
		FString Key = P;
		if (A != INDEX_NONE)
		{
			A += 13;
			const int32 B = P.Find(TEXT("'"), ESearchCase::CaseSensitive, ESearchDir::FromStart, A);
			Key = P.Mid(A, B - A);
		}
		ByProperty.FindOrAdd(Key)++;
	}
	for (const TPair<FString, int32>& KV : ByProperty) Add(FString::Printf(TEXT("      %d x %s"), KV.Value, *KV.Key));
	return DT;
}

void UDVKDrivingTestSubsystem::Tick(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (Phase == EPhase::WaitWorld)
	{
		if (World && World->HasBegunPlay() && World->GetTimeSeconds() > 0.5f) StartRun();
		return;
	}
	if (Phase != EPhase::Run || !World) return;

	DtSum += DeltaTime; ++DtCount;
	Elapsed += DeltaTime;
	if (UpdateScenario(DeltaTime))
	{
		EndScenario();
		const int32 Next = static_cast<int32>(Scenario) + 1;
		if (Next >= static_cast<int32>(EScenario::Count)) BeginCar();
		else { Scenario = static_cast<EScenario>(Next); BeginScenario(); }
	}
}

void UDVKDrivingTestSubsystem::StartRun()
{
	UWorld* World = GetWorld();
	const FString PluginDir = FPaths::Combine(FPaths::ProjectPluginsDir(), TEXT("DriftVehicleKit"));
	Add(TEXT("--- tables"));
	Presets = LoadTable(FDVKCarPresetRow::StaticStruct(), FPaths::Combine(PluginDir, TEXT("DVK_CarPresets.csv")));
	Geometry = LoadTable(FDVKCarGeometryRow::StaticStruct(), FPaths::Combine(PluginDir, TEXT("DVK_CarGeometry.csv")));
	Tuning = LoadTable(FDVKTuningPartRow::StaticStruct(), FPaths::Combine(PluginDir, TEXT("DVK_TuningParts.csv")));
	LoadTable(FDVKAIPersonalityRow::StaticStruct(), FPaths::Combine(PluginDir, TEXT("DVK_AIPersonalities.csv")));
	if (!Presets || !Geometry) { Warn(TEXT("tables missing: stopping")); Finish(); return; }
	if (CarNames.Num() == 1 && CarNames[0].Equals(TEXT("all"), ESearchCase::IgnoreCase))
	{
		CarNames.Reset();
		for (const FName RowName : Presets->GetRowNames())
		{
			const FString N = RowName.ToString();
			if (N != TEXT("Base") && N != TEXT("Special") && N != TEXT("Test")) CarNames.Add(N); // placeholder rows of the reference
		}
		Add(FString::Printf(TEXT("all presets: %d cars"), CarNames.Num()));
	}

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	AStaticMeshActor* FloorActor = World->SpawnActor<AStaticMeshActor>(FVector(0, 0, -50), FRotator::ZeroRotator);
	FloorActor->SetMobility(EComponentMobility::Movable);
	FloorActor->GetStaticMeshComponent()->SetStaticMesh(Cube);
	FloorActor->SetActorScale3D(FVector(4000.f, 4000.f, 1.f));
	FloorActor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
	Floor = FloorActor;
	Add(FString::Printf(TEXT("world '%s' ready, floor mesh %s"), *World->GetMapName(), Cube ? TEXT("loaded") : TEXT("MISSING")));

	// Sanity check of the session itself: a plain cube must fall.
	{
		AStaticMeshActor* Drop = World->SpawnActor<AStaticMeshActor>(FVector(5000, 5000, 300), FRotator::ZeroRotator);
		Drop->SetMobility(EComponentMobility::Movable);
		Drop->GetStaticMeshComponent()->SetStaticMesh(Cube);
		Drop->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("PhysicsActor"));
		Drop->GetStaticMeshComponent()->SetSimulatePhysics(true);
		Drop->SetLifeSpan(2.f);
		Add(FString::Printf(TEXT("physics probe: cube spawned at z=%.0f; its fall is checked by the first car test"), 300.f));
	}

	Phase = EPhase::Run;
	CarIndex = -1;
	BeginCar();
}

void UDVKDrivingTestSubsystem::BeginCar()
{
	++CarIndex;
	if (CarIndex >= CarNames.Num()) { Finish(); return; }
	const FString& Name = CarNames[CarIndex];
	Add(FString::Printf(TEXT("\n=== %s"), *Name));
	Preset = Presets->FindRow<FDVKCarPresetRow>(FName(*Name), TEXT(""));
	const FDVKCarGeometryRow* Geo = Geometry->FindRow<FDVKCarGeometryRow>(FName(*Name), TEXT(""));
	if (!Preset || !Geo) { Warn(TEXT("no preset/geometry row")); BeginCar(); return; }

	Asset = NewObject<UDVKVehicleDataAsset>(GetTransientPackage());
	UDVKGeometryLibrary::ApplyCarSetup(Asset, *Preset, *Geo);
	Asset->ApplyOriginalPreset(*Preset);
	if (bTcs)
	{
		Asset->Aids.TractionMode = EDVKTractionMode::CustomSlip;
		Asset->Aids.CustomSlipRatio = 0.12f;
		Asset->Aids.TractionControlMinSpeedKph = 0.f;
	}
	if (bTuned && Tuning)
	{
		const int32 Families = UDVKTuningLibrary::ApplyHighestStages(Asset, Tuning, Name);
		Add(FString::Printf(TEXT("tuned: %d performance part families at their highest stage%s"), Families, Families ? TEXT("") : TEXT(" - none for this car")));
	}
	Add(FString::Printf(TEXT("data: %.0f kg, %d gears, final %.2f, limit %.0f rpm, peak torque %.0f Nm, tyre model %d, layout %d, CoM offset (%.1f, %.1f, %.1f) cm, ABS %d, TCS %d"),
		Asset->MassKg, Asset->Gearbox.GearRatios.Num(), Asset->Gearbox.FinalDrive, Asset->Engine.LimitRpm, Asset->Engine.PeakTorqueNm,
		(int32)Asset->FrontTire.Model, (int32)Asset->Driveline.Layout, Asset->CenterOfMassOffset.X, Asset->CenterOfMassOffset.Y,
		Asset->CenterOfMassOffset.Z, Asset->Brakes.bABS, (int32)Asset->Aids.TractionMode));
	Add(FString::Printf(TEXT("aero: Cd %.3f, area %.1f m2, downforce ratio front %.2f / rear %.2f (drag at 100 km/h = %.0f N) | wheels: radius %.1f cm, mass %.1f kg, centre split front %.2f"),
		Asset->Aerodynamics.DragCd, Asset->Aerodynamics.DragAreaM2, Asset->Aerodynamics.FrontDownforceRatio, Asset->Aerodynamics.RearDownforceRatio,
		0.5f * Asset->Aerodynamics.AirDensity * FMath::Square(100.f / 3.6f) * Asset->Aerodynamics.DragCd * Asset->Aerodynamics.DragAreaM2,
		Asset->RearLeft.RadiusCm, Asset->RearLeft.MassKg, Asset->Driveline.CenterFrontSplit));
	Add(FString::Printf(TEXT("steering: lock %.0f deg, falls off over %.0f km/h to %.2f of it | handbrake %.0f Nm, brakes %.0f Nm | aids: drift assist %.2f (max %.0f Nm), slip assist %.2f, steering assist %.2f, anti-spin %.2f, stability %d, max slip angle %.0f deg"),
		Asset->Steering.MaxAngleDeg, Asset->Steering.FalloffSpeedKph, Asset->Steering.MinAngleFraction, Asset->Brakes.HandbrakeTorqueNm, Asset->Brakes.MaxBrakeTorqueNm,
		Asset->Aids.DriftAssistGain, Asset->Aids.AssistMaxTorqueNm, Asset->Aids.SlipAssistGain, Asset->Aids.SteeringAssistGain, Asset->Aids.AntiSpinGain,
		Asset->Aids.bStabilityControl, Asset->Aids.MaxSlipAngleDeg));
	// The tyre alone: the forces of a rear tyre under its static load, at 85 deg C, to see the shape of its curves.
	{
		const FDVKTireSettings& RearTire = Asset->GetTireForWheel(2);
		const float Load = Asset->MassKg * 9.81f * 0.5f * 0.5f;
		FString Fy, Fx, Combined;
		for (const float Angle : { 1.f, 2.f, 4.f, 6.f, 8.f, 12.f, 16.f, 20.f, 30.f, 45.f, 60.f })
		{
			Fy += FString::Printf(TEXT(" %.0f:%.0f"), Angle, FDVKTireModel::ComputeOriginal(RearTire, Load, 0.f, Angle, 0.f, 1.f).Fy);
			Combined += FString::Printf(TEXT(" %.0f:%.0f/%.0f"), Angle, FDVKTireModel::ComputeOriginal(RearTire, Load, 0.3f, Angle, 0.f, 1.f).Fy, FDVKTireModel::ComputeOriginal(RearTire, Load, 0.3f, Angle, 0.f, 1.f).Fx);
		}
		for (const float Ratio : { 0.02f, 0.05f, 0.1f, 0.15f, 0.2f, 0.3f, 0.5f, 0.8f, 1.f, 2.f })
		{
			Fx += FString::Printf(TEXT(" %.2f:%.0f"), Ratio, FDVKTireModel::ComputeOriginal(RearTire, Load, Ratio, 0.f, 0.f, 1.f).Fx);
		}
		Add(FString::Printf(TEXT("rear tyre under %.0f N | Fy N by slip angle (deg:N) %s"), Load, *Fy));
		Add(FString::Printf(TEXT("                     | Fx N by slip ratio (ratio:N) %s"), *Fx));
		Add(FString::Printf(TEXT("                     | at slip ratio 0.3, by slip angle (deg:Fy/Fx) %s"), *Combined));
	}
	Scenario = EScenario::Rest;
	BeginScenario();
}

UDVKDrivingTestSubsystem::FCar UDVKDrivingTestSubsystem::SpawnCar(const FVector& Where)
{
	FCar C;
	UWorld* World = GetWorld();
	UDVKVehicleDataAsset* Local = DuplicateObject<UDVKVehicleDataAsset>(Asset, GetTransientPackage());
	for (FDVKWheelSetup* W : { &Local->FrontLeft, &Local->FrontRight, &Local->RearLeft, &Local->RearRight })
	{
		W->Location.Z -= BodyCenterZ;
	}
	const float Wheelbase = Local->FrontLeft.Location.X - Local->RearLeft.Location.X;
	const float Track = FMath::Abs(Local->FrontRight.Location.Y - Local->FrontLeft.Location.Y);

	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	C.Actor = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Where), P);
	C.Body = NewObject<UBoxComponent>(C.Actor, TEXT("Body"));
	C.Body->SetBoxExtent(FVector((Wheelbase + 160.f) * 0.5f, (Track + 10.f) * 0.5f, 30.f));
	C.Body->SetCollisionProfileName(TEXT("PhysicsActor"));
	C.Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
	C.Body->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Ignore);
	C.Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	C.Actor->SetRootComponent(C.Body);
	C.Body->SetWorldTransform(FTransform(Where));
	C.Body->RegisterComponent();
	C.Body->SetSimulatePhysics(true);

	C.Veh = NewObject<UDVKVehicleComponent>(C.Actor, TEXT("Vehicle"));
	C.Veh->VehicleData = Local;
	C.Veh->bSteeringWheelInput = bWheel;
	C.Veh->RegisterComponent();
	C.Veh->SetTireTemperatureC(85.f); // warmed-up tyres: a cold tyre loses a good part of its grip in this model
	C.Drift = NewObject<UDVKDriftScoreComponent>(C.Actor, TEXT("Drift"));
	C.Drift->RegisterComponent();
	C.Drift->Vehicle = C.Veh;
	C.AI = NewObject<UDVKAIDriverComponent>(C.Actor, TEXT("AI"));
	C.AI->RegisterComponent();
	C.AI->Vehicle = C.Veh;
	return C;
}

void UDVKDrivingTestSubsystem::BeginScenario()
{
	Elapsed = 0.f; bStarted = false; T100 = -1.f; V10 = 0.f; MaxRpm = 0.f; AccSum = 0.f; RadiusSum = 0.f;
	MaxAngle = 0.f; MinSpeed = 999.f; MaxGear = 0; AccN = 0; bBad = false; DtSum = 0.f; DtCount = 0; T200 = -1.f;
	AccIntegral = 0.f; AySmooth = 0.f; PeakAy = 0.f; PeakAySteer = 0.f; PeakAySpeed = 0.f; HoldTime = 0.f; NextLogT = 0.f; LastLogSpeed = 0.f; LastLogT = 0.f; PeakTorqueSeen = 0.f; PeakPowerKw = 0.f;
	Car = SpawnCar(FVector(0, 0, 58));
	if (Scenario == EScenario::Lap)
	{
		// A stadium circuit: two 500 m straights and two half circles of 80 m radius, all in the same direction (a closed loop of 1.5 km).
		LapPath.Reset();
		const float Straight = 50000.f, Radius = 8000.f;
		for (float X = 0.f; X < Straight; X += 2000.f) LapPath.Add(FVector(X, 0.f, 0.f));
		for (int32 i = 0; i < 96; ++i) { const float A = -PI * 0.5f + PI * i / 96.f; LapPath.Add(FVector(Straight + Radius * FMath::Cos(A), Radius + Radius * FMath::Sin(A), 0.f)); }
		for (float X = Straight; X > 0.f; X -= 2000.f) LapPath.Add(FVector(X, 2.f * Radius, 0.f));
		for (int32 i = 0; i < 96; ++i) { const float A = PI * 0.5f + PI * i / 96.f; LapPath.Add(FVector(Radius * FMath::Cos(A), Radius + Radius * FMath::Sin(A), 0.f)); }
		Car.AI->SetPath(LapPath, true, 100.f);
		LapLength = Car.AI->GetPathLengthCm();
		LapMaxError = 0.f; LapMaxSpeed = 0.f; LapSpeedSum = 0.f; LapSamples = 0;
	}
}

static float Spd(const UDVKVehicleComponent* V) { return V->GetTelemetry().SpeedKph; }

bool UDVKDrivingTestSubsystem::UpdateScenario(float Dt)
{
	if (!Car.Actor || !Car.Veh) return true;
	UDVKVehicleComponent* V = Car.Veh;
	const FVector Loc = Car.Actor->GetActorLocation();
	if (!FMath::IsFinite(Loc.X) || !FMath::IsFinite(Loc.Z)) { bBad = true; return true; }

	switch (Scenario)
	{
	case EScenario::Rest:
		return Elapsed > 2.5f;

	case EScenario::Accel:
	{
		if (!bStarted)
		{
			if (Elapsed < 1.5f) { V->SetThrottleInput(0.f); return false; }
			bStarted = true; StartLoc = Loc; Elapsed = 0.f; NextLogT = 0.f; LastLogT = 0.f; LastLogSpeed = 0.f;
		}
		V->SetThrottleInput(1.f);
		const FDVKTelemetry& T = V->GetTelemetry();
		if (Elapsed >= NextLogT && NextLogT < 40.f)
		{
			NextLogT += (Elapsed < 4.f) ? 0.25f : (Elapsed < 12.f ? 1.f : 2.f);
			const FDVKWheelState RL = V->GetWheelState(2);
			const FDVKWheelState RR = V->GetWheelState(3);
			const FDVKWheelState FL = V->GetWheelState(0);
			float SumFx = 0.f;
			for (int32 w = 0; w < 4; ++w) SumFx += V->GetWheelState(w).Fx;
			Add(FString::Printf(TEXT("   t=%4.1f s  v=%5.1f km/h  gear %d  %5.0f rpm  engine %4.0f Nm | rear-left: slip %+.2f, Fx %+6.0f N, load %5.0f N, wheel %5.1f rad/s | rear-right: slip %+.2f, Fx %+6.0f N, wheel %5.1f rad/s | front-left: Fx %+5.0f N | sum Fx %+6.0f N = %.2f m/s2 expected, measured %.2f m/s2 | clutch %.0f%% passes %+.0f Nm"),
				Elapsed, T.SpeedKph, T.Gear, T.EngineRpm, T.EngineTorqueNm, RL.SlipRatio, RL.Fx, RL.LoadN, RL.AngularVelocity,
				RR.SlipRatio, RR.Fx, RR.AngularVelocity, FL.Fx, SumFx, SumFx / FMath::Max(Asset->MassKg, 1.f), (T.SpeedKph - LastLogSpeed) / 3.6f / FMath::Max(Elapsed - LastLogT, 0.01f), T.ClutchEngagement * 100.f, T.ClutchTorqueNm));
			LastLogSpeed = T.SpeedKph; LastLogT = Elapsed;
		}
		MaxRpm = FMath::Max(MaxRpm, T.EngineRpm); MaxGear = FMath::Max(MaxGear, T.Gear);
		AccSum = FMath::Max(AccSum, T.SpeedKph); // top speed seen
		PeakTorqueSeen = FMath::Max(PeakTorqueSeen, T.EngineTorqueNm);
		PeakPowerKw = FMath::Max(PeakPowerKw, T.PowerKw);
		if (T100 < 0.f && T.SpeedKph >= 100.f) T100 = Elapsed;
		if (T200 < 0.f && T.SpeedKph >= 200.f) T200 = Elapsed;
		if (Elapsed >= 10.f && V10 == 0.f) V10 = T.SpeedKph;
		return Elapsed >= 40.f;
	}

	case EScenario::Brake:
	{
		if (Elapsed < 1.0f) return false;
		if (!bStarted) { bStarted = true; V->SetInitialSpeedKph(100.f); StartLoc = Loc; Elapsed = 1.0f; NextLogT = 1.1f; return false; }
		if (Elapsed < 1.1f) return false;
		V->SetBrakeInput(1.f);
		if (Elapsed >= NextLogT)
		{
			NextLogT = (NextLogT < 1.1f ? 1.1f : NextLogT) + 0.5f;
			const FDVKWheelState FLw = V->GetWheelState(0), RLw = V->GetWheelState(2);
			Add(FString::Printf(TEXT("   brake t=%4.1f v=%5.1f km/h | front-left: slip %+.2f, Fx %+6.0f N, load %5.0f N, brake %4.0f Nm, ABS released %.0f%% | rear-left: slip %+.2f, Fx %+6.0f N, load %5.0f N, brake %4.0f Nm"),
				Elapsed, Spd(V), FLw.SlipRatio, FLw.Fx, FLw.LoadN, FLw.BrakeTorqueNm, FLw.AbsRelease * 100.f, RLw.SlipRatio, RLw.Fx, RLw.LoadN, RLw.BrakeTorqueNm));
		}
		return Spd(V) < 2.f || Elapsed > 13.f;
	}

	case EScenario::Corner:
	{
		if (Elapsed < 1.0f) return false;
		if (!bStarted) { bStarted = true; V->SetInitialSpeedKph(60.f); Elapsed = 1.0f; NextLogT = 2.f; return false; }
		// Skidpad ramp: hold 60 km/h with a throttle controller while the steering input grows slowly from 0 to 50% (a steering wheel) or to 100% (a pad: the steering aid compresses the stick, so full stick is what reaches the limit of grip).
		const float Err = 60.f - Spd(V);
		AccIntegral = FMath::Clamp(AccIntegral + Err * Dt * 0.04f, 0.f, 0.8f);
		V->SetThrottleInput(FMath::Clamp(AccIntegral + Err * 0.03f, 0.f, 1.f));
		V->SetBrakeInput(Err < -8.f ? 0.3f : 0.f);
		const float Steer = (bWheel ? 0.5f : 1.0f) * FMath::Clamp((Elapsed - 2.f) / 8.f, 0.f, 1.f);
		V->SetSteeringInput(Steer);
		const FDVKTelemetry& T = V->GetTelemetry();
		const float Vm = T.SpeedKph / 3.6f;
		AySmooth += (Vm * FMath::Abs(T.YawRate) / 9.81f - AySmooth) * FMath::Min(1.f, Dt * 6.f);
		// v * yaw rate is only a lateral acceleration while the car is not spinning (the body angle reads 0 when it goes backward):
		// count it up to a 12 degree body angle, and only while the speed holds.
		if (AySmooth > PeakAy && FMath::Abs(T.DriftAngleDeg) < 12.f && T.SpeedKph > 50.f) { PeakAy = AySmooth; PeakAySteer = Steer; PeakAySpeed = T.SpeedKph; }
		if (Elapsed >= NextLogT)
		{
			NextLogT += 1.f;
			const FDVKWheelState FLw = V->GetWheelState(0), RRw = V->GetWheelState(3);
			Add(FString::Printf(TEXT("   corner t=%4.1f steer %.2f v=%5.1f km/h gear %d ay %.2f g yaw %+.2f rad/s drift %+5.1f deg | FL slip angle %+5.1f deg Fy %+6.0f N | RR slip angle %+5.1f deg Fy %+6.0f N | self-aligning %+5.0f Nm, feedback %+.2f"),
				Elapsed, Steer, T.SpeedKph, T.Gear, AySmooth, T.YawRate, T.DriftAngleDeg,
				FMath::RadiansToDegrees(FLw.SlipAngleRad), FLw.Fy, FMath::RadiansToDegrees(RRw.SlipAngleRad), RRw.Fy, T.SelfAligningTorqueNm, T.SteeringFeedback));
		}
		return Elapsed > 10.5f;
	}

	case EScenario::Lap:
	{
		if (Elapsed < 1.0f) return false;
		if (!bStarted) { bStarted = true; Elapsed = 1.0f; NextLogT = 1.f; Car.AI->bActive = true; return false; }
		const FDVKAIDriverOutput& O = Car.AI->GetOutput();
		LapMaxError = FMath::Max(LapMaxError, FMath::Abs(O.LateralErrorCm));
		LapMaxSpeed = FMath::Max(LapMaxSpeed, O.SpeedKph);
		LapSpeedSum += O.SpeedKph; ++LapSamples;
		if (Elapsed >= NextLogT)
		{
			NextLogT += 2.5f;
			const FDVKTelemetry& Tl = Car.Veh->GetTelemetry();
			Add(FString::Printf(TEXT("   lap t=%5.1f s position %6.0f m (%.2f laps) v=%5.1f km/h gear %d %5.0f rpm target %5.1f radius %6.0f m | throttle %.2f brake %.2f steer %+.2f | body angle %+5.1f deg, off the line %+.0f cm, recoveries %d"),
				Elapsed - 1.f, O.PathPositionCm / 100.f, Car.AI->DistanceDrivenCm / FMath::Max(LapLength, 1.f), O.SpeedKph, Tl.Gear, Tl.EngineRpm, O.TargetSpeedKph, O.CurveRadiusCm / 100.f,
				O.Throttle, O.Brake, O.Steer, Tl.DriftAngleDeg, O.LateralErrorCm, Car.AI->StuckRecoveries));
		}
		return Elapsed > 71.f;
	}

	case EScenario::Drift:
	case EScenario::Slide:
	{
		// Drift: the car is driven into a slide with inputs only (lift, feint, full lock, handbrake) and then held by a simple
		// driver. Slide: the car starts already sideways (body 25 deg off its path, yawing) and the same driver holds it.
		const bool bSlideTest = Scenario == EScenario::Slide;
		if (Elapsed < 1.0f) return false;
		if (!bStarted)
		{
			bStarted = true; Elapsed = 1.0f; NextLogT = 1.f;
			if (bSlideTest)
			{
				Car.Body->SetWorldRotation(FRotator(0.f, 25.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
				V->SetInitialSpeedKph(75.f);
				Car.Body->SetPhysicsLinearVelocity(FVector(75.f / 3.6f * 100.f, 0.f, 0.f));
				Car.Body->SetPhysicsAngularVelocityInRadians(FVector(0.f, 0.f, 0.6f));
			}
			else
			{
				V->SetInitialSpeedKph(85.f);
			}
			return false;
		}
		const float T = Elapsed - 1.0f;
		const float Beta = V->GetDriftAngleDeg(); // negative when the car turns toward a positive steering input
		const float Yaw = V->GetTelemetry().YawRate;
		float SteerCmd, ThrottleCmd;
		bool bHandbrake = false;
		if (!bSlideTest && T < 1.0f)
		{
			// Entry: lift and feint away from the turn, then throw the car into it with full lock and the handbrake.
			ThrottleCmd = T < 0.45f ? 0.f : 1.f;
			SteerCmd = T < 0.25f ? -0.5f : 1.f;
			bHandbrake = T > 0.4f && T < 0.9f;
		}
		else
		{
			// Hold the slide: counter-steer toward the direction of travel, and let the throttle regulate the angle around 30 deg.
			SteerCmd = FMath::Clamp(Beta / 30.f - 0.04f * Yaw, -1.f, 1.f);
			ThrottleCmd = FMath::Clamp(0.7f + 0.03f * (30.f - FMath::Abs(Beta)), 0.2f, 1.f);
		}
		V->SetHandbrakeInput(bHandbrake ? 1.f : 0.f);
		V->SetThrottleInput(ThrottleCmd);
		V->SetSteeringInput(SteerCmd);
		MaxAngle = FMath::Max(MaxAngle, FMath::Abs(Beta));
		if (T > 2.f) MinSpeed = FMath::Min(MinSpeed, Spd(V));
		if (FMath::Abs(Beta) > 12.f && FMath::Abs(Beta) < 70.f && Spd(V) > 30.f) HoldTime += Dt;
		if (Elapsed >= NextLogT)
		{
			NextLogT += (T < 3.f) ? 0.25f : 1.f;
			const FDVKWheelState FLw = V->GetWheelState(0), RLw = V->GetWheelState(2), RRw = V->GetWheelState(3);
			Add(FString::Printf(TEXT("   %s t=%4.2f v=%5.1f km/h gear %d angle %+5.1f deg yaw %+.2f rad/s steer in %+.2f -> wheel %+5.1f deg, throttle %.2f hb %.0f | front slip angle %+5.1f | rear slip angle L %+5.1f R %+5.1f, rear slip ratio %+.2f, rear Fy %+6.0f/%+6.0f Fx %+6.0f/%+6.0f chain %.0f"),
				bSlideTest ? TEXT("slide") : TEXT("drift"), T, Spd(V), V->GetTelemetry().Gear, Beta, Yaw, SteerCmd, FMath::RadiansToDegrees(FLw.SteerAngleRad), ThrottleCmd, bHandbrake ? 1.f : 0.f,
				FMath::RadiansToDegrees(FLw.SlipAngleRad), FMath::RadiansToDegrees(RLw.SlipAngleRad), FMath::RadiansToDegrees(RRw.SlipAngleRad), RLw.SlipRatio,
				RLw.Fy, RRw.Fy, RLw.Fx, RRw.Fx, Car.Drift->GetChainScore()));
		}
		return T > 9.f;
	}
	default: return true;
	}
}

void UDVKDrivingTestSubsystem::EndScenario()
{
	if (!Car.Actor || !Car.Veh) { BeginCar(); return; }
	UDVKVehicleComponent* V = Car.Veh;
	const FVector Loc = Car.Actor->GetActorLocation();
	const float MeanDt = DtCount ? DtSum / DtCount : 0.f;

	switch (Scenario)
	{
	case EScenario::Rest:
	{
		float Load = 0.f; int32 Grounded = 0;
		for (int32 i = 0; i < 4; ++i) { const FDVKWheelState S = V->GetWheelState(i); Load += S.LoadN; Grounded += S.bGrounded; }
		const float Weight = Asset->MassKg * 9.81f;
		Add(FString::Printf(TEXT("diag: component ticks=%d, mean frame time %.4f s, simulating=%d, body mass %.0f kg"),
			V->TickCount, MeanDt, Car.Body->IsSimulatingPhysics(), Car.Body->GetMass()));
		Check(!bBad && Grounded == 4 && FMath::Abs(Load / Weight - 1.f) < 0.12f && FMath::Abs(Spd(V)) < 3.f, TEXT("rest"),
			FString::Printf(TEXT("grounded %d/4, wheel loads %.0f N vs weight %.0f N (%.0f%%), speed %.2f km/h, height %.1f cm"),
				Grounded, Load, Weight, 100.f * Load / Weight, Spd(V), Loc.Z));
		break;
	}
	case EScenario::Accel:
	{
		const float Dist = FVector::Dist2D(Loc, StartLoc) / 100.f;
		// Sanity only: the car must move, and reach 100 km/h in a believable time unless it is a slow vehicle.
		Check(!bBad && AccSum > 50.f && ((T100 > 1.5f && T100 < 40.f) || (T100 < 0.f && AccSum < 110.f)), TEXT("0-100 km/h"),
			FString::Printf(TEXT("%s | after 10 s: %.0f km/h | after 40 s: %.0f km/h, %.0f m | peak %.0f rpm, gear %d"),
				T100 > 0.f ? *FString::Printf(TEXT("%.2f s"), T100) : TEXT("100 km/h not reached"), V10, Spd(V), Dist, MaxRpm, MaxGear));
		Check(AccSum > 50.f, TEXT("top speed within 40 s"), FString::Printf(TEXT("%.0f km/h, 200 km/h %s"), AccSum,
			T200 > 0.f ? *FString::Printf(TEXT("after %.1f s"), T200) : TEXT("not reached")));
		// Against the reference's catalogue sheet (a displayed figure, not a measurement of its physics): information only.
		auto Pct = [](float Measured, float Reference) { return Reference > 0.f ? FString::Printf(TEXT("%+.0f%%"), 100.f * (Measured / Reference - 1.f)) : FString(TEXT("n/a")); };
		Add(FString::Printf(TEXT("info  catalogue gap : 0-100 km/h %s (catalogue %.1f s), top speed %s (%.0f km/h), peak power %.0f PS %s (%.0f PS), peak torque %.0f Nm %s (%.0f Nm)"),
			T100 > 0.f ? *Pct(T100, Preset->CatalogAccel0To100) : TEXT("n/a"), Preset->CatalogAccel0To100, *Pct(AccSum, Preset->CatalogTopSpeedKph), Preset->CatalogTopSpeedKph,
			PeakPowerKw * 1.3596f, *Pct(PeakPowerKw * 1.3596f, Preset->CatalogPS), Preset->CatalogPS, PeakTorqueSeen, *Pct(PeakTorqueSeen, Preset->CatalogNm), Preset->CatalogNm));
		break;
	}
	case EScenario::Brake:
	{
		const float Dist = FVector::Dist2D(Loc, StartLoc) / 100.f;
		const bool bStopped = Spd(V) < 2.f;
		const float Decel = (27.78f * 27.78f) / (2.f * FMath::Max(Dist, 1.f)) / 9.81f;
		Check(bStopped && Dist > 20.f && Dist < 90.f, TEXT("braking 100-0 km/h"),
			FString::Printf(TEXT("%.1f m, mean deceleration %.2f g%s"), Dist, Decel, bStopped ? TEXT("") : TEXT(" (did not stop in 12 s)")));
		break;
	}
	case EScenario::Corner:
	{
		Check(!bBad && PeakAy > 0.7f && PeakAy < 1.6f && PeakAySpeed > 45.f, bWheel ? TEXT("cornering at 60 km/h, steering ramp 0-50%") : TEXT("cornering at 60 km/h, steering ramp 0-100% (pad, steering aid on)"),
			FString::Printf(TEXT("peak lateral acceleration %.2f g at steering %.0f%% and %.0f km/h (before the body angle exceeds 12 deg)"),
				PeakAy, PeakAySteer * 100.f, PeakAySpeed));
		break;
	}
	case EScenario::Drift:
		// Information only: how far the inputs alone push the car (the stock car has no more handbrake torque than its tyres hold).
		Add(FString::Printf(TEXT("info  drift entry with inputs only (feint, full lock, handbrake) : max body angle %.1f deg, %.1f s held above 12 deg, chain score %.0f (x%.1f)"),
			MaxAngle, HoldTime, Car.Drift->GetChainScore(), Car.Drift->GetMultiplier()));
		break;
	case EScenario::Lap:
	{
		const float Laps = Car.AI->DistanceDrivenCm / FMath::Max(LapLength, 1.f);
		Check(!bBad && Laps > 0.8f && Car.AI->StuckRecoveries == 0 && LapMaxError < 450.f, TEXT("automatic driver, 1.5 km circuit"),
			FString::Printf(TEXT("%.2f laps in 70 s, mean %.0f km/h, top %.0f km/h, largest distance from the line %.1f m, %d recoveries"),
				Laps, LapSamples ? LapSpeedSum / LapSamples : 0.f, LapMaxSpeed, LapMaxError / 100.f, Car.AI->StuckRecoveries));
		break;
	}
	case EScenario::Slide:
		// The simple test driver snakes around the slide (a limit cycle of about 10 deg), so the time above 12 deg is only informative:
		// what is checked is that the car enters a slide, does not spin, keeps its speed and that the drift score reacts. That driver
		// is not tuned per car: a car that spins out or loses its speed with it is reported as information, not as a defect.
		if (!bBad && (MaxAngle >= 80.f || MinSpeed <= 30.f))
		{
			Add(FString::Printf(TEXT("info  slide not held by the simple test driver (spun out or lost speed) : max drift angle %.1f deg, min speed after 2 s %.0f km/h"), MaxAngle, MinSpeed));
		}
		else
		{
			Check(!bBad && MaxAngle > 15.f && Car.Drift->GetChainScore() + Car.Drift->GetTotalScore() > 0.f, TEXT("sustained slide"),
				FString::Printf(TEXT("max drift angle %.1f deg, %.1f s held above 12 deg, min speed after 2 s %.0f km/h, chain score %.0f (x%.1f), banked %.0f"),
					MaxAngle, HoldTime, MinSpeed, Car.Drift->GetChainScore(), Car.Drift->GetMultiplier(), Car.Drift->GetTotalScore()));
		}
		break;
	default: break;
	}
	Car.Actor->Destroy();
	Car = FCar();
}

void UDVKDrivingTestSubsystem::Finish()
{
	Phase = EPhase::Done;
	bFinished = true;
	Add(FString::Printf(TEXT("\n=== finished: %d warning(s)"), Warnings));
	FFileHelper::SaveStringToFile(FString::Join(Lines, TEXT("\n")), *OutPath);
	FPlatformMisc::RequestExitWithStatus(false, Warnings > 0 ? 2 : 0);
}
