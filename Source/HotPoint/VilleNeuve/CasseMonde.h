// La casse des objets de la ville neuve dans une partie (fiche TASKS/TM3e-casse.md ; le calcul pur : CasseCalcul.h).
//
// Comme dans GTA V et Forza Horizon 5 : en voiture, les arbres, lampadaires, poteaux, panneaux, poubelles, bancs… cassent, la voiture
// ralentit sans s'arrêter, l'objet vole (il disparaît de sa place et un double, soumis à la physique, est lancé avec des éclats), puis
// il revient à sa place après un temps réglable, quand personne n'est près.
//
//   - Les objets restent les instances posées par construire.py (un composant à instances par modèle) : à l'ouverture de la partie,
//     chaque machine range les mêmes objets dans le même ordre (types et maillages de Data/VilleNeuve/Cassables.csv) dans une grille.
//   - Le contact se calcule à chaque pas de la physique (60 par seconde), avant le pas de la voiture (UHotPointCassePas : les composants
//     passent avant les acteurs dans le rappel du moteur, PhysScene_Chaos.cpp, FAsyncPhysicsTickCallback) : la boîte de la voiture,
//     balayée d'un pas au suivant, contre le pied des objets. La perte de vitesse est retirée tout de suite au corps de la voiture.
//   - Le serveur décide : il calcule toutes les voitures, casse, ralentit et réplique la liste des objets cassés (AHotPointCasseReseau,
//     tableau répliqué dont seules les cases changées partent, toujours pertinent, rattrapée par un joueur qui arrive en cours de partie) ; il fait revenir
//     les objets. L'invité calcule seulement la voiture qu'il conduit (il la prédit depuis T02t) : il casse et ralentit chez lui au même
//     pas que le serveur (même grille, même CSV, même limiteur), donc sans correction ; un objet que le serveur ne confirme pas revient.
//   - Les doubles qui volent et les éclats sont du décor local (jamais répliqués, aucune collision avec les voitures ni les gens), 40 et
//     120 au plus, sur 250 m autour de la caméra.
// Rien du code de la voiture (Vehicles/) : toute voiture du jeu compte, c'est-à-dire tout pion dont la racine simule sa physique avec le
// profil de collision « Vehicle ».

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "VilleNeuve/CasseCalcul.h"
#include "CasseMonde.generated.h"

class AHotPointCasseReseau;
class AHotPointCasseVitres;
class AHotPointPersonnage;
class AHotPointVitreProche;
class APawn;
class APlayerController;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPrimitiveComponent;
class USoundAttenuation;
class USoundBase;
class USoundConcurrency;
class UStaticMesh;
class UStaticMeshComponent;

/** Un objet cassé, tel que le serveur le réplique (16 octets : 2 000 objets tiennent sous les limites d'Unreal pour un tableau répliqué,
 *  net.MaxRepArraySize 2048 et net.MaxRepArrayMemory 64 Ko) */
USTRUCT()
struct FHotPointCasseItem
{
	GENERATED_BODY()

	/** Numéro de l'objet dans le catalogue (le même sur toutes les machines) */
	UPROPERTY()
	int32 Objet = INDEX_NONE;

	/** La vitesse de la voiture qui l'a cassé [dm/s] : la direction des morceaux chez chacun */
	UPROPERTY()
	int16 ElanX = 0;
	UPROPERTY()
	int16 ElanY = 0;
	UPROPERTY()
	int16 ElanZ = 0;

	/** Le temps du serveur au choc [s] (un joueur qui arrive après coup ne voit pas voler ce qui est tombé avant lui) */
	UPROPERTY()
	float Temps = 0.f;

	void DefinirElan(const FVector& VitesseCmS)
	{
		ElanX = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(VitesseCmS.X / 10.0), -32000, 32000));
		ElanY = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(VitesseCmS.Y / 10.0), -32000, 32000));
		ElanZ = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(VitesseCmS.Z / 10.0), -32000, 32000));
	}
	FVector GetElan() const { return FVector(ElanX, ElanY, ElanZ) * 10.0; }
};

/** L'acteur du serveur qui porte la liste des objets cassés (créé par le serveur, répliqué à tous) */
UCLASS(NotPlaceable, Transient)
class HOTPOINT_API AHotPointCasseReseau : public AActor
{
	GENERATED_BODY()

public:
	AHotPointCasseReseau();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	/** Serveur : un objet casse ; un objet revient */
	void Ajouter(int32 Objet, const FVector& Elan, float Temps);
	void Retirer(int32 Objet);

	const TArray<FHotPointCasseItem>& GetItems() const { return Casses; }

	/** Empreinte du catalogue du serveur (nombre d'objets et places) : l'invité compare la sienne */
	UPROPERTY(Replicated)
	int32 EmpreinteServeur = 0;

	UPROPERTY(Replicated)
	int32 ObjetsServeur = 0;

	/** Au plus ce nombre d'objets cassés à la fois (limites d'Unreal pour un tableau répliqué) : au-delà, le plus ancien revient */
	static constexpr int32 MaxCasses = 2000;

private:
	/** Les objets cassés : Unreal n'envoie que les cases qui changent (un ajout à la fin, un retrait par échange avec la dernière) */
	UPROPERTY(ReplicatedUsing = OnRep_Casses)
	TArray<FHotPointCasseItem> Casses;

	/** Chez l'invité : ce qui est apparu et ce qui a disparu depuis la liste d'avant */
	UFUNCTION()
	void OnRep_Casses(const TArray<FHotPointCasseItem>& Avant);
};

/** Le rappel de chaque pas de la physique (composant : passe avant le pas des voitures, qui sont des acteurs) */
UCLASS(NotBlueprintable)
class HOTPOINT_API UHotPointCassePas : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointCassePas();
	virtual void AsyncPhysicsTickComponent(float DeltaTime, float SimTime) override;
};

/** Un objet qui vole (ou un éclat) : décor local, une boîte soumise à la physique qui ne touche que le sol et les murs */
UCLASS(NotPlaceable, Transient)
class HOTPOINT_API AHotPointCasseMorceau : public AActor
{
	GENERATED_BODY()

public:
	AHotPointCasseMorceau();
	virtual void Tick(float DeltaSeconds) override;

	/**
	 * Lance le morceau : Maillage (et ses matières) à la place Transfo ; Boite : la boîte du maillage (dans son repère) ; Vitesse [cm/s],
	 * Rotation [rad/s] ; Duree [s] avant qu'il rapetisse et disparaisse.
	 */
	void Lancer(UStaticMesh* Maillage, const TArray<UMaterialInterface*>& Matieres, const FTransform& Transfo, const FBox& Boite,
		const FVector& Vitesse, const FVector& Rotation, float MasseKg, float Duree);

	/** Range le morceau (caché, sans physique) */
	void Ranger();

	bool EstLibre() const { return !bEnVol; }
	double GetDepart() const { return Depart; }

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> Corps;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Forme;

private:
	bool bEnVol = false;
	double Depart = 0.0;
	float DureeVol = 6.f;
	FVector EchelleForme = FVector::OneVector;
};

/** Ce que la casse a fait depuis le début de la partie, sur cette machine (essais, journal) */
struct FHotPointCasseMesures
{
	/** Objets cassés par une voiture calculée ici (serveur : toutes ; invité : la sienne) */
	int32 Chocs = 0;
	/** Chocs qui ont retiré de la vitesse (le limiteur laisse passer) ; plus grande part retirée en un pas */
	int32 Pertes = 0;
	double PerteMaxPart = 0.0;
	/** Invité : chocs prédits, confirmés par le serveur, rendus faute de confirmation ; objets cassés reçus du serveur */
	int32 Predits = 0;
	int32 Confirmes = 0;
	int32 NonConfirmes = 0;
	int32 Recus = 0;
	/** Objets revenus à leur place */
	int32 Retours = 0;
	/** Doubles et éclats lancés */
	int32 Envols = 0;
	int32 Eclats = 0;
	/** Voitures suivies au dernier recensement */
	int32 Voitures = 0;
	/** Serveur : secousses de caméra envoyées aux conducteurs, et la plus forte échelle envoyée */
	int32 Secousses = 0;
	float SecousseMax = 0.f;
	/** Vitres (07/11) : au catalogue ; cassées par une balle, au coude, par une voiture ; crimes « vitre brisée » envoyés (serveur) */
	int32 Vitres = 0;
	int32 VitresBalle = 0;
	int32 VitresCoude = 0;
	int32 VitresVoiture = 0;
	int32 CrimesVitre = 0;
	/** Sons de casse (08/11) : variantes chargées ; sons demandés (un par objet cassé près de la caméra, cette machine) */
	int32 SonsCharges = 0;
	int32 Sons = 0;
};

/**
 * La casse sur une machine : le catalogue des objets, la grille, le contact à chaque pas de la physique, l'état de chaque objet, les
 * morceaux qui volent. Le serveur crée AHotPointCasseReseau. Inactive s'il n'y a aucun objet cassable dans la carte.
 */
UCLASS()
class HOTPOINT_API UHotPointCasseSousSysteme : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Le pas de la physique (UHotPointCassePas) */
	void PasPhysique(float Dt, float TempsSim);

	/** La liste répliquée a changé (chez l'invité) */
	void SurAjoutServeur(const FHotPointCasseItem& Item);
	void SurRetraitServeur(const FHotPointCasseItem& Item);
	/** L'acteur réseau est là (serveur ou invité) */
	void DefinirReseau(AHotPointCasseReseau* Reseau);

	// ---- lecture (essais, journal)
	bool EstActive() const { return bActive; }
	int32 NombreObjets() const { return Objets.Num(); }
	int32 NombreCasses() const;
	bool EstCasse(int32 Objet) const { return Etats.IsValidIndex(Objet) && Etats[Objet] != EEtat::Intact; }
	int32 Empreinte() const { return EmpreinteCatalogue; }
	const FHotPointCasseMesures& GetMesures() const { return Mesures; }
	const FHotPointCasseReglages& GetReglages() const { return Reglages; }
	const TArray<FHotPointCasseType>& GetTypes() const { return Types; }
	AHotPointCasseReseau* GetReseau() const { return Reseau.Get(); }
	/** Le pied de l'objet (monde, cm), son type (index dans GetTypes()) ; faux si le numéro n'existe pas */
	bool InfosObjet(int32 Objet, FVector& Pied, int32& Type) const;
	/** Morceaux en vol */
	int32 MorceauxEnVol() const;

	/** Essais : temps de retour forcé pour tous les types (négatif : celui du CSV) ; à appeler avant le début de la partie */
	static void ForcerRetourPourEssai(float RetourS);

	/**
	 * Essais (serveur) : casse d'un coup les N objets intacts de ce type les plus proches de Place, comme une voiture qui passerait à
	 * VitesseCmS en s'éloignant de Place (le pire cas des images par seconde) ; rend le nombre cassé
	 */
	int32 CasserPourEssai(FName Type, const FVector& Place, int32 N, double VitesseCmS);

	// ---- vitres (07/11, fiche TM3e « Vitres cassables »)
	/** Serveur : une balle a touché la plaque de collision n° Instance (l'ordre de Vitres.csv) ; à défaut, la vitre sous Point */
	void CasserVitreParBalle(int32 Instance, const FVector& Point, const FVector& Direction, AActor* Tireur);
	/** Serveur : un joueur à pied casse cette vitre au coude (E maintenu, AHotPointVitreProche) */
	void CasserVitreAuCoude(int32 Objet, APawn* Auteur);
	void ToucherTronc(const FHitResult& Impact);
	/** Serveur : casse la vitre intacte sous Point (à 30 cm près de son plan) ; vrai si une vitre a cassé */
	bool FrapperVitre(const FVector& Point, const FVector& Direction, AActor* Auteur);
	int32 NombreVitres() const { return Vitres.Num(); }
	/** L'objet de la casse de la vitre n° Vitre (ordre de Vitres.csv), INDEX_NONE sinon */
	int32 ObjetDeVitre(int32 Vitre) const { return ObjetsVitres.IsValidIndex(Vitre) ? ObjetsVitres[Vitre] : INDEX_NONE; }
	/** La vitre d'un objet (nul si l'objet n'est pas une vitre) */
	const FHotPointVitre* VitreDeObjet(int32 Objet) const;
	/** Serveur : la cible de E d'un joueur (nul s'il n'en a pas encore) */
	AHotPointVitreProche* VitreProcheDe(const APlayerController* Joueur) const;
	/** Serveur : la collision des vitres (pour les balles) */
	AHotPointCasseVitres* GetPorteurVitres() const { return PorteurVitres.Get(); }
	/** Plaques de verre brisé posées en ce moment (cette machine) */
	int32 PlaquesPosees() const { return PlaqueDeObjet.Num(); }
	/** Solides à pied (08/11) : boîtes posées en ce moment (cette machine), et si cet objet en a une */
	int32 SolidesPoses() const { return SolideDeObjet.Num(); }
	bool ASolide(int32 Objet) const { return SolideDeObjet.Contains(Objet); }

	/** Essais : des vitres à la place de Vitres.csv, sur toutes les machines (nul : le fichier) ; à appeler avant le début de la partie */
	static void ForcerVitresPourEssai(const TArray<FHotPointVitre>* InVitres);

private:
	enum class EEtat : uint8 { Intact, Predit, Casse };

	struct FFamille
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Composant;
		int32 Type = INDEX_NONE;
		bool bArbre = false;
		FBox Boite = FBox(ForceInit);
	};

	struct FObjet
	{
		int32 Famille = INDEX_NONE;
		int32 Instance = INDEX_NONE;
		/** La place d'origine de l'instance (repère du composant) */
		FTransform Origine;
		/** Pied (monde), bas et haut [cm] */
		FVector Pied = FVector::ZeroVector;
		float Bas = 0.f;
		float Haut = 0.f;
		/** Une vitre : son n° dans Vitres (Instance : sa plaque de collision, serveur) ; INDEX_NONE pour le mobilier */
		int32 Vitre = INDEX_NONE;
	};

	struct FVoiture
	{
		TWeakObjectPtr<APawn> Pion;
		TWeakObjectPtr<UPrimitiveComponent> Corps;
		FVector Demi = FVector(225.0, 90.0, 60.0);
		bool bPrecedent = false;
		FVector PlacePrecedente = FVector::ZeroVector;
		FHotPointCasseLimiteur Limiteur;
		/** Serveur : la plus forte perte de vitesse de ce pas, pas encore envoyée en secousse [km/h] */
		double SecousseKmh = 0.0;
	};

	/** Un objet cassé pendant un pas de la physique, à traiter sur le fil du jeu */
	struct FChocPas
	{
		int32 Objet = INDEX_NONE;
		FVector Elan = FVector::ZeroVector;
		/** Place et cap de la voiture (côté du choc, pour lancer le morceau vers l'extérieur) */
		FVector PlaceVoiture = FVector::ZeroVector;
	};

	void Construire(UWorld& Monde);
	void RecenserVoitures();
	/** Serveur : la secousse de caméra de chaque conducteur qui vient de perdre de la vitesse */
	void EnvoyerSecousses();
	bool EstServeur() const;
	/** L'objet disparaît de sa place, et vole si on est près ; bEnvol faux : il disparaît seulement */
	void Casser(int32 Objet, const FVector& Elan, const FVector& PlaceVoiture, bool bEnvol);
	void Restaurer(int32 Objet);
	void Envoler(int32 Objet, const FVector& Elan, const FVector& PlaceVoiture);
	AHotPointCasseMorceau* PrendreMorceau(TArray<TObjectPtr<AHotPointCasseMorceau>>& Reserve, int32 Max);
	bool PresDUneCamera(const FVector& Place, double DistanceCm) const;
	void FaireRevenir(double Maintenant);
	double TempsServeur() const;
	/** Serveur : met l'objet dans la liste répliquée (pleine : le plus ancien revient tout de suite) */
	void AjouterAuReseau(int32 Objet, const FVector& Elan);
	/** Serveur : casse un objet intact hors d'un pas de la physique (balle, coude, essais) */
	void CasserServeur(int32 Objet, const FVector& Elan, const FVector& PlaceRef);
	/** Les vitres : plaque de verre brisé, collision (serveur), éclats */
	void CasserVitre(int32 Objet, const FVector& Elan, bool bEnvol);
	void RestaurerVitre(int32 Objet);
	void EclatsVitre(int32 Objet, const FVector& Elan);
	/** Serveur : le crime « vitre brisée » (vitrine de commerce brisée à pied par un joueur) */
	void DiffuserCrimeVitre(int32 Objet, AActor* Auteur);
	/** Serveur : la cible de E de chaque joueur à pied (toutes les 0,25 s) */
	void MettreAJourVitresProches();
	/** L'objet vitre intact le plus proche de Point à moins de DistanceCm (DansVitre à MargeCm si MargeCm > 0) ; INDEX_NONE sinon */
	int32 ChercherVitre(const FVector& Point, double DistanceCm, double MargeCm) const;
	/** Les poses de la vitre : plaque de collision (serveur) et plaque de verre brisé */
	FTransform PoseCollision(const FHotPointVitre& V) const;
	FTransform PosePlaque(const FHotPointVitre& V) const;
	/** Les sons de casse (08/11) : variantes de chaque famille du CSV, atténuation et limite de sons à la fois ; un son au cassage */
	void ChargerSons();
	void JouerSon(int32 Type, const FVector& Place, double VitesseCmS);
	/** Solides à pied (08/11) : les boîtes des objets intacts près des joueurs à pied (toutes les 0,2 s) ; un objet cassé perd la sienne */
	void MettreAJourSolides();
	void RetirerSolide(int32 Objet);
	/** La boîte d'un objet (monde) : centre, rotation, demi-tailles [cm] ; faux pour une vitre ou un objet sans composant */
	bool BoiteSolide(int32 Objet, FVector& Centre, FQuat& Rotation, FVector& Demi) const;

	bool bActive = false;
	TArray<FHotPointCasseType> Types;
	FHotPointCasseReglages Reglages;
	TArray<FFamille> Familles;
	TArray<FObjet> Objets;
	TArray<EEtat> Etats;
	FHotPointCasseGrille Grille;
	int32 EmpreinteCatalogue = 0;

	struct FEntaille
	{
		double DernierImpact = 0.;
		int32 Coups = 0;
	};
	TMap<int32, FEntaille> Entailles;
	TArray<FVoiture> Voitures;
	double ProchainRecensement = 0.0;
	TArray<FChocPas> ChocsDuPas;
	/** Invité : objets cassés chez lui, en attente du serveur (temps local) */
	TMap<int32, double> EnAttente;
	/** Serveur : prochain contrôle des retours */
	double ProchainRetour = 0.0;

	TWeakObjectPtr<AHotPointCasseReseau> Reseau;
	TWeakObjectPtr<AActor> Rappel;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AHotPointCasseMorceau>> Doubles;
	UPROPERTY(Transient)
	TArray<TObjectPtr<AHotPointCasseMorceau>> PetitsMorceaux;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> Cube;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> MatiereEclat;
	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UMaterialInstanceDynamic>> MatieresEclats;

	FHotPointCasseMesures Mesures;
	FRandomStream Hasard;
	bool bEmpreinteVerifiee = false;

	// vitres : celles du catalogue (ordre de Vitres.csv), l'objet de chacune, la collision (serveur), les plaques de verre brisé
	TArray<FHotPointVitre> Vitres;
	TArray<int32> ObjetsVitres;
	TWeakObjectPtr<AHotPointCasseVitres> PorteurVitres;
	TWeakObjectPtr<UInstancedStaticMeshComponent> PlaquesBrisees;
	bool bPlaqueCube = false;
	TMap<int32, int32> PlaqueDeObjet;
	TArray<int32> PlaquesLibres;
	// DA2 (28/12) : les devantures des immeubles modernes ont une vraie vitre transparente (instance SM_FAC_Vitre des façades).
	// Cassée : elle est cachée (on voit et on passe), des dents de verre restent au cadre. Fait sur chaque machine d'après la
	// liste répliquée ; une façade pas encore chargée est reprise dans Tick (SuivreVerres).
	struct FVerreCache
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Composant;
		int32 Instance = INDEX_NONE;
		FTransform Origine;
	};
	TMap<int32, FVerreCache> VerresCaches;
	TSet<int32> VerresEnAttente;
	TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> FacadesVerre;
	double ProchainVerreS = 0.0;
	bool CacherVerre(int32 Objet, bool bRecenser);
	void MontrerVerre(int32 Objet);
	void SuivreVerres();
	TWeakObjectPtr<UInstancedStaticMeshComponent> DentsVerre;
	TMap<int32, int32> DentDeObjet;
	TArray<int32> DentsLibres;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> MaillageEclatVerre;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> MatiereVerre;
	TMap<TWeakObjectPtr<APlayerController>, TWeakObjectPtr<AHotPointVitreProche>> VitresProches;
	double ProchaineVisee = 0.0;

	// sons : les variantes chargées (une liste par famille), la famille de chaque type, l'atténuation et la limite de la casse
	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundBase>> SonsVariantes;
	TMap<FName, TArray<int32>> SonsDeFamille;
	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> AttenuationCasse;
	UPROPERTY(Transient)
	TObjectPtr<USoundConcurrency> ConcurrenceCasse;

	// solides à pied : la réserve de boîtes, l'objet de chacune (INDEX_NONE : libre), la boîte de chaque objet
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> Solides;
	TArray<int32> ObjetDeSolide;
	TMap<int32, int32> SolideDeObjet;
	double ProchainsSolides = 0.0;

	static float RetourForce;
	static bool bVitresForcees;
	static TArray<FHotPointVitre> VitresForcees;
};
