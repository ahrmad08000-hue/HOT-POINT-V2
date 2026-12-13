// Une arme posée au sol (S8 armes-tir ; GAME_DESIGN §6 : « prendre une 3e arme remplace l'arme en main, qui tombe au sol ; n'importe
// quel joueur peut la ramasser »). Répliquée, visible de tous ; E la ramasse (UHotPointArmes::ServeurRamasser) ; un policier la saisit
// (scellés de S6) ; au bout de `au_sol_duree_s` (Armes_Reglages.csv, 5 min comme le sac, GD §7) elle part aux scellés. Le serveur décide.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/HotPointInteractif.h"
#include "HotPointArmeAuSol.generated.h"

class USphereComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

UCLASS()
class AHotPointArmeAuSol : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointArmeAuSol();

	/** Serveur : pose une arme au sol près d'un point (posée sur le sol trouvé dessous) ; nul si impossible */
	static AHotPointArmeAuSol* Poser(UWorld* Monde, FName Arme, int32 Chargeur, const FVector& Pres, float LacetDeg, AActor* Origine);

	FName GetArme() const { return Arme; }
	int32 GetChargeur() const { return Chargeur; }
	bool EstDisponible() const { return !bRetire && !Arme.IsNone(); }

	/** Serveur : ramassée ou saisie, elle disparaît */
	void Retirer();

	//~ Begin IHotPointInteractif interface
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const override;
	virtual void Interagir(AHotPointPersonnage* Acteur) override;
	//~ End IHotPointInteractif interface

	//~ Begin AActor interface
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End AActor interface

protected:
	UFUNCTION()
	void SurRepArme();

private:
	void AfficherModele();

	UPROPERTY(ReplicatedUsing = SurRepArme)
	FName Arme;

	UPROPERTY(Replicated)
	int32 Chargeur = 0;

	UPROPERTY(VisibleAnywhere, Category = "Arme")
	TObjectPtr<USphereComponent> Zone;

	UPROPERTY(VisibleAnywhere, Category = "Arme")
	TObjectPtr<USkeletalMeshComponent> ModeleSquelette;

	UPROPERTY(VisibleAnywhere, Category = "Arme")
	TObjectPtr<UStaticMeshComponent> ModeleStatique;

	double FinS = 0.0;
	bool bRetire = false;
};
