// T29 (20/12, fiche TASKS/T29-indices-de-scene.md) : les autres indices d'une scène : pneus, vitre, serrure, affaires tombées, signature.
// Le serveur les pose quand le fait arrive, retient qui l'a fait (jamais envoyé aux clients) et les efface au bout de leur durée, doublée
// dans un périmètre de police. Un policier les relève (E) : une ligne au carnet, et une preuve au dossier pour ceux qui disent une méthode.
// Un voleur les efface (E, 1 s). Chiffres : Data/Indices_Traces.csv.

#pragma once

#include "CoreMinimal.h"
#include "Crime/HotPointIndicesActeurs.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointTraces.generated.h"

class AHotPointEtatJoueur;
struct FHotPointCrime;

namespace HotPointTraces
{
	struct FGenre
	{
		FName Nom;
		float DureeS = 0.f, LectureS = 0.f, EffacerS = 0.f;
		bool bPreuve = false, bDirection = false;
		FString Affiche, Apprend;
	};
	const TArray<FGenre>& Genres();
	const FGenre* Genre(FName Nom);
}

UCLASS(NotPlaceable)
class AHotPointTrace : public AHotPointIndicesVisuel, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointTrace();

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	FName Genre;
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	bool bReleve = false;
	/** Vers où il est parti (connu une fois relevée) */
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	bool bFuite = false;
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	float FuiteLacetDeg = 0.f;

	// serveur seulement
	TWeakObjectPtr<AHotPointEtatJoueur> Auteur;
	double PoseeA = 0.0;
	double FinA = 0.0;
	bool bDirectionVue = false;
	float DirectionVueDeg = 0.f;

	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Acteur) const override;
	virtual void Interagir(APawn* Acteur) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void Dessiner() override;
	virtual void SuivreEtat() override;
	UFUNCTION()
	void OnRep_Etat() { Redessiner(); }

	UPROPERTY(VisibleAnywhere, Category = "Indices")
	TObjectPtr<USphereComponent> Zone;
};

UCLASS()
class UHotPointTraces : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointTraces* Get(const UObject* Contexte);
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	virtual void Deinitialize() override;
	virtual void Tick(float Delta) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointTraces, STATGROUP_Tickables); }

	/** Un voleur laisse une trace ici (nul : un policier, un PNJ, ou la même trace tout près, seulement rafraîchie) */
	AHotPointTrace* ServeurPoser(FName Genre, AActor* Auteur, const FVector& Lieu);
	/** E tenu jusqu'au bout : un policier relève, un voleur efface */
	bool ServeurAgir(AHotPointTrace* Trace, APawn* Acteur);
	TArray<AHotPointTrace*> GetTraces() const;

private:
	void SurCrime(const FHotPointCrime& Crime);
	bool DansUnPerimetre(const FVector& Lieu) const;

	TArray<TWeakObjectPtr<AHotPointTrace>> Traces;
	FDelegateHandle HCrime;
	float Attente = 0.f;
};
