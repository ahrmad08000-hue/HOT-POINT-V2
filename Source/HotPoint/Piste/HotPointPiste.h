// Le cœur de la piste (atelier B, chose 5 ; lot 03 n° 2 ; règles : TASKS/PRODUCTION-AAA/03_chaleur-police.md R2, GAME_DESIGN §5).
//
// signalement → central → point chaud qui vieillit → piste perdue :
//   1. une SOURCE signale un voleur (ServeurSignaler : coup de feu, alarme d'un lieu, vu par un policier…) ; ses chiffres (délai,
//      précision, répétition, lieu exact) sont dans Data/Signalements.csv ; une force de l'ordre n'est jamais signalée (N1) ;
//   2. le CENTRAL le traite selon le palier du voleur (Data/Piste.csv : 20 s et ×2 au palier 1 … 2 s et ×0,5 au palier 4) ; les
//      alertes de lieu (alarme, piège, alarme silencieuse) arrivent sans délai du central, au lieu exact, à tous les paliers (L21) ;
//   3. le POINT CHAUD (position, rayon, âge, description) grandit à 3 m/s à pied, 12 m/s en voiture, jusqu'à 400 m ;
//   4. sans signalement pendant 90 s, la PISTE EST PERDUE (OnPistePerdue) : le point disparaît. Jamais de position en continu.
//   Palier 3 : une zone de 100 m toutes les 10 s même sans source ; palier 4 : la traque (10 m toutes les 5 s), sauf en planque.
//
// Ce que voit qui (canal privé AHotPointPisteJoueur, envoyé à son seul joueur) : un policier, les points chauds de tous les voleurs
// (lieu exact compris) ; un voleur, son SEUL point chaud tel que la police le voit, sauf ce qui vient d'une alarme silencieuse (L21),
// et jamais le lieu exact ; un joueur sans camp, rien. Les délais se comptent en heure de partie (UHotPointPartie::OnAvance).
// Le palier du voleur : AHotPointEtatJoueur::GetPalier s'il en est un, sinon ServeurDefinirPalier (pont du joueur du pack).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Math/RandomStream.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "Piste/HotPointPisteTypes.h"
#include "HotPointPiste.generated.h"

class AActor;
class APlayerState;

DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurSignalementTraite, const FHotPointSignalement& /*Signalement*/, const FHotPointPointChaud& /*Point*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurPistePerdue, APlayerState* /*Suspect*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurPointsChauds, const TArray<FHotPointPointChaud>& /*Points*/);

/** Le canal privé de la piste d'un joueur (possédé par son contrôleur, envoyé à lui seul) */
UCLASS(NotPlaceable)
class AHotPointPisteJoueur : public AInfo
{
	GENERATED_BODY()

public:
	AHotPointPisteJoueur();

	APlayerState* GetEtatJoueur() const { return EtatJoueur; }
	/** Les points chauds que ce joueur a le droit de voir */
	const TArray<FHotPointPointChaud>& GetPoints() const { return Points; }

	void ServeurDefinir(APlayerState* Joueur, const TArray<FHotPointPointChaud>& Nouveaux);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Points();

	UPROPERTY(Replicated)
	TObjectPtr<APlayerState> EtatJoueur;

	UPROPERTY(ReplicatedUsing = OnRep_Points)
	TArray<FHotPointPointChaud> Points;
};

UCLASS()
class UHotPointPiste : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointPiste* Get(const UObject* Contexte);

	// ---- Entrées (serveur) ----

	/** Une source signale un voleur ; faux si refusé (source inconnue, pas un voleur, répétition trop rapprochée, partie pas jouée) */
	bool ServeurSignaler(const FHotPointSignalement& Signalement);
	/** Fixe le palier d'un voleur (si son état n'est pas AHotPointEtatJoueur) ; 0 : pas recherché */
	void ServeurDefinirPalier(APlayerState* Voleur, int32 Palier);
	/** Il est en planque (ou à l'extraction) : aucun passant ne le reconnaît */
	void ServeurDefinirPlanque(APlayerState* Voleur, bool bEnPlanque);
	/** Sa recherche est remise à zéro (arrestation confirmée, réapparition : R1) : piste perdue tout de suite */
	void ServeurEffacer(APlayerState* Voleur);

	// ---- Lecture ----

	int32 GetPalier(const APlayerState* Voleur) const;
	/** Le point chaud que voit la police (serveur) ; nul s'il n'y en a pas */
	const FHotPointPointChaud* GetPointPolice(const APlayerState* Voleur) const;
	/** Le point chaud que voit le voleur sur lui (serveur) */
	const FHotPointPointChaud* GetPointVoleur(const APlayerState* Voleur) const;
	/** Le rayon actuel d'un point [m] */
	float RayonActuelM(const FHotPointPointChaud& Point) const;
	/** Signalements en attente au central (essais) */
	int32 NbEnAttente() const { return EnAttente.Num(); }
	/** Sur un client : les points reçus par cette machine */
	const TArray<FHotPointPointChaud>* GetPointsRecus() const;

	/** Serveur : un signalement est traité (appels radio du lot 03 R3, essais) */
	/** T28 : jusqu'où un policier joueur reconnaît ce recherché [cm] : plus loin si son dossier l'a identifié */
	float PorteeVueCm(const APlayerState* Voleur) const;

	/** T30 : ce policier voit et reconnaît ce voleur en ce moment (serveur) */
	bool PolicierReconnait(const APawn* Policier, const APawn* Voleur) const { return PolicierVoit(Policier, Voleur); }
	/** T30 : un policier a vérifié la zone où il se trouve : le rayon des recherches qui la couvrent se resserre (serveur) */
	bool ServeurZoneVerifiee(const FVector& Ou, float Facteur, float MinM);

	FHotPointSurSignalementTraite OnSignalementTraite;
	/** Serveur : la piste d'un voleur est perdue (lot 03 : SWAT de chaleur qui repartent 90 s après) */
	FHotPointSurPistePerdue OnPistePerdue;
	/** Sur chaque machine : les points chauds qu'elle voit ont changé (carte de la police, cercle du voleur : lot 07) */
	FHotPointSurPointsChauds OnPointsChauds;

	void DefinirGraine(int32 Graine) { Hasard.Initialize(Graine); }
	/** Essais sans foule : remplace le regard des passants */
	TFunction<bool(const APawn* Voleur, float PorteeM)> PassantPourTest;

	// ---- Appelé par le canal reçu ----
	void ClientPointsRecus(AHotPointPisteJoueur* Canal);

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	//~ End

private:
	struct FAttente
	{
		FHotPointSignalement S;
		float TraiterA = 0.f;
		float PrecisionM = 0.f;
		int32 Palier = 0;
		bool bLieuExact = false;
		bool bVoleurVoit = true;
	};
	struct FSuivi
	{
		TWeakObjectPtr<APlayerState> Voleur;
		FHotPointPointChaud Police;
		bool bPolice = false;
		FHotPointPointChaud VuParLui;
		bool bVuParLui = false;
		int32 PalierImpose = -1;
		bool bPlanque = false;
		float ProchaineAlerteA = -1.f;
		float ProchaineTraqueA = -1.f;
		/** 27/12 : la dernière fois que la zone des policiers IA a été élargie [s] */
		float DiffuseA = -1.f;
		/** 03.3 : planque longue (L30) : heure d'entrée, prochain signalement */
		float PlanqueDepuis = -1.f;
		float ProchainePlanqueLongueA = -1.f;
		/** 03.3 : depuis quand chaque policier joueur le voit (étiquette rouge 1 s) */
		TMap<TWeakObjectPtr<APlayerState>, float> VuParPolicierDepuis;
		/** T37 : ce qui a été signalé il y a peu, pour recouper (une entrée par source) */
		struct FRecent { FName Source; FVector Ou; float A; };
		TArray<FRecent> Recents;
	};

	bool EstServeur() const;
	FSuivi& Suivi(APlayerState* Voleur);
	FSuivi* TrouverSuivi(const APlayerState* Voleur);
	const FSuivi* TrouverSuivi(const APlayerState* Voleur) const;
	void Traiter(const FAttente& A, float Heure);
	void PoserPoint(FSuivi& Suivi, const FHotPointPointChaud& Point, bool bVoleurVoit);
	void Zone(FSuivi& Suivi, float RayonM, FName Source, float Heure);
	void Publier();
	/** 03.2 : un crime du canal Core devient le signalement de sa source (colonne `signalement` de ChaleurActes.csv ; alarme d'un
	 *  lieu : ALARME_LIEU au lieu exact) ; une voiture volée, ALARME_VOITURE */
	void SurCrimeCore(const struct FHotPointCrime& Crime);
	void SurVoitureVoleeCore(AActor* Voiture, AActor* Voleur);
	/** T60 : un passant a fini d'appeler ; rien s'il n'a pas vu qui */
	void SurTemoin(class AHotPointCivil* Temoin, AActor* Auteur, const FVector& Ou, FName Source);
	/** 03.3 : les sources que le serveur constate lui-même à chaque pas : vu par un policier joueur, planque longue (L30) */
	void SourcesDuPas(float Heure);
	/** Un policier joueur voit-il ce pion (distance, cône du regard, rien entre les deux) ? */
	bool PolicierVoit(const APawn* Policier, const APawn* Voleur) const;
	/** 27/12 : paliers 3 et 4 : un passant (vivant, avec un téléphone) le voit-il et le reconnaît-il, à PorteeM au plus ? */
	bool PassantReconnait(const APawn* Voleur, float PorteeM) const;
	void Perdre(FSuivi& Suivi);

	void SurAvance(float Avant, float Apres);
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);
	void SurInscrit(APlayerState* Joueur);
	void SurParti(APlayerState* Joueur);
	void SurViePerdue(APlayerState* Joueur, EHotPointCauseVie Cause, int32 Restantes, const TArray<AActor*>& Auteurs);
	void SurPlanqueCore(AActor* Joueur, bool bEnPlanque);

	TArray<FAttente> EnAttente;
	TArray<FSuivi> Suivis;
	TMap<FString, float> DerniereRepetition;
	TMap<TWeakObjectPtr<APlayerState>, TWeakObjectPtr<AHotPointPisteJoueur>> Canaux;
	TWeakObjectPtr<AHotPointPisteJoueur> CanalLocal;
	FRandomStream Hasard;
	FDelegateHandle HAvance, HMoment, HInscrit, HParti, HCamp, HVie, HPlanque, HAbsent, HRevenu, HAbsenceFinie, HCrime, HVoitureVolee, HTemoin;
	/** La piste des voleurs absents, rangée sous leur identité (L10 : se déconnecter ne la lave pas) */
	TMap<FString, FSuivi> SuivisAbsents;
};
