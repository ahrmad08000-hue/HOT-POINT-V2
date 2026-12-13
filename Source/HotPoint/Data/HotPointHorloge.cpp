// L'horloge commune des lieux : voir HotPointHorloge.h

#include "Data/HotPointHorloge.h"

#include "Engine/World.h"

UHotPointHorloge* UHotPointHorloge::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointHorloge>() : nullptr;
}

bool UHotPointHorloge::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

bool UHotPointHorloge::Heure(float& HeureOut) const
{
	if (HeureForcee >= 0.f)
	{
		HeureOut = FMath::Fmod(HeureForcee, 24.f);
		return true;
	}
	if (Source)
	{
		HeureOut = FMath::Fmod(FMath::Max(0.f, Source()), 24.f);
		return true;
	}
	HeureOut = 12.f;
	return false;
}

bool UHotPointHorloge::DansLaPlage(float Heure, float De, float A)
{
	const float H = FMath::Fmod(FMath::Fmod(Heure, 24.f) + 24.f, 24.f);
	const float D = FMath::Fmod(FMath::Fmod(De, 24.f) + 24.f, 24.f);
	const float F = FMath::Fmod(FMath::Fmod(A, 24.f) + 24.f, 24.f);
	if (FMath::IsNearlyEqual(D, F))
	{
		return true;
	}
	return D < F ? (H >= D && H < F) : (H >= D || H < F);
}
