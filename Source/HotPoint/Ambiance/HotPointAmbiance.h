// Le son de la ville (S12 ambiances, fiche TASKS/TS-ambiances.md) : sur chaque machine qui a un joueur, les fonds du quartier où
// l'on se trouve, selon l'heure et la météo du ciel (AHotPointCiel, décidés par le serveur et répliqués), les sons de la carte
// (mer, port, fleuve, autoroute, stades, chantiers, église), des sons isolés au loin, l'intérieur des bâtiments, l'écho des
// ruelles, des ponts et des tunnels, et le silence qui suit un coup de feu.
//
// Le serveur ne fait rien de plus : l'heure et la météo sont déjà répliquées par le ciel, la position est celle de l'auditeur
// local ; aucun octet réseau, aucun appel du client (rien à tricher). Rien n'est créé sur un serveur dédié.
// Réglages : Data/Ambiances.csv (couches), Data/Ambiances_Reglages.csv, Data/Ambiances_Echo.csv, Data/Ambiances_Interieurs.csv,
// Data/Ambiances_Sons.csv (sonie mesurée de chaque son : Tools/ambiances/preparer_sons.py). Carte : Data/VilleNeuve.
// Console : HotPoint.Ambiance.Etat (ce qu'on entend), HotPoint.Ambiance.Volume <dB>, HotPoint.Ambiance.Actif 0/1.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Ambiance/HotPointAmbianceDonnees.h"
#include "HotPointAmbiance.generated.h"

class AHotPointCiel;
class UAudioComponent;
class UReverbEffect;
class USoundAttenuation;
class USoundBase;
struct FStreamableHandle;

DECLARE_LOG_CATEGORY_EXTERN(LogHotPointAmbiance, Log, All);

/** Une couche en train de vivre sur cette machine */
USTRUCT()
struct FHotPointCoucheVivante
{
	GENERATED_BODY()

	int32 Index = INDEX_NONE;                 // dans Couches
	TArray<FSoftObjectPath> Chemins;
	TArray<float> Corrections;                // gain linéaire de sonie de chaque son (cible / mesurée)
	UPROPERTY() TArray<TObjectPtr<USoundBase>> Sons;
	UPROPERTY() TObjectPtr<UAudioComponent> Composant;              // LIT, POINT
	UPROPERTY() TObjectPtr<USoundAttenuation> Attenuation;          // POINT, PONCTUEL, CLOCHE
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Ponctuels;      // sons isolés en cours
	int32 SonChoisi = INDEX_NONE;
	float GainVise = 0.f;
	float GainActuel = 0.f;
	float FiltreHz = 20000.f;
	double Prochain = 0.0;
	int32 DernierSon = INDEX_NONE;
	FVector Lieu = FVector::ZeroVector;       // POINT : où est la source
	float DistanceSource = 0.f;               // cm
};

UCLASS()
class HOTPOINT_API UHotPointAmbiance : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointAmbiance* Get(const UObject* Contexte);

	/** Un bruit fort entendu sur cette machine (coup de feu, explosion, gros choc) : autour du lieu, les oiseaux, la foule et
	 *  les enfants se taisent un moment (couches « reaction », comme la faune de Red Dead Redemption 2 ou Far Cry). À appeler là
	 *  où le son est joué (chez le client) ; sans effet sur un serveur dédié. */
	static void SignalerBruitFort(const UObject* Contexte, const FVector& Lieu, float Force = 1.f);

	// ---- USubsystem / FTickableGameObject
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- essais et outils
	/** Lit les données et démarre (sur n'importe quelle carte : essais). DossierData : vide = <projet>/Data */
	bool Activer(const FString& DossierData = FString());
	void Desactiver();
	/** Essais : attend la fin du chargement des sons (30 s au plus) */
	void AttendreChargement();
	bool EstActif() const { return bActif; }
	const FString& GetErreur() const { return Erreur; }
	/** Essais : l'auditeur est là (sinon : l'auditeur du joueur local) ; ZeroVector + bAucune = rendre la main */
	void ForcerEcoute(const FVector& Lieu, bool bAucune = false);
	/** Essais sans ciel : heure et météo imposées (Pluie, Eclairs, Nuages, Brume, Soleil) ; Heure < 0 = rendre la main au ciel */
	void ForcerTemps(float Heure, float Pluie = 0.f, float Eclairs = 0.f, float Nuages = 0.f, float Brume = 0.f, float Soleil = 1.f);
	/** Fait tout le travail d'une mise à jour (temps écoulé Dt) */
	void MettreAJour(float Dt);
	/** Seulement le calcul (sans son) pour un lieu : pour la mesure de charge à 14 auditeurs */
	void CalculerPour(const FVector& Lieu, HotPointAmbiance::FEtat& Etat) const;

	const HotPointAmbiance::FEtat& GetEtat() const { return Etat; }
	const HotPointAmbiance::FCarte& GetCarte() const { return Carte; }
	const TArray<HotPointAmbiance::FCouche>& GetCouches() const { return Couches; }
	const HotPointAmbiance::FReglages& GetReglages() const { return Reglages; }
	float GetGainVise(FName Couche) const;
	float GetGainActuel(FName Couche) const;
	/** Coupe-haut appliqué à la couche (Hz ; 20 000 = aucun) */
	float GetFiltre(FName Couche) const;
	bool EstEnTrainDeJouer(FName Couche) const;
	int32 NombreVoix() const;
	FName GetEcho() const { return EchoActuel; }
	int32 NombreTonnerres() const { return TonnerresJoues; }
	int32 NombreCoupsCloche() const { return CoupsJoues; }
	int32 NombrePonctuels() const { return PonctuelsJoues; }
	double GetDureeMoyenneMs() const { return Mesures > 0 ? DureeTotaleMs / Mesures : 0.0; }
	double GetDureeMaxMs() const { return DureeMaxMs; }
	/** Les sons d'une couche sont-ils chargés ? */
	bool SonsCharges(FName Couche) const;
	/** Texte de HotPoint.Ambiance.Etat */
	FString Decrire() const;
	/** Essais : déclenche tout de suite un éclair vu (le tonnerre suit après sa distance) */
	void SimulerEclair(float DistanceM);
	/** Essais : remet à zéro les mesures de coût */
	void RemettreMesures();

	static float VolumeConsole;              // HotPoint.Ambiance.Volume (dB)

protected:
	bool bActif = false;
	FString Erreur;
	HotPointAmbiance::FReglages Reglages;
	HotPointAmbiance::FCarte Carte;
	TArray<HotPointAmbiance::FCouche> Couches;
	TMap<FName, HotPointAmbiance::FEcho> Echos;
	TMap<FName, HotPointAmbiance::FInterieur> Interieurs;
	TMap<FName, FString> DossiersSons;
	TMap<FName, float> Sonies;
	UPROPERTY() TArray<FHotPointCoucheVivante> Vivantes;
	UPROPERTY() TMap<FName, TObjectPtr<UReverbEffect>> Effets;
	UPROPERTY() TObjectPtr<USoundAttenuation> AttenuationTonnerre;
	TSharedPtr<FStreamableHandle> Chargement;
	TWeakObjectPtr<AHotPointCiel> Ciel;
	double ProchaineRechercheCiel = 0.0;

	HotPointAmbiance::FEtat Etat;
	FVector Ecoute = FVector::ZeroVector;
	bool bEcouteForcee = false;
	bool bSilence = false;
	float HeureForcee = -1.f;
	HotPointAmbiance::FEtat TempsForce;
	double Horloge = 0.0;                     // secondes depuis l'activation
	float Accumule = 0.f;
	float AccumuleSondes = 0.f;
	FName EchoActuel = NAME_None;
	FName EchoCandidat = NAME_None;
	double EchoCandidatDepuis = 0.0;
	float SondeHaut = -1.f;
	float SondesH[8] = { -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f };
	struct FBruit { FVector Lieu; double Quand; float Force; };
	TArray<FBruit> Bruits;
	struct FTonnerre { double Quand; float DistanceM; };
	TArray<FTonnerre> Tonnerres;
	bool bEclairPrecedent = false;
	double ProchainEclairSimule = 0.0;
	int32 HeureCloche = -1;
	int32 CoupsRestants = 0;
	double ProchainCoup = 0.0;
	int32 TonnerresJoues = 0;
	int32 CoupsJoues = 0;
	int32 PonctuelsJoues = 0;
	double DureeTotaleMs = 0.0;
	double DureeMaxMs = 0.0;
	int32 Mesures = 0;
	FRandomStream Hasard;

	FString CheminDuSon(const FString& Nom) const;
	void TrouverCiel();
	const HotPointAmbiance::FInterieur* TrouverInterieur(const HotPointAmbiance::FBatiment& B) const;
	/** Un composant de son prêt à jouer (pas démarré) ; Lieu nul : 2D */
	UAudioComponent* Creer(USoundBase* Son, const FVector* Lieu, USoundAttenuation* Attenuation, float Priorite, bool bJetable);
	/** Peut-on démarrer une boucle de ce gain sans dépasser MaxVoix ? (la plus faible cède si elle est moins forte) */
	bool PlaceDeVoix(float Gain);
	void PreparerCouches();
	void Lire(HotPointAmbiance::FEtat& E, const FVector& Lieu, bool bTemps) const;
	void LireTemps(HotPointAmbiance::FEtat& E) const;
	bool TrouverEcoute(FVector& Lieu) const;
	FVector SourcePlusProche(const HotPointAmbiance::FCouche& C, const FVector& Depuis, bool& bTrouve) const;
	USoundAttenuation* FaireAttenuation(float PleinM, float MaxM, float AiguesLoinHz, float EtalementCm);
	void MettreAJourCouche(FHotPointCoucheVivante& V, float Dt, float Lissage);
	void JouerPonctuel(FHotPointCoucheVivante& V, const FVector& Lieu, float Gain, float FiltreHz);
	void MettreAJourTonnerre(float Dt);
	void MettreAJourCloche();
	void MettreAJourEcho();
	void Sonder();
	float FacteurReaction(const FVector& Lieu) const;
	float FiltreDeLaCouche(const HotPointAmbiance::FCouche& C) const;
	void LimiterVoix();
};
