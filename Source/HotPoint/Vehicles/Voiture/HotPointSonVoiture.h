// Le son de LA voiture (S1 sons-voitures, fiche TASKS/TS-sons-voitures.md).
//
// Depuis le 11/11 : les sons ENREGISTRÉS du pack du créateur (PACK_CONDUITE\SONS), chaque voiture avec sa voix (Data/SonsVoitures.csv) :
// moteur et échappement en boucles par régime et par charge, turbo, compresseur, limiteur, soupape, pets et crépitements, passages de
// rapport, pneus selon le sol et la pluie, vent, freins, nitro, portes, chocs (banque commune et pack Crash_and_Smash), mélangés
// en UN son par voiture (FHotPointMixeurSonVoiture, HotPointSonVoitureMixeur.h), placé dans le monde sur la voiture, avec l'effet
// de passage (Doppler) et moins de détail au loin. Le klaxon et la sirène ont leur propre son (UHotPointSonSignal), qui porte plus
// loin. Si la banque de la voiture manque (pas encore faite sur ce PC), le son CALCULÉ d'avant prend le relais (plus bas).
//
// Réseau : le son ne décide rien. Chaque machine qui a un écran le calcule d'après l'état déjà répliqué de la voiture (tableau de
// bord du serveur : régime, charge, rapport, crissement, nitro ; vitesse du corps ; conducteur ; moteur cassé ; chocs diffusés).
// Le klaxon et la sirène sont des états décidés par le serveur (ServeurSignaux : seul le conducteur peut demander ; la sirène
// seulement pour un policier au volant d'une voiture de police, ou le pilote automatique d'une voiture de police), répliqués à tous.
// Rien ne joue sur un serveur dédié.
//
// Le son calculé (repli) : un moteur à quatre temps fait un cycle tous les deux tours ; chacun de ses cylindres y explose une fois.
// Le son est la somme des harmoniques de ce cycle : celles des explosions (tous les « nombre de cylindres ») fortes, les autres faibles
// et un peu irrégulières, plus le bruit des explosions. Plus de charge : plus fort et plus clair ; au limiteur, coupé par à-coups.
// Les pneus : un bruit filtré autour de 1 kHz quand ils glissent ; le vent : un souffle grave qui monte avec la vitesse.

#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "HAL/CriticalSection.h"
#include "Vehicles/Voiture/HotPointSonVoitureBanque.h"
#include "Vehicles/Voiture/HotPointSonVoitureMixeur.h"
#include <atomic>
#include "HotPointSonVoiture.generated.h"

class AHotPointVoiture;
class AHotPointCiel;
class UHotPointSonSignal;
class USoundAttenuation;
class UAudioComponent;

/** La sirène d'une voiture de police (répliquée) */
UENUM()
enum class EHotPointSirene : uint8
{
	Eteinte,
	/** Le deux-tons de la police française (435 / 580 Hz, 55 cycles par minute) */
	DeuxTons,
	/** La sirène mécanique du pack (montée lente, tenue, descente) */
	Hurlement,
	/** Les deux sirènes du pack de police IA du créateur (Content/PoliceAI/Audio/Siren : SW_PoliceSiren_01 et _03, jouées par leurs Sound Cue) */
	MotifA,
	MotifB
};

/** Diffusé sur le serveur quand une sirène s'allume ou s'éteint (la circulation dégage le passage : T02i, S3) */
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurSirene, AHotPointVoiture* /*Voiture*/, bool /*bAllumee*/);

/** L'état de la voiture pour le son calculé (repli), écrit par le fil du jeu, lu par le fil du son */
struct FHotPointSonParametres
{
	std::atomic<float> Regime{ 900.f };
	std::atomic<float> Charge{ 0.f };
	std::atomic<float> Crissement{ 0.f };
	std::atomic<float> VitesseKmh{ 0.f };
	std::atomic<float> RalentiRpm{ 900.f };
	std::atomic<float> LimiteRpm{ 7000.f };
	std::atomic<int32> Cylindres{ 4 };
	/** 1 : moteur allumé (quelqu'un conduit) ; 0 : coupé (voiture garée) */
	std::atomic<float> MoteurAllume{ 0.f };
	/** Échantillons calculés depuis le début et niveau du dernier paquet (moyenne quadratique, 0 à 1) : vérification que le son tourne */
	std::atomic<int64> Echantillons{ 0 };
	std::atomic<float> Niveau{ 0.f };
	/** Voix lues au dernier paquet (sons enregistrés) */
	std::atomic<int32> Voix{ 0 };
};

UCLASS(ClassGroup = (HotPoint))
class HOTPOINT_API UHotPointSonVoiture : public USynthComponent
{
	GENERATED_BODY()

public:
	UHotPointSonVoiture(const FObjectInitializer& ObjectInitializer);

	/** Le moteur de la voiture : nombre de cylindres, régimes de ralenti et du limiteur [tr/min] */
	void DefinirMoteur(int32 Cylindres, float RalentiRpm, float LimiteRpm);

	/** Son calculé seulement (repli et essais) : l'état à chaque image */
	void DefinirEtat(float Regime, float Charge, float Crissement, float VitesseKmh, bool bMoteurAllume);

	/**
	 * À chaque image, sur une machine qui a un écran (AHotPointVoiture::MettreAJourSon) : lit l'état répliqué de la voiture, décide
	 * des sons ponctuels (rapports, soupape, pets, portes, démarrage, calage), lit les touches du klaxon et de la sirène si cette
	 * machine conduit, démarre ou arrête le son selon la distance de celui qui écoute.
	 */
	void MettreAJour(float Delta);

	/** Un choc diffusé par le serveur (AHotPointVoiture::MulticastChoc) : point, normale (vers la voiture), vitesse du choc [km/h] */
	void Choc(const FVector& Point, const FVector& Normale, float VitesseChocKmh);

	/** Une autre banque que celle de la ligne de la voiture (circulation : CIRC_...) ; vide : celle de Data/SonsVoitures.csv */
	void DefinirBanque(const FString& NomBanque);
	/** Usure du moteur (0 neuf, 1 près de casser) : le moteur tousse de plus en plus (règle « moteur cassé » : signal avant la panne) */
	void DefinirUsure(float Usure01) { Usure = FMath::Clamp(Usure01, 0.f, 1.f); }

	/**
	 * Pour un véhicule qui n'est pas une AHotPointVoiture (circulation, S3) : ce composant posé sur lui, une banque (DefinirBanque,
	 * par exemple « CIRC_honda_beat »), et à chaque image son état (régime, charge, vitesse...) : le son démarre et s'arrête selon la
	 * distance de celui qui écoute, avec l'effet de passage et le détail réduit au loin. Rien sur un serveur dédié.
	 */
	void MettreAJourLibre(const FHotPointEtatSonVoiture& EtatVoulu, float Delta);

	// ---- klaxon et sirène (le serveur décide)

	/** Demande au serveur (ou décide, sur le serveur) : klaxon tenu, et la sirène si bChangeSirene ; refusé si ce n'est pas permis */
	void DemanderSignaux(bool bVeutKlaxon, EHotPointSirene VeutSirene, bool bChangeSirene = true);
	bool EstKlaxon() const { return bKlaxon; }
	EHotPointSirene GetSirene() const { return Sirene; }
	/** La règle du serveur : un policier (ou le pilote automatique) au volant d'une voiture de police, moteur en état */
	static bool SireneAutorisee(const AHotPointVoiture& Voiture);
	static FHotPointSurSirene OnSirene;
	/** Demandes refusées par le serveur (essais : client tricheur) */
	int32 GetRefus() const { return Refus; }

	// ---- lecture (essais)

	/** Échantillons calculés depuis le début (0 : le son ne tourne pas, par exemple sans carte son) */
	int64 GetEchantillons() const { return Parametres->Echantillons.load(std::memory_order_relaxed); }
	/** Niveau du dernier paquet calculé (moyenne quadratique, 0 à 1 ; 0 : silence) */
	float GetNiveau() const { return Parametres->Niveau.load(std::memory_order_relaxed); }
	int32 GetVoixActives() const { return Parametres->Voix.load(std::memory_order_relaxed); }
	/** La banque en service (vide : son calculé) */
	const FString& GetNomBanque() const { return NomBanqueEnService; }
	bool UtiliseBanque() const { return !NomBanqueEnService.IsEmpty(); }
	const FHotPointEtatSonVoiture& GetEtat() const { return EtatSon; }
	FName GetDernierChoc() const { return DernierChoc; }
	int32 GetChocsJoues() const { return ChocsJoues; }
	int32 GetEvenements() const { return EvenementsPousses; }
	UHotPointSonSignal* GetSignalSirene() const { return SignalSirene; }
	UHotPointSonSignal* GetSignalKlaxon() const { return SignalKlaxon; }

	/** Pour les essais et l'écoute hors du jeu (sans carte son) : le son calculé d'un moteur (repli) */
	static TArray<float> CalculerHorsJeu(int32 Cylindres, float RalentiRpm, float LimiteRpm, int32 TauxHz, float DureeS,
		TFunctionRef<void(float TempsS, float& Regime, float& Charge, float& Crissement, float& VitesseKmh, bool& bMoteur)> Etat);

	/**
	 * Pour les essais et l'écoute hors du jeu : le son enregistré de la voiture NomVoiture (ligne de Data/SonsVoitures.csv), TauxHz
	 * échantillons par seconde, DureeS secondes ; Scenario donne l'état et les sons ponctuels à chaque paquet (TempsS). Vide si la
	 * banque manque.
	 */
	static TArray<float> RendreHorsJeu(const FString& NomVoiture, int32 TauxHz, float DureeS,
		TFunctionRef<void(float TempsS, FHotPointEtatSonVoiture& Etat, TArray<FHotPointEvenementSon>& Evenements)> Scenario,
		int32* VoixMax = nullptr, TArray<float>* EcartsTransposition = nullptr);

	/** L'effet de passage : f'/f = (c + v_oreille·u) / (c + v_voiture·u), u de l'oreille vers la voiture (positions [cm], vitesses [cm/s]),
	 *  l'écart à 1 multiplié par Facteur */
	static float RapportDoppler(const FVector& Oreille, const FVector& VitesseOreille, const FVector& Voiture, const FVector& VitesseVoiture, float Facteur);

	/** Le genre du choc (famille de Data/SonsVoitures_Chocs.csv) d'après ce qui est touché : une voiture, le sol, un objet nommé */
	static const FHotPointFamilleChoc* FamilleChoc(const AActor* Touche, const UPrimitiveComponent* Composant, const FVector& Normale);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& InParams) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION(Server, Reliable)
	void ServeurSignaux(bool bVeutKlaxon, EHotPointSirene VeutSirene, bool bChangeSirene);
	void AppliquerSignaux(bool bVeutKlaxon, EHotPointSirene VeutSirene, bool bChangeSirene);
	void EnvoyerEnAttente();
	UFUNCTION()
	void OnRep_Signaux();

	void ChoisirBanque(AHotPointVoiture& V);
	void Demarrer();
	void Arreter();
	void Pousser(const FHotPointEvenementSon& Ev);
	void LireTouches(AHotPointVoiture& V);
	void MettreAJourSignaux(AHotPointVoiture& V, float Distance);
	float SolSous(AHotPointVoiture& V);

	TSharedRef<FHotPointSonParametres, ESPMode::ThreadSafe> Parametres;

	UPROPERTY(ReplicatedUsing = OnRep_Signaux)
	bool bKlaxon = false;
	UPROPERTY(ReplicatedUsing = OnRep_Signaux)
	EHotPointSirene Sirene = EHotPointSirene::Eteinte;

	UPROPERTY(Transient)
	TObjectPtr<UHotPointSonSignal> SignalKlaxon;
	UPROPERTY(Transient)
	TObjectPtr<UHotPointSonSignal> SignalSirene;
	/** La sirène du pack de police IA (MotifA ou MotifB) : un composant audio attaché à la voiture, avec l'atténuation du pack */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> AudioMotif;
	EHotPointSirene MotifJoue = EHotPointSirene::Eteinte;
	/** L'atténuation des débris des gros chocs (celle du son de la voiture) */
	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> AttenuationDebris;

	// la voix en service
	FString BanqueImposee;
	FString NomBanqueVoulue;
	FString NomBanqueEnService;
	FHotPointLigneSonVoiture LigneEnService;
	FHotPointBanqueSonPtr Banque;
	FHotPointBanqueSonPtr Commun;
	TSharedPtr<FHotPointMixeurSonVoiture, ESPMode::ThreadSafe> Mixeur;
	double ProchainChoixS = 0.0;

	// l'état
	FHotPointEtatSonVoiture EtatSon;
	/** Les sons ponctuels décidés à cette image : envoyés au mélangeur en service après le choix marche / arrêt (un mélangeur neuf les reçoit) */
	TArray<FHotPointEvenementSon> EnAttente;
	/** Le mélangeur est lu par le fil du son (CreateSoundGenerator) et remplacé par le fil du jeu (Demarrer) */
	FCriticalSection VerrouMixeur;
	double DemarreS = -100.0;
	bool bJoue = false;
	bool bEnregistre = false;
	double DernierEvenementS = -100.0;
	float ChargePrecedente = 0.f;
	float ChargeIlYA = 0.f;
	double TempsChargeBasse = -100.0;
	int32 RapportPrecedent = 0;
	bool bMoteurPrecedent = false;
	bool bCassePrecedent = false;
	bool bNitroPrecedent = false;
	TWeakObjectPtr<AActor> ConducteurPrecedent;
	bool bConducteurConnu = false;
	double FinPets = -100.0;
	float VitessePrecedente = 0.f;
	float Deceleration = 0.f;
	FVector OreillePrecedente = FVector::ZeroVector;
	FVector VitesseOreille = FVector::ZeroVector;
	bool bOreilleConnue = false;
	float Usure = 0.f;
	double ProchainSolS = 0.0;
	uint8 SolMemorise = 0;
	TWeakObjectPtr<AHotPointCiel> Ciel;
	double ProchainCielS = 0.0;
	double ProchainEssuieS = 0.0;
	double ProchainClignotantS = 0.0;
	bool bEssuieMonte = true;
	bool bClignotantAllume = true;
	FName DernierChoc;
	double DernierPleinChocS = -100.0;
	int32 ChocsJoues = 0;
	int32 EvenementsPousses = 0;
	uint32 Graine = 0x9E3779B9u;

	// les touches (machine du conducteur) et la règle du serveur
	bool bToucheKlaxon = false;
	bool bToucheSirene = false;
	bool bToucheVoix = false;
	bool bTouchePolice = false;
	int32 Refus = 0;
	double FenetreDemandesS = 0.0;
	int32 DemandesDansFenetre = 0;
};

/** L'état d'un son de signal (klaxon, sirène), écrit par le fil du jeu, lu par le fil du son */
struct FHotPointSignalParametres
{
	std::atomic<bool> bKlaxon{ false };
	std::atomic<int32> Sirene{ 0 };
	std::atomic<int32> TypeKlaxon{ 0 };
	std::atomic<float> Doppler{ 1.f };
	std::atomic<int64> Echantillons{ 0 };
	std::atomic<float> Niveau{ 0.f };
};

/** Le klaxon ou la sirène d'une voiture : son propre son, qui porte plus loin que le moteur (sirène : 600 m, derrière les murs) */
UCLASS(ClassGroup = (HotPoint))
class HOTPOINT_API UHotPointSonSignal : public USynthComponent
{
	GENERATED_BODY()

public:
	UHotPointSonSignal(const FObjectInitializer& ObjectInitializer);

	/** bSirene : la sirène (deux-tons, hurlement, yelp quand on klaxonne sirène allumée) ; sinon le klaxon. PorteeM : où il s'éteint */
	void Preparer(bool bSirene, FHotPointBanqueSonPtr Commun, const FHotPointReglagesSonVoiture& Reglages, float PorteeM, int32 TypeKlaxon);
	void Definir(bool bKlaxonTenu, EHotPointSirene Sirene, float Doppler);
	bool EstSirene() const { return bEstSirene; }
	int64 GetEchantillons() const { return P->Echantillons.load(std::memory_order_relaxed); }
	float GetNiveau() const { return P->Niveau.load(std::memory_order_relaxed); }

	/** Hors du jeu (essais, écoute) : DureeS secondes du signal ; Etat donne à chaque instant klaxon tenu et sirène */
	static TArray<float> RendreHorsJeu(bool bSirene, FHotPointBanqueSonPtr Commun, const FHotPointReglagesSonVoiture& Reglages,
		int32 TypeKlaxon, int32 TauxHz, float DureeS, TFunctionRef<void(float TempsS, bool& bKlaxon, EHotPointSirene& Sirene)> Etat, float Doppler = 1.f);

protected:
	virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& InParams) override;

private:
	TSharedRef<FHotPointSignalParametres, ESPMode::ThreadSafe> P;
	FHotPointBanqueSonPtr Commun;
	FHotPointReglagesSonVoiture Reglages;
	bool bEstSirene = false;
};
