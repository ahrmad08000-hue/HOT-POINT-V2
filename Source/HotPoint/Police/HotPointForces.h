// L'état-major des forces IA (S10, fiche TASKS/T07s-swat-militaires.md ; GAME_DESIGN §1 « La partie » et §3 « Police, SWAT et militaires »).
//   - SWAT en renfort : 1 par voleur recherché au palier 3, 2 au palier 4, 6 au plus ; ils partent 90 s après la perte de la piste.
//     Ce sont des policiers IA (même repérage que T07a), d'une autre allure, d'une autre vue, hors des places de police.
//   - Assaut final : annoncé à 35:00 (sirène d'état d'urgence), lancé à 40:00 : 2 SWAT par voleur, 12 au plus, en ratissage autour
//     de chaque voleur ; les pertes sont remplacées par vagues toutes les 60 s (repère : les assauts de Payday 2).
//   - Bouclage : à 44:00, les militaires arrivent hors de vue près de chaque joueur libre et marchent sur lui (75 % du sprint, comme
//     le poursuivant invincible de Resident Evil 2) ; à moins de 3 m pendant 2 s, il est arrêté : hors de la partie. Ils ne tirent pas
//     et ne peuvent pas être vaincus. On les évite ou on les ralentit (voiture, ruelle). À 45:00, tout joueur encore libre est arrêté.
//
// L'horloge : en attendant le système de la partie (T10, aucune session pour l'instant), l'état-major compte le temps de partie depuis
// le départ du monde ; ServeurCaler(Heure) le recale (le futur système de la partie, les essais, la commande HotPoint.Forces.AllerA).
// Le serveur décide de tout : ce sous-système n'agit que sur le serveur ; les clients lisent la phase dans l'acteur répliqué
// AHotPointForcesEtat (interface, sons, joueur arrivé en cours de partie) et voient les agents par leurs personnages répliqués.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Subsystems/WorldSubsystem.h"
#include "Police/HotPointForcesDonnees.h"
#include "HotPointForces.generated.h"

class AHotPointMilitaireIA;
class AHotPointPolicierIA;
class APawn;
class APlayerState;

/** La phase de la partie, vue par les forces de l'ordre */
UENUM()
enum class EHotPointPhaseForces : uint8
{
	/** La police et ses renforts SWAT selon la chaleur */
	Normale,
	/** L'assaut est annoncé (35:00 : sirène d'état d'urgence) */
	Alerte,
	/** Assaut des SWAT (40:00) */
	Assaut,
	/** Bouclage par les militaires (44:00) */
	Bouclage,
	/** Fin de la partie (45:00) : tout joueur encore libre est arrêté */
	Fin
};

DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurPhaseForces, EHotPointPhaseForces /*Phase*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointSurArreteParMilitaires, APlayerState* /*EtatJoueur*/, APawn* /*Joueur*/, APawn* /*Militaire*/);

/** L'état des forces, envoyé à tous (toujours pertinent) : la phase, l'heure de partie, les joueurs arrêtés par les militaires */
UCLASS(NotPlaceable)
class AHotPointForcesEtat : public AInfo
{
	GENERATED_BODY()

public:
	AHotPointForcesEtat();

	EHotPointPhaseForces GetPhase() const { return Phase; }

	/** L'heure de partie [s] sur cette machine (calée sur l'heure du serveur) */
	float GetHeurePartieS() const;

	/** Ce joueur (son état) a-t-il été arrêté par les militaires ? */
	bool EstArrete(const APlayerState* EtatJoueur) const;
	int32 NbArretes() const { return Arretes.Num(); }

	// ---- Serveur ----
	void ServeurDefinir(EHotPointPhaseForces NouvellePhase, float HeurePartieS);
	void ServeurAjouterArrete(APlayerState* Etat);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	/** Chez un client : la phase change ; UHotPointForces::OnPhase est diffusé là aussi (sirène, bandeau, sons) */
	UFUNCTION()
	void OnRep_Phase();

	UPROPERTY(ReplicatedUsing = OnRep_Phase)
	EHotPointPhaseForces Phase = EHotPointPhaseForces::Normale;

	/** L'heure de partie à l'heure du serveur HeureServeurReferenceS */
	UPROPERTY(Replicated)
	float HeurePartieReferenceS = 0.f;

	UPROPERTY(Replicated)
	double HeureServeurReferenceS = 0.0;

	UPROPERTY(Replicated)
	TArray<TObjectPtr<APlayerState>> Arretes;
};

UCLASS()
class UHotPointForces : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointForces* Get(const UObject* Contexte);

	// ---- L'horloge ----

	/** L'heure de partie [s] (0 au départ du monde) ; sur un client, celle de l'état répliqué */
	float GetHeurePartieS() const;

	/** Serveur : la partie est à cette heure [s] (système de la partie, essais, commande HotPoint.Forces.AllerA) */
	void ServeurCaler(float HeurePartieS);

	EHotPointPhaseForces GetPhase() const;

	/** L'acteur répliqué de l'état (nul avant qu'il soit arrivé ; retrouvé et retenu chez un client) */
	AHotPointForcesEtat* GetEtat() const;

	/** Sur chaque machine : la phase change (Alerte à 35:00, Assaut à 40:00, Bouclage à 44:00, Fin à 45:00) ; chez un client, quand
	 *  l'état répliqué arrive (un joueur qui arrive en cours de partie la reçoit une fois) */
	FHotPointSurPhaseForces OnPhase;

	/** Serveur : un joueur est arrêté par un militaire (ou à 45:00, Militaire nul ; Joueur nul s'il n'avait plus de personnage) :
	 *  les sacs (S6) et l'arrestation (S5) s'y abonnent */
	FHotPointSurArreteParMilitaires OnArreteParMilitaires;

	// ---- Les agents ----

	const FHotPointLigneForce& GetLigne(EHotPointForce Force) const;
	TArray<AHotPointPolicierIA*> GetSwat() const;
	TArray<AHotPointMilitaireIA*> GetMilitaires() const;
	int32 NbSwat() const { return GetSwat().Num(); }
	int32 NbMilitaires() const { return GetMilitaires().Num(); }

	/** SWAT voulus maintenant (palier des recherchés hors assaut, voleurs présents pendant l'assaut), avant le plafond */
	int32 SwatVoulus() const;
	/** Militaires voulus maintenant (joueurs libres pendant le bouclage) */
	int32 MilitairesVoulus() const;

	/** Relit les tables (essais) */
	void RechargerTables();

	/** Les pièces des tenues sont-elles chargées ? (préchargement en arrière-plan au départ du monde, sur les machines qui dessinent :
	 *  sans lui, la première apparition de chaque pièce coûtait 11 ms d'un coup, essai .Charge du 11/11) */
	bool PrechargementFini() const;

	/** Remplace le délai de départ des SWAT (essais) ; < 0 : celui du CSV */
	void DefinirRetraitSwatPourTest(float S) { RetraitSwatPourTestS = S; }

	/** Retire tous les agents de l'état-major (essais) */
	void RetirerTous();

	// ---- Les arrestations par les militaires (serveur) ----

	/** Ce joueur est-il hors de la partie, arrêté par les militaires ? */
	bool EstArreteParMilitaires(const AActor* Joueur) const;

	/**
	 * Arrête ce joueur (militaire à son contact, ou fin de la partie) : hors de la partie. Son personnage reste là, intouchable (voiture
	 * au moteur cassé) ; le joueur passe spectateur : il ne marche, ne tire, ne frappe ni n'agit plus. Faux s'il l'est déjà.
	 */
	bool ServeurArreterParMilitaires(APawn* Joueur, APawn* Militaire);

	/** Même chose par l'état du joueur (45:00 : aussi celui qui n'a plus de personnage) */
	bool ServeurArreterEtat(APlayerState* EtatJoueur, APawn* Militaire);

	/** Un militaire peut-il poursuivre ce personnage ? (joueur humain encore libre, voleur ou policier) */
	bool EstCibleDesMilitaires(const APawn* Pion) const;

	/** …et l'arrêter maintenant ? (à pied, ou dans une voiture à l'arrêt : moins de 5 km/h, la règle de la voiture saisie) */
	bool PeutEtreArreteMaintenant(const APawn* Pion) const;

	/** Fait avancer l'état-major de DeltaS secondes (serveur) */
	void Avancer(float DeltaS);

	/** Serveur : fait venir un militaire pour ce joueur (bouclage ; essais de charge) ; nul si l'apparition échoue */
	AHotPointMilitaireIA* ServeurFaireVenirMilitaire(APawn* Joueur);

	/** Combien de militaires poursuivent ce joueur (pour que chacun ait les siens) */
	int32 NbPoursuivants(const APawn* Joueur) const;

	/** Diffuse OnPhase chez un client (appelé par l'état répliqué) */
	void DiffuserPhaseClient(EHotPointPhaseForces NouvellePhase);

	//~ Begin USubsystem interface
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	//~ End USubsystem interface

	//~ Begin UWorldSubsystem interface
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	//~ End UWorldSubsystem interface

	//~ Begin FTickableGameObject interface
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~ End FTickableGameObject interface

private:
	bool EstServeur() const;
	void MettreAJourPhase();
	void PasserA(EHotPointPhaseForces Nouvelle);

	/** Les joueurs humains libres (personnages) d'un camp (Aucune : tous) */
	TArray<APawn*> JoueursLibres(bool bBanditsSeulement) const;

	void AvancerSwat(float DeltaS);
	void AvancerMilitaires(float DeltaS);
	AHotPointPolicierIA* FaireVenirSwat(const FVector& Centre, float RayonCm);
	void RetirerSwat(int32 Nombre);

	/** L'état répliqué (mutable : retrouvé à la demande chez un client) */
	mutable TWeakObjectPtr<AHotPointForcesEtat> Etat;
	TSharedPtr<struct FStreamableHandle> Prechargement;
	TArray<TWeakObjectPtr<AHotPointPolicierIA>> Swat;
	TArray<TWeakObjectPtr<AHotPointMilitaireIA>> Militaires;
	/** Pendant l'assaut : le centre du ratissage autour de chaque voleur (sa position à 100 m près, revue toutes les 30 s) */
	TMap<TWeakObjectPtr<APawn>, FVector> Ratissage;
	TMap<EHotPointForce, FHotPointLigneForce> Lignes;
	bool bTablesChargees = false;

	/** L'heure du monde (serveur) au départ de la partie, et le décalage posé par ServeurCaler */
	double DebutMondeS = 0.0;
	float DecalageS = 0.f;
	EHotPointPhaseForces Phase = EHotPointPhaseForces::Normale;

	float DepuisSwatS = 1.0e6f;
	float DepuisVagueS = 0.f;
	float ExcedentSwatS = 0.f;
	float DepuisRatissageS = 1.0e6f;
	float DepuisMilitaireS = 1.0e6f;
	/** Pendant l'assaut : la vague en cours a fini d'arriver (les pertes attendent la vague suivante) */
	bool bVagueComplete = false;
	float RetraitSwatPourTestS = -1.f;
	int32 ProchainJoueur = 0;
};
