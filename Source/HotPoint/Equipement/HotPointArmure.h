// Le bouclier (gilet pare-balles) d'un personnage (S14, fiche TASKS/TU1-interface.md, élément E1 ; GAME_DESIGN §6 « Armure », §17).
//   - Une barre à part qui absorbe les dégâts AVANT les 100 points de santé ; elle ne se régénère pas et se perd à la mise à terre.
//   - Police : gilet de service neuf, +100, remis à chaque (ré)apparition. Bandit : gilet civil 1, 2, 3 (+30, +50, +70) ou gilet de
//     police récupéré (+50, objet illégal tant qu'il n'est pas repeint). Plaques renforcées : +10 chacune, 5 au plus. Plaques de
//     rechange : +25 en 3 s, usage unique (touche 4, comme les plaques de Warzone). Un seul gilet porté.
//   - Arrestation confirmée : gilet et plaques sont saisis avec tout ce qu'il porte (GAME_DESIGN §9, créateur, 15/11).
//   - Chiffres : Data/Armure.csv.
//
// Le serveur décide : il pose le composant sur chaque personnage joueur (UHotPointArmures), donne le gilet de service à la police,
// absorbe les dégâts (UHotPointSante l'appelle : ServeurAbsorber) ; le joueur ne fait que demander une plaque de rechange (RPC).
// L'interface (UI/) lit GetArmure et GetArmureMax.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointArmure.generated.h"

/** Une ligne de Data/Armure.csv */
struct FHotPointLigneArmure
{
	FName Nom;
	float Armure = 0.f;
	bool bIllegal = false;
	int32 Max = 1;
	float DureeS = 0.f;
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointArmure : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointArmure();

	/** Le bouclier d'un acteur : un personnage, ou le conducteur d'une voiture ; nul sinon */
	static UHotPointArmure* De(const AActor* Acteur);

	/** Les lignes de Data/Armure.csv (lues une fois) ; faux si la ligne manque */
	static bool TrouverLigne(FName Nom, FHotPointLigneArmure& Ligne);

	float GetArmure() const { return Armure; }
	float GetArmureMax() const { return ArmureMax; }
	FName GetGilet() const { return Gilet; }
	bool PorteGilet() const { return !Gilet.IsNone(); }
	int32 GetPlaquesRenforcees() const { return Plaques; }
	int32 GetPlaquesRechange() const { return PlaquesRechange; }
	/** Une plaque de rechange est en train d'être posée : avancement de 0 à 1 ; -1 sinon */
	float GetAvancementPlaque() const;

	/** Le joueur pose une plaque de rechange (touche 4) : demandé au serveur */
	void DemanderPlaque();

	// ---- Serveur seulement ----

	/** Absorbe des dégâts : renvoie ce qui reste pour la santé (tout, s'il n'y a pas de bouclier) */
	static float ServeurAbsorber(AActor* Porteur, float Degats);

	/** Met un gilet (une ligne d'Armure.csv) avec ses plaques renforcées : le bouclier est plein ; faux si la ligne manque */
	bool ServeurEquiperGilet(FName NouveauGilet, int32 NbPlaques = 0);
	void ServeurRetirerGilet();
	/** Ajoute des plaques renforcées (5 au plus) : le maximum et le bouclier montent d'autant */
	void ServeurAjouterPlaques(int32 Nombre);
	void ServeurAjouterPlaquesRechange(int32 Nombre);
	/** Commence à poser une plaque de rechange (3 s) ; faux sans gilet, sans plaque, bouclier plein, à terre, ou déjà en cours */
	bool ServeurCommencerPlaque();
	/** La mise à terre : le bouclier tombe à 0 (le gilet reste porté) */
	void ServeurMisATerre();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;

	/** Serveur : le gilet de départ de ce corps a déjà été décidé (UHotPointArmures) */
	bool bDejaEquipeParServeur = false;

private:
	UFUNCTION(Server, Reliable)
	void RpcDemanderPlaque();

	void FinPlaque();

	UPROPERTY(Replicated)
	float Armure = 0.f;

	UPROPERTY(Replicated)
	float ArmureMax = 0.f;

	UPROPERTY(Replicated)
	FName Gilet;

	UPROPERTY(Replicated)
	uint8 Plaques = 0;

	UPROPERTY(Replicated)
	uint8 PlaquesRechange = 0;

	/** Pose d'une plaque de rechange : début et fin en heure du serveur (0 : aucune) */
	UPROPERTY(Replicated)
	double DebutPlaqueS = 0.0;

	UPROPERTY(Replicated)
	double FinPlaqueS = 0.0;

	FTimerHandle MinuteriePlaque;
};

/** Serveur : pose le bouclier sur chaque personnage joueur, donne le gilet de service à la police, le vide à la mise à terre */
UCLASS()
class UHotPointArmures : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointArmures* Get(const UObject* Contexte);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Pose le bouclier sur ce personnage s'il n'en a pas (serveur) ; un policier joueur reçoit son gilet de service */
	UHotPointArmure* Assurer(APawn* Personnage);

private:
	void SurMisATerre(AActor* Victime, AActor* Auteur);

	FDelegateHandle HMisATerre;
	float Attente = 0.f;
};
