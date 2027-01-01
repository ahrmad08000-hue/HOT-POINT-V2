// Le central de police (T07a, module Police ; GAME_DESIGN §3 et §5) : fait venir et repartir les policiers IA à pied.
//   - Écoute Core : la zone de recherche de chaque recherché (donnée par Heat), le statut recherché.
//   - Nombre voulu = selon le palier le plus haut parmi les recherchés (Police.csv : ia_palier_1 à 4), JAMAIS plus que les
//     places de police libres (places_police moins les policiers humains : un humain qui rejoint la police fait partir une IA).
//   - Ils apparaissent un par un, à 60 à 150 m du centre de la zone, sur le maillage de navigation, loin des recherchés ;
//     chacun reçoit la zone d'un recherché (à tour de rôle). Plus personne de recherché : ils s'en vont après `retrait_s`.
//   - Agrège « vu » : un joueur est vu tant qu'AU MOINS un policier le voit (OnVuParPolice vrai au premier, faux au dernier) ;
//     écrit la jauge de repérage la plus haute dans l'état du joueur repéré (Core, répliquée au propriétaire : T09a l'affiche).
//
// Le serveur décide : ce sous-système n'agit que sur le serveur (ou en jeu solo) ; sur un client il ne fait rien.
// Il ne connaît ni Heat ni Crime : il lit l'état des joueurs (Core) et le canal d'événements (Core). Chiffres : Police.csv.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Data/HotPointLignesJeu.h"
#include "Police/HotPointForcesDonnees.h"
#include "Police/HotPointAllure.h"
#include "HotPointPolice.generated.h"

class AActor;
class ACharacter;
class AController;
class APawn;
class AHotPointEtatJoueur;
class AHotPointPolicierIA;
class APlayerState;
struct FHotPointCrime;
class UHotPointEvenements;

UCLASS()
class UHotPointPolice : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointPolice* Get(const UObject* Contexte);

	/** S'abonne au canal d'événements (appelé à l'initialisation ; les tests l'appellent à la main) */
	void Brancher(UHotPointEvenements* Canal);

	/** Relit Police.csv (les tests qui changent un chiffre) */
	void RechargerTables();

	/** Fait avancer le central de `DeltaS` secondes : apparitions, retraits, zones, « vu », jauges. Appelé à chaque image sur le serveur */
	void Avancer(float DeltaS);

	const FHotPointLignePolice& GetLigne() const { return Ligne; }

	/** Les policiers IA en vie (quota et hors quota) */
	TArray<AHotPointPolicierIA*> GetPoliciers() const;
	int32 NbPoliciers(bool bQuotaSeulement = true) const;

	/** Effectif affichable, gardes de poste compris et renforts spéciaux exclus. */
	int32 NbAgentsDebout() const;

	/** Policiers humains : les contrôleurs de joueur dont l'état est Police */
	int32 NbPoliciersHumains() const;

	/** Places de police libres = places (CSV, ou la valeur des tests) moins les policiers humains */
	int32 PlacesLibres() const;

	/** Policiers IA voulus d'après le palier le plus haut parmi les recherchés (avant le plafond des places) */
	int32 PoliciersVoulus() const;

	/** Le palier le plus haut parmi les recherchés connus (0 : personne) */
	int32 PalierMax() const;

	/** Remplace `places_police` (tests) ; -1 : la valeur du CSV */
	void DefinirPlacesPourTest(int32 Places) { PlacesPourTest = Places; }

	/** Pose un policier hors quota, pieds en `Pieds`, tourné vers `LacetDeg` (tests, T07b) ; nul sur un client */
	AHotPointPolicierIA* PoserPolicier(const FVector& Pieds, float LacetDeg);

	// ---- S10 : l'allure et les autres forces (fiche T07s) ----

	/**
	 * Serveur : crée un agent à pied de cette force (personnage du jeu + contrôleur de policier IA), habillé d'une allure tirée au sort
	 * qui ne ressemble à aucune autre de la même force (anti-clones), avec la vue et la marche de sa force. Ni compté ni retiré par le
	 * central : c'est à l'appelant (le central pour la police, l'état-major UHotPointForces pour les SWAT). Nul sur un client.
	 */
	AHotPointPolicierIA* CreerAgent(const FVector& Pieds, float LacetDeg, EHotPointForce Force);

	// ---- Les policiers IA postés (GAME_DESIGN §6 « Les gardes », décision 7 = B) ----

	/**
	 * Serveur : un poste de garde d'un lieu (banque : GARDE_1 et GARDE_2, S13). Le lieu dit où et quand (ses horaires) ; le central y
	 * pose un policier IA s'il reste une place de police libre APRÈS la poursuite (elle passe d'abord), un seul lieu à la fois (le
	 * premier déclaré qui a un poste actif), et le retire quand le poste ferme ou que la poursuite a besoin de la place. Le policier
	 * posté ne quitte pas son poste ; il repère comme les autres (« vu »). Un poste déjà connu (même lieu, même nom) est mis à jour.
	 */
	void DefinirPoste(FName Lieu, FName Nom, const FTransform& Ou, bool bActif);

	/** Les policiers postés en ce moment */
	TArray<AHotPointPolicierIA*> GetPostes() const;

	/** Inscrit un agent créé par CreerAgent hors des places de police (SWAT) : il compte pour les jauges de repérage, les scènes de
	 *  crime (GetPoliciers) et les retraits, jamais pour le quota ni les zones du central */
	void InscrireHorsQuota(AHotPointPolicierIA* Agent);

	/** L'arme en main voulue pour un agent de cette force (police : selon le palier le plus haut des recherchés ; autres : au sort) */
	FName ArmePour(EHotPointForce Force);

	/** Serveur : donne cette arme à ce personnage et la lui met en main (armes de S8 ; munitions illimitées pour une IA) */
	static void Equiper(APawn* Pion, FName Arme);

	/** Habille ce personnage d'une allure de cette force (serveur) ; l'allure posée, ou vide */
	FHotPointAllure Habiller(ACharacter* Personnage, EHotPointForce Force);

	/** Les allures portées en ce moment par les personnages de cette force (anti-clones) */
	TArray<FHotPointAllure> AlluresEnJeu(EHotPointForce Force) const;

	/** Rend le tirage des allures reproductible (essais) */
	void DefinirGraine(int32 Graine) { Hasard.Initialize(Graine); }

	/**
	 * Où faire apparaître quelqu'un hors de vue : entre MinM et MaxM du centre, sur le maillage de navigation et relié au centre par un
	 * chemin complet s'il y en a un (sinon au sol), jamais à moins de LoinM d'un point de AEviter. Le meilleur essai sur 24.
	 */
	FVector ChoisirLieu(const FVector& Centre, float MinM, float MaxM, float LoinM, const TArray<FVector>& AEviter) const;

	/**
	 * Le mode de jeu demande de faire réapparaître ce contrôleur (UHotPointSante, policier à terre depuis 30 s) : un policier IA ne
	 * réapparaît jamais au point de départ de la carte (T08c E11) : il est retiré, et le central (ou l'état-major) en fait venir un
	 * autre près de la zone s'il en manque (militaires compris). Vrai si c'était un agent IA des forces (rien d'autre à faire), faux sinon.
	 */
	bool ServeurRemplacerAgent(AController* Controleur);

	/** Retire un policier (tests) ; tous */
	void RetirerPolicier(AHotPointPolicierIA* Qui);
	void RetirerTous();

	/** La dernière zone connue pour ce joueur ; faux s'il n'en a pas */
	bool DerniereZone(const AActor* Joueur, FVector& CentreOut, float& RayonCmOut) const;

	/** Combien de policiers voient ce joueur en ce moment */
	int32 NbQuiVoient(const AActor* Joueur) const;

	// ---- Lot A (13/11) : posture et jetons d'attaque (GAME_DESIGN §5 « Posture » ; jetons d'après Narrative Pro) ----

	/** Ce recherché est-il « armé » (une violence signalée depuis son dernier palier perdu) ? La police IA ne tire que sur lui */
	bool EstArme(const AActor* Recherche) const;

	// ---- T37 : logique de la police IA (fiche TASKS/T37-police-ia.md) ----

	/**
	 * Un agent face à ce recherché : le premier crie, une fois pour tous. Vrai quand il peut agir : tout de suite pour un « à
	 * interpeller » (il crie et court) ; après 1,5 s pour un « armé » ; sans attendre s'il vient de tirer ou de frapper.
	 */
	bool SommerPuisAgir(AHotPointPolicierIA* Agent, APawn* Recherche, bool bArme);
	/** Il a tiré ou frappé un agent il y a moins de `ia_attaque_recente_s` */
	bool VientDAttaquer(const AActor* Qui) const;
	/** Cet agent vient d'être touché : attaqué par plusieurs voleurs, il demande du renfort */
	void SurAgentTouche(AHotPointPolicierIA* Agent, AActor* Auteur);
	bool VientDEtreTouche(const AHotPointPolicierIA* Agent) const;
	bool EstPoste(const AHotPointPolicierIA* Agent) const;
	int32 GetNbSommations() const { return NbSommations; }
	int32 GetNbRenforts() const { return NbRenforts; }

	/** Essais : rend ce recherché « armé » (ou non) sans passer par un crime */
	void DefinirArmePourTest(AActor* Recherche, bool bArme);

	/**
	 * Un agent demande à tirer sur cette cible : vrai s'il a un jeton (il en avait un, une place est libre, ou il le vole au tireur le
	 * plus loin quand il est nettement plus près, comme Narrative) ; faux pendant son repos ou si la force ne tire pas.
	 */
	bool DemanderJeton(AHotPointPolicierIA* Agent, AActor* Cible);

	/** L'agent rend son jeton (rafale finie, cible perdue, retiré) ; il se repose avant d'en redemander un */
	void RendreJeton(AHotPointPolicierIA* Agent);

	/** Combien d'agents ont un jeton sur cette cible ; l'agent en a-t-il un */
	int32 NbJetons(const AActor* Cible) const;
	bool AJeton(const AHotPointPolicierIA* Agent) const;

	// ---- Appelé par les policiers (même module) ----

	void SignalerVu(AActor* Joueur, AHotPointPolicierIA* Qui, bool bVu);
	void SignalerDepart(AHotPointPolicierIA* Qui);

	//~ Begin USubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	//~ End USubsystem interface

	//~ Begin UWorldSubsystem interface
	/** Au départ de la partie, côté serveur : construit le maillage de navigation en entier (sur Paris, la génération automatique s'arrête à moitié, TM1a) */
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	//~ End UWorldSubsystem interface

	//~ Begin FTickableGameObject interface
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~ End FTickableGameObject interface

private:
	/** Un recherché et la dernière zone donnée pour lui */
	struct FRecherche
	{
		TWeakObjectPtr<AHotPointEtatJoueur> Etat;
		TWeakObjectPtr<AActor> Joueur;
		FVector Centre = FVector::ZeroVector;
		float RayonCm = 0.f;
	};

	bool PeutAgir() const;
	void SurZoneRecherche(AActor* Joueur, const FVector& Centre, float RayonCm);
	void SurStatutRecherche(AActor* Joueur, bool bRecherche);
	void SurCrime(const FHotPointCrime& Crime);
	void SurChaleur(AActor* Joueur, float Ancienne, float Nouvelle);

	/** L'état de joueur d'un personnage, d'un contrôleur ou de l'état lui-même (nul sinon) */
	static APlayerState* EtatDe(const AActor* Acteur);
	/** 08.15 : la même personne, à pied ou au volant : son état de joueur (l'acteur lui-même s'il n'en a pas), et son corps du moment */
	static const AActor* Sujet(const AActor* Acteur);
	static AActor* CorpsDe(AActor* Sujet);
	/** 08.15 : les voitures de la poursuite : une à la fois, par la route, sur les places des policiers voulus */
	void AvancerVoitures(float DeltaS, int32 Voulus);

	/** Les jetons dont l'agent ou la cible a disparu, ou gardés trop longtemps, sont rendus */
	void NettoyerJetons();

	/** Enlève les recherchés disparus ou qui ne le sont plus, et les policiers morts */
	void Nettoyer();

	/** Fait apparaître un policier pour cette recherche ; nul si le monde refuse */
	AHotPointPolicierIA* FaireApparaitre(const FRecherche& Recherche);

	/** Où faire apparaître un policier : entre `apparition_distance_min_m` et `_max_m` du centre, sur le maillage (sinon au sol), loin des recherchés */
	FVector ChoisirLieuApparition(const FRecherche& Recherche) const;
	/** Un policier à pied attend une place que personne ne voit, depuis [s] ; négatif sinon */
	double AttenteCacheDepuis = -1.0;

	/** Crée un policier du central (force Police, compté dans la liste) à cet endroit (pieds), tourné vers `LacetDeg` */
	AHotPointPolicierIA* CreerPolicier(const FVector& Pieds, float LacetDeg);

	/** Le personnage d'un recherché (nul s'il n'est pas dans le monde) */
	static APawn* PionDe(const FRecherche& Recherche);

	/** Écrit dans chaque état de joueur la jauge la plus haute parmi ses policiers (0 pour les autres) */
	void EcrireJauges();

	/** Pose ou retire les policiers postés selon les places qui restent après la poursuite */
	void AvancerPostes(int32 PlacesApresPoursuite);

	struct FPoste
	{
		FName Lieu;
		FName Nom;
		FTransform Ou;
		bool bActif = false;
		TWeakObjectPtr<AHotPointPolicierIA> Agent;
	};
	TArray<FPoste> Postes;

	TWeakObjectPtr<UHotPointEvenements> Canal;
	FHotPointLignePolice Ligne;
	bool bTablesChargees = false;
	FDelegateHandle HZone;
	FDelegateHandle HStatut;
	FDelegateHandle HCrime;
	FDelegateHandle HChaleur;

	/** Les recherchés « armés » et le palier qu'ils avaient à leur dernière violence (la posture retombe sous ce palier) */
	TMap<TWeakObjectPtr<APlayerState>, int32> Armes;
	/** T37 : la dernière sommation et la dernière attaque de chaque recherché ; ce que chaque agent a reçu [heure du monde] */
	TMap<TWeakObjectPtr<const AActor>, double> Sommations;
	TMap<TWeakObjectPtr<const AActor>, double> Attaques;
	struct FAgentTouche { TMap<TWeakObjectPtr<const AActor>, double> Par; double Renfort = -1e9; };
	TMap<TWeakObjectPtr<const AHotPointPolicierIA>, FAgentTouche> Touches;
	int32 NbSommations = 0;
	int32 NbRenforts = 0;
	/** Essais : acteurs « armés » sans état de joueur */
	TSet<TWeakObjectPtr<AActor>> ArmesSansEtat;

	struct FJeton
	{
		TWeakObjectPtr<AHotPointPolicierIA> Agent;
		TWeakObjectPtr<AActor> Cible;
		double Debut = 0.0;
		float DureeS = 0.f;
	};
	TArray<FJeton> Jetons;
	/** Heure (monde) jusqu'à laquelle un agent se repose après avoir rendu son jeton */
	TMap<TWeakObjectPtr<AHotPointPolicierIA>, double> ReposJusqua;

	TArray<FRecherche> Recherches;
	TArray<TWeakObjectPtr<AHotPointPolicierIA>> Policiers;
	/** Qui voit qui, pour n'avertir Heat qu'au premier et au dernier */
	TMap<TWeakObjectPtr<AActor>, TArray<TWeakObjectPtr<AHotPointPolicierIA>>> Vus;
	/** Les états dont la jauge a été écrite (à remettre à zéro quand plus personne ne les repère) */
	TSet<TWeakObjectPtr<AHotPointEtatJoueur>> EtatsReperes;

	/** Temps depuis la dernière apparition [s] (commence « prêt » : le premier arrive tout de suite) */
	float DepuisApparitionS = 1.0e6f;
	float DepuisVoitureS = 1.0e6f;
	/** Temps depuis qu'il y a plus de policiers que voulu (retrait après `retrait_s`) */
	float ExcedentDepuisS = 0.f;
	/** Tour de rôle des zones entre les policiers */
	int32 ProchaineRecherche = 0;
	int32 PlacesPourTest = -1;
	/** Le tirage des allures (graine fixée par les essais) */
	FRandomStream Hasard = FRandomStream(static_cast<int32>(FPlatformTime::Cycles()));
};
