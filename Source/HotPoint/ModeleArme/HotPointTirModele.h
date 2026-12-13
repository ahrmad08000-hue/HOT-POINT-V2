// Le tir par le modèle d'arme, entre le joueur et le serveur (atelier B ; modèle : HotPointModeleArme.h).
//
// UHotPointTirModele se pose sur n'importe quel acteur qui implémente IHotPointTireur, lui-même ou par un de ses composants
// (UHotPointTireurPersonnage pour le personnage du pack ; le tireur d'essai). Rien ne tourne tant qu'il n'est pas posé : le modèle
// d'arme n'a aucun service qui se crée seul. Chemin d'un tir :
//   1. chez le joueur : TirerLocal() lit l'arme, l'état, l'œil et la visée, tire avec SA copie du modèle (affichage immédiat : trait,
//      recul, réticule) et envoie au serveur une INTENTION : numéro, heure commune (heure du serveur vue par le joueur), état,
//      œil, visée, et le trait qu'il a affiché ;
//   2. chez le serveur : ServeurRecevoir() vérifie le numéro (exactement le suivant ; une fois bon, il est consommé même si le tir
//      est refusé plus bas, et ce tir refusé compte dans la copie du serveur), l'arme en main, la visée (à tolerance_visee_deg au
//      plus de la visée que LUI connaît), l'état (un joueur ne peut pas se dire plus précis que ce que voit le serveur : sinon l'état
//      du serveur est pris), et, seulement si bDelaisActifs, la cadence, le sprint et le délai course → tir. L'heure n'est jamais
//      un motif de refus : hors de sa fenêtre, le serveur prend la sienne (NbHeuresCorrigees). Puis il refait le tir avec SA copie
//      du modèle et la même graine. Avec les mêmes entrées, le trait est exactement celui du joueur ; sinon le trait du serveur
//      fait foi (NbTraitsCorriges). But (chef, 16/11) : aucun tir honnête perdu.
//   3. OnTirServeur(Oeil, Resultat) : le système qui trace et applique les dégâts (le tir du pack, nos armes) s'y abonne.
// Le sel de la graine est tiré par le serveur et n'est envoyé qu'au propriétaire (un autre joueur ne peut pas prévoir ses tirs).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Info.h"
#include "ModeleArme/HotPointModeleArme.h"
#include "ModeleArme/HotPointFileTirs.h"
#include "HotPointTirModele.generated.h"

/** Trois flottants exacts (la visée et l'œil voyagent sans arrondi : le serveur refait le même calcul au bit près) */
USTRUCT()
struct FHotPointVecteurExact
{
	GENERATED_BODY()

	UPROPERTY()
	float X = 0.f;
	UPROPERTY()
	float Y = 0.f;
	UPROPERTY()
	float Z = 0.f;

	FHotPointVecteurExact() = default;
	explicit FHotPointVecteurExact(const FVector& V) : X(static_cast<float>(V.X)), Y(static_cast<float>(V.Y)), Z(static_cast<float>(V.Z)) {}
	FVector Vecteur() const { return FVector(X, Y, Z); }
};

/** Un tir tel que le joueur l'annonce (une intention ; rien n'y est cru sans contrôle) */
USTRUCT()
struct FHotPointTirAnnonce
{
	GENERATED_BODY()

	UPROPERTY()
	FName Arme;
	UPROPERTY()
	uint32 Numero = 0;
	/** Heure du tir sur l'horloge commune (heure du serveur vue par le joueur) */
	UPROPERTY()
	double HeureS = 0.0;
	UPROPERTY()
	FHotPointEtatTireur Etat;
	UPROPERTY()
	FHotPointVecteurExact Oeil;
	UPROPERTY()
	FHotPointVecteurExact Visee;
	/** Le trait que le joueur a affiché (contrôle : le serveur doit trouver le même) */
	UPROPERTY()
	FHotPointVecteurExact Trait;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurTirModele, const FVector& /*Oeil*/, const FHotPointResultatTir& /*Resultat*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurRefusTirModele, const FHotPointTirAnnonce& /*Tir*/, EHotPointRefusTir /*Raison*/);

UCLASS(ClassGroup = (HotPoint), meta = (BlueprintSpawnableComponent))
class UHotPointTirModele : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointTirModele();

	static UHotPointTirModele* De(const AActor* Acteur);

	// ---- Chez le joueur qui tire ----

	/**
	 * Tire maintenant avec l'arme en main ; vrai si le tir part (Sortie : directions, recul, réticule à afficher tout de suite).
	 * Faux seulement : sans tireur ou pour une arme absente de ModeleArme.csv (Raison = ArmeInconnue : le chemin du pack doit tirer
	 * lui-même), ou, si bDelaisActifs, pour un délai (Sprint, CourseVersTir, Cadence : le tir ne part pas). Sans sel encore reçu,
	 * le tir part quand même (graine provisoire à l'affichage ; le serveur refait le tir avec la vraie et son trait fait foi).
	 */
	bool TirerLocal(FHotPointResultatTir& Sortie, EHotPointRefusTir* Raison = nullptr);
	/** L'ouverture du réticule maintenant [deg] (même valeur que celle du serveur) */
	float ReticuleDeg() const;

	// ---- Chez le serveur ----

	/** Vérifie et refait un tir annoncé ; vrai s'il est accepté (public pour le banc d'essai) */
	bool ServeurRecevoir(const FHotPointTirAnnonce& Tir);

	FHotPointSurTirModele OnTirServeur;
	FHotPointSurRefusTirModele OnRefus;
	/** Chez le joueur : son tir affiché (effets, recul) */
	FHotPointSurTirModele OnTirLocal;

	int32 GetSel() const { return Sel; }
	int32 GetNbAcceptes() const { return NbAcceptes; }
	int32 GetNbRefus() const { return NbRefus; }
	int32 GetNbTraitsCorriges() const { return NbTraitsCorriges; }
	int32 GetNbEtatsCorriges() const { return NbEtatsCorriges; }
	int32 GetNbHeuresCorrigees() const { return NbHeuresCorrigees; }
	int32 GetNbOeilsCorriges() const { return NbOeilsCorriges; }

	/** Délais du modèle (cadence, sprint, course → tir) : faux par défaut, la cadence du pack reste seule. Le serveur décide
	 *  (la valeur du serveur est envoyée au propriétaire) ; à poser avant le premier tir. */
	void SetDelaisActifs(bool bActifs) { bDelaisActifs = bActifs; }
	bool GetDelaisActifs() const { return bDelaisActifs; }

	/** La file de tirs (chose 17, faux par défaut) : un tir en trop attend son tour au lieu d'être refusé ; OnTirServeur part à son
	 *  tour, jamais deux à moins d'un intervalle de cadence, avec HeureTirS = l'heure à laquelle le juger. Serveur. */
	void SetFileDeTirs(bool bActive);
	bool GetFileDeTirs() const { return bFileDeTirs; }
	/** L'œil annoncé borné autour de la tête (livraison 4 ; atelier A : interrupteur HotPoint.JoueurPack.OeilBorne). Faux : l'œil
	 *  annoncé est rendu tel quel (illisible : la tête), comme avant la livraison 4. Vrai par défaut (atelier B). Serveur. */
	void SetBornerOeil(bool bActif) { bBornerOeil = bActif; }
	bool GetBornerOeil() const { return bBornerOeil; }
	/** Serveur, à chaque image (et les essais) : exécute les tirs dont le tour est venu */
	void ServeurSuivreFile();
	int32 GetNbEnFile() const { return File.Attente.Num(); }
#if WITH_EDITOR
	/** Banc d'essai seulement : oublier le sel (comme un joueur chez qui il n'est pas encore arrivé) */
	void EssaiViderSel() { Sel = 0; }
#endif
	EHotPointRefusTir GetDernierRefus() const { return DernierRefus; }
	const FHotPointModeleArme& GetModeleLocal() const { return ModeleLocal; }
	const FHotPointModeleArme& GetModeleServeur() const { return ModeleServeur; }

	/** L'heure commune sur cette machine (heure du serveur ; heure du monde sans état du jeu) */
	double HeureCommune() const;

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** L'appel au serveur (public : n'importe quel client peut l'envoyer avec n'importe quoi ; le serveur vérifie tout) */
	UFUNCTION(Server, Reliable)
	void ServerTirer(const FHotPointTirAnnonce& Tir);

	/** Le tireur : le propriétaire s'il implémente IHotPointTireur, sinon son composant qui l'implémente (UHotPointTireurPersonnage) */
	const IHotPointTireur* Tireur() const;

private:
	bool Refuser(const FHotPointTirAnnonce& Tir, EHotPointRefusTir Raison);
	/** Refus après le contrôle du numéro : le tir a eu lieu chez le joueur, la copie du serveur le compte aussi (sans balle) */
	bool RefuserApresNumero(const FHotPointTirAnnonce& Tir, EHotPointRefusTir Raison, FName ArmeServeur, const FHotPointEtatTireur& EtatServeur, double Heure, const FVector& ViseeServeur);

	/** Délais du modèle : voir SetDelaisActifs */
	UPROPERTY(EditAnywhere, Replicated, Category = "HotPoint")
	bool bDelaisActifs = false;

	/** La file de tirs : voir SetFileDeTirs (serveur seulement) */
	UPROPERTY(EditAnywhere, Category = "HotPoint")
	bool bFileDeTirs = false;
	/** L'œil borné : voir SetBornerOeil (serveur seulement) */
	bool bBornerOeil = true;
	FHotPointFileTirs File;
	/** Les tirs en file : œil et résultat, par numéro de file */
	TMap<int32, TPair<FVector, FHotPointResultatTir>> EnFile;
	int32 ProchainIdFile = 0;

	/** Le sel de la graine (tiré par le serveur, envoyé au seul propriétaire) */
	UPROPERTY(Replicated)
	int32 Sel = 0;

	FHotPointModeleArme ModeleLocal;
	FHotPointModeleArme ModeleServeur;
	uint32 DernierNumeroServeur = 0;
	double DerniereHeureServeur = -1.0e9;
	int32 NbAcceptes = 0;
	int32 NbRefus = 0;
	int32 NbTraitsCorriges = 0;
	int32 NbEtatsCorriges = 0;
	int32 NbHeuresCorrigees = 0;
	int32 NbOeilsCorriges = 0;
	EHotPointRefusTir DernierRefus = EHotPointRefusTir::Aucun;
};

/**
 * Un tireur sans corps pour les bancs d'essai (et l'exemple d'implémentation de l'interface) : son arme, son état, son œil et sa
 * visée sont posés à la main, chez le joueur et chez le serveur séparément (comme le verrait chaque machine).
 */
UCLASS(NotPlaceable)
class AHotPointTireurEssai : public AInfo, public IHotPointTireur
{
	GENERATED_BODY()

public:
	AHotPointTireurEssai();

	FName Arme = TEXT("FUSIL_ASSAUT");
	FHotPointEtatTireur Etat;
	FVector Oeil = FVector::ZeroVector;
	FVector Visee = FVector::ForwardVector;
	/** Sa vitesse vue par cette machine (élargit les bornes de l'œil) */
	FVector Vitesse = FVector::ZeroVector;

	UPROPERTY()
	TObjectPtr<UHotPointTirModele> Tir;

	virtual FName DonnerArmeEnMain() const override { return Arme; }
	virtual FHotPointEtatTireur DonnerEtatTireur() const override { return Etat; }
	virtual FVector DonnerOeil() const override { return Oeil; }
	virtual FVector DonnerVisee() const override { return Visee; }
	virtual FVector GetVelocity() const override { return Vitesse; }
};
