// Les objets de jeu d'un commerce (T06c), de la banque (TB1) et des distributeurs (T06d), posés par le serveur, endormis pour
// le réseau tant qu'ils ne changent pas, cibles de la touche E :
//   AHotPointArticle       : un présentoir d'aliments (O7) : E acheter (A1), Maj + E 1 s voler (A3), repas mangé sur place (A2)
//   AHotPointCameraVille   : une caméra de surveillance (O8, B9, D18) : filme (serveur), se masque (E 2 s), se coupe au coffret
//   AHotPointEnregistreur  : l'enregistreur de la caméra (O12) : la police le consulte (E 3 s), un bandit le casse (E 2 s)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/HotPointInteractif.h"
#include "HotPointCommerceObjets.generated.h"

class AHotPointCommerce;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/** Un présentoir d'aliments : la marchandise d'un commerce ouvert */
UCLASS(NotBlueprintable)
class AHotPointArticle : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointArticle();

	/** Serveur : rattache au commerce ; l'aliment (Nourriture.csv) et le stock */
	void Initialiser(AHotPointCommerce* InCommerce, FName InAliment, int32 InStock);

	FName GetAliment() const { return Aliment; }
	int32 GetStock() const { return Stock; }
	AHotPointCommerce* GetCommerce() const { return Commerce; }
	APawn* GetVoleur() const { return Voleur; }

	/** Serveur */
	void ServeurRemplir(int32 InStock);
	bool ServeurPrendre();

	// IHotPointInteractif
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const override;
	virtual void Interagir(AHotPointPersonnage* Acteur) override;
	virtual void DebutMaintien(AHotPointPersonnage* Acteur) override;
	virtual void FinMaintien(AHotPointPersonnage* Acteur, bool bTermine) override;

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Stock();
	void MontrerStock();

	UPROPERTY(VisibleAnywhere, Category = "Commerce")
	TObjectPtr<UBoxComponent> Boite;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Produits;

	UPROPERTY(Replicated)
	TObjectPtr<AHotPointCommerce> Commerce;

	UPROPERTY(ReplicatedUsing = OnRep_Stock)
	FName Aliment;

	UPROPERTY(ReplicatedUsing = OnRep_Stock)
	int32 Stock = 0;

	/** Le joueur qui maintient E (vol, ou repas sur place) */
	UPROPERTY(Replicated)
	TObjectPtr<APawn> Voleur;

	/** Le maintien en cours est un vol (Maj) et non un repas */
	bool bVolEnCours = false;
	int32 StockAffiche = -1;
	int32 Essais = 0;
};

/** Une caméra de surveillance */
UCLASS(NotBlueprintable)
class AHotPointCameraVille : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointCameraVille();

	/** Serveur : champ (degrés), portée (m), durée du masquage (s ; 0 = ne se masque pas), et durée du maintien pour masquer */
	void Initialiser(AActor* InProprietaire, float InConeDeg, float InPorteeM, float InMasqueDureeS, float InMasquerS, const FString& Modele);

	/** Serveur : elle filme ce point (active, champ, portée, ligne de vue) */
	bool Filme(const FVector& Point, const AActor* Ignore = nullptr) const;
	bool EstActive() const;
	/** Serveur : coupée (coffret électrique, B9) jusqu'à cette heure du serveur */
	void ServeurCouper(double JusquaS);
	/** Serveur : remise en marche (fin de partie, essais) */
	void ServeurRetablir();

	// IHotPointInteractif
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const override;
	virtual void Interagir(AHotPointPersonnage* Acteur) override;

	virtual void Tick(float DeltaS) override;

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Modele();

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UBoxComponent> Boite;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UStaticMeshComponent> Corps;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Voyant;

	UPROPERTY(Replicated)
	TObjectPtr<AActor> Proprietaire;

	UPROPERTY(ReplicatedUsing = OnRep_Modele)
	FString ModeleCamera;

	UPROPERTY(Replicated)
	float ConeDeg = 90.f;

	UPROPERTY(Replicated)
	float PorteeM = 15.f;

	UPROPERTY(Replicated)
	float MasquerS = 2.f;

	UPROPERTY(Replicated)
	float MasqueDureeS = 900.f;

	/** Masquée ou coupée jusqu'à (temps du serveur) */
	UPROPERTY(Replicated)
	double InactiveJusquaS = 0.0;
};

/** L'enregistreur de la caméra d'un lieu */
UCLASS(NotBlueprintable)
class AHotPointEnregistreur : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointEnregistreur();

	void Initialiser(AActor* InProprietaire, float InConsulterS, float InCasserS, float InMemoireS, const FString& Modele, const FString& NomLieu);

	/** Serveur : la caméra a filmé ce bandit faire cet acte */
	void ServeurEnregistrer(AActor* Bandit, FName Acte, const FVector& Lieu);
	bool EstCasse() const { return bCasse; }
	/** Serveur : les enregistrements encore en mémoire */
	int32 NombreEnregistrements() const;
	/** Serveur : combien de fois la police l'a lu (essais) */
	int32 GetLectures() const { return Lectures; }
	/** Remis à neuf (fin de la recharge du lieu) */
	void ServeurRemettre();

	// IHotPointInteractif
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const override;
	virtual void Interagir(AHotPointPersonnage* Acteur) override;
	virtual void DebutMaintien(AHotPointPersonnage* Acteur) override;
	virtual void FinMaintien(AHotPointPersonnage* Acteur, bool bTermine) override;
	virtual FHotPointEtatSonore DonnerEtatSonore() const override;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Modele();

	struct FEnregistrement
	{
		TWeakObjectPtr<AActor> Bandit;
		FName Acte;
		FVector Lieu = FVector::ZeroVector;
		double TempsS = 0.0;
	};

	UPROPERTY(VisibleAnywhere, Category = "Enregistreur")
	TObjectPtr<UBoxComponent> Boite;

	UPROPERTY(VisibleAnywhere, Category = "Enregistreur")
	TObjectPtr<UStaticMeshComponent> Corps;

	UPROPERTY(Replicated)
	TObjectPtr<AActor> Proprietaire;

	UPROPERTY(ReplicatedUsing = OnRep_Modele)
	FString ModeleEnregistreur;

	UPROPERTY(Replicated)
	bool bCasse = false;

	UPROPERTY(Replicated)
	TObjectPtr<APawn> Occupant;

	UPROPERTY(Replicated)
	bool bLectureEnCours = false;

	UPROPERTY(Replicated)
	float ConsulterS = 3.f;

	UPROPERTY(Replicated)
	float CasserS = 2.f;

	float MemoireS = 300.f;
	FString NomDuLieu;
	TArray<FEnregistrement> Enregistrements;
	int32 Lectures = 0;
};
