#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataAsset.h"
#include "DVKPresentationTypes.h"
#include "DVKVehicleAudio.generated.h"

class USoundBase;
class UAudioComponent;

/** One recorded loop of an engine at a steady RPM. */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKLoopSample
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USoundBase> Sound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Rpm = 0.f;
};

UENUM(BlueprintType)
enum class EDVKLayerControl : uint8
{
	/** Only rpm and load decide the volume (engine, exhaust). */
	RpmLoad,
	/** Also scaled by the boost pressure (turbo, supercharger). */
	RpmLoadBoost
};

/**
 * A family of recordings of one sound source at many RPMs, with an 'on load' set (foot down) and an 'off load' set (lifting).
 * The reference's FMOD events do the same with the 'rpm' and 'load' parameters: crossfade between neighbouring RPM loops, pitch-shift to the exact RPM,
 * and crossfade between the two load states.
 */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKRpmLayer
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FDVKLoopSample> OnLoad;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FDVKLoopSample> OffLoad;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Gain = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDVKLayerControl Control = EDVKLayerControl::RpmLoad;
	/** Played only in the cockpit mix (interior) or only outside; both = always. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bInterior = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bExterior = true;
	/** A sound set may hold several tunes of the same source (stock, stage 1, stage 2): only the enabled ones play. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bEnabled = true;
};

USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKSoundGroup
{
	GENERATED_BODY()
	/** One of these is picked at random each time. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<USoundBase>> Sounds;
};

/**
 * All the sounds of one car: engine layers, one-shots (gear changes, blow-off, exhaust pops, horn, impacts) and continuous loops
 * (rev limiter, tyre skids, tyre roll). Built from the reference's FMOD banks by the importer script (ue_import_car_audio.py).
 */
UCLASS(BlueprintType)
class DVKPRESENTATION_API UDVKVehicleSoundSet : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Engine") TArray<FDVKRpmLayer> RpmLayers;
	/** Keys: GearUpInterior, GearDownInterior, GearUpExterior, GearDownExterior, BlowOff, ExhaustPop, HornStart, Impact. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "One shots") TMap<FName, FDVKSoundGroup> OneShots;
	/** Keys: RevLimiter, LongSkid, LatSkid, TyreRoll, HornLoop. These must be looping sound waves. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loops") TMap<FName, TObjectPtr<USoundBase>> Loops;
	/** Where the data came from (bank name, number of samples). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Info") FString Source;
};

/**
 * Plays the sounds of a vehicle from its state (rpm, load, boost, skids, gear...). Put it on the vehicle actor, give it a sound set and call SetState each frame.
 * Engine loops are crossfaded by RPM and load, tyre loops follow the slip, gear changes / blow-off / exhaust pops are triggered by the state.
 */
UCLASS(ClassGroup = (Vehicle), meta = (BlueprintSpawnableComponent))
class DVKPRESENTATION_API UDVKVehicleAudioComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDVKVehicleAudioComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") TObjectPtr<UDVKVehicleSoundSet> SoundSet;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") float MasterVolume = 1.f;
	/** Cockpit mix (true) or outside mix (false): picks the layers and the interior / exterior gear sounds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") bool bInteriorMix = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") float PitchMin = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") float PitchMax = 2.0f;
	/** How fast the load value follows the throttle (1/s) so the on/off load crossfade is not abrupt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") float LoadInterpSpeed = 8.f;
	/** Exhaust pops per second at full effect (when lifting at high rpm). 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio") float ExhaustPopRate = 4.f;

	UFUNCTION(BlueprintCallable, Category = "Audio") void SetState(const FDVKPresentationState& InState) { State = InState; }
	UFUNCTION(BlueprintCallable, Category = "Audio") void SetSoundSet(UDVKVehicleSoundSet* NewSet);
	UFUNCTION(BlueprintCallable, Category = "Audio") void PlayOneShot(FName Key, float Volume = 1.f);
	UFUNCTION(BlueprintCallable, Category = "Audio") void StopAllSounds();
	/** Switch an engine layer on or off for this car (for example when a tuning part is fitted). */
	UFUNCTION(BlueprintCallable, Category = "Audio") void SetLayerEnabled(FName LayerName, bool bEnable);

	/** One update step (called by the tick; callable by hand for tests). */
	UFUNCTION(BlueprintCallable, Category = "Audio") void Step(float DeltaTime);
	/** Number of engine loops that currently have a non-zero volume (a test hook). */
	UFUNCTION(BlueprintPure, Category = "Audio") int32 GetAudibleSoundCount() const;
	/** Crossfade weights for a list of RPMs, for tests and tools: returns [lowerIndex, weightLower, weightUpper]. */
	UFUNCTION(BlueprintCallable, Category = "Audio") static void RpmWeightsFor(const TArray<float>& LoopRpms, float Rpm, int32& Lower, float& WeightLower, float& WeightUpper);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Crossfade weights of a sorted loop list for an rpm: index of the lower loop, weight of the lower, weight of the upper (index+1). Exposed for tests. */
	static void RpmWeights(const TArray<FDVKLoopSample>& Sorted, float Rpm, int32& Lower, float& WeightLower, float& WeightUpper);

private:
	FDVKPresentationState State;
	float SmoothedLoad = 0.f;
	int32 PrevGear = 0;
	float PrevThrottle = 0.f;
	float PopAccumulator = 0.f;
	TMap<FName, bool> LayerOverride;

	/** Sorted copies of the sample lists (by rpm), rebuilt when the sound set changes. */
	struct FSortedLayer { TArray<FDVKLoopSample> On, Off; int32 Index = 0; };
	TArray<FSortedLayer> Sorted;

	/** One audio component per sound that is currently audible. */
	UPROPERTY(Transient) TMap<TObjectPtr<USoundBase>, TObjectPtr<UAudioComponent>> Active;
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UAudioComponent>> LoopComps;

	void RebuildSorted();
	void SetLoopLevel(USoundBase* Sound, float Volume, float Pitch, TMap<TObjectPtr<USoundBase>, TObjectPtr<UAudioComponent>>& Pool);
	void UpdateEngine(float Dt);
	void UpdateLoops(float Dt);
	void UpdateEvents(float Dt);
	UAudioComponent* Spawn(USoundBase* Sound, float Volume, float Pitch);
};
