#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HotPointAnnonce.generated.h"

enum class EHotPointPhaseAttaque : uint8 { Libre, Preparation, Frappe, Repos };

struct FHotPointTempsAttaque
{
	int32 PreparationMs = 0, FrappeMs = 0, ReposMs = 0;
	FString Pose, Son, Animation, Bruit;
	float Volume = 0.f, Hauteur = 0.f;
	EHotPointPhaseAttaque Phase(int64 AgeMs) const;
};

// Une seule donnée répliquée. Ni cible ni coordonnées, même pour l'agent IA.
USTRUCT()
struct FHotPointSignalAttaque
{
	GENERATED_BODY()

	UPROPERTY()
	FName Geste;

	UPROPERTY()
	double Debut = 0.;
};

UCLASS()
class HOTPOINT_API UHotPointAnnonceAttaque final : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointAnnonceAttaque();
	static const FHotPointTempsAttaque* Regle(FName Geste);
	static EHotPointPhaseAttaque Phase(const AActor* Auteur);
	static bool Preparer(AActor* Auteur, FName Geste, TFunction<void()> Impact);
	static void Annuler(AActor* Auteur);
	/** Lecture visuelle seule, commune à la réplication et aux aperçus locaux. */
	static void JouerSignal(class ACharacter* P, FName Geste, float Age);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;

private:
	UPROPERTY(ReplicatedUsing=Montrer)
	FHotPointSignalAttaque Signal;

	UFUNCTION()
	void Montrer();

	void Frapper();
	FTimerHandle Minuteur;
	TFunction<void()> EnAttente;
};
