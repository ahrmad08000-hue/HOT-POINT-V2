// Copyright Narrative Tools 2025.


#include "AI/Mass/Peds/MassPedSpawnerSubsystem.h"

#include "MassEntityManager.h"
#include "MassEntityUtils.h"
#include "Engine/World.h"
#include "AI/NarrativeCharacterSubsystem.h"
#include "AI/Mass/Peds/NarrativePedFragments.h"

ESpawnRequestStatus UMassPedSpawnerSubsystem::SpawnActor(const FSpawnArgs& Args,
	FActorSpawnParameters& InOutSpawnParameters) const
{
	UWorld* World = GetWorld();
	check(World);

	FMassActorSpawnRequest& SpawnRequest = Args.Request;

	if (SpawnRequest.Guid.IsValid())
	{
		// offsetting `D` by 1 since `0` has special meaning for FNames
		InOutSpawnParameters.Name = FName(FString::Printf(TEXT("%s_%ud_%ud_%ud"), *SpawnRequest.Template->GetName(), SpawnRequest.Guid.A, SpawnRequest.Guid.B, SpawnRequest.Guid.C), SpawnRequest.Guid.D + 1);
		//InOutSpawnParameters.OverrideLevel = InOutSpawnParameters.OverrideLevel ? OverrideLevel : World->GetCurrentLevel();

		AActor* SpawnedActor = FindActorByName(InOutSpawnParameters.Name, InOutSpawnParameters.OverrideLevel ? InOutSpawnParameters.OverrideLevel : World->GetCurrentLevel());
		SpawnRequest.SpawnedActor = SpawnedActor;
		if (SpawnedActor)
		{
			SpawnedActor->SetActorEnableCollision(true);
			SpawnedActor->SetActorHiddenInGame(false);
			return ESpawnRequestStatus::Succeeded;
		}
	}

	InOutSpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	UNarrativeCharacterSubsystem* CharacterSubsystem = World->GetSubsystem<UNarrativeCharacterSubsystem>();
	check(CharacterSubsystem)

		FMassEntityManager* EntityManager = UE::Mass::Utils::GetEntityManager(World);
	auto& PedFragment = EntityManager->GetFragmentDataChecked<FNarrativePedFragment>(SpawnRequest.MassAgent);
	auto& PedProperties = EntityManager->GetConstSharedFragmentDataChecked<FNarrativePedProperties>(SpawnRequest.MassAgent);

	AActor* SpawnedActor = CharacterSubsystem->SpawnNPC(PedProperties.NarrativePeds[PedFragment.NarrativePedIndex].LoadSynchronous(), SpawnRequest.Transform);
	Args.Request.SpawnedActor = SpawnedActor;

	return IsValid(SpawnedActor) ? ESpawnRequestStatus::Succeeded : ESpawnRequestStatus::Failed;
}
