#include "DVKEmergencyLights.h"
#include "DVKCarVisual.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"

DEFINE_LOG_CATEGORY_STATIC(LogDVKEmergency, Log, All);

namespace
{
	ELightUnits ToEngineUnits(EDVKLightUnits U)
	{
		switch (U)
		{
		case EDVKLightUnits::Candelas: return ELightUnits::Candelas;
		case EDVKLightUnits::Lumens: return ELightUnits::Lumens;
		default: return ELightUnits::Unitless;
		}
	}
	/** A sound that loops forever reports a huge length: anything above this is "indefinite". */
	constexpr double IndefiniteSeconds = 1000.0;
}

UDVKEmergencyLightsComponent::UDVKEmergencyLightsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UDVKEmergencyLightsComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UDVKEmergencyLightsComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	ClearRuntime();
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

void UDVKEmergencyLightsComponent::ClearRuntime()
{
	StopSirenAudio();
	for (USpotLightComponent* L : BeaconSpots) if (L && IsValid(L)) L->DestroyComponent();
	for (UPointLightComponent* L : FlareLights) if (L && IsValid(L)) L->DestroyComponent();
	BeaconSpots.Reset();
	FlareLights.Reset();
	FlareLit.Reset();
	Beacons.Reset();
	MissingNodes.Reset();
	StartSound = nullptr;
	LoopSound = nullptr;
	SirenPhase = EDVKSirenPhase::Off;
	SirenElapsed = 0.0;
	BeaconYaw = 0.0;
	FlareClock = 0.0;
	bLightsOn = false;
	bSetUp = false;
}

double UDVKEmergencyLightsComponent::DurationOf(const USoundBase* Sound, double Fallback)
{
	if (Sound)
	{
		const double D = Sound->GetDuration();
		if (D > 0.0 && D < IndefiniteSeconds) return D;
		// a looping wave reports "indefinite" through GetDuration(); its own length is the Duration property
		if (Sound->Duration > 0.f && Sound->Duration < IndefiniteSeconds) return Sound->Duration;
	}
	return Fallback;
}

bool UDVKEmergencyLightsComponent::Setup(const FDVKEmergencyLightConfig& InConfig, UDVKCarVisualComponent* Visual)
{
	ClearRuntime();
	Config = InConfig;
	VisualOwner = Visual;
	AActor* Owner = GetOwner();
	if (!Owner) return false;
	USceneComponent* ModelRoot = Visual ? static_cast<USceneComponent*>(Visual) : Owner->GetRootComponent();
	if (!ModelRoot) return false;

	// ---- beacons: the spot lights ride on the beacon nodes, which Step turns
	for (const FName& NodeName : Config.BeaconNodes)
	{
		USceneComponent* Node = Visual ? Visual->GetNodeComponent(NodeName) : nullptr;
		if (!Node)
		{
			MissingNodes.Add(NodeName);
			UE_LOG(LogDVKEmergency, Warning, TEXT("beacon node %s is not in the car model"), *NodeName.ToString());
			continue;
		}
		FBeacon B; B.Name = NodeName; B.Node = Node;
		Beacons.Add(B);
		for (const FDVKBeaconSpot& S : Config.BeaconSpots)
		{
			USpotLightComponent* L = NewObject<USpotLightComponent>(Owner, NAME_None, RF_Transient);
			L->SetMobility(EComponentMobility::Movable);
			L->Intensity = Config.BeaconIntensity;
			L->IntensityUnits = ToEngineUnits(Config.BeaconIntensityUnits);
			L->AttenuationRadius = Config.BeaconAttenuationRadiusCm;
			L->LightColor = Config.BeaconColor.ToFColor(true);
			L->InnerConeAngle = Config.BeaconInnerConeDeg;
			L->OuterConeAngle = Config.BeaconOuterConeDeg;
			L->SourceRadius = Config.BeaconSourceRadiusCm;
			L->SoftSourceRadius = Config.BeaconSoftSourceRadiusCm;
			L->SourceLength = Config.BeaconSourceLengthCm;
			L->CastShadows = Config.bBeaconCastShadows ? 1 : 0;
			L->RegisterComponent();
			L->AttachToComponent(Node, FAttachmentTransformRules::KeepRelativeTransform);
			L->SetRelativeLocation(S.LocationCm);
			L->SetRelativeRotation(FRotator(0.f, S.YawDeg, 0.f));
			BeaconSpots.Add(L);
		}
	}

	// ---- halos: one small red point light per marker (the reference draws a flare quad with a material, which is not reproduced)
	for (const FDVKEmergencyFlare& F : Config.Flares)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(Owner, NAME_None, RF_Transient);
		L->SetMobility(EComponentMobility::Movable);
		L->Intensity = Config.FlareLightIntensityCd;
		L->IntensityUnits = ELightUnits::Candelas;
		L->AttenuationRadius = Config.FlareLightRadiusCm;
		L->LightColor = Config.FlareColor.ToFColor(true);
		L->SourceRadius = 1.f;
		L->CastShadows = 0;
		L->RegisterComponent();
		L->AttachToComponent(ModelRoot, FAttachmentTransformRules::KeepRelativeTransform);
		L->SetRelativeLocation(F.LocationCm);
		FlareLights.Add(L);
	}
	FlareLit.Init(false, FlareLights.Num());

	// ---- siren assets
	StartSound = Config.SirenStart.IsNull() ? nullptr : Config.SirenStart.LoadSynchronous();
	LoopSound = Config.SirenLoop.IsNull() ? nullptr : Config.SirenLoop.LoadSynchronous();
	if (!Config.SirenStart.IsNull() && !StartSound) UE_LOG(LogDVKEmergency, Warning, TEXT("siren start sound %s did not load"), *Config.SirenStart.ToString());
	if (!Config.SirenLoop.IsNull() && !LoopSound) UE_LOG(LogDVKEmergency, Warning, TEXT("siren loop sound %s did not load"), *Config.SirenLoop.ToString());

	// ---- variants
	ActiveVariant = NAME_None;
	if (Config.Variants.Num() > 0)
	{
		ActiveVariant = FindVariant(Config.DefaultVariant) ? Config.DefaultVariant : Config.Variants[0].Name;
	}

	bSetUp = true;
	bLightsOn = false;
	ApplyLightState();   // everything dark first, then the start-up state
	SetEmergencyLights(Config.bLightsOnAtStart);
	if (Config.bSirenOnAtStart) SetSiren(true);
	return BeaconSpots.Num() > 0 || FlareLights.Num() > 0 || StartSound || LoopSound || Config.Variants.Num() > 0;
}

// ---------------------------------------------------------------------------------------------------------------------- lights
void UDVKEmergencyLightsComponent::ApplyLightState()
{
	for (USpotLightComponent* L : BeaconSpots) if (L) L->SetVisibility(bLightsOn);
	for (int32 i = 0; i < FlareLights.Num(); ++i)
	{
		const bool bLit = bLightsOn && FlareLit.IsValidIndex(i) && FlareLit[i];
		if (FlareLights[i]) FlareLights[i]->SetVisibility(bLit);
	}
}

void UDVKEmergencyLightsComponent::SetEmergencyLights(bool bOn)
{
	if (bOn == bLightsOn && bSetUp) return;
	bLightsOn = bOn;
	if (bOn)
	{
		FlareClock = 0.0;   // the blink cycle starts lit
		for (int32 i = 0; i < FlareLit.Num(); ++i)
		{
			const double T = Config.Flares.IsValidIndex(i) ? Config.Flares[i].PhaseOffsetSeconds : 0.0;
			FlareLit[i] = IsBlinkLit((float)T, Config.FlareOnSeconds, Config.FlareOffSeconds);
		}
	}
	ApplyLightState();
}

bool UDVKEmergencyLightsComponent::IsBlinkLit(float TimeSeconds, float OnSeconds, float OffSeconds)
{
	if (OnSeconds <= 0.f) return false;
	if (OffSeconds <= 0.f) return true;
	const double Cycle = (double)OnSeconds + (double)OffSeconds;
	double T = FMath::Fmod((double)TimeSeconds, Cycle);
	if (T < 0.0) T += Cycle;
	return T < (double)OnSeconds;
}

void UDVKEmergencyLightsComponent::StepBeacons(float Dt)
{
	BeaconYaw = FMath::Fmod(BeaconYaw + (double)Config.BeaconSpinDegPerSec * (double)Dt, 360.0);
	if (BeaconYaw < 0.0) BeaconYaw += 360.0;
	for (const FBeacon& B : Beacons)
	{
		if (USceneComponent* N = B.Node.Get()) N->SetRelativeRotation(FRotator(0.f, (float)BeaconYaw, 0.f));
	}
}

void UDVKEmergencyLightsComponent::StepFlares(float Dt)
{
	FlareClock += (double)Dt * (double)Config.FlareSpeedAnimation;
	// keep the clock small: a cycle is a few seconds, double precision would last for years anyway
	const double Cycle = (double)Config.FlareOnSeconds + (double)Config.FlareOffSeconds;
	if (Cycle > 0.0 && FlareClock > 1.0e6) FlareClock = FMath::Fmod(FlareClock, Cycle);
	bool bChanged = false;
	for (int32 i = 0; i < FlareLit.Num(); ++i)
	{
		const double Offset = Config.Flares.IsValidIndex(i) ? Config.Flares[i].PhaseOffsetSeconds : 0.0;
		const bool bLit = IsBlinkLit((float)FMath::Fmod(FlareClock + Offset, Cycle > 0.0 ? Cycle : 1.0), Config.FlareOnSeconds, Config.FlareOffSeconds);
		if (bLit != FlareLit[i]) { FlareLit[i] = bLit; bChanged = true; }
	}
	if (bChanged) ApplyLightState();
}

void UDVKEmergencyLightsComponent::Step(float Dt)
{
	if (Dt <= 0.f || !bSetUp) return;
	if (bLightsOn)
	{
		StepBeacons(Dt);
		StepFlares(Dt);
	}
	StepSiren(Dt);
}

void UDVKEmergencyLightsComponent::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(Dt, TickType, ThisTickFunction);
	if (bAutoTick) Step(Dt);
}

// ---------------------------------------------------------------------------------------------------------------------- readers
float UDVKEmergencyLightsComponent::GetBeaconYawDeg(int32 Index) const
{
	if (!Beacons.IsValidIndex(Index)) return 0.f;
	const USceneComponent* N = Beacons[Index].Node.Get();
	if (!N) return 0.f;
	float Y = (float)FRotator::NormalizeAxis(N->GetRelativeRotation().Yaw);
	if (Y < 0.f) Y += 360.f;
	return Y;
}

TArray<USpotLightComponent*> UDVKEmergencyLightsComponent::GetBeaconSpotLights(int32 Index) const
{
	TArray<USpotLightComponent*> Out;
	if (!Beacons.IsValidIndex(Index)) return Out;
	const USceneComponent* Node = Beacons[Index].Node.Get();
	for (USpotLightComponent* L : BeaconSpots) if (L && L->GetAttachParent() == Node) Out.Add(L);
	return Out;
}

bool UDVKEmergencyLightsComponent::IsFlareLit(int32 Index) const
{
	return bLightsOn && FlareLit.IsValidIndex(Index) && FlareLit[Index];
}

UPointLightComponent* UDVKEmergencyLightsComponent::GetFlareLight(int32 Index) const
{
	return FlareLights.IsValidIndex(Index) ? FlareLights[Index].Get() : nullptr;
}

// ---------------------------------------------------------------------------------------------------------------------- siren
UAudioComponent* UDVKEmergencyLightsComponent::SpawnSirenAudio(USoundBase* Sound)
{
	if (!Sound) return nullptr;
	AActor* Owner = GetOwner();
	USceneComponent* Attach = VisualOwner.IsValid() ? static_cast<USceneComponent*>(VisualOwner.Get()) : (Owner ? Owner->GetRootComponent() : nullptr);
	if (!Attach) return nullptr;
	USoundAttenuation* Att = Config.SirenAttenuation.IsNull() ? nullptr : Config.SirenAttenuation.LoadSynchronous();
	return UGameplayStatics::SpawnSoundAttached(Sound, Attach, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset,
		/*bStopWhenAttachedToDestroyed*/ true, Config.SirenVolume, 1.f, 0.f, Att, nullptr, /*bAutoDestroy*/ true);
}

void UDVKEmergencyLightsComponent::StopSirenAudio()
{
	if (StartAudio && IsValid(StartAudio)) StartAudio->Stop();
	if (LoopAudio && IsValid(LoopAudio)) LoopAudio->Stop();
	StartAudio = nullptr;
	LoopAudio = nullptr;
}

void UDVKEmergencyLightsComponent::SetSiren(bool bOn)
{
	if (!bSetUp) return;
	if (!bOn)
	{
		StopSirenAudio();
		SirenPhase = EDVKSirenPhase::Off;
		SirenElapsed = 0.0;
		return;
	}
	if (SirenPhase != EDVKSirenPhase::Off) return;
	if (!StartSound && !LoopSound) UE_LOG(LogDVKEmergency, Warning, TEXT("siren on, but no siren sound is loaded: the phases run silently"));
	SirenStartDuration = DurationOf(StartSound, Config.SirenStartSeconds);
	SirenLoopDuration = DurationOf(LoopSound, Config.SirenLoopSeconds);
	SirenElapsed = 0.0;
	SirenPhase = EDVKSirenPhase::Start;
	StartAudio = SpawnSirenAudio(StartSound);
}

void UDVKEmergencyLightsComponent::EnterLoop()
{
	SirenPhase = EDVKSirenPhase::Loop;
	if (StartAudio && IsValid(StartAudio)) StartAudio->Stop();
	StartAudio = nullptr;
	if (USoundWave* W = Cast<USoundWave>(LoopSound.Get()))
	{
		if (!W->bLooping)
		{
			W->bLooping = true;   // in memory only: the loop sound must repeat
			UE_LOG(LogDVKEmergency, Log, TEXT("the loop wave %s was not marked as looping: set in memory"), *W->GetName());
		}
	}
	LoopAudio = SpawnSirenAudio(LoopSound);
}

void UDVKEmergencyLightsComponent::StepSiren(float Dt)
{
	if (SirenPhase == EDVKSirenPhase::Off) return;
	SirenElapsed += (double)Dt;
	if (SirenPhase == EDVKSirenPhase::Start && SirenElapsed >= SirenStartDuration) EnterLoop();
}

USoundBase* UDVKEmergencyLightsComponent::GetSirenCurrentSound() const
{
	switch (SirenPhase)
	{
	case EDVKSirenPhase::Start: return StartSound.Get();
	case EDVKSirenPhase::Loop: return LoopSound.Get();
	default: return nullptr;
	}
}

int32 UDVKEmergencyLightsComponent::GetSirenLoopCount() const
{
	if (SirenPhase != EDVKSirenPhase::Loop || SirenLoopDuration <= 0.0) return 0;
	return (int32)FMath::FloorToDouble((SirenElapsed - SirenStartDuration) / SirenLoopDuration);
}

bool UDVKEmergencyLightsComponent::IsSirenAudioPlaying() const
{
	const UAudioComponent* A = (SirenPhase == EDVKSirenPhase::Loop) ? LoopAudio.Get() : StartAudio.Get();
	return A && IsValid(A) && A->IsPlaying();
}

// ---------------------------------------------------------------------------------------------------------------------- variants
const FDVKEmergencyVariant* UDVKEmergencyLightsComponent::FindVariant(FName VariantName) const
{
	if (VariantName == NAME_None) return nullptr;
	for (const FDVKEmergencyVariant& V : Config.Variants) if (V.Name == VariantName) return &V;
	return nullptr;
}

bool UDVKEmergencyLightsComponent::SetVariant(FName VariantName)
{
	if (!FindVariant(VariantName)) return false;
	ActiveVariant = VariantName;
	return true;
}

bool UDVKEmergencyLightsComponent::GetVariantData(FDVKEmergencyVariant& OutVariant) const
{
	const FDVKEmergencyVariant* V = FindVariant(ActiveVariant);
	if (!V) return false;
	OutVariant = *V;
	return true;
}

bool UDVKEmergencyLightsComponent::IsPolice() const
{
	const FDVKEmergencyVariant* V = FindVariant(ActiveVariant);
	return V && V->bIsPolice;
}

float UDVKEmergencyLightsComponent::GetFrontLightIntensity(bool bLong) const
{
	const FDVKEmergencyVariant* V = FindVariant(ActiveVariant);
	if (!V) return 0.f;
	return bLong ? V->LightFrontIntensityLong : V->LightFrontIntensity;
}
