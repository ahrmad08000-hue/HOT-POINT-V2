// Les vitres cassables de la ville neuve (fiche TASKS/TM3e-casse.md, « Vitres cassables », 07/11).
//   - AHotPointCasseVitres (serveur seulement) : les plaques de collision des vitres intactes, invisibles, à la place des vitres de
//     Data/VilleNeuve/Vitres.csv ; elles bloquent la trace des balles (ECC_Visibility, Weapons/HotPointArmes.cpp l.589) et rien d'autre.
//     UHotPointArmes::ServeurTirer appelle RecevoirBalle (IHotPointCibleBalle) : la vitre touchée (Impact.Item) casse ;
//   - AHotPointVitreProche (une par joueur à pied, posée par le serveur, envoyée à son seul joueur) : la cible de « E maintenu —
//     Casser la vitre », devant la vitre intacte la plus proche (la cible de E se choisit par la boîte de tout l'acteur,
//     AHotPointPersonnage::TrouverCibleInteraction : un acteur portant toutes les vitres de la ville serait « à portée » partout).
// L'état des vitres est celui de la casse (UHotPointCasseSousSysteme) : liste répliquée, retour comme le mobilier.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/HotPointInteractif.h"
#include "Weapons/HotPointCibleBalle.h"
#include "CasseVitres.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
struct FHotPointVitre;

/** Porte les boîtes de proximité déjà utilisées pour les piétons. Seuls les troncs arrêtent un tir. */
UCLASS(NotPlaceable, NotBlueprintable, Transient)
class HOTPOINT_API AHotPointCasseTroncs : public AActor, public IHotPointCibleBalle
{
	GENERATED_BODY()
public:
	virtual void RecevoirBalle(float PartDeViePct, AActor* Tireur, const FHitResult& Impact) override;
};

/** Serveur : la collision des vitres intactes, pour les balles (une instance par vitre, dans l'ordre de Vitres.csv) */
UCLASS(NotPlaceable, NotBlueprintable)
class HOTPOINT_API AHotPointCasseVitres : public AActor, public IHotPointCibleBalle
{
	GENERATED_BODY()

public:
	AHotPointCasseVitres();

	virtual void RecevoirBalle(float PartDeViePct, AActor* Tireur, const FHitResult& Impact) override;

	UInstancedStaticMeshComponent* GetPlaques() const { return Plaques; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Casse")
	TObjectPtr<UInstancedStaticMeshComponent> Plaques;
};

/** La vitre intacte la plus proche d'un joueur à pied : ce que vise sa touche E (serveur : posée et visée ; client : affichage) */
UCLASS(NotPlaceable, NotBlueprintable)
class HOTPOINT_API AHotPointVitreProche : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointVitreProche();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Acteur) const override;
	virtual void Interagir(APawn* Acteur) override;
	virtual void DebutMaintien(APawn* Acteur) override;
	virtual void FinMaintien(APawn* Acteur, bool bTermine) override;

	/** Serveur : vise cet objet de la casse (une vitre intacte), ou rien (Objet INDEX_NONE) ; jamais pendant un maintien */
	void Viser(int32 InObjet, const FHotPointVitre* Vitre, float InMaintienS);

	int32 GetObjet() const { return Objet; }
	bool EstTenue() const { return bTenue; }
	bool EstDisponible() const { return bDisponible; }

private:
	UFUNCTION()
	void OnRep_Cible();
	/** La boîte : à la taille de la vitre, et trouvable par E seulement quand une vitre est visée */
	void Appliquer();

	UPROPERTY(VisibleAnywhere, Category = "Casse")
	TObjectPtr<UBoxComponent> Boite;

	UPROPERTY(ReplicatedUsing = OnRep_Cible)
	bool bDisponible = false;

	UPROPERTY(ReplicatedUsing = OnRep_Cible)
	FVector Demi = FVector(1.0, 50.0, 50.0);

	UPROPERTY(Replicated)
	float MaintienS = 1.f;

	/** Serveur : l'objet visé, et un joueur qui maintient E dessus */
	int32 Objet = INDEX_NONE;
	bool bTenue = false;
};
