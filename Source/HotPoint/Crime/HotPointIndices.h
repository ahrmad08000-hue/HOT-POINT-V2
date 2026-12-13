// La scène de crime (T04c, module Crime ; fiche TASKS/T04c-scene-de-crime.md ; GAME_DESIGN §5 « La piste », fiche T04b S24).
// Chaque crime laisse des traces que la police lit pour remonter la piste ; tout disparaît avec la partie (le serveur repart à neuf).
//   - Un tir laisse des douilles (un tas par tireur et par endroit) ; une personne à terre, une arrestation, un mort laissent une marque.
//   - Un policier humain relève un tas (E 2 s) ; un policier (humain ou IA) resté près d'une scène la traite (l'IA relève tout).
//     Relever = un rapport pour la piste (T04b, source INDICE : appel radio, le cercle est l'affaire de la piste), une ligne au carnet
//     de chaque policier (une fois par tireur et par scène), une ligne au carnet du tireur, une preuve de plus contre lui.
//   - Un bandit ramasse un tas (E 1 s) : il efface la trace.
//   - Une scène grave traitée reçoit son ruban, ses barrières et sa mallette ; une silhouette à la craie apparaît quand la personne est
//     partie ; un mort est couvert d'un drap, mis en housse, emporté. Qui franchit le ruban (sauf la police) le casse.
//   - Chaque élément n'est traité qu'au passage de la police : une trace arrivée après attend le passage suivant.
//
// Le serveur décide : ce sous-système n'agit que sur le serveur (ou en jeu solo) ; un client ne fait que demander (touche E, vérifiée
// par le personnage et ici) et dessiner l'état répliqué. Il écoute le canal de Core (OnCrime, OnMisATerre, OnArrestation) ; il lit les
// policiers IA du central (Police) sans rien leur demander ; les sons passent par la bibliothèque de S7 (HotPointSons::JouerPourTous).
// Chiffres : Data/Indices.csv ; assets : Data/Indices_Assets.csv (tout le pack Content/Crime_Scenes).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointIndices.generated.h"

class AActor;
class APawn;
class APlayerController;
class AHotPointEtatJoueur;
class AHotPointIndicesTas;
class AHotPointIndicesMarque;
class AHotPointIndicesPerimetre;
class UHotPointEvenements;
struct FHotPointCrime;

/** Ce que la police apprend d'un indice : le rapport que la piste (T04b, source INDICE) reçoit */
struct FHotPointRapportIndice
{
	/** DOUILLES, CHUTE, ARRESTATION, MORT */
	FName Genre;
	/** Qui l'a relevé (un policier humain ou IA) */
	TWeakObjectPtr<AActor> Lecteur;
	bool bLecteurIA = false;
	/** L'auteur : le tireur (DOUILLES), celui qui a mis à terre, le policier qui a menotté, le tueur s'il est connu */
	TWeakObjectPtr<AActor> Suspect;
	TWeakObjectPtr<AHotPointEtatJoueur> EtatSuspect;
	FString NomSuspect;
	bool bSuspectRecherche = false;
	/** La personne touchée, arrêtée ou morte, et son rôle (« civil », « commerçant », « arrêté »... ; son nom pour un joueur) */
	TWeakObjectPtr<AActor> Victime;
	FString RoleVictime;
	/** Où et quand le fait a eu lieu (heure du sous-système, en secondes), et son âge au relevé */
	FVector Lieu = FVector::ZeroVector;
	double HeureFait = 0.0;
	double AgeS = 0.0;
	FString Calibre;
	FString GenreArme;
	int32 Nombre = 0;
	int32 Numero = 0;
	/** La ligne du carnet des policiers */
	FString Texte;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurRapportIndice, const FHotPointRapportIndice& /*Rapport*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurCorpsCouvert, AActor* /*Mort*/);

UCLASS()
class UHotPointIndices : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointIndices* Get(const UObject* Contexte);

	/** S'abonne au canal d'événements (appelé à l'initialisation ; les tests l'appellent à la main) */
	void Brancher(UHotPointEvenements* Canal);

	/** Fait avancer la scène de `DeltaS` secondes : durées, passage de la police, rubans franchis, silhouettes, drap et housse */
	void Avancer(float DeltaS);

	/** L'heure du sous-système [s] (avance avec Avancer) */
	double Heure() const { return Horloge; }

	// ---- Ce que fait un joueur (serveur seulement, après la vérification de la touche E par le personnage) ----

	/** Touche E sur un tas : un policier le relève, un bandit le ramasse ; renvoie vrai si quelque chose s'est fait */
	bool ServeurAgirSurTas(AHotPointIndicesTas* Tas, AActor* Joueur);

	/** Un policier relève un tas (humain : tout de suite ; IA : au passage) ; faux si ce n'est pas possible */
	bool Relever(AHotPointIndicesTas* Tas, AActor* Lecteur, bool bIA);

	/** Un bandit ramasse un tas ; faux si ce n'est pas possible */
	bool Effacer(AHotPointIndicesTas* Tas, AActor* Bandit);

	// ---- Ce que disent les autres systèmes ----

	/** Un mort (PNJ tué, arrêté qui succombe) : sa marque, couverte d'un drap au passage de la police (pnj-civils, arrestation).
	 *  Auteur : le tueur s'il est connu (nul sinon). Role : « civil », « commerçant », « vigile », « arrêté »... (texte du carnet) */
	AHotPointIndicesMarque* SignalerMort(AActor* Mort, AActor* Auteur, const FVector& Lieu, float LacetDeg, const FString& Role);
	/** La même, sans auteur connu (forme déjà branchée par l'arrestation, S5) */
	AHotPointIndicesMarque* SignalerMort(AActor* Mort, const FVector& Lieu, float LacetDeg, const FString& Role)
	{
		return SignalerMort(Mort, nullptr, Lieu, LacetDeg, Role);
	}

	/** La police passe sur une scène : ses marques en attente sont traitées, le ruban posé si elle est grave ; une IA relève tout */
	void TraiterScene(int32 Scene, AActor* Qui, bool bIA);

	/** Retire tout (remise à zéro de la partie dans le même monde, essais) */
	void ToutEffacer();

	// ---- Lecture (essais, autres systèmes) ----

	TArray<AHotPointIndicesTas*> GetTas() const;
	TArray<AHotPointIndicesMarque*> GetMarques() const;
	TArray<AHotPointIndicesPerimetre*> GetPerimetres() const;
	int32 NbScenes() const { return Scenes.Num(); }
	bool SceneTraitee(int32 Scene) const;
	/** Combien d'indices la police a relevés contre ce joueur (rangé par joueur : survit à sa réapparition) */
	int32 NbPreuves(const AActor* Joueur) const;
	/** Les derniers rapports (essais) */
	const TArray<FHotPointRapportIndice>& GetRapports() const { return Rapports; }

	/** Un rapport par tireur et par scène relevés, par chute, arrestation ou mort traités (la piste, T04b, s'y abonne : source INDICE) */
	FHotPointSurRapportIndice OnRapportIndice;
	/** Un mort vient d'être couvert d'un drap : le système qui montre son corps le cache (pnj-civils, arrestation) */
	FHotPointSurCorpsCouvert OnCorpsCouvert;

	/** Policier (humain : son état ; IA : un policier du central) ? */
	static bool EstPolice(const AActor* Acteur);
	/** Le nom à écrire dans le carnet (nom du joueur, sinon celui de l'acteur) */
	static FString NomDe(const AActor* Acteur);

	//~ Begin USubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	//~ End USubsystem interface

	//~ Begin FTickableGameObject interface
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~ End FTickableGameObject interface

private:
	struct FScene
	{
		int32 Id = 0;
		FVector Centre = FVector::ZeroVector;
		double HeureCreation = 0.0;
		bool bTraitee = false;
		bool bGrave = false;
		bool bMort = false;
		int32 NbDouilles = 0;
		int32 ProchainNumero = 1;
		int32 ProchaineLettre = 1;
		FName FamillePlaquette;
		/** Temps passé par la police à portée, d'affilée (remis à zéro dès qu'elle s'en va) */
		float TempsPresence = 0.f;
		/** Les tireurs déjà signalés dans cette scène (un rapport et une ligne de carnet par tireur et par scène : T04b S24) */
		TSet<TWeakObjectPtr<UObject>> TireursSignales;
		double HeureDernierRubanFranchi = -1000.0;
		TWeakObjectPtr<AHotPointIndicesPerimetre> Perimetre;
	};

	bool PeutAgir() const;
	void SurCrime(const FHotPointCrime& Crime);
	void SurMisATerre(AActor* Victime, AActor* Auteur);
	void SurArrestation(AActor* Policier, AActor* Bandit);

	/** Le tas où tombe la douille de ce tir (le tas du tireur s'il est près, récent et pas plein, sinon un nouveau) */
	AHotPointIndicesTas* TasPourTir(AActor* Tireur, FName Arme, AActor* Victime);
	AHotPointIndicesMarque* PoserMarque(AActor* Personne, AActor* Auteur, uint8 Genre, const FVector& Lieu, float LacetDeg, const FString& Role);

	/** La scène qui contient ce point (créée au besoin). Attention : un ajout invalide les références vers les autres scènes */
	FScene& SceneEn(const FVector& Lieu);
	FScene* TrouverScene(int32 Id);
	void MettreAJourGravite(FScene& Scene);
	void PoserPerimetre(FScene& Scene);
	/** Y a-t-il quelque chose à traiter dans cette scène pour un policier humain (bIA faux) ou IA ? */
	bool AFaire(const FScene& Scene, bool bIA) const;

	/** Le sol sous un point (monde) ; le point lui-même s'il n'y a rien */
	FVector Sol(const FVector& Lieu, const AActor* Ignore) const;
	/** Place libre devant et derrière une personne couchée (un mur tout près : silhouette partielle) [dm] */
	uint8 PlaceLibre(const FVector& Lieu, float LacetDeg, const AActor* Ignore) const;

	/** Le rapport d'un ou de plusieurs tas relevés d'un même tireur (une ligne au carnet de chaque policier et du tireur) */
	void Signaler(const TArray<AHotPointIndicesTas*>& TasDuTireur, AActor* Lecteur, bool bIA);
	void Diffuser(const FHotPointRapportIndice& Rapport);

	/** Écrit une ligne au carnet de chaque policier humain (et, à part, à celui d'un joueur) */
	void EcrireAuxPoliciers(const FString& Texte, const FVector& Lieu);
	void EcrireA(AHotPointEtatJoueur* Joueur, const FString& Texte, const FVector& Lieu);

	void SuivreTireurs();
	void PassageDeLaPolice(float DeltaS);
	void ControlerRubans();
	void FaireVivreMarques();
	void Expirer();
	void Plafonner();
	void RangerCarnets();

	TWeakObjectPtr<UHotPointEvenements> Canal;
	FDelegateHandle HCrime, HATerre, HArrestation;

	double Horloge = 0.0;
	float ChronoRuban = 0.f;
	float ChronoCarnets = 0.f;
	int32 ProchaineScene = 1;
	int32 GrainesDonnees = 0;
	TArray<FScene> Scenes;
	TArray<TWeakObjectPtr<AHotPointIndicesTas>> Tas;
	TArray<TWeakObjectPtr<AHotPointIndicesMarque>> Marques;
	TArray<TWeakObjectPtr<AHotPointIndicesPerimetre>> Perimetres;
	/** Indices relevés contre chaque joueur (rangés par son état de joueur) */
	TMap<TWeakObjectPtr<AHotPointEtatJoueur>, int32> Preuves;
	/** Le dernier tas de chaque tireur (seul celui-là suit la fuite) */
	TMap<TWeakObjectPtr<AActor>, TWeakObjectPtr<AHotPointIndicesTas>> DernierTas;
	/** Où était chaque personnage au dernier contrôle des rubans */
	TMap<TWeakObjectPtr<AActor>, FVector> PositionsAvant;
	TArray<FHotPointRapportIndice> Rapports;
};
