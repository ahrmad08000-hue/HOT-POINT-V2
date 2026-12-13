#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DVKEmergencyLights.generated.h"

class USoundBase;
class USoundAttenuation;
class UAudioComponent;
class USceneComponent;
class USpotLightComponent;
class UPointLightComponent;
class UDVKCarVisualComponent;

/**
 * Emergency lights, siren and police flags of a car (the Toyota Crown police car of the reference, number 79).
 * Every value below says in its comment where it comes from: "read" = written in the reference's data (Core/VOITURES/police/POLICE_CROWN.md),
 * "estimated" = chosen here because the reference's data does not have it, "engine default" = what the reference gets because its blueprint writes nothing.
 */

/** Light units of a spot or point light (the engine's ELightUnits is not exposed to Blueprint). */
UENUM(BlueprintType)
enum class EDVKLightUnits : uint8
{
	Unitless,
	Candelas,
	Lumens
};

/** One spot light of a beacon, in the local space of the beacon node (cm, X forward). It looks along +X turned by YawDeg about Z. */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKBeaconSpot
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector LocationCm = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float YawDeg = 0.f;
};

/** One blinking halo marker (a quad with the flare material in the reference). Position in the car's model space (cm, X forward, Y right, Z up, origin on the ground). */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKEmergencyFlare
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector LocationCm = FVector::ZeroVector;
	/** Scale of the quad in the reference (0.01 on the four roof markers, 1 on the others). Kept as information: a light has no quad. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float QuadScale = 1.f;
	/** Shift of this halo in the blink cycle, seconds. 0 = all halos blink together (the reference's CustomPrimitiveData is not known to be a phase). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PhaseOffsetSeconds = 0.f;
	/** The 4 CustomPrimitiveData values the reference writes on this halo (read). Their meaning is not readable (the material graph is not in the cooked game): stored, not used. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> CustomPrimitiveData;
};

/** The settings that differ between the police car and the story opponents (read: Police_Crown_Config, 504_..._Car_A / _B). Defaults = Police_Crown_Config. */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKEmergencyVariant
{
	GENERATED_BODY()
	/** Name of the reference blueprint: Police_Crown_Config, 504_Police_Crown_ConfigAI_Car_A, 504_Police_Crown_ConfigAI_Car_B. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	/** The reference's native IsPolice flag of the pawn (false on Police_Crown_Config, true on the two 504 opponents). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bIsPolice = false;
	/** Localisation key of the displayed name ("ADDITIONAL/corrupted_police" = "Corrupted Police" / "Police corrompue"), empty when the blueprint has none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString DisplayNameKey;
	/** Front light settings of the actor, with the reference's names. Not applied to any light by this plugin: data for whoever drives the headlights. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LightFrontIntensity = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LightFrontIntensityLong = 2.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LightFrontFalloffExp = 8.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LightFrontFalloffExpLong = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ShortLightAngleY = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LongLightAngleY = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LongRightLightAngleYOffset = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LowLightFrontIntensity = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LowLightFrontIntensityLong = 3.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Note;
};

/**
 * Everything the police car needs: the beacons, the halos, the siren and the variants. Carried by UDVKCarVisualSet; EMPTY for the other cars
 * (all the arrays empty and no siren sound), in which case the visual component creates no UDVKEmergencyLightsComponent.
 */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKEmergencyLightConfig
{
	GENERATED_BODY()

	// ---- beacons (BP_PoliceRotate of the reference)
	/** Nodes of the car model that carry a beacon and are turned about Z (POLICE_BEACON_LEFT, POLICE_BEACON_RIGHT). Empty = no beacon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") TArray<FName> BeaconNodes;
	/** The spot lights of each beacon, relative to the beacon node: two, back to back (read: SpotLight at x -4.113, SpotLight1 at x +3.678 and yaw 180, z 0.456). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") TArray<FDVKBeaconSpot> BeaconSpots;
	/** Rotation about Z, degrees per second (read: BP_PoliceRotate.RotatingMovement.RotationRate.Yaw = 540, that is 1.5 turns per second). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") float BeaconSpinDegPerSec = 540.f;
	/** Light colour (read: 255, 0, 0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") FLinearColor BeaconColor = FLinearColor(1.f, 0.f, 0.f, 1.f);
	/** Cone angles (read: 10 and 42 degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") float BeaconInnerConeDeg = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") float BeaconOuterConeDeg = 42.f;
	/** Light source shape (read: radius 3, soft radius 10, length 5 cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") float BeaconSourceRadiusCm = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") float BeaconSoftSourceRadiusCm = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") float BeaconSourceLengthCm = 5.f;
	/** ABSENT from the reference's data (the blueprint does not write it): the engine defaults of USpotLightComponent are used, 5000 unitless, radius 1000 cm, shadows on. Adjust freely. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") float BeaconIntensity = 5000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") EDVKLightUnits BeaconIntensityUnits = EDVKLightUnits::Unitless;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") float BeaconAttenuationRadiusCm = 1000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beacons") bool bBeaconCastShadows = true;

	// ---- blinking halos (the 12 S_FILL LIGHT_* markers with Mi_FlarePolice)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flares") TArray<FDVKEmergencyFlare> Flares;
	/** Lit time and dark time of one blink cycle, seconds (read: M_FlarePolice TurnOnPeriod 0.25, TurnOffPeriod 2.0). The cycle starts lit (order estimated: the material graph is not in the cooked game). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flares") float FlareOnSeconds = 0.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flares") float FlareOffSeconds = 2.0f;
	/** Speed of the blink clock (read: SpeedAnimation 1; used as a multiplier of time, estimated meaning). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flares") float FlareSpeedAnimation = 1.f;
	/** Halo colour (read: Color 1, 0, 0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flares") FLinearColor FlareColor = FLinearColor(1.f, 0.f, 0.f, 1.f);
	/** ESTIMATED (the reference draws a screen-space flare quad, not a light): one small point light per halo, in candelas, and its radius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flares") float FlareLightIntensityCd = 30.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flares") float FlareLightRadiusCm = 200.f;

	// ---- siren (event world_object_police: bank vehicle_police, siren_start 7.767 s then siren_loop 15.225 s)
	/** The imported sound waves (/Game/Audio/vehicle_police/...). The start sound plays once, then the loop sound repeats. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Siren") TSoftObjectPtr<USoundBase> SirenStart;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Siren") TSoftObjectPtr<USoundBase> SirenLoop;
	/** Lengths measured in the reference's FMOD (read), used when a sound asset reports no length of its own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Siren") float SirenStartSeconds = 7.767f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Siren") float SirenLoopSeconds = 15.225f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Siren") float SirenVolume = 1.f;
	/** Optional distance attenuation. The reference's event is 3D (FMOD min / max 1 / 20, Doppler on) but its attenuation curve is not readable: none by default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Siren") TSoftObjectPtr<USoundAttenuation> SirenAttenuation;

	// ---- start-up
	/** The reference's beacons turn and shine as soon as they exist: lights on at start. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Start") bool bLightsOnAtStart = true;
	/** The reference starts the siren at the beacon's BeginPlay; here it is on demand by default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Start") bool bSirenOnAtStart = false;

	// ---- variants (flag IsPolice and front lights)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variants") TArray<FDVKEmergencyVariant> Variants;
	/** Variant active at start (empty = the first of the list). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variants") FName DefaultVariant;

	/** True when there is anything to build (otherwise the car is not a police car and gets no emergency component). */
	bool HasContent() const
	{
		return BeaconNodes.Num() > 0 || Flares.Num() > 0 || Variants.Num() > 0 || !SirenStart.IsNull() || !SirenLoop.IsNull();
	}
};

UENUM(BlueprintType)
enum class EDVKSirenPhase : uint8
{
	Off,
	/** The start sound (7.767 s) is playing. */
	Start,
	/** The loop sound is playing and repeats. */
	Loop
};

/**
 * Beacons, blinking halos and siren of a police car. Created by UDVKCarVisualComponent::BuildFromSet when the visual set has a non-empty EmergencyLights;
 * ticks itself (set bAutoTick false to call Step by hand). SetEmergencyLights / SetSiren are callable from Blueprint and Python.
 * What the reference does and this does not: see Plugins/DVKPresentation/README_FR.md and Core/VOITURES/police/FONCTIONS_POLICE.md.
 */
UCLASS(ClassGroup = (Vehicle), meta = (BlueprintSpawnableComponent))
class DVKPRESENTATION_API UDVKEmergencyLightsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDVKEmergencyLightsComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Emergency") FDVKEmergencyLightConfig Config;
	/** Step is called by the component's own tick. Switch off to drive it from somewhere else (the car preview actor does). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Emergency") bool bAutoTick = true;

	/** Builds the spot lights (under the beacon nodes of Visual), the halo lights and the siren state from InConfig. Returns false when nothing could be built. */
	UFUNCTION(BlueprintCallable, Category = "Emergency") bool Setup(const FDVKEmergencyLightConfig& InConfig, UDVKCarVisualComponent* Visual);

	/** Beacons turn and shine, halos blink. Off: everything dark and still (the beacon angle is kept). Switching on restarts the halo blink cycle lit. */
	UFUNCTION(BlueprintCallable, Category = "Emergency") void SetEmergencyLights(bool bOn);
	UFUNCTION(BlueprintPure, Category = "Emergency") bool AreLightsOn() const { return bLightsOn; }
	/** Siren on: the start sound then the loop, until switched off. Off: stops at once. */
	UFUNCTION(BlueprintCallable, Category = "Emergency") void SetSiren(bool bOn);
	UFUNCTION(BlueprintPure, Category = "Emergency") bool IsSirenOn() const { return SirenPhase != EDVKSirenPhase::Off; }

	/** Advance by DeltaSeconds: beacon angle, halo blink clock, siren phase (the tick calls it; callable by hand for tests). */
	UFUNCTION(BlueprintCallable, Category = "Emergency") void Step(float DeltaSeconds);

	// ---- the variants (data only)
	UFUNCTION(BlueprintCallable, Category = "Emergency") bool SetVariant(FName VariantName);
	UFUNCTION(BlueprintPure, Category = "Emergency") FName GetVariantName() const { return ActiveVariant; }
	/** The reference's IsPolice flag of the active variant. */
	UFUNCTION(BlueprintPure, Category = "Emergency") bool IsPolice() const;
	/** LightFrontIntensity (bLong false) or LightFrontIntensityLong (true) of the active variant: 2 / 2.25 for Police_Crown_Config, 250 / 400 for the opponents A and B. */
	UFUNCTION(BlueprintPure, Category = "Emergency") float GetFrontLightIntensity(bool bLong) const;
	UFUNCTION(BlueprintPure, Category = "Emergency") bool GetVariantData(FDVKEmergencyVariant& OutVariant) const;

	// ---- state readers (also test hooks)
	UFUNCTION(BlueprintPure, Category = "Emergency") int32 GetBeaconCount() const { return Beacons.Num(); }
	/** Angle of beacon Index about Z, degrees in [0, 360), read from the node's real rotation. */
	UFUNCTION(BlueprintPure, Category = "Emergency") float GetBeaconYawDeg(int32 Index) const;
	UFUNCTION(BlueprintPure, Category = "Emergency") TArray<USpotLightComponent*> GetBeaconSpotLights(int32 Index) const;
	UFUNCTION(BlueprintPure, Category = "Emergency") int32 GetFlareCount() const { return FlareLights.Num(); }
	/** Is halo Index lit right now (the lights are on and the blink cycle is in its lit part). */
	UFUNCTION(BlueprintPure, Category = "Emergency") bool IsFlareLit(int32 Index) const;
	UFUNCTION(BlueprintPure, Category = "Emergency") UPointLightComponent* GetFlareLight(int32 Index) const;
	UFUNCTION(BlueprintPure, Category = "Emergency") float GetFlareClockSeconds() const { return (float)FlareClock; }
	UFUNCTION(BlueprintPure, Category = "Emergency") EDVKSirenPhase GetSirenPhase() const { return SirenPhase; }
	/** Seconds since the siren was switched on. */
	UFUNCTION(BlueprintPure, Category = "Emergency") float GetSirenElapsedSeconds() const { return (float)SirenElapsed; }
	/** The sound the siren plays now (start or loop), null when off or when the asset is missing. */
	UFUNCTION(BlueprintPure, Category = "Emergency") USoundBase* GetSirenCurrentSound() const;
	UFUNCTION(BlueprintPure, Category = "Emergency") float GetSirenStartDuration() const { return (float)SirenStartDuration; }
	UFUNCTION(BlueprintPure, Category = "Emergency") float GetSirenLoopDuration() const { return (float)SirenLoopDuration; }
	/** Number of complete loops played since the loop began. */
	UFUNCTION(BlueprintPure, Category = "Emergency") int32 GetSirenLoopCount() const;
	/** True when an audio component is really playing the siren (false when the world has no audio, as in a headless editor). */
	UFUNCTION(BlueprintPure, Category = "Emergency") bool IsSirenAudioPlaying() const;
	/** Beacon nodes of the config that the car model does not have. */
	UFUNCTION(BlueprintPure, Category = "Emergency") TArray<FName> GetMissingNodes() const { return MissingNodes; }

	/** Blink test: is a halo lit at TimeSeconds for a cycle of OnSeconds lit then OffSeconds dark (starting lit). */
	UFUNCTION(BlueprintPure, Category = "Emergency") static bool IsBlinkLit(float TimeSeconds, float OnSeconds, float OffSeconds);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void BeginPlay() override;
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

private:
	struct FBeacon
	{
		FName Name;
		TWeakObjectPtr<USceneComponent> Node;
	};
	TArray<FBeacon> Beacons;
	TArray<FName> MissingNodes;
	TArray<bool> FlareLit;
	double BeaconYaw = 0.0;
	double FlareClock = 0.0;
	bool bLightsOn = false;
	bool bSetUp = false;
	FName ActiveVariant;
	TWeakObjectPtr<UDVKCarVisualComponent> VisualOwner;

	EDVKSirenPhase SirenPhase = EDVKSirenPhase::Off;
	double SirenElapsed = 0.0;
	double SirenStartDuration = 0.0;
	double SirenLoopDuration = 0.0;

	UPROPERTY(Transient) TArray<TObjectPtr<USpotLightComponent>> BeaconSpots;
	UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> FlareLights;
	UPROPERTY(Transient) TObjectPtr<USoundBase> StartSound;
	UPROPERTY(Transient) TObjectPtr<USoundBase> LoopSound;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> StartAudio;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> LoopAudio;

	void ClearRuntime();
	void ApplyLightState();
	void StepBeacons(float Dt);
	void StepFlares(float Dt);
	void StepSiren(float Dt);
	void EnterLoop();
	void StopSirenAudio();
	UAudioComponent* SpawnSirenAudio(USoundBase* Sound);
	const FDVKEmergencyVariant* FindVariant(FName VariantName) const;
	static double DurationOf(const USoundBase* Sound, double Fallback);
};
