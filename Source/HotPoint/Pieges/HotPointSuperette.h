// 04.5 — les coques de Ville Neuve réutilisent les acteurs T06a et T06c.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Pieges/HotPointPiege.h"
#include "HotPointSuperette.generated.h"

class AHotPointCommerce;
class AHotPointLieu;
class AHotPointJoueurFPS;
class AHotPointObjectif;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class AHotPointCapteurMagasin : public AHotPointPiege
{
	GENERATED_BODY()
public:
	AHotPointCapteurMagasin();
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sécurité")
	TObjectPtr<UStaticMeshComponent> Voyant;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sécurité")
	TObjectPtr<UStaticMeshComponent> Boitier;
};

UCLASS(Blueprintable)
class AHotPointSuperette : public AActor
{
	GENERATED_BODY()
public:
	AHotPointSuperette();
	UPROPERTY(EditAnywhere, Category="Magasin")
	FName CodeLieu;
	UPROPERTY(EditAnywhere, Category="Magasin")
	TSubclassOf<AHotPointCapteurMagasin> Contact;
	UPROPERTY(EditAnywhere, Category="Magasin")
	TSubclassOf<AHotPointCapteurMagasin> Camera;
	UPROPERTY(Replicated)
	TObjectPtr<AHotPointCommerce> Commerce;
	UPROPERTY(Replicated)
	TObjectPtr<AHotPointCapteurMagasin> Seuil;
	UPROPERTY(Replicated)
	TObjectPtr<AHotPointCapteurMagasin> ObjectifCamera;
	UPROPERTY(ReplicatedUsing=PlacerPorte)
	bool bOuverte = false;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	UFUNCTION()
	void PlacerPorte();
	void Ouvrir();
	void Filmer(APawn* Auteur);
	static AHotPointSuperette* De(const AHotPointLieu* Lieu);
	static void Parcours(UWorld* Monde, double Temps, APawn* Police, APawn* Bandit, TSet<int32>& Etapes);
private:
	UPROPERTY(VisibleAnywhere, Category="Magasin")
	TObjectPtr<UStaticMeshComponent> Porte;
	double RefermerA = 0;
	FDelegateHandle Abonnement;
	void SurAlerte(const FHotPointAlerteLieu& Alerte);
};

// Le serveur retrouve la cible dans son monde et chronomètre lui-même le maintien.
UCLASS()
class UHotPointActionMagasin : public UActorComponent
{
	GENERATED_BODY()
public:
	UHotPointActionMagasin();
	virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction) override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	FString Invite;
	float Avancee = -1.f;
	UFUNCTION(Server, Reliable, BlueprintCallable, Category="Magasin")
	void ServeurAgir(FName Cible, bool bForce);
private:
	struct FChoix
	{
		AHotPointSuperette* Magasin = nullptr;
		AHotPointObjectif* Point = nullptr;
		FName Nom;
		float Duree = 0;
		FString Message;
	};
	FChoix Choisir(AHotPointJoueurFPS* Joueur, bool bForce) const;
	void Annuler();
	void Terminer(AHotPointJoueurFPS* Joueur, const FChoix& Choix);
	TWeakObjectPtr<AHotPointSuperette> EnCours;
	TWeakObjectPtr<AHotPointObjectif> Occupe;
	FName Action;
	double Debut = 0;
	float Duree = 0;
	bool bRapide = false;
	bool bTenu = false;
	double Appui = 0;
};
