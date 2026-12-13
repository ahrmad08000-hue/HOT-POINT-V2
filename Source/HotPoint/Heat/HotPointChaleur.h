// La chaleur (T04, module Heat ; GAME_DESIGN §5) : tout acte illégal fait monter la chaleur d'un joueur (0 à 100, 4 paliers) ;
// la chaleur dit à la police où chercher (une zone, de plus en plus petite et mise à jour de plus en plus souvent) ; sans être vu,
// le joueur « se fait oublier » et redescend d'un palier toutes les 60 s ; à zéro, il n'est plus recherché.
//
// Le serveur décide : ce sous-système n'agit que sur le serveur (ou en jeu solo). Il lit le canal d'événements de Core
// (crime commis, monté, vu par un policier, planque, butin porté) et y écrit (chaleur changée, zone de recherche donnée).
// Il écrit la chaleur et la barre d'oubli dans AHotPointEtatJoueur (Core). Il ne connaît ni Police, ni Crime, ni Player.
// Les chiffres sont dans Chaleur.csv, ChaleurActes.csv et Oubli.csv (T03) : aucun en dur ici.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Data/HotPointLignesJeu.h"
#include "HotPointChaleur.generated.h"

class AActor;
class AHotPointEtatJoueur;
class UHotPointEvenements;
struct FHotPointCrime;

UCLASS()
class UHotPointChaleur : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** La dernière zone de recherche donnée pour un joueur (centre et rayon en cm) */
	struct FZone
	{
		FVector Centre = FVector::ZeroVector;
		float RayonCm = 0.f;
	};

	static UHotPointChaleur* Get(const UObject* Contexte);

	/** S'abonne au canal d'événements (appelé à l'initialisation ; les tests l'appellent à la main) */
	void Brancher(UHotPointEvenements* Canal);

	/** Relit les CSV de chaleur (les tests qui changent un chiffre) */
	void RechargerTables();

	/** Fait avancer le temps de `DeltaS` secondes : barre d'oubli et zones. Appelé à chaque image sur le serveur ; les tests l'appellent à la main */
	void Avancer(float DeltaS);

	/** La dernière zone donnée pour ce joueur ; faux s'il n'y en a pas */
	bool DerniereZone(const AHotPointEtatJoueur* Etat, FZone& ZoneOut) const;

	//~ Begin USubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	//~ End USubsystem interface

	//~ Begin FTickableGameObject interface
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~ End FTickableGameObject interface

private:
	/** Ce que Heat retient de chaque joueur, en plus de son état répliqué */
	struct FFiche
	{
		TWeakObjectPtr<AActor> Joueur;
		FVector DernierDelit = FVector::ZeroVector;
		float VuDepuisS = 0.f;
		bool bVu = false;
		bool bPlanque = false;
		bool bButin = false;
		/** Palier où le bonus « changer de voiture » a été pris (0 : pas encore pris) */
		int32 PalierBonusVoiture = 0;
		TWeakObjectPtr<AActor> DerniereVoiture;
		float ZoneRestanteS = 0.f;
		bool bZoneDonnee = false;
		FZone DerniereZone;
	};

	bool PeutAgir() const;
	FFiche* FicheDe(AActor* Joueur, AActor* Autre = nullptr, AHotPointEtatJoueur** EtatOut = nullptr);

	void SurCrime(const FHotPointCrime& Crime);
	void SurMonte(AActor* Joueur, AActor* Voiture);
	void SurVuParPolice(AActor* Joueur, bool bVu);
	void SurPlanque(AActor* Joueur, bool bEnPlanque);
	void SurButinPorte(AActor* Joueur, bool bPorte);

	void AjouterChaleur(AHotPointEtatJoueur* Etat, FFiche& Fiche, float Points, const FVector& Lieu);
	void BaisserUnPalier(AHotPointEtatJoueur* Etat, FFiche& Fiche, const FHotPointLignePalierChaleur& Palier);
	void DonnerLaZone(AHotPointEtatJoueur* Etat, FFiche& Fiche, const FHotPointLignePalierChaleur& Palier);
	void DiffuserChaleur(AHotPointEtatJoueur* Etat, FFiche& Fiche, float Ancienne);

	/** Le palier d'une chaleur (arrondie vers le haut) et un palier par son numéro, d'après les paliers lus au démarrage */
	bool PalierPour(float Chaleur, FHotPointLignePalierChaleur& LigneOut) const;
	int32 PalierDe(float Chaleur) const;
	bool TrouverPalierNumero(int32 Numero, FHotPointLignePalierChaleur& LigneOut) const;

	/** Des pointeurs partagés : une fiche reste à la même place même si un abonné ajoute un joueur pendant une diffusion */
	TMap<TWeakObjectPtr<AHotPointEtatJoueur>, TSharedPtr<FFiche>> Fiches;

	TWeakObjectPtr<UHotPointEvenements> Canal;
	FHotPointLigneOubli Oubli;
	TArray<FHotPointLignePalierChaleur> Paliers;
	bool bTablesChargees = false;
	FDelegateHandle HCrime;
	FDelegateHandle HMonte;
	FDelegateHandle HVu;
	FDelegateHandle HPlanque;
	FDelegateHandle HButin;
};
