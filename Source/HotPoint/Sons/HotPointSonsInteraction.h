// La bibliothèque commune des sons d'interaction (S7, fiche TASKS/TS-sons-interaction.md) : chaque porte, tiroir, caisse,
// distributeur, coffre et objet du jeu sonne avec les 700 Sound Cue du pack Interact_Sound_Effects, d'après Data/SonsInteraction.csv
// (« OBJET.ACTION » → variantes, volume, portée, écoute).
//
// Le serveur décide de l'action ; le son est joué sur chaque machine qui a un joueur, de deux façons :
//   1. par l'ÉTAT (la règle) : à chaque image, la bibliothèque lit l'état sonore des cibles (IHotPointInteractif::DonnerEtatSonore,
//      ou les branchements des portes et des points de fouille, HotPointSonsBranchements.cpp), déjà répliqué par la cible ; un
//      changement joue « Objet.Etat » (et « Objet.<Etat>_FINI » quand un état minuté arrive à son terme). Aucun octet réseau en plus ;
//      le son part en même temps que ce qu'on voit ; un joueur qui arrive entend un état minuté pour le temps qui reste ;
//   2. par ÉVÉNEMENT (sans état répliqué) : HotPointSons::JouerPourTous, sur le serveur, envoie « Objet.Action » aux seuls joueurs
//      à portée, par leur écouteur (AHotPointEcouteurSons, appel non fiable du serveur vers le joueur).
// Rien n'est joué sur un serveur dédié (aucun joueur n'y écoute).
//
// Égalisation : la sonie de chaque variante est mesurée (Data/SonsInteraction_Mesures.csv, norme UIT-R BS.1770) ; les variantes
// d'une ligne sont ramenées à leur sonie médiane, puis `volume_db` est ajouté (gain borné de -24 à +12 dB : MAX_VOLUME = 4,
// AudioMixerCore/Public/AudioDefines.h l.28). Variation : variante tirée sans répéter la précédente, hauteur dans
// [hauteur_min, hauteur_max], volume ±1 dB.
// Espace : atténuation « son naturel » (Engine/Attenuation.h l.20-64) jusqu'à `portee_m`, filtre des aigus avec la distance
// (absorption de l'air), étouffement à travers les murs si `occlusion` = 1 (Sound/SoundAttenuation.h l.174, l.234-353) ;
// au plus `max_simultanes` sons par ligne (le plus lointain s'arrête d'abord : Sound/SoundConcurrency.h l.45, l.89).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Player/HotPointInteractif.h"
#include "UObject/ObjectKey.h"
#include "HotPointSonsInteraction.generated.h"

class AHotPointEcouteurSons;
class AController;
class AGameModeBase;
class APlayerController;
class USoundAttenuation;
class USoundBase;
class USoundConcurrency;
struct FStreamableHandle;

DECLARE_LOG_CATEGORY_EXTERN(LogHotPointSons, Log, All);

/** Une ligne de Data/SonsInteraction.csv prête à jouer */
USTRUCT()
struct FHotPointSonPrepare
{
	GENERATED_BODY()

	FName Cle;
	/** Les variantes (chemins), et leur volume linéaire d'égalisation (volume_db compris) */
	TArray<FSoftObjectPath> Chemins;
	TArray<float> Volumes;
	/** Les variantes chargées (à la première demande, ou par le préchargement du début de partie) */
	UPROPERTY()
	TArray<TObjectPtr<USoundBase>> Sons;
	UPROPERTY()
	TObjectPtr<USoundAttenuation> Attenuation;
	UPROPERTY()
	TObjectPtr<USoundConcurrency> Concurrence;

	float PorteeCm = 2000.f;
	float HauteurMin = 1.f;
	float HauteurMax = 1.f;
	float RepeterS = 0.f;
	float RetardS = 0.f;
	FString Puis;
	bool bActeurSeul = false;
	bool bCharge = false;
	int32 Derniere = INDEX_NONE;

	bool EstMuet() const { return Chemins.IsEmpty(); }
};

/** Un son joué (ou refusé hors de portée) sur cette machine : le journal des essais et de la commande HotPoint.Sons.Journal */
struct FHotPointSonJoue
{
	FName Cle;          // la ligne jouée (après repli)
	FName Demande;      // « Objet.Action » demandé
	FName Son;          // le Sound Cue tiré
	FVector Lieu = FVector::ZeroVector;
	double TempsS = 0.0;
	float Volume = 0.f;
	float Hauteur = 1.f;
	bool bMoteur = false;   // vrai : le moteur audio l'a reçu (faux sans appareil audio, -nosound)
};

UCLASS()
class HOTPOINT_API UHotPointSonsInteraction : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointSonsInteraction* Get(const UObject* Contexte);

	/** « OBJET.ACTION » */
	static FName Cle(FName Objet, FName Action);

	/** La ligne de « Objet.Action », avec repli : OBJET.ACTION, PREFIXE.ACTION (avant le premier « _ »), DEFAUT.ACTION ; nul sinon */
	const FHotPointSonPrepare* Trouver(FName Objet, FName Action);

	/** Relit les deux tables (les essais qui changent une ligne, la commande HotPoint.Sons.Recharger) */
	void Recharger();

	/** Les lignes prêtes (essais) */
	const TMap<FName, FHotPointSonPrepare>& GetLignes();

	/**
	 * Cette machine seulement : joue « Objet.Action » au lieu donné, si un joueur de cette machine est à portée.
	 * bActeurLocal : le joueur de cette machine est celui qui agit (les lignes ACTEUR ne sont jouées que dans ce cas).
	 * Renvoie vrai si un son part (ou est mis en attente de son retard). Rien sur un serveur dédié.
	 */
	bool JouerIci(FName Objet, FName Action, const FVector& Lieu, bool bActeurLocal);

	/** Serveur : voir HotPointSons::JouerPourTous (HotPointInteractif.h) ; renvoie le nombre de joueurs à qui le son est parti */
	int32 JouerPourTous(const AActor* Source, FName Objet, FName Action, const AActor* Acteur, const FVector* Lieu);

	/** Fait suivre l'état sonore de cet acteur (les acteurs qui ont une interaction sont trouvés seuls : essais) */
	void Suivre(AActor* Acteur);

	// --- essais et mesures
	const TArray<FHotPointSonJoue>& GetJournal() const { return Journal; }
	void ViderJournal() { Journal.Reset(); Comptes.Reset(); }
	int32 CompterJoues(FName Cle) const;
	int32 NombreSuivis() const { return Suivis.Num(); }
	int32 NombreRepetitions() const { return Repetitions.Num(); }
	int32 NombreEnvois() const { return Envois; }
	double GetPireCoutMs() const { return PireCoutMs; }
	void RemettreCout() { PireCoutMs = 0.0; }
	AHotPointEcouteurSons* GetEcouteur(const APlayerController* Controleur) const;
	/** Vrai si cette machine joue des sons (pas un serveur dédié) */
	bool EntendIci() const;

	//~ Begin USubsystem / UWorldSubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	//~ End USubsystem / UWorldSubsystem

	//~ Begin FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~ End FTickableGameObject

private:
	struct FSuivi
	{
		TWeakObjectPtr<AActor> Acteur;
		FHotPointEtatSonore Etat;
		bool bVu = false;
		/** Moment où la bibliothèque l'a trouvé (temps du monde de cette machine) */
		double DecouvertS = 0.0;
		/** Dernier son d'entrée joué pour lui (un tricheur qui martèle E ne fait pas claquer une porte 30 fois par seconde) */
		double DernierSonS = -1.0;
	};

	struct FEnAttente
	{
		FName Cle;
		FName Demande;
		FName Objet;
		FVector Lieu;
		bool bActeurLocal = false;
		double QuandS = 0.0;
		/** Rang dans un enchaînement (`puis`) : arrêté au-delà de 8 (une boucle dans la table ne bloque pas le jeu) */
		int32 Rang = 0;
	};

	struct FRepetition
	{
		TWeakObjectPtr<AActor> Source;
		FName Objet;
		FName Action;
		bool bActeurLocal = false;
		double ProchainS = 0.0;
		double FinS = 0.0;   // temps du monde de cette machine ; 0 = jusqu'à l'arrêt
	};

	void Preparer();
	void ChargerSons(FHotPointSonPrepare& Ligne);
	/** Joue tout de suite la ligne déjà trouvée (après son retard), puis met sa suite (`puis`) en attente */
	void JouerLigne(FHotPointSonPrepare& Ligne, FName Demande, FName Objet, const FVector& Lieu, bool bActeurLocal, int32 Rang = 0);
	void Programmer(FName Objet, FName Action, const FVector& Lieu, bool bActeurLocal, int32 Rang);

	/** Le point d'écoute de cette machine (caméra du joueur local) ; faux sans joueur local */
	bool PointEcoute(FVector& Sortie) const;
	const AActor* PionLocal() const;
	double TempsServeur() const;

	void Observer();
	void Decouvrir(AActor* Acteur);
	void DemarrerRepetition(AActor* Source, const FHotPointEtatSonore& Etat, bool bActeurLocal, double FinLocaleS);
	void ArreterRepetition(const AActor* Source);
	void AvancerAttentes();

	// serveur : écouteurs des joueurs
	void SurArrivee(AGameModeBase* Mode, APlayerController* Nouveau);
	void SurDepart(AGameModeBase* Mode, AController* Parti);
	AHotPointEcouteurSons* EcouteurPour(APlayerController* Controleur);

	UPROPERTY()
	TMap<FName, FHotPointSonPrepare> Lignes;

	/** Nom de Cue (sans _Cue) → chemin et sonie mesurée */
	TMap<FString, TPair<FSoftObjectPath, float>> Pack;

	UPROPERTY()
	TMap<TObjectPtr<APlayerController>, TObjectPtr<AHotPointEcouteurSons>> Ecouteurs;

	TArray<FSuivi> Suivis;
	TSet<FObjectKey> SuivisConnus;
	TArray<FEnAttente> Attentes;
	TArray<FRepetition> Repetitions;
	TArray<FHotPointSonJoue> Journal;
	/** Sons joués par clé (ligne et demande) depuis le dernier ViderJournal : exacts même quand le journal déborde */
	TMap<FName, int32> Comptes;
	TSharedPtr<FStreamableHandle> Prechargement;

	FDelegateHandle HApparition;
	FDelegateHandle HArrivee;
	FDelegateHandle HDepart;

	bool bPrepare = false;
	int32 Envois = 0;
	double PireCoutMs = 0.0;
	float CumulObservationS = 0.f;
	int32 CompteObservations = 0;
	float PorteeMaxCm = 0.f;
	double ChargementS = 0.0;
};
