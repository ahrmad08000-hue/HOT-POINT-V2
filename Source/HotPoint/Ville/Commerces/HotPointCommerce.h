// Un commerce ouvert (T06c) : le rôle « commerce » posé sur un lieu de la fouille (AHotPointLieu, T06a). Il tient l'employé
// (AHotPointEmploye), les présentoirs, la caméra et son enregistreur, l'étui de l'arme, le bouton d'alarme, le rideau et le
// panneau d'horaires ; il décide (serveur) des horaires, de l'achat, du vol à l'étalage, de la menace (A9), du braquage (A6), de
// la riposte (A7), de la fuite (A4), du deuil (S9) et de la méfiance. La caisse, le coffre et l'alarme restent ceux de la fouille :
// le commerce vide leurs objectifs (braquage, clé) et déclenche leur alarme par un crime `Alarme` dans le lieu (fouille, E5).
// Le même acteur sert aux guichets de la banque (TB1 B3, B5 : ligne GUICHETIER, son objectif CAISSE_n).
//
// Réseau : toujours pertinent dans 150 m (comme les objectifs, T06a E10), endormi tant qu'il ne change pas ; le décor est construit
// par chaque machine d'après les tables (rien n'est envoyé).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/TimerHandle.h"
#include "Math/RandomStream.h"
#include "Ville/Commerces/HotPointEmploye.h"
#include "Ville/Commerces/HotPointDecor.h"
#include "Ville/Commerces/HotPointVilleLignes.h"
#include "HotPointCommerce.generated.h"

class AHotPointArticle;
class AHotPointCameraVille;
class AHotPointEnregistreur;
class AHotPointLieu;
class AHotPointObjectif;
class AHotPointSuperette;
class APawn;
class UHotPointSonnerie;
class UStaticMeshComponent;
class UTextRenderComponent;
struct FHotPointCrime;

/** L'état d'un commerce, vu de tous */
UENUM()
enum class EHotPointEtatCommerce : uint8
{
	/** Hors des heures : rideau baissé, personne */
	Ferme,
	Ouvert,
	/** Volé ou braqué : rideau baissé jusqu'à la fin de la recharge du lieu */
	FermeApresVol,
	/** Le gérant a fui sans vol : il revient 2 min après le départ du dernier bandit armé */
	FermeFuite,
	/** Le gérant est mort : fermé au moins fermeture_mort_min_s, puis un proche reprend (S9) */
	FermeDeuil
};

UCLASS(NotBlueprintable)
class AHotPointCommerce : public AActor, public IHotPointRoleEmploye
{
	GENERATED_BODY()

public:
	AHotPointCommerce();

	/**
	 * Serveur : le commerce du lieu. TypeCommerce : ligne de Commerces.csv (TABAC… ; GUICHETIER pour un guichet de banque).
	 * Poste : le nom de la place de l'employé (COMPTOIR ; PLACE_GUICHETIER_1) ; Caisse : son objectif de caisse (CAISSE ; CAISSE_1).
	 */
	void Initialiser(AHotPointLieu* InLieu, FName InTypeCommerce, FName InPoste = TEXT("COMPTOIR"), FName InCaisse = TEXT("CAISSE"), bool bInDecor = true);

	// ---- Lecture (toutes les machines) ----

	AHotPointLieu* GetLieu() const { return Lieu; }
	FName GetTypeCommerce() const { return TypeCommerce; }
	EHotPointEtatCommerce GetEtat() const { return Etat; }
	bool EstOuvert() const { return Etat == EHotPointEtatCommerce::Ouvert; }
	AHotPointEmploye* GetEmploye() const { return Employe; }
	const TArray<TObjectPtr<AHotPointArticle>>& GetArticles() const { return Articles; }
	AHotPointCameraVille* GetCamera() const { return Camera; }
	AHotPointEnregistreur* GetEnregistreur() const { return Enregistreur; }
	/** Serveur : la boutique d'une supérette : porte, enseigne, contact, caméra, coffret (04.5) */
	AHotPointSuperette* GetBoutique() const { return Boutique; }
	/** L'employé a son arme (étui plein) : armé au départ, la nuit, ou pendant la méfiance (O11) */
	bool EstArme() const { return bArme; }
	APawn* GetMenacePar() const { return MenacePar; }
	double GetDebutMenaceS() const { return DebutMenaceS; }
	APawn* GetBraqueur() const { return Braqueur; }
	double GetFinBraquageS() const { return FinBraquageS; }
	float GetOuvertDe() const { return OuvertDe; }
	float GetOuvertA() const { return OuvertA; }
	const FHotPointLigneCommerce& GetLigne() const { return Ligne; }
	const HotPointDecor::FConstruit& GetDecor() const { return Decor; }
	const HotPointDecor::FKit& GetKit() const { return Kit; }

	// ---- Serveur : lecture pour les essais ----

	bool BoutonDeLaVisite() const { return bBoutonDeLaVisite; }
	int32 GetNbBoutons() const { return NbBoutons; }
	int32 GetNbRipostes() const { return NbRipostes; }
	int32 GetNbFrappes() const { return NbFrappes; }
	bool EstMefiant() const;
	/** Le tirage d'une riposte (chances de Commerces.csv, méfiance, faute) : public pour l'essai .Riposte */
	static float ChanceRiposte(const FHotPointLigneCommerce& L, float BasePct, bool bMefiant, bool bFaute);

	// ---- Serveur : les présentoirs ----

	FHotPointInfoInteraction InfoArticle(const AHotPointArticle* Article, const APawn* Acteur) const;
	void ServeurAcheter(AHotPointArticle* Article, APawn* Acteur);
	/** Début d'un vol à l'étalage : faux s'il est refusé ; le gérant qui le voit intervient peut-être (A3) */
	bool ServeurDebutVol(AHotPointArticle* Article, APawn* Acteur);
	void ServeurFinVol(AHotPointArticle* Article, APawn* Acteur, bool bTermine);
	void ServeurManger(AHotPointArticle* Article, APawn* Acteur);
	/** Un client PNJ au comptoir (S11, UHotPointFoule::OnClientAuComptoir) : l'employé encaisse (geste et bip) ; rien s'il est fermé ou occupé */
	void ServeurClientAuComptoir(AActor* Client, float DureeS);

	// ---- Serveur : essais ----

	void SetGrainePourTest(int32 Graine) { Hasard.Initialize(Graine); if (Employe) { Employe->SetGraine(Graine + 1); } }
	void ControlerMaintenantPourTest() { Controler(); }
	/** Le bouton (A4, A9) : public pour les essais et la banque */
	void ServeurBouton(AActor* Auteur, FName Acte);

	// IHotPointRoleEmploye
	virtual FHotPointInfoInteraction InfoSurEmploye(const AHotPointEmploye* InEmploye, const APawn* Acteur) const override;
	virtual void InteragirEmploye(AHotPointEmploye* InEmploye, APawn* Acteur) override;
	virtual void DebutMaintienEmploye(AHotPointEmploye* InEmploye, APawn* Acteur) override;
	virtual void FinMaintienEmploye(AHotPointEmploye* InEmploye, APawn* Acteur, bool bTermine) override;
	virtual void EmployeTouche(AHotPointEmploye* InEmploye, AActor* Auteur) override;
	virtual void EmployeMort(AHotPointEmploye* InEmploye, AActor* Auteur) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaS) override;

private:
	UFUNCTION()
	void OnRep_Lieu();
	UFUNCTION()
	void OnRep_Vu();

	/** Chaque machine : lignes, décor, habillage des objectifs, étui, bouton, rideau, panneau */
	void Preparer();
	void ConstruireVisuels();
	void HabillerObjectifs();
	void MettreAJourVu();

	/** Serveur : les acteurs de jeu (employé, présentoirs, caméra, enregistreur) */
	void PoserActeurs();

	/** Serveur : le contrôle régulier (horaires, menaces, riposte, fuite, visite) */
	void Controler();
	void ControlerHoraires(double Maintenant);
	void ControlerVisite();
	void ControlerMenace(double Maintenant);
	void ControlerBraquage(double Maintenant);
	void ControlerArmes(double Maintenant);
	void ControlerObjectifs();
	void ControlerRiposte(double Maintenant);
	void ControlerFuite(double Maintenant);
	void ControlerDeuil(double Maintenant);
	void ChangerEtat(EHotPointEtatCommerce Nouveau);
	void Reveiller();

	/** La riposte : tirée une fois par acte ; vrai si elle part */
	bool TirerRiposte(float BasePct, bool bFaute);
	void LancerRiposte(AActor* Cible, double Maintenant);
	void FinRiposte();
	void Relacher(double Maintenant);
	void Remettre(APawn* Bandit, const TArray<FName>& TypesObjectifs, bool bMarquerVol);
	void CompterBraquage(APawn* Bandit);
	void Temoin(AActor* Bandit, FName Acte, bool bVuParEmploye);
	void FinBraquage(bool bReussi);

	bool EstDansLeCommerce(const FVector& Position) const;
	bool EstBanque() const;
	TArray<APawn*> PersonnagesDedans() const;
	AHotPointObjectif* ObjectifDuType(FName Type) const;
	bool EmployeEstTenu() const;
	bool EmployeArmeMaintenant(double Maintenant) const;
	void SurCrime(const FHotPointCrime& Crime);

	// ---- Répliqué ----

	UPROPERTY(ReplicatedUsing = OnRep_Lieu)
	TObjectPtr<AHotPointLieu> Lieu;

	UPROPERTY(ReplicatedUsing = OnRep_Lieu)
	FName TypeCommerce;

	UPROPERTY(Replicated)
	FName NomPoste = TEXT("COMPTOIR");

	UPROPERTY(Replicated)
	FName NomCaisse = TEXT("CAISSE");

	UPROPERTY(Replicated)
	bool bAvecDecor = true;

	UPROPERTY(ReplicatedUsing = OnRep_Vu)
	EHotPointEtatCommerce Etat = EHotPointEtatCommerce::Ferme;

	UPROPERTY(ReplicatedUsing = OnRep_Vu)
	bool bArme = false;

	UPROPERTY(Replicated)
	float OuvertDe = 7.f;

	UPROPERTY(Replicated)
	float OuvertA = 20.f;

	UPROPERTY(Replicated)
	TObjectPtr<AHotPointEmploye> Employe;

	UPROPERTY(Replicated)
	TArray<TObjectPtr<AHotPointArticle>> Articles;

	UPROPERTY(Replicated)
	TObjectPtr<AHotPointCameraVille> Camera;

	UPROPERTY(Replicated)
	TObjectPtr<AHotPointEnregistreur> Enregistreur;

	/** A9 : le bandit qui tient l'employé en joue, et depuis quand (le compte de 6 s se calcule chez le bandit) */
	UPROPERTY(Replicated)
	TObjectPtr<APawn> MenacePar;

	UPROPERTY(Replicated)
	double DebutMenaceS = 0.0;

	/** A6 : le braqueur et la fin prévue du remplissage (raccourcie par le tir d'intimidation) */
	UPROPERTY(Replicated)
	TObjectPtr<APawn> Braqueur;

	UPROPERTY(Replicated)
	double FinBraquageS = 0.0;

	// ---- Visuels (chaque machine) ----

	UPROPERTY(VisibleAnywhere, Category = "Commerce")
	TObjectPtr<USceneComponent> Racine;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> RacineLieu;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Etui;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> EtuiArme;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Rideau;

	UPROPERTY(Transient)
	TObjectPtr<UTextRenderComponent> Panneau;

	UPROPERTY(Transient)
	TObjectPtr<UHotPointSonnerie> Sonnerie;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Habillages;

	HotPointDecor::FConstruit Decor;
	/** Le kit du pack (Commerces_Kit.csv : l'armurerie Gun_Shop des lots de la ville neuve) */
	HotPointDecor::FKit Kit;
	double ProchainControleKitS = 0.0;
	double ProchainPorteS = 0.0;
	FHotPointLigneCommerce Ligne;
	bool bPrepare = false;
	bool bVisuelsFaits = false;
	bool bObjectifsHabilles = false;
	bool bSonnerieAllumee = false;
	/** Les rangées d'articles sont posées un peu après le mobilier (il doit être dans la scène physique) */
	bool bProduitsPoses = false;
	double VisuelsDepuisS = -1.0;

	// ---- Serveur ----

	UPROPERTY(Transient)
	TObjectPtr<AHotPointSuperette> Boutique;

	/** Le vendeur : sa place, sa porte de fuite et son apparence (gardées pour le recréer quand un joueur revient) */
	FTransform PosteEmploye;
	FTransform SortieEmploye;
	FString ModeleEmploye;
	void CreerEmploye();
	/** Les boutiques à proximite_m : le vendeur arrive quand un joueur approche, repart quand il n'y a plus personne */
	void ControlerProximite();

	FRandomStream Hasard;
	FTimerHandle MinuterieControle;
	FDelegateHandle AbonnementCrime;
	double DernierControleS = -1.0;
	/** Une alarme par visite (règle 9) */
	bool bBoutonDeLaVisite = false;
	bool bVolDeLaVisite = false;
	bool bVisitePrecedente = false;
	/** Le bouton part à cette heure (relâché : 3 s plus tard) ; < 0 sinon */
	double BoutonAS = -1.0;
	TWeakObjectPtr<AActor> AuteurBouton;
	FName ActeBouton;
	/** La menace : riposte tirée, clé donnée, dernière fois vue dans le cône */
	bool bRiposteMenaceTiree = false;
	bool bCleDonnee = false;
	double MenaceVueS = 0.0;
	/** Le braquage : début, riposte tirée, intimidation déjà prise, dos tourné depuis */
	double DebutBraquageS = 0.0;
	bool bRiposteBraquageTiree = false;
	bool bIntimidationPrise = false;
	double DosTourneDepuisS = -1.0;
	bool bBraquageTermine = false;
	/** Les bandits déjà comptés pour BRAQUAGE_GERANT pendant cette visite (un seul acte : menace, clé, caisse) */
	TSet<TWeakObjectPtr<APawn>> Braquages;
	/** Les attaques d'objectifs déjà vues (A4.2) */
	TSet<TWeakObjectPtr<APawn>> AttaquesVues;
	/** La riposte en cours */
	TWeakObjectPtr<AActor> CibleRiposte;
	double DebutRiposteS = -1.0;
	double ProchainTirS = 0.0;
	/** La fuite (A4.1) : arme vue depuis, dernier bandit armé dedans */
	double ArmeVueDepuisS = -1.0;
	/** T60 : une arme baissée sous ses yeux (réaction BOUTON) depuis */
	double ArmeBaisseeDepuisS = -1.0;
	TWeakObjectPtr<APawn> ArmeVuePar;
	double DernierArmeDedansS = -1.0;
	/** La méfiance : jusqu'à (temps du serveur) */
	double MefianceJusquaS = -1.0;
	/** Le deuil : depuis ; et combien de proches ont repris */
	double DeuilDepuisS = -1.0;
	int32 Releves = 0;
	/** Compteurs (essais) */
	int32 NbBoutons = 0;
	int32 NbRipostes = 0;
	int32 NbFrappes = 0;
	/** Les présentoirs dont le vol a déjà été vu (pour un seul appel par vol) */
	TMap<TWeakObjectPtr<AHotPointArticle>, bool> VolsVus;
};
