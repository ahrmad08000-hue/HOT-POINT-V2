#include "DVKVehicleAudio.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "GameFramework/Actor.h"

UDVKVehicleAudioComponent::UDVKVehicleAudioComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UDVKVehicleAudioComponent::BeginPlay()
{
	Super::BeginPlay();
	RebuildSorted();
}

void UDVKVehicleAudioComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopAllSounds();
	Super::EndPlay(EndPlayReason);
}

void UDVKVehicleAudioComponent::SetSoundSet(UDVKVehicleSoundSet* NewSet)
{
	StopAllSounds();
	SoundSet = NewSet;
	RebuildSorted();
}

void UDVKVehicleAudioComponent::SetLayerEnabled(FName LayerName, bool bEnable)
{
	LayerOverride.Add(LayerName, bEnable);
}

void UDVKVehicleAudioComponent::StopAllSounds()
{
	for (auto& Pair : Active) if (Pair.Value) Pair.Value->Stop();
	Active.Reset();
	for (auto& Pair : LoopComps) if (Pair.Value) Pair.Value->Stop();
	LoopComps.Reset();
}

void UDVKVehicleAudioComponent::RebuildSorted()
{
	Sorted.Reset();
	if (!SoundSet) return;
	for (int32 i = 0; i < SoundSet->RpmLayers.Num(); ++i)
	{
		FSortedLayer L; L.Index = i;
		L.On = SoundSet->RpmLayers[i].OnLoad; L.Off = SoundSet->RpmLayers[i].OffLoad;
		L.On.RemoveAll([](const FDVKLoopSample& S) { return !S.Sound; });
		L.Off.RemoveAll([](const FDVKLoopSample& S) { return !S.Sound; });
		L.On.Sort([](const FDVKLoopSample& A, const FDVKLoopSample& B) { return A.Rpm < B.Rpm; });
		L.Off.Sort([](const FDVKLoopSample& A, const FDVKLoopSample& B) { return A.Rpm < B.Rpm; });
		Sorted.Add(MoveTemp(L));
	}
}

UAudioComponent* UDVKVehicleAudioComponent::Spawn(USoundBase* Sound, float Volume, float Pitch)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Sound) return nullptr;
	USceneComponent* Root = Owner->GetRootComponent();
	return UGameplayStatics::SpawnSoundAttached(Sound, Root, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset,
		/*bStopWhenAttachedToDestroyed*/ true, Volume, Pitch, 0.f, nullptr, nullptr, /*bAutoDestroy*/ false);
}

void UDVKVehicleAudioComponent::SetLoopLevel(USoundBase* Sound, float Volume, float Pitch, TMap<TObjectPtr<USoundBase>, TObjectPtr<UAudioComponent>>& Pool)
{
	if (!Sound) return;
	TObjectPtr<UAudioComponent>* Found = Pool.Find(Sound);
	if (Volume <= 0.003f)
	{
		if (Found && *Found) { (*Found)->SetVolumeMultiplier(0.f); }   // keep it alive (muted) to avoid restarting the loop on every crossing
		return;
	}
	if (!Found || !*Found)
	{
		UAudioComponent* C = Spawn(Sound, Volume, Pitch);
		if (C) Pool.Add(Sound, C);
		return;
	}
	(*Found)->SetVolumeMultiplier(Volume);
	(*Found)->SetPitchMultiplier(Pitch);
}

void UDVKVehicleAudioComponent::RpmWeights(const TArray<FDVKLoopSample>& S, float Rpm, int32& Lower, float& WL, float& WU)
{
	Lower = 0; WL = 0.f; WU = 0.f;
	const int32 N = S.Num();
	if (N == 0) return;
	if (Rpm <= S[0].Rpm || N == 1) { Lower = 0; WL = 1.f; return; }
	if (Rpm >= S[N - 1].Rpm) { Lower = N - 1; WL = 1.f; return; }
	for (int32 i = 0; i < N - 1; ++i)
	{
		if (Rpm >= S[i].Rpm && Rpm < S[i + 1].Rpm)
		{
			const float Span = FMath::Max(1.f, S[i + 1].Rpm - S[i].Rpm);
			const float T = (Rpm - S[i].Rpm) / Span;
			Lower = i;
			WL = FMath::Cos(T * HALF_PI);          // equal-power crossfade
			WU = FMath::Sin(T * HALF_PI);
			return;
		}
	}
}

void UDVKVehicleAudioComponent::RpmWeightsFor(const TArray<float>& LoopRpms, float Rpm, int32& Lower, float& WL, float& WU)
{
	TArray<FDVKLoopSample> S;
	for (float R : LoopRpms) { FDVKLoopSample X; X.Rpm = R; S.Add(X); }
	S.Sort([](const FDVKLoopSample& A, const FDVKLoopSample& B) { return A.Rpm < B.Rpm; });
	RpmWeights(S, Rpm, Lower, WL, WU);
}

void UDVKVehicleAudioComponent::UpdateEngine(float Dt)
{
	if (!SoundSet) return;
	SmoothedLoad = FMath::FInterpTo(SmoothedLoad, FMath::Clamp(State.Load, 0.f, 1.f), Dt, LoadInterpSpeed);
	const float WOn = FMath::Sqrt(SmoothedLoad), WOff = FMath::Sqrt(1.f - SmoothedLoad);   // equal power
	const float Rpm = State.EngineRpm;
	for (const FSortedLayer& L : Sorted)
	{
		const FDVKRpmLayer& Def = SoundSet->RpmLayers[L.Index];
		const bool* Ov = LayerOverride.Find(Def.Name);
		const bool bAudible = (bInteriorMix ? Def.bInterior : Def.bExterior) && (Ov ? *Ov : Def.bEnabled);
		float Boost = 1.f;
		if (Def.Control == EDVKLayerControl::RpmLoadBoost) Boost = FMath::Clamp(State.BoostLoad, 0.f, 1.f);
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			const TArray<FDVKLoopSample>& List = (Pass == 0) ? L.On : L.Off;
			const float LoadW = (Pass == 0) ? WOn : WOff;
			int32 Lo; float WL, WU;
			RpmWeights(List, Rpm, Lo, WL, WU);
			for (int32 k = 0; k < List.Num(); ++k)
			{
				float W = 0.f;
				if (k == Lo) W = WL; else if (k == Lo + 1) W = WU;
				const float Vol = bAudible ? Def.Gain * MasterVolume * LoadW * Boost * W : 0.f;
				const float Pitch = FMath::Clamp(Rpm / FMath::Max(List[k].Rpm, 100.f), PitchMin, PitchMax);
				SetLoopLevel(List[k].Sound, Vol, Pitch, Active);
			}
		}
	}
}

void UDVKVehicleAudioComponent::UpdateLoops(float Dt)
{
	if (!SoundSet) return;
	auto Level = [&](FName Key, float Volume, float Pitch)
	{
		const TObjectPtr<USoundBase>* S = SoundSet->Loops.Find(Key);
		if (!S || !*S) return;
		TObjectPtr<UAudioComponent>* Found = LoopComps.Find(Key);
		if (Volume <= 0.003f) { if (Found && *Found) (*Found)->SetVolumeMultiplier(0.f); return; }
		if (!Found || !*Found) { if (UAudioComponent* C = Spawn(*S, Volume, Pitch)) LoopComps.Add(Key, C); return; }
		(*Found)->SetVolumeMultiplier(Volume); (*Found)->SetPitchMultiplier(Pitch);
	};
	const float Grounded = State.bGrounded ? 1.f : 0.f;
	Level("RevLimiter", State.bRevLimiter ? MasterVolume : 0.f, 1.f);
	Level("LongSkid", FMath::Clamp(State.LongSkid, 0.f, 1.f) * MasterVolume * Grounded, 0.9f + State.LongSkid * 0.2f);
	Level("LatSkid", FMath::Clamp(State.LatSkid, 0.f, 1.f) * MasterVolume * Grounded, 0.9f + State.LatSkid * 0.2f);
	const float Roll = FMath::Clamp(State.SpeedKph / 120.f, 0.f, 1.f);
	Level("TyreRoll", Roll * 0.6f * MasterVolume * Grounded, 0.8f + Roll * 0.5f);
}

void UDVKVehicleAudioComponent::PlayOneShot(FName Key, float Volume)
{
	if (!SoundSet) return;
	const FDVKSoundGroup* G = SoundSet->OneShots.Find(Key);
	if (!G || G->Sounds.Num() == 0) return;
	USoundBase* S = G->Sounds[FMath::RandRange(0, G->Sounds.Num() - 1)];
	if (!S || !GetOwner()) return;
	UGameplayStatics::PlaySoundAtLocation(this, S, GetOwner()->GetActorLocation(), Volume * MasterVolume);
}

void UDVKVehicleAudioComponent::UpdateEvents(float Dt)
{
	if (!SoundSet) return;
	if (State.Gear != PrevGear && PrevGear != 0 && State.Gear != 0)
	{
		const bool bUp = State.Gear > PrevGear;
		PlayOneShot(bInteriorMix ? (bUp ? "GearUpInterior" : "GearDownInterior") : (bUp ? "GearUpExterior" : "GearDownExterior"));
	}
	PrevGear = State.Gear;

	// blow-off valve: sudden throttle lift with boost
	if (PrevThrottle > 0.6f && State.Throttle < 0.15f && State.BoostLoad > 0.4f) PlayOneShot("BlowOff", FMath::Clamp(State.BoostLoad, 0.3f, 1.f));
	// exhaust pops: lifting at high rpm
	if (ExhaustPopRate > 0.f && State.Throttle < 0.05f && State.EngineRpm > 3500.f)
	{
		PopAccumulator += Dt * ExhaustPopRate * FMath::Clamp((State.EngineRpm - 3500.f) / 3000.f, 0.f, 1.f);
		if (PopAccumulator >= 1.f && FMath::FRand() < 0.5f) { PlayOneShot("ExhaustPop", 0.8f); PopAccumulator = 0.f; }
		else if (PopAccumulator >= 1.f) PopAccumulator = 0.f;
	}
	else PopAccumulator = 0.f;
	PrevThrottle = State.Throttle;

	if (State.ImpactEnergy > 0.f) PlayOneShot("Impact", FMath::Clamp(State.ImpactEnergy / 100.f, 0.2f, 1.f));
}

void UDVKVehicleAudioComponent::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(Dt, TickType, ThisTickFunction);
	Step(Dt);
}

int32 UDVKVehicleAudioComponent::GetAudibleSoundCount() const
{
	int32 N = 0;
	for (const auto& P : Active) if (P.Value && P.Value->VolumeMultiplier > 0.003f) ++N;
	return N;
}

void UDVKVehicleAudioComponent::Step(float Dt)
{
	if (!SoundSet || Dt <= KINDA_SMALL_NUMBER) return;
	UpdateEngine(Dt);
	UpdateLoops(Dt);
	UpdateEvents(Dt);
}
