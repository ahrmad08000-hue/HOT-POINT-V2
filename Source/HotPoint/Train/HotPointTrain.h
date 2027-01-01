// DA8 (31/12) : une rame du train (fiche TASKS/DA8-train.md, plan E). L'acteur est posé dans la ville (un par rame) ; il ne réplique
// aucune position : chaque machine la calcule depuis l'heure du serveur (HotPointTrainTables.h). Le serveur décide donc où est le
// train (les tirs s'arrêtent dessus chez lui), et tout le monde le voit au même endroit.
// Étape 1 : la rame roule et s'arrête, les portes s'ouvrent à quai ; on ne monte pas encore.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Train/HotPointTrainTables.h"
#include "HotPointTrain.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

USTRUCT()
struct FHotPointVoiturePosee
{
	GENERATED_BODY()

	UPROPERTY(Transient) TObjectPtr<USceneComponent> Pivot;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Caisse;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Vitres;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> PortesAvant;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> PortesArriere;
	bool bCachee = false;
};

UCLASS()
class HOTPOINT_API AHotPointTrain : public AActor
{
	GENERATED_BODY()

public:
	AHotPointTrain();

	/** Ligne de Data/VilleNeuve/Train_Rames.csv */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HotPoint|Train")
	FName Rame = TEXT("RAME_BOUCLE_1");

	/** Les maillages, une case par voiture, de l'avant vers l'arrière (posés par Tools/ville_neuve/poser_train.py) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HotPoint|Train")
	TArray<TObjectPtr<UStaticMesh>> Caisses;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HotPoint|Train")
	TArray<TObjectPtr<UStaticMesh>> Vitres;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HotPoint|Train")
	TArray<TObjectPtr<UStaticMesh>> PortesAvant;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HotPoint|Train")
	TArray<TObjectPtr<UStaticMesh>> PortesArriere;

	static constexpr double LongueurVoiture = 1400.0;   // cm
	static constexpr double EcartVoitures = 80.0;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** L'heure du serveur telle que cette machine l'estime [s] */
	double Heure() const { return HeureCourante; }
	/** Où en est la rame à l'heure T */
	FHotPointEtatTrain EtatA(double T) const;
	const FHotPointEtatTrain& Etat() const { return EtatCourant; }
	/** La place d'une voiture quand le milieu de la rame est à la distance S : milieu au niveau du rail, X vers l'avant */
	bool PlaceVoiture(int32 I, double S, FTransform& Place) const;
	int32 NombreVoitures() const { return Posees.Num(); }
	const FHotPointVoiturePosee* Voiture(int32 I) const { return Posees.IsValidIndex(I) ? &Posees[I] : nullptr; }
	double LongueurRame() const;

private:
	void Construire();
	void Placer();
	double LireHeure(float DeltaSeconds);

	UPROPERTY(Transient)
	TArray<FHotPointVoiturePosee> Posees;

	FHotPointReseauFerre Reseau;
	FHotPointHoraire Horaire;
	const FHotPointVoie* Voie = nullptr;
	FHotPointEtatTrain EtatCourant;
	double Decalage = 0.0;       // s
	double HeureCourante = -1.0;
};
