// Les traces visibles d'une scène de crime (T04c, module Crime ; fiche TASKS/T04c-scene-de-crime.md).
//   - AHotPointIndicesTas       : les douilles d'un tireur, au sol ; la police les relève (E 2 s), le bandit les ramasse (E 1 s).
//                                 Relevées : plaquette numérotée, cube d'échelle, étiquettes, règle, sachet, cercles et chiffre à la craie,
//                                 empreintes de fuite et flèche de trajectoire à la craie.
//   - AHotPointIndicesMarque    : une personne à terre, arrêtée ou morte : silhouette (ou mains) à la craie et lettre ; pour un mort,
//                                 le corps sous un drap, puis la housse, puis rien que la craie.
//   - AHotPointIndicesPerimetre : poteaux et ruban autour d'une scène grave (cassé là où quelqu'un l'a franchi), barrières, cônes,
//                                 plaquettes de boussole, mallette ouverte, boîtes et sachets fermés.
//   - AHotPointIndicesDessin    : un dessin à la craie posé par la carte (marelle, dessins d'enfants : Indices_Dessins.csv).
//
// Le serveur décide (UHotPointIndices) : il crée ces acteurs, change leur état et les détruit ; ils se répliquent (état seulement :
// famille, nombre, graine, numéro, poteaux) et chaque machine dessine la même chose à partir de la graine (rien de dessiné sur un serveur
// dédié). Les maillages et décalques viennent tous du pack Content/Crime_Scenes, par familles (Data/Indices_Assets.csv).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "Player/HotPointInteractif.h"
#include "HotPointIndicesActeurs.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UDecalComponent;
class USphereComponent;
class UStaticMesh;
class AHotPointEtatJoueur;
struct FHotPointLigneIndiceAsset;

/** Ce qui est dessiné : commun aux acteurs de la scène (composants refaits à chaque changement d'état) */
UCLASS(Abstract, NotPlaceable)
class AHotPointIndicesVisuel : public AActor
{
	GENERATED_BODY()

public:
	AHotPointIndicesVisuel();

	/** Refait tout ce qui se voit d'après l'état répliqué (appelé chez chacun, jamais sur un serveur dédié) */
	virtual void Redessiner();

	/** Combien de composants dessinés (essais : ce qui se voit chez un client) */
	int32 NbComposantsDessines() const { return Dessines.Num(); }

	/** Les maillages et décalques dessinés, par chemin (essais : chaque famille du pack est bien utilisée) */
	TArray<FString> CheminsDessines() const;

	/** Le serveur a changé l'état : réveille l'acteur pour la réplication et redessine chez soi */
	void EtatChange();

	//~ Begin AActor interface
	virtual void BeginPlay() override;
	//~ End AActor interface

protected:
	/** Ce que chaque acteur dessine (dans Redessiner, après l'effacement) */
	virtual void Dessiner() {}

	/** Ce qui suit l'état partout, serveur dédié compris (collision de la zone d'interaction) */
	virtual void SuivreEtat() {}

	// ---- Aides de dessin (coordonnées locales à l'acteur, sol en Z = 0) ----

	UStaticMeshComponent* PoserMaillage(const FHotPointLigneIndiceAsset& Asset, const FVector& Lieu, float LacetDeg, float Echelle = 1.f);
	UStaticMeshComponent* PoserMaillage(FName Famille, int32 Ordre, const FVector& Lieu, float LacetDeg);
	/** Un maillage pris au hasard (graine) dans la famille */
	UStaticMeshComponent* PoserMaillageAuHasard(FName Famille, FRandomStream& Hasard, const FVector& Lieu, float LacetDeg);
	UDecalComponent* PoserCraie(const FHotPointLigneIndiceAsset& Asset, const FVector& Lieu, float LacetDeg, float TailleCm = 0.f);
	UDecalComponent* PoserCraie(FName Famille, int32 Ordre, const FVector& Lieu, float LacetDeg, float TailleCm = 0.f);
	/** Un tas de maillages identiques (douilles) */
	UInstancedStaticMeshComponent* Instances(UStaticMesh* Maillage);

	/** Le sol sous un point local (trace vers le bas, chez soi) : la hauteur locale ; 0 si rien n'est trouvé */
	float SolLocal(const FVector& LieuLocal) const;

	UPROPERTY(VisibleAnywhere, Category = "Indices")
	TObjectPtr<USceneComponent> Racine;

	/** Les composants dessinés (retirés à chaque Redessiner ; jamais enregistrés avec une carte) */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Dessines;

	UPROPERTY(Transient)
	TMap<TObjectPtr<UStaticMesh>, TObjectPtr<UInstancedStaticMeshComponent>> ParMaillage;
};

UENUM()
enum class EHotPointEtatTas : uint8
{
	/** Au sol : la police peut le relever, un bandit peut le ramasser */
	AuSol,
	/** Relevé par la police : plaquette, craie, sachet ; plus rien à faire */
	Releve,
	/** Ramassé par un bandit : plus rien ne se voit (l'acteur part une seconde plus tard) */
	Ramasse
};

/** Les douilles d'un tireur, au sol */
UCLASS(NotPlaceable)
class AHotPointIndicesTas : public AHotPointIndicesVisuel, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointIndicesTas();

	// ---- État répliqué (écrit par le serveur seulement) ----

	/** Famille de douilles (Indices_Assets.csv : DOUILLE_9MM...) */
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	FName Famille;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	uint8 Nombre = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	int32 Graine = 0;

	/** Faux : douilles de la police (décor, rien à relever) */
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	bool bLisible = true;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	EHotPointEtatTas Etat = EHotPointEtatTas::AuSol;

	/** Numéro de la plaquette (1, 2...) et sa famille (PLAQUETTE_CLASSIQUE, PLAQUETTE_CONE), une fois relevé */
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	uint8 Numero = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	FName FamillePlaquette;

	/** Direction de fuite du tireur (empreintes à la craie), si on l'a vu partir [degrés, monde] */
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	bool bFuite = false;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	float FuiteLacetDeg = 0.f;

	/** Direction de la personne touchée (flèche de trajectoire à la craie) [degrés, monde] */
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	bool bTrajectoire = false;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	float TrajectoireLacetDeg = 0.f;

	// ---- Serveur seulement (jamais répliqué : le nom du tireur ne va qu'aux policiers, par leur carnet) ----

	TWeakObjectPtr<AActor> Tireur;
	/** Le joueur qui a tiré (survit à sa réapparition ; nul pour un PNJ) */
	TWeakObjectPtr<AHotPointEtatJoueur> EtatTireur;
	FString NomTireur;
	FName Arme;
	double HeurePremierTir = 0.0;
	double HeureDernierTir = 0.0;
	double HeureReleve = 0.0;
	int32 Scene = INDEX_NONE;
	/** Où était le tireur à son dernier tir, et ses positions juste après (la direction de fuite part de là) */
	FVector PositionTir = FVector::ZeroVector;
	TArray<FVector> Suivi;

	//~ Begin IHotPointInteractif interface
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const override;
	virtual void Interagir(AHotPointPersonnage* Acteur) override;
	//~ End IHotPointInteractif interface

	//~ Begin AActor interface
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End AActor interface

	/** Combien de douilles se voient (essais) */
	int32 NbDouillesDessinees() const;

	/** Un tas au sol qui grossit n'ajoute que ses nouvelles douilles ; sinon, tout est refait */
	virtual void Redessiner() override;

protected:
	virtual void Dessiner() override;
	virtual void SuivreEtat() override;

	UFUNCTION()
	void OnRep_Etat();

	/** Ce qui est dessiné chez soi (pour n'ajouter que les nouvelles douilles) */
	EHotPointEtatTas EtatDessine = EHotPointEtatTas::Ramasse;
	uint8 NombreDessine = 0;
	FName FamilleDessinee;
	int32 GraineDessinee = 0;

	/** La zone d'interaction (requêtes seulement : ne bloque rien, ni balle ni personnage) */
	UPROPERTY(VisibleAnywhere, Category = "Indices")
	TObjectPtr<USphereComponent> Zone;
};

UENUM()
enum class EHotPointGenreMarque : uint8
{
	/** Une personne mise à terre (joueur ou PNJ) */
	Chute,
	/** Une arrestation (menotté sur place) */
	Arrestation,
	/** Un mort (PNJ tué, arrêté qui succombe) */
	Mort
};

UENUM()
enum class EHotPointEtatMarque : uint8
{
	/** Rien ne se voit encore (la police n'est pas passée, ou la personne est encore là) */
	Attente,
	/** Mort seulement : le corps est couvert d'un drap */
	Drap,
	/** Mort seulement : le corps est dans sa housse */
	Housse,
	/** La craie seule (silhouette ou mains, et la lettre) */
	Craie
};

/** Une personne tombée, arrêtée ou morte à cet endroit */
UCLASS(NotPlaceable)
class AHotPointIndicesMarque : public AHotPointIndicesVisuel
{
	GENERATED_BODY()

public:
	AHotPointIndicesMarque();

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	EHotPointGenreMarque Genre = EHotPointGenreMarque::Chute;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	EHotPointEtatMarque Etat = EHotPointEtatMarque::Attente;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	int32 Graine = 0;

	/** Lettre de la plaquette (1 = A) */
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	uint8 Lettre = 0;

	/** Place libre le long du corps [dm] (un mur tout près : silhouette partielle) */
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	uint8 PlaceLibreDm = 20;

	/** Deux personnes tombées l'une contre l'autre : la silhouette double */
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	bool bDouble = false;

	// ---- Serveur seulement ----

	TWeakObjectPtr<AActor> Personne;
	/** Son nom (joueur) ou son rôle (« civil », « commerçant », « arrêté ») */
	FString NomPersonne;
	TWeakObjectPtr<AActor> Auteur;
	double HeureFait = 0.0;
	double HeureEtat = 0.0;
	int32 Scene = INDEX_NONE;
	/** La police est passée depuis que la marque existe (sinon elle attend le prochain passage) */
	bool bTraitee = false;

	//~ Begin AActor interface
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End AActor interface

protected:
	virtual void Dessiner() override;

	UFUNCTION()
	void OnRep_Etat();
};

/** Le ruban et le matériel autour d'une scène grave */
UCLASS(NotPlaceable)
class AHotPointIndicesPerimetre : public AHotPointIndicesVisuel
{
	GENERATED_BODY()

public:
	AHotPointIndicesPerimetre();

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	float RayonCm = 600.f;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	int32 Graine = 0;

	/** Un bit par travée de ruban (32 au plus) : 1 = cassée (quelqu'un est passé au travers) */
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	int32 Cassees = 0;

	/** Les poteaux (monde), calculés une fois par le serveur contre le décor (devant un mur s'il y en a un) et envoyés tels quels :
	 *  toutes les machines ont les mêmes travées, même si leur décor diffère (objets cassés, chargement) */
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	TArray<FVector_NetQuantize> Poteaux;

	/** Un mort dans la scène : une housse pliée attend dans la mallette */
	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	bool bMort = false;

	/** Les poteaux d'un ruban de ce rayon autour de `Centre` (serveur, à la pose) */
	static TArray<FVector_NetQuantize> CalculerPoteaux(const UWorld* Monde, const FVector& Centre, float Rayon, int32 Nombre, int32 Graine);

	/** La travée franchie par un segment (monde) ; INDEX_NONE si le segment ne traverse pas le ruban */
	int32 TraveeFranchie(const FVector& Avant, const FVector& Apres) const;

	/** Casse une travée (serveur) ; vrai si elle ne l'était pas */
	bool CasserTravee(int32 Travee);

	int32 Scene = INDEX_NONE;
	double HeurePose = 0.0;

	//~ Begin AActor interface
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End AActor interface

protected:
	virtual void Dessiner() override;

	UFUNCTION()
	void OnRep_Etat();
};

/** Un dessin à la craie posé dans la carte (marelle, dessins d'enfants) : la recette est dans Indices_Dessins.csv */
UCLASS()
class AHotPointIndicesDessin : public AHotPointIndicesVisuel
{
	GENERATED_BODY()

public:
	AHotPointIndicesDessin();

	/** Le dessin (une valeur de la colonne dessin d'Indices_Dessins.csv) */
	UPROPERTY(EditAnywhere, Category = "Indices")
	FName NomDessin = TEXT("MARELLE");

	//~ Begin AActor interface
	virtual void OnConstruction(const FTransform& Transform) override;
	//~ End AActor interface

protected:
	virtual void Dessiner() override;
};
