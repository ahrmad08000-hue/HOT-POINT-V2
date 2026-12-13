// Un distributeur de billets (T06d D1, D3 à D9, D12, D15, D16, D18), cible de la touche E :
//   Maj + E maintenu (5 s ; 3,75 s avec un pied-de-biche) : forcer : alarme de la grappe dès le début, 55 à 160 $ chauds à la fin ;
//   E maintenu (10 s) avec une carte bancaire volée : retirer 20 à 80 $ (code connu, ou un essai au hasard : 3 essais à 1,9 %).
// Le serveur décide de tout (grappe, recharge, alarme, code : UHotPointDistributeurs) ; endormi pour le réseau tant qu'il ne change
// pas ; sa caméra est un objet à part (AHotPointCameraVille, masquable : D18) ; sa sonnerie se joue chez chaque joueur (D6).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/HotPointInteractif.h"
#include "HotPointDistributeur.generated.h"

class AHotPointCameraVille;
class UBoxComponent;
class UHotPointSonnerie;
class UStaticMeshComponent;

UCLASS(NotBlueprintable)
class AHotPointDistributeur : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointDistributeur();

	/** Serveur : sa grappe, son porteur (modèle : Distributeurs_Modeles.csv) et son nom affiché */
	void Initialiser(FName InNom, FName InGrappe, FName InPorteur, const FString& InNomAffiche);

	FName GetNom() const { return Nom; }
	FName GetGrappe() const { return Grappe; }
	bool EstVide() const { return bVide; }
	bool AlarmeSonne() const;
	APawn* GetOccupant() const { return Occupant; }
	bool EstForcageEnCours() const { return bForcage; }
	AHotPointCameraVille* GetCamera() const { return Camera; }
	FString GetModele() const { return Modele; }

	/** Serveur (sous-système) : vidé, rempli, alarme jusqu'à */
	void ServeurDefinirVide(bool bInVide);
	void ServeurDefinirAlarme(double JusquaS);

	// IHotPointInteractif
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const override;
	virtual void Interagir(AHotPointPersonnage* Acteur) override;
	virtual void DebutMaintien(AHotPointPersonnage* Acteur) override;
	virtual void FinMaintien(AHotPointPersonnage* Acteur, bool bTermine) override;
	virtual FHotPointEtatSonore DonnerEtatSonore() const override;

	virtual void Tick(float DeltaS) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Porteur();

	void Habiller();
	float DureeForcage(const AHotPointPersonnage* Acteur) const;

	UPROPERTY(VisibleAnywhere, Category = "Distributeur")
	TObjectPtr<USceneComponent> Racine;

	UPROPERTY(VisibleAnywhere, Category = "Distributeur")
	TObjectPtr<UBoxComponent> Boite;

	UPROPERTY(VisibleAnywhere, Category = "Distributeur")
	TObjectPtr<UStaticMeshComponent> Corps;

	UPROPERTY(Transient)
	TObjectPtr<UHotPointSonnerie> Sonnerie;

	UPROPERTY(Replicated)
	TObjectPtr<AHotPointCameraVille> Camera;

	UPROPERTY(Replicated)
	FName Nom;

	UPROPERTY(Replicated)
	FName Grappe;

	UPROPERTY(ReplicatedUsing = OnRep_Porteur)
	FName Porteur;

	UPROPERTY(ReplicatedUsing = OnRep_Porteur)
	FString Modele;

	UPROPERTY(Replicated)
	FString NomAffiche;

	UPROPERTY(Replicated)
	bool bVide = false;

	/** L'alarme de la grappe sonne jusqu'à (temps du serveur) */
	UPROPERTY(Replicated)
	double AlarmeJusquaS = 0.0;

	UPROPERTY(Replicated)
	TObjectPtr<APawn> Occupant;

	UPROPERTY(Replicated)
	bool bForcage = false;

	UPROPERTY(Replicated)
	double DebutMaintienS = 0.0;

	UPROPERTY(Replicated)
	float DureeMaintienS = 0.f;

	bool bHabille = false;
	bool bSonneAffiche = false;
};
