// Une porte à charnière qui s'ouvre et se ferme avec E (T02c, étape 4).
// Elle prouve que le système d'interaction sert à autre chose qu'aux voitures : les bâtiments à cambrioler (T06) l'utiliseront.
// L'angle et la durée d'ouverture sont dans Data/Joueur.csv. Le serveur décide : l'état « ouverte » est répliqué.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/HotPointInteractif.h"
#include "HotPointPorte.generated.h"

class UStaticMeshComponent;

UCLASS()
class AHotPointPorte : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointPorte();

	/** Dimensions du battant [cm] : largeur (de la charnière au bord libre), épaisseur, hauteur */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HotPoint")
	FVector DimensionsCm = FVector(110.f, 8.f, 210.f);

	/** Sens d'ouverture : +1 ou -1 (de quel côté la porte s'ouvre) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HotPoint")
	float SensOuverture = 1.f;

	/** T48 : sa serrure (Name de Data/Acces/Serrures.csv) ; vide : elle s'ouvre sans rien, comme avant */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "HotPoint")
	FName Serrure;

	/** T49 : le lieu de cette porte (Name de Lieux.csv) : ses clés seules l'ouvrent ; vide : aucune clé */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "HotPoint")
	FName Lieu;

	bool EstOuverte() const { return bOuverte; }
	/** Fermée à clé : ouverte une fois, elle le reste pour tout le monde jusqu'à la fin de la partie */
	bool EstVerrouillee() const { return !Serrure.IsNone() && !bDeverrouillee; }
	APawn* GetOccupant() const { return Occupant; }

	/** Angle actuel du battant, en degrés (0 = fermée) */
	float GetAngleActuel() const { return AngleActuel; }

	//~ Begin IHotPointInteractif interface
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Acteur) const override;
	virtual void Interagir(APawn* Acteur) override;
	virtual void DebutMaintien(APawn* Acteur) override;
	virtual void FinMaintien(APawn* Acteur, bool bTermine) override;
	//~ End IHotPointInteractif interface

	//~ Begin AActor interface
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End AActor interface

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> Charniere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Battant;

	UPROPERTY(Replicated)
	bool bOuverte = false;

	UPROPERTY(Replicated)
	bool bDeverrouillee = false;

	/** Celui qui travaille sa serrure : un seul à la fois */
	UPROPERTY(Replicated)
	TObjectPtr<APawn> Occupant;

	UPROPERTY(Replicated)
	float DureeEnCoursS = 0.f;

	/** Serveur : la façon en cours */
	FName Methode;

	float AngleActuel = 0.f;
	float AngleOuvert = 100.f;
	float DureeS = 0.6f;
};
