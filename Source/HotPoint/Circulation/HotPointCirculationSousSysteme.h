// TM4 — circulation civile : le sous-système du monde (fiche TASKS/TM4-circulation.md).
//
// Sur toutes les machines : lit les CSV et construit le réseau de voies (le même partout), charge les modèles (sauf serveur dédié).
// Sur le serveur seulement (le serveur décide) :
//   - apparition et retrait autour des joueurs (« population ambiante » de GTA : hors de la vue, jamais sous les yeux ; densité par
//     joueur et plafond du serveur, CirculationReglages.csv) ;
//   - les obstacles du monde (voitures et personnages des joueurs, policiers, épaves) et les coups de feu (événement OnCrime) donnés
//     à la simulation (FHotPointCirculationSimulation) ;
//   - choc : une voiture de joueur va toucher une voiture de la circulation dans moins de 0,35 s : celle-ci passe en physique (sa vraie
//     masse) avant le contact ; ses pneus sont refaits par des forces (adhérence du sol : les 38 sols du pack ; pluie de HotPointCiel) ;
//     elle s'arrête, feux de détresse, klaxon ; elle revient sur sa voie quand plus personne n'est près, ou est retirée hors de la vue ;
//   - l'état envoyé aux clients (seulement quand leur prédiction dériverait), et les mesures de coût (temps serveur par image).
// Il ne marche que sur la carte du plan (Graphe_VilleNeuve.json : « carte » = L_VilleNeuve), ou quand un essai le force.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Circulation/HotPointCirculationDonnees.h"
#include "Circulation/HotPointCirculationReseau.h"
#include "Circulation/HotPointCirculationSimulation.h"
#include "Circulation/HotPointVoitureCirculation.h"
#include "Circulation/HotPointCirculationHorloge.h"
#include "HotPointCirculationSousSysteme.generated.h"

class AHotPointVoitureCirculation;
class UPhysicalMaterial;
class UStaticMesh;
class USoundBase;
struct FHotPointCrime;

/** Un choc entre une voiture de joueur et une voiture de la circulation (serveur) */
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurChocCirculation, AActor* /*VoitureCirculation*/, AActor* /*VoitureJoueur*/);

/** Un joueur vu par la circulation : où il est et où il regarde */
struct FHotPointCircJoueur
{
	FVector Lieu = FVector::ZeroVector;
	FVector Regard = FVector::ForwardVector;
};

UCLASS()
class HOTPOINT_API UHotPointCirculationSousSysteme : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointCirculationSousSysteme* Get(const UObject* Contexte);

	// ---- USubsystem / FTickableGameObject
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Données lues et réseau construit */
	bool EstPret() const { return bPret; }
	const FHotPointCirculationReseau& GetReseau() const { return Reseau; }
	const FHotPointCircDonnees& GetDonnees() const { return Donnees; }
	FHotPointCirculationSimulation& GetSimulation() { return Simulation; }
	const FString& GetErreur() const { return Erreur; }

	// ---- essais et outils (serveur)
	/** Construit tout depuis Data/ même si la carte n'est pas celle du plan (essais) ; JsonRemplacant : un autre plan (essais sur sol plat) */
	bool Forcer(const FString& JsonRemplacant = FString());
	/** Circulation en service, densité par joueur et plafond (0 et 0 : plus d'apparition) */
	void DefinirActif(bool bActif) { bActifManuel = bActif; }
	void DefinirDensite(int32 ParJoueur, int32 Plafond) { VoituresParJoueur = ParJoueur; PlafondServeur = Plafond; }
	/** Joueurs fictifs (essai de charge sans 14 clients) : remplacent les vrais pour l'apparition ; vide : les vrais */
	void DefinirJoueursFictifs(const TArray<FHotPointCircJoueur>& Joueurs) { JoueursFictifs = Joueurs; }
	/** Une voiture sur cette voie, à cette abscisse et cette vitesse [cm/s] (Modele < 0 : tiré au hasard) ; renvoie son agent */
	int32 Apparaitre(int32 Voie, float S, float V, int32 Modele = -1);
	void Retirer(int32 Agent);
	AHotPointVoitureCirculation* GetVoiture(int32 Agent) const;
	/** Un coup de feu ici (le serveur l'apprend par OnCrime ; les essais peuvent l'appeler) */
	void SignalerTir(const FVector& Lieu) { Tirs.Add(Lieu); }
	/** Voiture d'urgence : sirène allumée (propriété du CSV) ou police au pilote automatique (gyrophares de la police IA d'essai) */
	bool EstUrgence(const AActor* Voiture) const;

	// ---- pour les voitures
	UStaticMesh* ChargerModele(int32 Modele);
	UStaticMesh* ChargerRoue(int32 Modele);
	USoundBase* GetSonKlaxon();
	bool EstLaNuit() const { return bNuit; }
	/** L'heure du serveur pour les voitures : la sienne sur le serveur ; chez un client, au présent (+ demi aller-retour) et lissée */
	double Horloge() const;
	/** Client : le décalage d'horloge mesuré par l'échange de Cristian (AHotPointCirculationHorloge) ; faux s'il n'est pas encore connu */
	bool MesureHorloge(double& Decalage, double& AllerRetour) const { return MonHorloge.IsValid() && MonHorloge->DecalageConnu(Decalage, AllerRetour); }
	UPhysicalMaterial* GetMatiereCaisse() const { return MatiereCaisse; }
	/** Les caisses de A et B (centre, sens, vitesse, demi-dimensions) vont-elles se toucher d'ici TTC [s] ? (rectangles gonflés de 15 cm) */
	static bool ChocAVenir(const FVector& CentreA, const FVector& AvantA, const FVector& VitesseA, const FVector& DemiA,
		const FVector& CentreB, const FVector& AvantB, const FVector& VitesseB, const FVector& DemiB, float TTC);
	/** Une voiture de joueur a touché la voiture de cet agent sans que le choc ait été prévu (serveur) */
	void ChocImprevu(int32 Agent, AActor* VoitureJoueur);
	/** 27/12, serveur : quelqu'un ouvre sa portière : elle freine et ne repart pas pendant DureeS */
	void Retenir(int32 Agent, float DureeS);
	/**
	 * 27/12, serveur : la voiture de la circulation devient une vraie voiture (même modèle, même couleur, même vitesse), son conducteur en
	 * sort (tout de suite, ou une fois arrêtée s'il est blessé : BlessureCible) et prend peur d'Auteur. Nulle si c'est impossible.
	 */
	class AHotPointVoiture* ServeurVider(AHotPointVoitureCirculation* V, AActor* Auteur, float Blessure = 0.f);
	/** Diffusé sur le serveur à chaque choc avec une voiture de joueur */
	FHotPointSurChocCirculation OnChocCirculation;
	/** Le sol touché par le rayon d'une voiture (serveur : son adhérence) */
	void NoterSol(int32 Agent, const UPhysicalMaterial* Matiere);

	// ---- mesures (essais, HotPoint.TM4.Charge)
	double TempsMoyenMs = 0.0, TempsMaxMs = 0.0;
	int64 NbImagesMesurees = 0;
	int32 NbApparitions = 0, NbRetraits = 0, NbPassagesPhysique = 0, NbRetoursVoie = 0, NbAccidents = 0, NbEnvois = 0;
	int32 NbPhysiqueMax = 0;
	int32 NbChocsImprevus = 0;
	void RemettreMesures();
	int32 NbVoitures() const { return Simulation.NbActifs(); }
	/** Les feux de la carte qui montrent la phase (machines avec écran) ; nul ailleurs */
	class AHotPointFeuxCirculation* GetFeux() const { return Feux; }

private:
	bool bPret = false;
	bool bServeur = false;
	bool bActifManuel = true;
	bool bNuit = false;
	FString Erreur;
	FHotPointCircDonnees Donnees;
	FHotPointCirculationReseau Reseau;
	FHotPointCircParams Params;
	FHotPointCirculationSimulation Simulation;
	int32 VoituresParJoueur = 12;
	int32 PlafondServeur = 96;
	FRandomStream Hasard;
	double HorlogeLissee = 0.0;
	double TempsMondeHorloge = 0.0;
	bool bHorlogeConnue = false;
	/** Serveur : une horloge par joueur distant ; client : la sienne (répliquée à lui seul) */
	UPROPERTY(Transient) TArray<TObjectPtr<AHotPointCirculationHorloge>> Horloges;
	TWeakObjectPtr<AHotPointCirculationHorloge> MonHorloge;
	double ProchainesHorloges = 0.0;
	void GererHorloges(UWorld* W);
	/** Les obstacles de l'image en cours (apparition, retour sur la voie) */
	TArray<FHotPointCircObstacle> ObstaclesImage;
	TArray<FHotPointCircJoueur> JoueursFictifs;
	int32 ProchaineGraine = 1;
	float CreditApparitions = 0.f;
	double ProchaineMeteo = 0.0;
	float Mouille = 0.f;

	UPROPERTY(Transient) TArray<TObjectPtr<AHotPointVoitureCirculation>> Voitures;   // par agent
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> Modeles;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> ModelesRoues;
	UPROPERTY(Transient) TObjectPtr<UPhysicalMaterial> MatiereCaisse;
	UPROPERTY(Transient) TObjectPtr<USoundBase> SonKlaxon;
	UPROPERTY(Transient) TObjectPtr<class AHotPointFeuxCirculation> Feux;
	double ProchainsFeux = 0.0;
	bool bSonKlaxonCherche = false;

	/** Par agent : temps hors de la vue de tous, temps en physique, temps sans joueur près, dernier état envoyé */
	struct FSuivi
	{
		float HorsVue = 0.f;
		float EnPhysique = 0.f;
		float SansJoueur = 0.f;
		float Retournee = 0.f;
		float ApresChoc = 0.f;
		FHotPointEtatCirculation Envoye;
		bool bEnvoye = false;
		double DernierEnvoi = 0.0;
		int32 SolSurface = INDEX_NONE;
	};
	TArray<FSuivi> Suivis;
	TArray<FVector> Tirs;
	/** Un conducteur touché par une balle, encore dans sa voiture qui ralentit */
	struct FBlesse { TWeakObjectPtr<class AHotPointVoiture> Voiture; TWeakObjectPtr<AActor> Auteur; float Degats = 0.f; double Depuis = 0.0; };
	TArray<FBlesse> Blesses;
	void SortirConducteur(class AHotPointVoiture* V, AActor* Auteur, float Blessure);
	/** Points d'apparition : tous les 25 m des voies d'apparition, rangés par case de 100 m */
	struct FPointApparition { int32 Voie; float S; FVector Lieu; float Poids; };
	TArray<FPointApparition> PointsApparition;
	TMap<FIntPoint, TArray<int32>> CasesApparition;
	FDelegateHandle AbonnementCrime;
	TWeakObjectPtr<AActor> Ciel;

	bool Construire(const FString& JsonRemplacant);
	void PreparerApparitions();
	void ListerJoueurs(TArray<FHotPointCircJoueur>& Joueurs) const;
	void ListerObstacles(TArray<FHotPointCircObstacle>& Obstacles) const;
	void GererApparitions(float Dt, const TArray<FHotPointCircJoueur>& Joueurs);
	void GererPhysique(float Dt, const TArray<FHotPointCircJoueur>& Joueurs);
	void MettreEnPhysique(int32 Agent, const FVector& Vitesse, AActor* VoitureJoueur);
	void PoserEtEnvoyer(double Maintenant);
	void LireMeteo(double Maintenant);
	bool EstVue(const FVector& Lieu, const TArray<FHotPointCircJoueur>& Joueurs, float DistanceVue) const;
	void SurCrime(const FHotPointCrime& Crime);
	double MaintenantServeur() const;
};
