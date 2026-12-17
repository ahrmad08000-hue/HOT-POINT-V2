// Les bruits de pas (S16, fiche TASKS/TS16-systemes-complets.md, élément C2 ; repris de la banque « Foley » du pack Narrative
// (FoleyAudioBank : un son par événement et par sol) et des sons de pas du pack CMC, réécrits dans notre C++).
//   - Chaque machine qui a un joueur (client, hôte, partie solo ; jamais le serveur dédié) entend les pas de tous les personnages
//     proches : joueurs, policiers IA, SWAT, militaires, civils, employés. Rien n'est envoyé sur le réseau : chaque machine les déduit
//     de ce qu'elle reçoit déjà (position, vitesse, mode de déplacement répliqués), comme le moteur Source ou Valorant.
//   - Un pas part à chaque foulée parcourue au sol (vitesse / cadence de l'allure) ; son allure (marche, course, accroupi, rampe) dit la longueur du pas, son
//     volume et jusqu'où on l'entend (Data/Pas_Allures.csv : course 40 m, marche 15 m, accroupi 5 m, rampe 3 m ; les PNJ moins loin).
//   - Le sol se lit sous les pieds (matière physique, maillage, acteur), comme les impacts de balles (T05c) : béton, terre, métal, bois.
//     Ses sons : Data/Pas.csv (« SOL.ALLURE »). Un saut, un atterrissage et les mains qui prennent appui (escalade) ont leur son.
//   - On entend ses propres pas sans distance (1re personne) ; ceux des autres sont placés aux pieds, étouffés derrière un mur
//     (occlusion), avec un nombre de voix plafonné par allure.
//   - Un atterrissage dur secoue la vue de celui qui tombe (Data/Chute.csv) ; ses dégâts sont décidés par le serveur (HotPointChute.h).

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraShakeBase.h"
#include "Subsystems/WorldSubsystem.h"
#include "Systemes/HotPointSystemesDonnees.h"
#include "HotPointPas.generated.h"

class ACharacter;
class USoundAttenuation;
class USoundBase;
class USoundConcurrency;
struct FStreamableHandle;

/** Ce qu'un pas a joué (essais et journal) */
struct FHotPointPasJoue
{
	TWeakObjectPtr<ACharacter> Qui;
	EHotPointSolPas Sol = EHotPointSolPas::Beton;
	EHotPointAllurePas Allure = EHotPointAllurePas::Aucune;
	bool bSoi = false;
	float VolumeLineaire = 0.f;
	double TempsS = 0.0;
};

UCLASS()
class HOTPOINT_API UHotPointPas : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override;

	/** Relit les CSV et recharge les sons (commande HotPoint.Pas.Relire) */
	void Relire();

	/** Les sons sont-ils chargés (les essais attendent ce moment) */
	bool EstPret() const { return bPret; }

	// ---- essais ----
	int32 NombreJoues(const ACharacter* Qui = nullptr, EHotPointAllurePas Allure = EHotPointAllurePas::Aucune) const;
	const TArray<FHotPointPasJoue>& Historique() const { return Joues; }
	void ViderHistorique() { Joues.Reset(); }
	/** Le sol lu sous ce personnage au dernier pas */
	EHotPointSolPas DernierSol(const ACharacter* Qui) const;
	/** Personnages suivis, et temps moyen d'une mise à jour [ms] depuis le début (coût de la charge à 14 joueurs) */
	int32 NombreSuivis() const { return Suivis.Num(); }
	double CoutMoyenMs() const { return NombreMesures > 0 ? CumulMs / NombreMesures : 0.0; }
	void RemettreMesures() { CumulMs = 0.0; NombreMesures = 0; }
	/** Nombre de variantes chargées pour « SOL.ALLURE » (0 si la ligne manque) */
	int32 NombreVariantes(const FString& Cle) const;
	/** Le sol sous un point (même lecture que pour un pas) */
	EHotPointSolPas LireSol(const FVector& Pieds, const AActor* Ignorer, bool& bSurfaceParDefaut) const;

private:
	struct FSuivi
	{
		TWeakObjectPtr<ACharacter> Perso;
		FVector Precedente = FVector::ZeroVector;
		float Cumul = 0.f;
		float PlusBasseVitesseZ = 0.f;
		bool bEnLAir = false;
		bool bConnu = false;
		bool bPnj = false;
		uint8 DernierMode = 0;
		EHotPointSolPas DernierSol = EHotPointSolPas::Beton;
	};

	struct FAllure
	{
		FHotPointLignePasAllure Ligne;
		USoundAttenuation* Attenuation = nullptr;
		USoundAttenuation* AttenuationPnj = nullptr;
		USoundConcurrency* Concurrence = nullptr;
	};

	struct FBanque
	{
		FHotPointLignePas Ligne;
		TArray<USoundBase*> Sons;
		int32 Dernier = INDEX_NONE;
	};

	void Suivre(AActor* Acteur);
	void Charger();
	void SurSonsCharges();
	USoundAttenuation* FaireAttenuation(float PorteeM);

	/** Joue un pas de `Allure` pour ce personnage ; `Force` (0-1) règle un atterrissage */
	void Jouer(FSuivi& S, EHotPointAllurePas Allure, bool bSoi, float DistanceM, float Force = 1.f);

	/** Le pion de ce joueur local (ses pas sont entendus sans distance) */
	const APawn* PionLocal() const;

	TArray<FSuivi> Suivis;
	TMap<EHotPointAllurePas, FAllure> Allures;
	TMap<FString, FBanque> Banques;
	TSharedPtr<FStreamableHandle> Chargement;
	FDelegateHandle Apparitions;
	FHotPointLigneChute Chute;
	TArray<FHotPointPasJoue> Joues;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> Garde;

	float VitesseMarcheMin = 60.f;
	float VitesseCourseMin = 450.f;
	float PorteeSuiviM = 45.f;
	bool bPret = false;
	double CumulMs = 0.0;
	int64 NombreMesures = 0;
};

/** La vue qui plonge à l'atterrissage (celui qui tombe, sur sa machine) : une demi-onde de 0,25 s, plus forte pour une grande chute */
UCLASS(NotBlueprintable, HideDropdown)
class HOTPOINT_API UHotPointAtterrissageMotif : public UCameraShakePattern
{
	GENERATED_BODY()

public:
	UHotPointAtterrissageMotif(const FObjectInitializer& ObjectInitializer);

private:
	virtual void GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const override;
	virtual void StartShakePatternImpl(const FCameraShakePatternStartParams& Params) override;
	virtual void UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params, FCameraShakePatternUpdateResult& OutResult) override;
	virtual bool IsFinishedImpl() const override;
	virtual void StopShakePatternImpl(const FCameraShakePatternStopParams& Params) override;

	double Temps = 0.0;
	bool bEnCours = false;
};

UCLASS(NotBlueprintable, HideDropdown)
class HOTPOINT_API UHotPointAtterrissageSecousse : public UCameraShakeBase
{
	GENERATED_BODY()

public:
	UHotPointAtterrissageSecousse(const FObjectInitializer& ObjectInitializer);
};
