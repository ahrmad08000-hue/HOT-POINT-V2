// 04.5 — la supérette « Marché Soleil » de Codex (18/12), posée le 27/12 sur les façades actuelles de la ville (règles : fiche 04, R2, R3 et (m)).
//   - Porte coulissante : un client l'ouvre avec E aux heures d'ouverture. Fermé, un voleur crochète (rien ne sonne) ou force (Maj + E) :
//     le contact part dès l'appui, même s'il lâche. De l'intérieur, elle s'ouvre toujours.
//   - Caméra : un délit filmé (fouille, menace, braquage) prévient la police 2 s plus tard, avec sa tenue s'il n'est pas masqué.
//   - Coffret, dehors, derrière : E tenu 6 s coupe le contact et la caméra 3 min.
// Le commerce pose la boutique (AHotPointCommerce::PoserActeurs) et la retire. La touche E est celle de tous les lieux (UHotPointMains) :
// le serveur y juge la portée, la vue et le temps. La caisse, le coffre et le caissier restent au lieu et au commerce.

#pragma once

#include "CoreMinimal.h"
#include "Pieges/HotPointPiege.h"
#include "Player/HotPointInteractif.h"
#include "HotPointSuperette.generated.h"

class AHotPointCommerce;
class UBoxComponent;
class UStaticMeshComponent;

/** Un piège avec son boîtier (contact) et son voyant ; la caméra a déjà son corps, posé par le commerce */
UCLASS(NotBlueprintable)
class AHotPointCapteurMagasin : public AHotPointPiege
{
	GENERATED_BODY()

public:
	AHotPointCapteurMagasin();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Voyant;
};

/** Le coulissant vitré de la rue */
UCLASS(NotBlueprintable)
class AHotPointPorteMagasin : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointPorteMagasin();

	bool EstOuverte() const { return bOuverte; }
	/** Serveur : ouverte 5 s, puis elle se referme quand il n'y a plus personne devant */
	void Ouvrir();

	// IHotPointInteractif
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Acteur) const override;
	virtual void Interagir(APawn* Acteur) override;
	virtual void DebutMaintien(APawn* Acteur) override;

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated)
	TObjectPtr<AHotPointCommerce> Commerce;

	UPROPERTY(Transient)
	TObjectPtr<AHotPointCapteurMagasin> Seuil;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void PlacerPorte();

	UPROPERTY(ReplicatedUsing = PlacerPorte)
	bool bOuverte = false;

	UPROPERTY(VisibleAnywhere, Category = "Magasin")
	TObjectPtr<UStaticMeshComponent> Porte;

	double RefermerA = 0.0;
};

/** Le coffret électrique, dehors, contre le mur du fond */
UCLASS(NotBlueprintable)
class AHotPointCoffretMagasin : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointCoffretMagasin();

	// IHotPointInteractif
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Acteur) const override;
	virtual void Interagir(APawn* Acteur) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Envoyé aux joueurs : « Courant coupé » se lit sur le contact */
	UPROPERTY(Replicated)
	TObjectPtr<AHotPointCapteurMagasin> Seuil;

	UPROPERTY(Transient)
	TObjectPtr<AHotPointCapteurMagasin> ObjectifCamera;

	UPROPERTY(Transient)
	TObjectPtr<AHotPointCommerce> Commerce;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Magasin")
	TObjectPtr<UBoxComponent> Boite;
};

/** La boutique : son enseigne, et ce qui surveille le magasin (serveur) */
UCLASS(NotBlueprintable)
class AHotPointSuperette : public AActor
{
	GENERATED_BODY()

public:
	AHotPointSuperette();

	/** Serveur : la boutique de ce commerce ; nulle si ce lieu n'est pas une supérette, ou sans règles de partie */
	static AHotPointSuperette* Poser(AHotPointCommerce* Commerce);

	AHotPointCapteurMagasin* GetSeuil() const { return Seuil; }
	AHotPointCapteurMagasin* GetObjectifCamera() const { return ObjectifCamera; }
	AHotPointPorteMagasin* GetPorte() const { return Porte; }
	AHotPointCoffretMagasin* GetCoffret() const { return Coffret; }
	/** Le milieu de la porte de la rue, au sol (repère du lieu, cm) : la place de Tools/ville_neuve/devantures.py */
	static FVector PorteRue() { return FVector(400.0, 280.0, 0.0); }

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;

protected:
	virtual void BeginPlay() override;

private:
	void Filmer(APawn* Auteur);
	void SurAlerte(const FHotPointAlerteLieu& Alerte);

	// ---- Serveur ----

	UPROPERTY(Transient)
	TObjectPtr<AHotPointCommerce> Commerce;
	UPROPERTY(Transient)
	TObjectPtr<AHotPointCapteurMagasin> Seuil;
	UPROPERTY(Transient)
	TObjectPtr<AHotPointCapteurMagasin> ObjectifCamera;
	UPROPERTY(Transient)
	TObjectPtr<AHotPointPorteMagasin> Porte;
	UPROPERTY(Transient)
	TObjectPtr<AHotPointCoffretMagasin> Coffret;
	FDelegateHandle Abonnement;
};
