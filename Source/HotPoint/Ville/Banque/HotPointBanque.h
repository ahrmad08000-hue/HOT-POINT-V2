// La banque jouable (TB1) : posée sur un lieu BANQUE de la fouille (AHotPointLieu, T06a), elle tient :
//   - les 2 guichets (AHotPointCommerce, ligne GUICHETIER : braquer, menacer, bouton à 0 s ; B3, B5, B25),
//   - les vigiles armés du hall (AHotPointEmploye, ligne VIGILE : B8), postés de jour,
//   - les caméras du hall et des coffres (B9), coupées 15 min au coffret électrique (E 6 s),
//   - le tiroir du bureau du directeur (B11 : le code du coffre ; E 12 s crocheter, Maj + E 3 s forcer),
//   - la porte de la salle des coffres (AHotPointPorteCoffres : perceuse 160 s, B12 ; code et temporisation 90 s, B13),
//   - les zones (B6 : vu dans la zone privée ou la salle des coffres → jauge → alarme silencieuse),
//   - l'alarme (B7 : silencieuse ou sonore ; une par visite) et la remise à zéro à la fin de la recharge (B16).
// Les caisses des guichets et les 6 coffres individuels sont des objectifs de la fouille (CAISSE, COFFRE ; B5, B14) : butin, crochetage,
// forçage, recharge et sons viennent de la fouille ; la porte fermée en barre l'accès (collision).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/TimerHandle.h"
#include "Math/RandomStream.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Player/HotPointInteractif.h"
#include "Ville/Commerces/HotPointDecor.h"
#include "Ville/Commerces/HotPointEmploye.h"
#include "Ville/Commerces/HotPointVilleLignes.h"
#include "HotPointBanque.generated.h"

class AHotPointCameraVille;
class AHotPointCommerce;
class AHotPointFaisceau;
class AHotPointLieu;
class APawn;
class UBoxComponent;
class UHotPointSonnerie;
class UStaticMeshComponent;
struct FHotPointCrime;

/** La porte de la salle des coffres */
UENUM()
enum class EHotPointEtatPorteCoffres : uint8
{
	Fermee,
	/** La perceuse tourne (ou est arrêtée : bPerceuseArretee) */
	Perceuse,
	/** Le code est entré : la porte s'ouvrira seule à FinS */
	Temporisation,
	Ouverte
};

/** Un point de la banque qu'on actionne : le tiroir du directeur ou le coffret électrique */
UENUM()
enum class EHotPointPointBanque : uint8
{
	TiroirDirecteur,
	CoffretElectrique
};

class AHotPointBanque;

/** La porte ronde de la salle des coffres (SM_VaultDoor dans SM_WallDoorVault, BankHeistBundlePack) */
UCLASS(NotBlueprintable)
class AHotPointPorteCoffres : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointPorteCoffres();

	void Initialiser(AHotPointBanque* InBanque, const FHotPointLigneBanque& InLigne);

	EHotPointEtatPorteCoffres GetEtat() const { return Etat; }
	bool EstOuverte() const { return Etat == EHotPointEtatPorteCoffres::Ouverte; }
	bool PerceuseArretee() const { return bPerceuseArretee; }
	/** L'avancée de la perceuse (s), sur chaque machine */
	float AvanceePerceuseS() const;
	double GetFinTemporisationS() const { return FinS; }
	double GetOuvertureS() const { return OuvertureS; }

	/** Serveur : refermée, perceuse et code oubliés (fin de la recharge, B16) */
	void ServeurFermer();
	/** Serveur : ouverte (fin de la perceuse ou de la temporisation) */
	void ServeurOuvrir();
	/** Serveur : le code entré par un guichetier menacé (B25) */
	void ServeurTemporisation(AActor* Auteur);

	// IHotPointInteractif
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Acteur) const override;
	virtual void Interagir(APawn* Acteur) override;
	virtual void DebutMaintien(APawn* Acteur) override;
	virtual void FinMaintien(APawn* Acteur, bool bTermine) override;
	virtual FHotPointEtatSonore DonnerEtatSonore() const override;

	virtual void Tick(float DeltaS) override;

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Etat();
	void Habiller();
	void MettreAJourPorte();
	FName ActionPour(const APawn* Acteur) const;

	UPROPERTY(VisibleAnywhere, Category = "Banque") TObjectPtr<USceneComponent> Racine;
	UPROPERTY(VisibleAnywhere, Category = "Banque") TObjectPtr<UStaticMeshComponent> Mur;
	UPROPERTY(VisibleAnywhere, Category = "Banque") TObjectPtr<USceneComponent> Gond;
	UPROPERTY(VisibleAnywhere, Category = "Banque") TObjectPtr<UStaticMeshComponent> Battant;
	UPROPERTY(VisibleAnywhere, Category = "Banque") TObjectPtr<UStaticMeshComponent> Perceuse;
	UPROPERTY(VisibleAnywhere, Category = "Banque") TObjectPtr<UBoxComponent> Boite;

	UPROPERTY(Replicated) TObjectPtr<AHotPointBanque> Banque;
	UPROPERTY(ReplicatedUsing = OnRep_Etat) EHotPointEtatPorteCoffres Etat = EHotPointEtatPorteCoffres::Fermee;
	/** La perceuse : avancée gardée (s) et départ de la marche en cours (temps du serveur, < 0 si arrêtée) */
	UPROPERTY(Replicated) float AvanceeGardeeS = 0.f;
	UPROPERTY(Replicated) double MarcheDepuisS = -1.0;
	UPROPERTY(Replicated) bool bPerceuseArretee = false;
	/** Fin de la temporisation (temps du serveur) */
	UPROPERTY(Replicated) double FinS = 0.0;
	UPROPERTY(ReplicatedUsing = OnRep_Etat) double OuvertureS = 0.0;
	UPROPERTY(Replicated) TObjectPtr<APawn> Occupant;
	UPROPERTY(Replicated) FName ActionEnCours;
	UPROPERTY(Replicated) FHotPointLigneBanque Ligne;

	FTimerHandle MinuterieFin;
	double DernierBipS = 0.0;
	TWeakObjectPtr<AActor> AuteurCode;
};

/** Le tiroir du directeur (le code du coffre) ou le coffret électrique (les caméras) */
UCLASS(NotBlueprintable)
class AHotPointPointBanque : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointPointBanque();

	void Initialiser(AHotPointBanque* InBanque, EHotPointPointBanque InGenre, const FHotPointLigneBanque& InLigne, const FString& Modele);
	EHotPointPointBanque GetGenre() const { return Genre; }
	bool EstFait() const { return bFait; }
	void ServeurRemettre();

	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Acteur) const override;
	virtual void Interagir(APawn* Acteur) override;
	virtual void DebutMaintien(APawn* Acteur) override;
	virtual void FinMaintien(APawn* Acteur, bool bTermine) override;
	virtual FHotPointEtatSonore DonnerEtatSonore() const override;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Modele();

	UPROPERTY(VisibleAnywhere, Category = "Banque") TObjectPtr<UBoxComponent> Boite;
	UPROPERTY(VisibleAnywhere, Category = "Banque") TObjectPtr<UStaticMeshComponent> Corps;
	UPROPERTY(Replicated) TObjectPtr<AHotPointBanque> Banque;
	UPROPERTY(Replicated) EHotPointPointBanque Genre = EHotPointPointBanque::TiroirDirecteur;
	UPROPERTY(ReplicatedUsing = OnRep_Modele) FString ModelePoint;
	UPROPERTY(Replicated) bool bFait = false;
	UPROPERTY(Replicated) TObjectPtr<APawn> Occupant;
	UPROPERTY(Replicated) bool bForce = false;
	UPROPERTY(Replicated) double DebutS = 0.0;
	UPROPERTY(Replicated) float DureeS = 0.f;
	UPROPERTY(Replicated) FHotPointLigneBanque Ligne;
};

UCLASS(NotBlueprintable)
class AHotPointBanque : public AActor, public IHotPointRoleEmploye
{
	GENERATED_BODY()

public:
	AHotPointBanque();

	/** Serveur : la banque d'un lieu (sa ligne de Banque.csv porte le nom du lieu, sinon celui de son type) */
	void Initialiser(AHotPointLieu* InLieu);

	AHotPointLieu* GetLieu() const { return Lieu; }
	const FHotPointLigneBanque& GetLigne() const { return Ligne; }
	bool EstOuverte() const { return bOuverte; }
	bool AlarmeSonore() const;
	AHotPointPorteCoffres* GetPorte() const { return Porte; }
	const TArray<TObjectPtr<AHotPointCommerce>>& GetGuichets() const { return Guichets; }
	const TArray<TObjectPtr<AHotPointEmploye>>& GetVigiles() const { return Vigiles; }
	const TArray<TObjectPtr<AHotPointCameraVille>>& GetCameras() const { return Cameras; }
	const TArray<TObjectPtr<AHotPointFaisceau>>& GetFaisceaux() const { return Faisceaux; }
	/** Serveur (essais) : la zone d'une position : 0 dehors, 1 public, 2 privé, 3 coffres */
	int32 ZonePourTest(const FVector& Position) const { return ZoneDe(Position); }
	AHotPointPointBanque* GetTiroir() const { return Tiroir; }
	AHotPointPointBanque* GetCoffret() const { return Coffret; }

	// ---- Serveur ----

	/** L'alarme de la banque (une par visite, R6) : silencieuse (le central seul) ou sonore (perceuse, forçage : 100 m, 3 min) */
	void ServeurAlarme(AActor* Auteur, FName Acte, bool bSonore);
	bool AlarmeDeLaVisite() const { return bAlarmeDeLaVisite; }
	/** Le code du coffre : appris au tiroir du directeur (B11) ; oublié de tous à l'ouverture de la porte (B13) */
	void ServeurApprendreCode(AActor* Bandit);
	bool ConnaitLeCode(const AActor* Bandit) const;
	void OublierCodes() { CodesConnus.Reset(); }
	/** Les caméras coupées au coffret jusqu'à (temps du serveur) */
	void ServeurCouperCameras();
	/** La porte s'est ouverte : de nuit, l'alarme silencieuse part alarme_ouverture_nuit_s plus tard, quoi qu'il arrive (B13) */
	void SurPorteOuverte(bool bParLeCode, AActor* Auteur);
	/** Un vigile voit-il ce bandit (essais, coffret) */
	bool UnVigileVoit(const AActor* Bandit) const;
	/** Le contrôle tout de suite (essais) */
	void ControlerMaintenantPourTest() { Controler(); }
	void SetGrainePourTest(int32 Graine) { Hasard.Initialize(Graine); }
	int32 GetNbAlarmes() const { return NbAlarmes; }
	/** Essais : d'autres réglages (durées courtes), donnés à la porte, au tiroir et au coffret */
	void ReglerPourTest(const FHotPointLigneBanque& InLigne);

	// IHotPointRoleEmploye (les vigiles)
	virtual FHotPointInfoInteraction InfoSurEmploye(const AHotPointEmploye* Employe, const APawn* Acteur) const override;
	virtual void InteragirEmploye(AHotPointEmploye* Employe, APawn* Acteur) override {}
	virtual void EmployeTouche(AHotPointEmploye* Employe, AActor* Auteur) override;
	virtual void EmployeMort(AHotPointEmploye* Employe, AActor* Auteur) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaS) override;

private:
	UFUNCTION()
	void OnRep_Lieu();
	void ConstruireVisuels();
	void PoserActeurs();
	void Controler();
	void ControlerVigiles(double Maintenant);
	void ControlerZones(float DeltaS);
	void SurCrime(const FHotPointCrime& Crime);
	/** La zone d'une position : 0 dehors, 1 hall, 2 privée, 3 coffres */
	int32 ZoneDe(const FVector& Position) const;
	bool EstDedans(const FVector& Position) const;

	UPROPERTY(ReplicatedUsing = OnRep_Lieu) TObjectPtr<AHotPointLieu> Lieu;
	UPROPERTY(Replicated) FHotPointLigneBanque Ligne;
	UPROPERTY(Replicated) bool bOuverte = false;
	/** L'alarme sonore sonne jusqu'à (temps du serveur) */
	UPROPERTY(Replicated) double SonoreJusquaS = 0.0;
	UPROPERTY(Replicated) TObjectPtr<AHotPointPorteCoffres> Porte;
	UPROPERTY(Replicated) TArray<TObjectPtr<AHotPointCommerce>> Guichets;
	UPROPERTY(Replicated) TArray<TObjectPtr<AHotPointEmploye>> Vigiles;
	UPROPERTY(Replicated) TArray<TObjectPtr<AHotPointCameraVille>> Cameras;
	/** Les faisceaux mobiles (la cathédrale) */
	UPROPERTY(Replicated) TArray<TObjectPtr<AHotPointFaisceau>> Faisceaux;
	/** Serveur : les pièces du lieu quand il a des étages (Volumes_Interieurs.csv : DEDANS_…, PRIVEE_…, COFFRES_…) */
	TArray<HotPointLieuxGeometrie::FHotPointBoiteVolume> BoitesDedans, BoitesPrivees, BoitesCoffres;
	UPROPERTY(Replicated) TObjectPtr<AHotPointPointBanque> Tiroir;
	UPROPERTY(Replicated) TObjectPtr<AHotPointPointBanque> Coffret;
	/** Limites des zones dans le repère du lieu (x, cm) : hall au-dessus de XPrivee, coffres en dessous de XCoffres */
	UPROPERTY(Replicated) float XPrivee = 0.f;
	UPROPERTY(Replicated) float XCoffres = -1200.f;

	UPROPERTY(VisibleAnywhere, Category = "Banque") TObjectPtr<USceneComponent> Racine;
	UPROPERTY(Transient) TObjectPtr<USceneComponent> RacineLieu;
	UPROPERTY(Transient) TObjectPtr<UHotPointSonnerie> Sonnerie;

	HotPointDecor::FConstruit Decor;
	/** Le kit de la banque de la ville neuve (Commerces_Kit.csv : sa lumière intérieure, 13/11) */
	HotPointDecor::FKit Kit;
	double ProchainPorteS = 0.0;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Habillages;
	bool bHabille = false;
	bool bVisuels = false;
	bool bProduits = false;
	double VisuelsDepuisS = -1.0;
	bool bSonneAffiche = false;

	// serveur
	FRandomStream Hasard;
	FTimerHandle MinuterieControle;
	FTimerHandle MinuterieAlarmeNuit;
	/** Les postes des policiers IA de la police (GARDE_1, GARDE_2 : S10), dans le monde ; déclarés ouverts aux heures d'ouverture */
	TArray<TPair<FName, FTransform>> PostesPolice;
	/** -1 : jamais déclarés ; sinon le dernier état déclaré (0 fermés, 1 ouverts) */
	int32 PostesDeclares = -1;
	void DeclarerPostesPolice(bool bOuverts);
	FDelegateHandle AbonnementCrime;
	bool bAlarmeDeLaVisite = false;
	bool bVisitePrecedente = false;
	int32 NbAlarmes = 0;
	TSet<TWeakObjectPtr<AActor>> CodesConnus;
	/** B6 : la jauge de chaque bandit vu dans une zone interdite (s) */
	TMap<TWeakObjectPtr<AActor>, float> Jauges;
	/** B8 : la cible de chaque vigile, son prochain tir, le début de sa riposte */
	TMap<TWeakObjectPtr<AHotPointEmploye>, TWeakObjectPtr<AActor>> CiblesVigiles;
	TMap<TWeakObjectPtr<AHotPointEmploye>, double> ProchainTir;
	TMap<TWeakObjectPtr<AHotPointEmploye>, double> DebutRiposte;
	/** T60 : l'arme baissée sous les yeux d'un vigile : depuis quand il a sommé ce bandit (un seul avertissement par visite), et s'il a donné l'alerte */
	struct FSommation { double DepuisS = 0.0; bool bAlerte = false; };
	TMap<TWeakObjectPtr<AActor>, FSommation> Sommations;
	/** Le bandit que chaque vigile tient en respect, sans tirer */
	TMap<TWeakObjectPtr<AHotPointEmploye>, TWeakObjectPtr<AActor>> EnRespect;
	void Sommer(AHotPointEmploye* Vigile, APawn* Bandit, double Maintenant);
	/** Les bandits qui ont commis une violence dans la banque (les vigiles tirent sur eux) */
	TSet<TWeakObjectPtr<AActor>> Violents;
	FHotPointLigneCommerce LigneVigile;
	double DernierControleS = -1.0;
};
