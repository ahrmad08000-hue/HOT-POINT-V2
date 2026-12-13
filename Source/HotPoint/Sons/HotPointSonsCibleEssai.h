// Une cible d'essai des sons d'interaction (S7) : elle rend elle-même son état sonore (IHotPointInteractif::DonnerEtatSonore),
// comme le feront les cibles des autres systèmes (portes des intérieurs, banque, distributeurs...). Son état est décidé par le
// serveur et répliqué ; sa portée réseau se règle (essai « arrivée en cours de partie »). Posée par les essais seulement.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/HotPointInteractif.h"
#include "HotPointSonsCibleEssai.generated.h"

UCLASS(NotPlaceable, NotBlueprintable, Transient)
class HOTPOINT_API AHotPointSonsCibleEssai : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointSonsCibleEssai();

	/** Serveur : nouvel état (DureeS > 0 : état minuté, fin en temps du serveur) et joueur qui agit */
	void ServeurDefinirEtat(FName InObjet, FName InEtat, float DureeS = 0.f, AActor* InActeur = nullptr);

	// IHotPointInteractif
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const AHotPointPersonnage* Joueur) const override { return FHotPointInfoInteraction(); }
	virtual void Interagir(AHotPointPersonnage* Joueur) override {}
	virtual FHotPointEtatSonore DonnerEtatSonore() const override;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UPROPERTY(Replicated)
	FName Objet;

	UPROPERTY(Replicated)
	FName Etat;

	UPROPERTY(Replicated)
	double FinS = 0.0;

	UPROPERTY(Replicated)
	TObjectPtr<AActor> Acteur;
};
