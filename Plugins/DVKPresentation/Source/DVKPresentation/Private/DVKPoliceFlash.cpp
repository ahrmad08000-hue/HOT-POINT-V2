#include "DVKPoliceFlash.h"
#include "Components/PostProcessComponent.h"
#include "GameFramework/Actor.h"

UDVKPoliceFlashComponent::UDVKPoliceFlashComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;   // ticks only while a flash is fading
}

void UDVKPoliceFlashComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	if (PostProcess && IsValid(PostProcess)) PostProcess->DestroyComponent();
	PostProcess = nullptr;
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

void UDVKPoliceFlashComponent::EnsurePostProcess()
{
	if (PostProcess && IsValid(PostProcess)) return;
	AActor* Owner = GetOwner();
	if (!Owner) return;
	// UPostProcessComponent is not exported by the engine module: it cannot be derived from, only created and configured.
	PostProcess = NewObject<UPostProcessComponent>(Owner, NAME_None, RF_Transient);
	PostProcess->bUnbound = true;
	PostProcess->bEnabled = false;
	PostProcess->BlendWeight = 0.f;
	PostProcess->Priority = 100.f;
	PostProcess->Settings.bOverride_SceneColorTint = true;
	PostProcess->Settings.SceneColorTint = FlashColor;
	if (USceneComponent* Root = Owner->GetRootComponent()) PostProcess->SetupAttachment(Root);
	if (GetWorld()) PostProcess->RegisterComponent();
}

float UDVKPoliceFlashComponent::GetBlendWeight() const
{
	return PostProcess ? PostProcess->BlendWeight : 0.f;
}

bool UDVKPoliceFlashComponent::IsVolumeEnabled() const
{
	return PostProcess && PostProcess->bEnabled;
}

void UDVKPoliceFlashComponent::Apply()
{
	EnsurePostProcess();
	if (PostProcess)
	{
		PostProcess->Settings.bOverride_SceneColorTint = true;
		PostProcess->Settings.SceneColorTint = FlashColor;
		PostProcess->BlendWeight = FMath::Clamp(Level, 0.f, 1.f);
		PostProcess->bEnabled = Level > 0.f;
	}
	SetComponentTickEnabled(bAutoTick && bFading && Level > 0.f);
}

void UDVKPoliceFlashComponent::Trigger(float Strength)
{
	Level = FMath::Clamp(Strength, 0.f, 1.f) * FMath::Clamp(Blend, 0.f, 1.f);
	bFading = true;
	Apply();
}

void UDVKPoliceFlashComponent::SetFlash(float InLevel)
{
	Level = FMath::Clamp(InLevel, 0.f, 1.f) * FMath::Clamp(Blend, 0.f, 1.f);
	bFading = false;
	Apply();
}

void UDVKPoliceFlashComponent::Stop()
{
	Level = 0.f;
	bFading = false;
	Apply();
}

void UDVKPoliceFlashComponent::Step(float DeltaSeconds)
{
	if (DeltaSeconds <= 0.f || !bFading || Level <= 0.f || Speed <= 0.f) return;
	Level = FMath::Max(0.f, Level - Speed * DeltaSeconds);
	if (Level <= 0.f) bFading = false;
	Apply();
}

void UDVKPoliceFlashComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bAutoTick) Step(DeltaTime);
}
