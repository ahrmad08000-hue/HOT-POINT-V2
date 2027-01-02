// Le commissariat qui fonctionne (S10, fiche TASKS/T08c-commissariat.md, éléments E1 à E8 ; GAME_DESIGN §1, §3, §6).
//   E1  le lieu : COMMISSARIAT_1 de la ville neuve ; ses points sont donnés dans le repère du mur de la cour (porte du vestiaire,
//       Data/VilleNeuve/Reperes_VilleNeuve.csv) par Data/PoliceCommissariat_Points.csv ; un essai peut le poser n'importe où.
//   E2  un policier HUMAIN apparaît et réapparaît au commissariat (le mode de jeu le demande ici) ; jamais un voleur ; jamais une IA.
//   E3  protégé 15 s à la réapparition (choix 5.1 B du créateur) : aucun dégât ; perdue dès qu'il tire ou frappe ; un reflet bleu le
//       montre à tous (le voleur comprend pourquoi ses balles ne font rien).
//   E4  l'armoire de service (QAPoliceStation) : « E — Se réarmer » remet la réserve au plafond (Data/Munitions.csv) ; un voleur peut
//       s'y servir (choix 5.9 A), mais c'est un cambriolage : il devient recherché.
//   E6  En ville, dix places initialement libres. La borne délivre le modèle du QG à la demande du policier.
//   E7  Le véhicule abandonné hors de la cour libère sa place après le délai habituel, sans retour automatique.
// En attendant l'intérieur (le bâtiment de la carte est plein : demande à S9), l'armoire et le vestiaire sont dans la cour, contre le
// mur de la porte du vestiaire. Le serveur décide de tout ; le commissariat ne modifie aucune carte (posé au départ du serveur).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "Player/HotPointInteractif.h"
#include "Police/HotPointForcesDonnees.h"
#include "HotPointCommissariat.generated.h"

class AHotPointVoiture;
class APawn;
class UStaticMeshComponent;
class UMaterialInterface;

/** Borne dans la cour. La même action E que l'armoire, arbitrée par le serveur. */
UCLASS(NotPlaceable)
class AHotPointBorneParc : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()
public:
	AHotPointBorneParc();
	virtual void BeginPlay() override;
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Pion) const override;
	virtual void Interagir(APawn* Pion) override;
};

UCLASS(NotPlaceable)
class AHotPointBorneConcession : public AHotPointBorneParc
{
	GENERATED_BODY()
};

/** L'armoire de service : se réarmer (E4) */
UCLASS(NotPlaceable)
class AHotPointArmoirePolice : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointArmoirePolice();
	/** T36, serveur : sert le joueur actuel selon son grade (un voleur : des munitions, et l'alarme) ; rend le nombre de choses données */
	int32 ServeurServir(APawn* Pion);

	/** Le maillage (QAPoliceStation), posé par le serveur avant l'apparition, envoyé à tous */
	void DefinirMaillage(const FString& Chemin);

	/** Réarmements faits (essais) */
	int32 GetNbReArmements() const { return NbReArmements; }

	/** Le maillage posé (essais : l'invité le voit) */
	UStaticMeshComponent* GetCorps() const { return Corps; }

	//~ Begin IHotPointInteractif interface
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Pion) const override;
	virtual void Interagir(APawn* Pion) override;
	//~ End IHotPointInteractif interface

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Maillage();

	UPROPERTY(VisibleAnywhere, Category = "HotPoint")
	TObjectPtr<UStaticMeshComponent> Corps;

	UPROPERTY(ReplicatedUsing = OnRep_Maillage)
	FString CheminMaillage;

	int32 NbReArmements = 0;

	void Alarme(APawn* Voleur);
	/** T36 : quand chaque policier a repris autre chose que des munitions */
	TMap<TWeakObjectPtr<APlayerState>, double> DerniereReprise;
};

/** Un élément de décor du commissariat (QAPoliceStation : casiers, banc, extincteur…), posé par le serveur, envoyé à tous */
UCLASS(NotPlaceable)
class AHotPointDecorCommissariat : public AActor
{
	GENERATED_BODY()

public:
	AHotPointDecorCommissariat();
	void DefinirMaillage(const FString& Chemin);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Maillage();

	UPROPERTY(VisibleAnywhere, Category = "HotPoint")
	TObjectPtr<UStaticMeshComponent> Corps;

	UPROPERTY(ReplicatedUsing = OnRep_Maillage)
	FString CheminMaillage;
};

/** La protection d'un policier qui réapparaît (E3) : sur son personnage, envoyée à tous (le reflet) */
UCLASS(ClassGroup = (HotPoint))
class UHotPointProtectionPolice : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointProtectionPolice();

	static UHotPointProtectionPolice* De(const AActor* Acteur);

	bool EstProtege() const { return bProtege; }

	/** Serveur : protège pendant DureeS secondes (aucun dégât) ; perdue au premier tir ou coup */
	void ServeurProteger(float DureeS);

	/** Serveur : fin de la protection (délai écoulé, tir, coup) */
	void ServeurArreter(const TCHAR* Raison);

	/** La matière du reflet (/Game/Police/Materiaux/M_ProtectionPolice, faite par Tools/police/materiaux.py) */
	static const TCHAR* CheminReflet();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Protege();

	/** Pose ou retire le reflet sur toutes les pièces du personnage (chaque machine qui dessine) ; tant qu'il est protégé, il est
	 *  reposé sur les pièces qui arrivent ou sont refaites après (l'habillage du joueur arrive souvent après la protection) */
	void AppliquerReflet();

	/** Une pièce dessinée sans le reflet attendu ? */
	bool RefletAJour() const;

	UPROPERTY(ReplicatedUsing = OnRep_Protege)
	bool bProtege = false;

	double FinS = 0.0;
	int32 TirsAuDepart = 0;
	int32 CoupsAuDepart = 0;
};

/** Le commissariat : un sous-système du monde (serveur), qui pose et fait vivre ses éléments */
UCLASS()
class UHotPointCommissariat : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointCommissariat* Get(const UObject* Contexte);

	bool EstPose() const { return bPose; }
	const FTransform& GetMur() const { return Mur; }
	const TArray<FTransform>& GetPointsReapparition() const { return PointsReapparition; }
	const FHotPointLigneCommissariat& GetLigne() const { return Ligne; }
	AHotPointArmoirePolice* GetArmoire() const { return Armoire.Get(); }

	/** Les voitures de la cour en ce moment (une par place) */
	TArray<AHotPointVoiture*> GetVoitures() const;
	const TArray<FTransform>& GetPlaces() const { return Places; }
	AHotPointBorneParc* GetBorne() const { return Borne.Get(); }
	/** Numéro visible dans la cour, 0 si le véhicule n'est plus garé. */
	int32 NumeroPlace(const AHotPointVoiture* Voiture) const;

	/** Retours de voitures faits (essais) */
	int32 GetNbRetours() const { return NbRetours; }

	/**
	 * Serveur : pose le commissariat : le mur de la cour (sol, face à la cour), les places de la cour (sol, l'avant vers la rue).
	 * Points de réapparition, armoire, décor et voitures. Faux sur un client, ou s'il est déjà posé (ServeurRetirer d'abord).
	 */
	bool ServeurPoser(const FTransform& MurCour, const TArray<FTransform>& PlacesCour, bool bAvecVoitures = false);

	/** Serveur : pose le commissariat d'après la carte (ville neuve : repère du mur et places) ; faux si la carte n'en a pas */
	bool ServeurPoserDepuisCarte();

	/** Les repères de la ville neuve (Data/VilleNeuve/Reperes_VilleNeuve.csv, en m ; x et y comme Unreal), par nom */
	static TMap<FName, FTransform> ReperesVilleNeuve();

	/** Serveur : retire tout ce qu'il a posé (essais) */
	void ServeurRetirer();

	/** Serveur : un point de réapparition libre, au hasard (un occupé si tous le sont) ; faux sans commissariat */
	bool ChoisirReapparition(FTransform& PointOut) const;

	/** Serveur : ce policier vient de réapparaître : protégé `protection_s` secondes */
	void ServeurProteger(APawn* Policier);

	/** Fait avancer le retour des voitures de DeltaS secondes (serveur) */
	void Avancer(float DeltaS);

	/** Remplace la durée d'abandon (essais) ; < 0 : celle du CSV */
	void DefinirAbandonPourTest(float S) { AbandonPourTestS = S; }

	//~ Begin USubsystem interface
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	//~ End USubsystem interface

	//~ Begin UWorldSubsystem interface
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	//~ End UWorldSubsystem interface

	//~ Begin FTickableGameObject interface
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~ End FTickableGameObject interface

private:
	bool EstServeur() const;
	friend class UHotPointSalons;
	AHotPointVoiture* PoserVoiture(int32 Index, FName Choix = NAME_None);
	AHotPointVoiture* Delivrer(FName Modele);
	bool bParcPermanent = false;
	TWeakObjectPtr<AHotPointBorneParc> Borne;
	TWeakObjectPtr<AHotPointBorneConcession> Concession;

	/** Une place de la cour et sa voiture */
	struct FPlace
	{
		int32 Index = 0;
		TWeakObjectPtr<AHotPointVoiture> Voiture;
		/** Depuis combien de temps la voiture est vide et loin de tout joueur [s] */
		float AbandonS = 0.f;
	};

	bool bPose = false;
	FTransform Mur;
	FHotPointLigneCommissariat Ligne;
	TArray<FTransform> PointsReapparition;
	TArray<FTransform> Places;
	TArray<FPlace> EtatPlaces;
	TWeakObjectPtr<AHotPointArmoirePolice> Armoire;
	TArray<TWeakObjectPtr<AActor>> Decor;
	float DepuisVerificationS = 0.f;
	float AbandonPourTestS = -1.f;
	int32 NbRetours = 0;
};
