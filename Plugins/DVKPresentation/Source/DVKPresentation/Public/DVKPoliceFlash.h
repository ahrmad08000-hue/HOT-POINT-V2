#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DVKPoliceFlash.generated.h"

class UPostProcessComponent;

/**
 * Optional full-screen red flash, triggered by hand (Trigger / SetFlash). Stands for the reference's post-process material PP_Police
 * (domain post-process, red, carried by CM_PlayerPostprocess through the native property PoliceFlash).
 *
 * WHAT TRIGGERS IT IN le projet (read later in the native code, Core/VOITURES/police/PP_POLICE_DECLENCHEUR.md): every frame, on the player's pawn,
 * Blend = 1 - clamp((d^2 - 4e6) / 6e7, 0, 1) with d (cm) the distance to the nearest IsPolice pawn: full up to 20 m, none from 80 m, no fade.
 * ADVKVehiclePawn::UpdatePoliceFlash (DVKGame_Host) does that with SetFlash; this component itself does not look for police cars.
 * WHAT IS READ: Color (1, 0, 0), Blend 1.0 (PP_Police_Inst), Speed 2.0, MaskRadius 0.7, MaskDensity 0.2, EnviromentIntenisty 0.03 (PP_Police defaults).
 * WHAT IS REPRODUCED: a plain red tint of the whole screen whose strength is the flash level. NOT reproduced: the radial mask (MaskRadius, MaskDensity),
 * the screen blend mode and the environment term (the material graph is not in the cooked game); Speed is used here as the fade-out rate (estimated).
 *
 * It owns an unbound post-process component (created on the first flash): put it on any actor (the player's pawn, for example); it affects the view of the world it is in.
 */
UCLASS(ClassGroup = (Vehicle), meta = (BlueprintSpawnableComponent))
class DVKPRESENTATION_API UDVKPoliceFlashComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDVKPoliceFlashComponent();

	/** PP_Police Color (read). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Police flash") FLinearColor FlashColor = FLinearColor(1.f, 0.f, 0.f, 1.f);
	/** Strongest level of the flash, 0..1 (read: PP_Police_Inst Blend = 1.0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Police flash") float Blend = 1.f;
	/** Read as PP_Police Speed = 2.0; used as the fade-out rate in level per second (ESTIMATED meaning). 0 = the flash does not fade. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Police flash") float Speed = 2.f;
	/** Read from PP_Police and kept as information only (not used: the material's radial mask is not reproduced). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Police flash") float MaskRadius = 0.7f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Police flash") float MaskDensity = 0.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Police flash") float EnvironmentIntensity = 0.03f;
	/** Step is called by the component's own tick (only while a flash is showing). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Police flash") bool bAutoTick = true;

	/** Flash now at Strength (0..1, times Blend); it then fades out at Speed per second. */
	UFUNCTION(BlueprintCallable, Category = "Police flash") void Trigger(float Strength = 1.f);
	/** Hold the flash at Level (0..1, times Blend) without fading, until SetFlash(0) or Stop. */
	UFUNCTION(BlueprintCallable, Category = "Police flash") void SetFlash(float InLevel);
	UFUNCTION(BlueprintCallable, Category = "Police flash") void Stop();
	/** Advance the fade by DeltaSeconds (the tick calls it; callable by hand for tests). */
	UFUNCTION(BlueprintCallable, Category = "Police flash") void Step(float DeltaSeconds);
	/** Current level of the flash, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Police flash") float GetFlashLevel() const { return Level; }
	UFUNCTION(BlueprintPure, Category = "Police flash") bool IsFlashing() const { return Level > 0.f; }
	/** The post-process component that draws the flash (null before the first Trigger / SetFlash). Test hook. */
	UFUNCTION(BlueprintPure, Category = "Police flash") UPostProcessComponent* GetPostProcessComponent() const { return PostProcess; }
	/** BlendWeight and enabled state of that post-process component (test hooks). */
	UFUNCTION(BlueprintPure, Category = "Police flash") float GetBlendWeight() const;
	UFUNCTION(BlueprintPure, Category = "Police flash") bool IsVolumeEnabled() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

private:
	float Level = 0.f;
	bool bFading = false;
	UPROPERTY(Transient) TObjectPtr<UPostProcessComponent> PostProcess;
	void EnsurePostProcess();
	void Apply();
};
