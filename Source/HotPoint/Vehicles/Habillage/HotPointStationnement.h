// Le décor groupé de Ville Neuve ne nécessite un pion de conduite qu'à portée d'un joueur.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointStationnement.generated.h"

class AHotPointVoiture;
class UInstancedStaticMeshComponent;

UCLASS()
class UHotPointStationnement : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
};

/** Le serveur décide quelles places sont remplacées par une vraie voiture. La liste reste disponible
 *  aux arrivants, même si la voiture volée a depuis quitté la zone de réplication de son point d'origine. */
UCLASS(Transient, NotPlaceable)
class AHotPointPlacesDeRue : public AActor
{
	GENERATED_BODY()

public:
	AHotPointPlacesDeRue();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	struct FPlace
	{
		FName Ligne;
		int32 Index = INDEX_NONE;
		FTransform Sol;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Collision;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Caisse;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Roues;
		FTransform Origines[6];
		TWeakObjectPtr<AHotPointVoiture> Voiture;
		bool bMasquee = false;
		/** 27/12 : une sur vingt n'est que du décor (la même sur toutes les machines) */
		bool bDecor = false;

		bool Masquer(bool bMasquer);
		/** Grandit la voiture du décor autour du milieu de ses roues */
		void Agrandir(double K);
		bool PeutRanger() const;
	};

	void Recenser();
	bool Activer(int32 Id, FPlace& Place);
	TMap<int32, FPlace> Places;

	UPROPERTY(ReplicatedUsing=OnRep_Masquees)
	TArray<int32> Masquees;

	UFUNCTION()
	void OnRep_Masquees();
};
