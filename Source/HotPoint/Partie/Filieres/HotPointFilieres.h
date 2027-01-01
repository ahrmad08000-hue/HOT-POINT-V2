// Sortir à tout moment (T79 à T81, T83 ; règles : Docs/GDD-COMPLET/14 ; décisions : TASKS/T79-sortie-a-tout-moment.md). Le serveur décide de tout.
//   - Le FOURGON : un voleur appelle (10 s) ; un vrai véhicule vient par les rues jusqu'à un lieu calme loin de la police, attend 60 s au
//     plus, prend 4 passagers et fuit sur 350 m. Arrêté (moteur cassé, saisi) : tous dehors avec leurs sacs. Passé : ils sortent de la partie.
//   - La NAVETTE : le même véhicule, à heures fixes, aux points EXTRACTION de la carte ; 30 s à l'arrêt ; partie, on ne l'arrête plus.
//   - Les sacs lancés (G) contre le véhicule arrêté partent avec lui ; leur voleur reste.
//   - La commission est prise sur les dollars de toute sortie (UHotPointExtractionPartie::Prelevement).
// Allumé quand Data/Partie/Extraction.csv `facon` vaut FILIERES. Conduite : FHotPointVolantRoute. Passagers : UHotPointConduitePack.
// Côté joueur (touches, invites) : UHotPointSortieJoueur.

#pragma once

#include "CoreMinimal.h"
#include "Partie/HotPointPartieTypes.h"
#include "Sac/HotPointSacContenu.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointFilieres.generated.h"

class AHotPointVoiture;
class APawn;
class APlayerState;
struct FHotPointVolantRoute;

namespace HotPointFilieres
{
	/** Data/Partie/Extraction.csv */
	float Reglage(const TCHAR* Nom, float ParDefaut);
	/** La commission du réseau à cette heure de partie [%] */
	int32 CommissionPct(float HeureS);
	/** … pour ce voleur (T13 : Marchand) */
	int32 CommissionPour(const AActor* Voleur, float HeureS);
	/** Navette n° Quai (0, 1, 2…) : son prochain passage à partir de cette heure [s] ; < 0 : plus aucun */
	float ProchaineNavette(int32 Quai, float HeureS);

	struct FLieu
	{
		FName Nom;
		FVector Lieu = FVector::ZeroVector;
	};
	/** Data/Partie/AiresRDV.csv, SortiesVille.csv [cm] */
	TArray<FLieu> LireLieux(const TCHAR* Fichier);
	/** Le rendez-vous : le plus proche d'Ici, à plus de LoinCm de toute force, à MaxCm au plus ; sinon le plus proche permis ; INDEX_NONE : aucun */
	int32 ChoisirLieu(const TArray<FLieu>& Lieux, const FVector& Ici, const TArray<FVector>& Forces, const TSet<int32>& Interdits, double LoinCm, double MaxCm);
}

/** Où en est un véhicule du passeur */
enum class EHotPointPhaseFiliere : uint8
{
	/** Le voleur est au téléphone */
	Appel,
	/** Le serveur lui cherche une rue de départ, hors de vue */
	Depart,
	/** Il roule vers le rendez-vous */
	Route,
	/** Il attend, portes ouvertes */
	Attente,
	/** Il fuit avec quelqu'un ou un sac à bord : la police peut encore l'arrêter */
	Fuite,
	/** Plus rien ne se joue : il s'en va, puis disparaît hors de vue */
	Loin
};

struct FHotPointVehiculePasseur
{
	EHotPointPhaseFiliere Phase = EHotPointPhaseFiliere::Appel;
	/** Navette : le numéro du point ; fourgon : INDEX_NONE */
	int32 Quai = INDEX_NONE;
	/** Fourgon : le groupe qui l'a appelé, et celui qui a appelé */
	int32 Groupe = 0;
	TWeakObjectPtr<APlayerState> Appelant;
	/** Fourgon : le rendez-vous (AiresRDV.csv) */
	int32 Aire = INDEX_NONE;
	FVector Lieu = FVector::ZeroVector;
	TWeakObjectPtr<AHotPointVoiture> Voiture;
	TSharedPtr<FHotPointVolantRoute> Volant;
	/** Depuis quand il est dans cette phase [s de jeu] */
	double Depuis = 0.0;
	/** Il quittera l'arrêt à [s de jeu] ; tout le groupe est à bord depuis */
	double RepartA = 0.0;
	double CompletDepuis = -1.0;
	bool bChange = false;
	bool bVibre = false;
	int32 Reprises = 0;
	double Klaxon = -1.0;
	/** Départ : le meilleur essai pour l'instant */
	int32 Essais = 0;
	FVector DepartLieu = FVector::ZeroVector;
	float DepartLacet = 0.f;
	float DepartEcart = TNumericLimits<float>::Max();
	/** Heure serveur minimale d’ouverture du fourgon. Les raccourcis ne réduisent pas le préavis. */
	double OuvertureMin = 0.0;

	struct FPassager
	{
		TWeakObjectPtr<APlayerState> Joueur;
		TWeakObjectPtr<APawn> Corps;
	};
	TArray<FPassager> Passagers;
	struct FSac
	{
		TWeakObjectPtr<APlayerState> Joueur;
		FHotPointContenuSac Contenu;
	};
	TArray<FSac> Sacs;

	/** Fuite : vers où, le chemin fait [cm], sa dernière place, depuis quand il n'avance plus [s] */
	FVector Fuite = FVector::ZeroVector;
	float FaitCm = 0.f;
	FVector Derniere = FVector::ZeroVector;
	float ImmobileS = 0.f;
};

/** Ce que son téléphone dit à un voleur (envoyé à lui seul) */
USTRUCT()
struct FHotPointTelephone
{
	GENERATED_BODY()

	/** 0 : rien ; 1 : il appelle ; 2 : le fourgon roule ; 3 : il attend ; 4 : il fuit ; 5 : il est à bord d'une navette ou d'un fourgon arrêté */
	UPROPERTY()
	uint8 Etat = 0;
	UPROPERTY()
	FVector_NetQuantize Lieu = FVector::ZeroVector;
	/** Heure de partie [s] : fin de l'appel, arrivée prévue, ou départ */
	UPROPERTY()
	int32 HeureS = 0;
	/** Il peut rappeler à partir de cette heure de partie [s] */
	UPROPERTY()
	int32 RappelS = 0;
	/** « Change de coin » est encore possible */
	UPROPERTY()
	bool bChange = false;
	/** Fuite : le chemin fait [%] */
	UPROPERTY()
	uint8 FaitPct = 0;
	/** Une force de l'ordre voit le véhicule qu'il veut prendre : la montée attend */
	UPROPERTY()
	bool bPause = false;

	bool operator==(const FHotPointTelephone& O) const
	{
		return Etat == O.Etat && Lieu.Equals(O.Lieu, 1.0) && FMath::Abs(HeureS - O.HeureS) <= 1 && RappelS == O.RappelS && bChange == O.bChange && FaitPct == O.FaitPct && bPause == O.bPause;
	}
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurVehiculePasseur, const FHotPointVehiculePasseur&, EHotPointPhaseFiliere /*Avant*/);

UCLASS()
class HOTPOINT_API UHotPointFilieres : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointFilieres* Get(const UObject* Contexte);
	/** Essais : forcer allumé ou éteint (non fixé : la table décide) */
	static void ForcerActives(TOptional<bool> Valeur);
	static bool EstActif();

	// ---- Demandes d'un voleur (serveur) ----

	/** T tenue 2 s : appeler ; ou, un fourgon en route, le faire changer de coin (une fois). Faux et la raison si refusé */
	bool ServeurAppeler(APlayerState* Voleur, FString* Raison = nullptr);
	/** E tenue (V) ou lâchée (nul) contre un véhicule du passeur : le serveur compte les 2 s */
	void ServeurTenir(APlayerState* Voleur, AHotPointVoiture* V);
	/** Descendre d'un véhicule encore à l'arrêt */
	bool ServeurDescendre(APlayerState* Voleur);

	// ---- Lecture (serveur) ----

	const TArray<TSharedPtr<FHotPointVehiculePasseur>>& GetVehicules() const { return Vehicules; }
	const FHotPointVehiculePasseur* FourgonDe(int32 Groupe) const;
	/** Une force de l'ordre debout voit ce lieu à moins de pause_forces_m */
	bool ForceEnVue(const FVector& Lieu, const AActor* Vehicule) const;

	/** Serveur : un véhicule change de phase */
	FHotPointSurVehiculePasseur OnPhase;

	// ---- Essais ----
	void DefinirLieux(TArray<HotPointFilieres::FLieu> NouvellesAires, TArray<HotPointFilieres::FLieu> NouvellesFuites);
	void DefinirGraine(int32 Graine) { Hasard.Initialize(Graine); }
	/** Sans conduite ni voiture (essais des règles) : la route prend ce temps [s] ; < 0 : vraie conduite */
	float RouteSimuleeS = -1.f;
	/** Fait avancer les règles (chaque image ; les essais l'appellent) */
	void Avancer(float Dt);
	/** Essais des règles sans voiture : ce joueur est à bord */
	bool AsseoirPourEssai(APlayerState* Voleur);
	void ArreterPourEssai(int32 Groupe);
	/** Essais sans rues : ce véhicule attend là pour ce groupe */
	void PoserPourEssai(AHotPointVoiture* V, int32 Groupe);

	//~ Begin UTickableWorldSubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~ End

private:
	using FVehicule = FHotPointVehiculePasseur;
	struct FTenue
	{
		TWeakObjectPtr<AHotPointVoiture> Voiture;
		float FaitS = 0.f;
		bool bPause = false;
	};

	bool EstServeur() const;
	double Temps() const;
	void Changer(FVehicule& F, EHotPointPhaseFiliere Phase);
	void AvancerVehicule(FVehicule& F, float Dt);
	void AvancerAppel(FVehicule& F);
	void ChercherDepart(FVehicule& F);
	void AvancerRoute(FVehicule& F, float Dt);
	void AvancerAttente(FVehicule& F, float Dt);
	void AvancerFuite(FVehicule& F, float Dt);
	void AvancerLoin(FVehicule& F, float Dt);
	void AvancerTenues(float Dt);
	void PrendreSacs(FVehicule& F);
	void LancerNavettes(float Heure);
	bool ChoisirAire(FVehicule& F, const FVector& Pres);
	void Partir(FVehicule& F);
	bool Asseoir(FVehicule& F, APlayerState* Voleur);
	void Retirer(FVehicule& F, int32 Passager, bool bSonne);
	/** Arrêté par la police : passagers et sacs dehors, une seule fois */
	void Vider(FVehicule& F, const TCHAR* Pourquoi);
	/** Passé : passagers et sacs comptés, une seule fois */
	void Reussir(FVehicule& F);
	/** Le fourgon n'est pas venu : le groupe peut rappeler (tout de suite si ce n'est pas sa faute) */
	void Perdre(FVehicule& F, const TCHAR* Pourquoi, bool bPenalite);
	/** Le recherché à bord que la police voit dans ce véhicule */
	void MontrerRecherche(FVehicule& F);
	bool UnJoueurRegarde(const FVector& Lieu) const;
	TArray<FVector> PlacesDesForces() const;
	TArray<APlayerState*> MembresEnJeu(int32 Groupe) const;
	FString Quartier(const FVehicule& F) const;
	void Publier();
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);
	void SurDepart(APlayerState* Joueur);

	TArray<TSharedPtr<FVehicule>> Vehicules;
	TArray<HotPointFilieres::FLieu> Aires;
	TArray<HotPointFilieres::FLieu> Fuites;
	TMap<TWeakObjectPtr<APlayerState>, FTenue> Tenues;
	/** Groupe → heure de partie à partir de laquelle il peut rappeler */
	TMap<int32, float> RappelDes;
	/** Par quai : l'heure de la dernière navette lancée */
	TMap<int32, float> NavettesLancees;
	float ProchainePublication = 0.f;
	FRandomStream Hasard;
	FDelegateHandle HMoment, HDepart;
};
