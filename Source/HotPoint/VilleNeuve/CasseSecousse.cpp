#include "VilleNeuve/CasseSecousse.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "UObject/ObjectKey.h"
#include "VilleNeuve/CasseMonde.h"

namespace HotPointCasseSecoussePrive
{
	/** Secousses démarrées par monde (essais) */
	TMap<TObjectKey<UWorld>, int32>& DepartsParMonde()
	{
		static TMap<TObjectKey<UWorld>, int32> Departs;
		return Departs;
	}
}

UHotPointCasseMotif::UHotPointCasseMotif(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

int32 UHotPointCasseMotif::Departs(const UWorld* Monde)
{
	const int32* N = Monde ? HotPointCasseSecoussePrive::DepartsParMonde().Find(TObjectKey<UWorld>(Monde)) : nullptr;
	return N ? *N : 0;
}

UWorld* UHotPointCasseMotif::MondeDeJeu() const
{
	const UCameraShakeBase* Secousse = GetShakeInstance();
	const APlayerCameraManager* Camera = Secousse ? Secousse->GetCameraManager() : nullptr;
	return Camera ? Camera->GetWorld() : nullptr;
}

FHotPointCasseReglages UHotPointCasseMotif::LireReglages() const
{
	const UWorld* Monde = MondeDeJeu();
	const UHotPointCasseSousSysteme* Casse = Monde ? Monde->GetSubsystem<UHotPointCasseSousSysteme>() : nullptr;
	return Casse ? Casse->GetReglages() : FHotPointCasseReglages();
}

void UHotPointCasseMotif::GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const
{
	OutInfo.Duration = FCameraShakeDuration(LireReglages().SecousseDureeS);
	OutInfo.BlendIn = 0.f;
	OutInfo.BlendOut = 0.f;
}

void UHotPointCasseMotif::StartShakePatternImpl(const FCameraShakePatternStartParams& Params)
{
	// un nouveau choc pendant la secousse la relance du début (un seul exemplaire : UHotPointCasseSecousse)
	Reglages = LireReglages();
	Temps = 0.0;
	bEnCours = Reglages.SecousseDureeS > 0.f;
	if (const UWorld* Monde = MondeDeJeu())
	{
		++HotPointCasseSecoussePrive::DepartsParMonde().FindOrAdd(TObjectKey<UWorld>(Monde));
	}
}

void UHotPointCasseMotif::UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params, FCameraShakePatternUpdateResult& OutResult)
{
	if (!bEnCours)
	{
		return;
	}
	Temps += FMath::Max(Params.DeltaTime, 0.f);
	FRotator Rotation;
	double HauteurCm = 0.0;
	bEnCours = HotPointCasseCalcul::Secousse(Temps, Reglages, Rotation, HauteurCm);
	// décalages locaux et additifs : le moteur applique l'échelle reçue (perte de vitesse) et l'espace de la caméra
	OutResult.Rotation = Rotation;
	OutResult.Location = FVector(0.0, 0.0, HauteurCm);
}

bool UHotPointCasseMotif::IsFinishedImpl() const
{
	return !bEnCours;
}

void UHotPointCasseMotif::StopShakePatternImpl(const FCameraShakePatternStopParams& Params)
{
	bEnCours = false;
}

UHotPointCasseSecousse::UHotPointCasseSecousse(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UHotPointCasseMotif>(TEXT("RootShakePattern")))
{
	bSingleInstance = true;
}
