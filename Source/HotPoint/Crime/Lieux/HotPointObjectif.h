// Un point de fouille (caisse, coffre, réserve, râtelier…) : la cible de la touche E dans un lieu (T06a, E2 à E4, E7, E8, E10).
// Posé par son lieu (serveur), à un repère. Le serveur décide de tout : qui l'occupe, son état, son contenu.
// Endormi pour le réseau tant qu'il ne change pas (DORM_DormantAll, Actor.h l.3174 ; réveil par FlushNetDormancy, l.3178).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/HotPointInteractif.h"
#include "Crime/Lieux/HotPointTirageButin.h"
#include "HotPointObjectif.generated.h"

class AHotPointLieu;
namespace HotPointSerrures { struct FFacon; struct FSerrure; }
class UBoxComponent;
class UStaticMeshComponent;

/** Plein, entamé (il reste quelque chose : sac plein), vide (jusqu'à la recharge du lieu) */
UENUM()
enum class EHotPointEtatObjectif : uint8
{
	Plein,
	Entame,
	Vide
};

UCLASS(NotBlueprintable)
class AHotPointObjectif : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointObjectif();

	/** Serveur : rattache le point à son lieu et lui donne son type */
	void Initialiser(AHotPointLieu* InLieu, FName InTypeObjectif);

	// IHotPointInteractif
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Acteur) const override;
	virtual void Interagir(APawn* Acteur) override;
	virtual void DebutMaintien(APawn* Acteur) override;
	virtual void FinMaintien(APawn* Acteur, bool bTermine) override;

	// Serveur : ce que le lieu fait du point
	void Remplir();
	void Vider(const TArray<FHotPointObjetTire>& Reste);

	EHotPointEtatObjectif GetEtat() const { return Etat; }
	APawn* GetOccupant() const { return Occupant; }
	bool EstForceEnCours() const { return bForceEnCours; }
	double GetDebutMaintienS() const { return DebutMaintienS; }
	float GetDureeMaintienS() const { return DureeMaintienS; }
	FName GetTypeObjectif() const { return TypeObjectif; }
	AHotPointLieu* GetLieu() const { return Lieu; }
	const TArray<FHotPointObjetTire>& GetReste() const { return Reste; }
	/** T48 : la serrure de ce point (Data/Acces/Serrures.csv) ; nulle : il s'ouvre comme avant (une caisse) */
	const HotPointSerrures::FSerrure* GetSerrure() const;
	FName GetMethode() const { return Methode; }

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	/** La façon que ce joueur emploierait ici (une durée écrite pour ce lieu précis dans Lieux.csv l'emporte) */
	HotPointSerrures::FFacon FaconPour(const APawn* Acteur, bool bForte) const;

	/** Un changement d'état : réveil réseau (le moteur envoie, puis le point se rendort) */
	void ChangerObjectif();

	UPROPERTY(VisibleAnywhere, Category = "Fouille")
	TObjectPtr<UBoxComponent> Boite;

	UPROPERTY(VisibleAnywhere, Category = "Fouille")
	TObjectPtr<UStaticMeshComponent> Bloc;

	UPROPERTY(Replicated)
	TObjectPtr<AHotPointLieu> Lieu;

	UPROPERTY(Replicated)
	FName TypeObjectif;

	UPROPERTY(Replicated)
	EHotPointEtatObjectif Etat = EHotPointEtatObjectif::Plein;

	/** Le bandit qui le fouille (un seul à la fois, Q3) */
	UPROPERTY(Replicated)
	TObjectPtr<APawn> Occupant;

	UPROPERTY(Replicated)
	bool bForceEnCours = false;

	/** Début de la fouille en cours, en temps du serveur (GameStateBase.h l.72), et sa durée : pour la barre des autres joueurs (lot 3) */
	UPROPERTY(Replicated)
	double DebutMaintienS = 0.0;

	UPROPERTY(Replicated)
	float DureeMaintienS = 0.f;

	/** Serveur : la façon en cours sur la serrure (Data/Acces/Methodes.csv) */
	FName Methode;

	/** Serveur : ce qui reste dans un point entamé */
	TArray<FHotPointObjetTire> Reste;
};
