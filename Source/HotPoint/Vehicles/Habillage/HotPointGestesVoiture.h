// Les gestes des joueurs autour des voitures (fiche TC1 E21, S2, 12/11) : monter, descendre, forcer une voiture garée ou rare, sortir
// un conducteur, être sorti. Animations : CarInteractAnimations_VOL1 reciblées sur Manny (/Game/Animations/Reciblees/CIA) ; réglages et
// mesures de nos copies : Data/GestesVoiture.csv ; règles : Data/GestesVoiture_Reglages.csv.
//
// Méthode (celle des blessés de S5, UHotPointBlessure) :
//   1. L'ÉTAT, décidé par le serveur et répliqué (aux joueurs arrivés après aussi) : le geste, la voiture, l'heure du serveur au début.
//      Le composant est ajouté au personnage par le serveur à son premier geste (répliqué comme tout composant) : le personnage n'est
//      pas touché. Branchements : les événements OnMonte et OnDescendu (UHotPointEvenements), le maintien de E sur une voiture
//      (AHotPointVoiture::DebutMaintien, FinMaintien) et « sortir le conducteur » (AHotPointVoiture::Interagir).
//   2. Le GESTE, joué sur chaque machine qui affiche (jamais un serveur dédié), décalé de l'heure du serveur :
//      - monter : le personnage est déjà caché au volant (la règle ne change pas) ; une DOUBLURE (copie du corps : meneur, pièces, peau,
//        corpulence) joue l'entrée à la portière du conducteur, attachée à la voiture, et s'efface à la fin ou dès que la voiture roule ;
//      - descendre, être sorti, forcer, ouvrir de force : le personnage lui-même, en montage dynamique sur le créneau DefaultSlot
//        (UAnimInstance::PlaySlotAnimationAsDynamicMontage, Engine/Classes/Animation/AnimInstance.h l.591) ; arrêté s'il court.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/SoftObjectPath.h"
#include "HotPointGestesVoiture.generated.h"

class AHotPointPersonnage;
class ACharacter;
class AHotPointVoiture;
class UAnimMontage;
class UAnimSequenceBase;
class USkeletalMeshComponent;

UENUM()
enum class EHotPointGesteVoiture : uint8
{
	Aucun,
	Monter,
	Descendre,
	Forcer,
	OuvrirDeForce,
	EtreSorti
};

/** Une ligne de Data/GestesVoiture.csv : l'animation d'un geste, comment la jouer, et la mesure de notre copie.
 *  Nom : MONTER, DESCENDRE, FORCER, OUVRIR_DE_FORCE, ETRE_SORTI ; « _DROITE » : la variante par la portière droite (volant à droite,
 *  sortie ou personnage du côté droit), sinon celle de gauche sert. */
struct FHotPointLigneGesteVoiture
{
	FName Nom;
	FSoftObjectPath Animation;
	float Cadence = 1.f;
	/** Le début et la fin joués dans l'animation [s] (fin 0 : jusqu'au bout) */
	float DebutS = 0.f;
	float FinS = 0.f;
	bool bBoucle = false;
	float FonduS = 0.15f;
	/** Joué par une doublure posée à la portière (monter) plutôt que par le personnage */
	bool bDoublure = false;
	/** Le bassin au début et à la fin de notre copie (repère du maillage de Manny, cm ; mesurer_gestes.py) */
	FVector BassinDebut = FVector::ZeroVector;
	FVector BassinFin = FVector::ZeroVector;

	/** La durée jouée à cette cadence [s] (0 pour une boucle) */
	float DureeJouee(float Longueur) const;
};

/** Les règles (Data/GestesVoiture_Reglages.csv) */
struct FHotPointReglagesGestesVoiture
{
	/** Sortir un conducteur : durée du maintien de E [s], vitesse au-dessus de laquelle la voiture n'est plus « arrêtée » [cm/s] */
	float DureeSortirS = 1.5f;
	float VitesseArretCmS = 195.f;
	/** La doublure de « monter » s'efface quand la voiture dépasse cette vitesse [cm/s] */
	float VitesseEffacerDoublureCmS = 280.f;
	/** Un geste du personnage s'arrête s'il va plus vite que ça [cm/s] */
	float VitesseArretGesteCmS = 250.f;
	/** Le siège du conducteur d'après le volant de la voiture détaillée (recul, hauteur sous le volant) [cm] */
	float SiegeReculCm = 45.f;
	float SiegeSousVolantCm = 25.f;
};

namespace HotPointGestesVoiture
{
	HOTPOINT_API FString CheminGestes();
	HOTPOINT_API FString CheminReglages();
	/** Les lignes d'un texte au format de Data/GestesVoiture.csv ; faux et la raison si un geste est inconnu ou une colonne manque */
	HOTPOINT_API bool LireGestesTexte(const FString& Texte, TMap<FName, FHotPointLigneGesteVoiture>& Out, FString& Erreur);
	HOTPOINT_API bool LireReglagesTexte(const FString& Texte, FHotPointReglagesGestesVoiture& Out, FString& Erreur);
	/** Les tableaux (lus une fois ; Recharger pour les relire) */
	HOTPOINT_API const TMap<FName, FHotPointLigneGesteVoiture>& Gestes();
	/** La ligne d'un geste, côté droit si demandé et s'il existe, sinon côté gauche ; nul si rien */
	HOTPOINT_API const FHotPointLigneGesteVoiture* Ligne(EHotPointGesteVoiture Geste, bool bDroite);
	HOTPOINT_API const FHotPointReglagesGestesVoiture& Reglages();
	HOTPOINT_API void Recharger();
	HOTPOINT_API FName NomDuGeste(EHotPointGesteVoiture Geste);

	/** Serveur : cet acteur peut-il sortir le conducteur de cette voiture ? (arrêtée, conduite par un joueur de l'autre camp) */
	HOTPOINT_API bool PeutSortirConducteur(const AHotPointVoiture* Voiture, const AHotPointPersonnage* Acteur, FString* Raison = nullptr);
	/** Serveur : sort le conducteur (il joue « être sorti ») ; un bandit prend le volant (vol), un policier non. Faux si impossible. */
	HOTPOINT_API bool ServeurSortirConducteur(AHotPointVoiture* Voiture, AHotPointPersonnage* Acteur);
	/** Serveur : le maintien de E sur une voiture commence ou finit (forcer une garée, ouvrir de force une conduite) */
	HOTPOINT_API void ServeurDebutMaintien(AHotPointVoiture* Voiture, AHotPointPersonnage* Acteur);
	HOTPOINT_API void ServeurFinMaintien(AHotPointVoiture* Voiture, AHotPointPersonnage* Acteur, bool bTermine);
	/** Le siège du conducteur et le sol sous lui (monde), le sens pour y entrer depuis sa portière, et si le volant est à droite :
	 *  d'après le volant de la voiture détaillée, sinon d'après la boîte (volant à gauche) */
	HOTPOINT_API FVector SiegeConducteur(const AHotPointVoiture* Voiture, FVector& VersInterieur, float& SolZ, bool& bVolantADroite);
	/** Ce personnage est-il du côté droit de la voiture ? */
	HOTPOINT_API bool CoteDroit(const AHotPointVoiture* Voiture, const AActor* Personnage);
}

/** L'état répliqué d'un geste */
USTRUCT()
struct FHotPointGesteVoitureEtat
{
	GENERATED_BODY()

	UPROPERTY()
	EHotPointGesteVoiture Geste = EHotPointGesteVoiture::Aucun;

	UPROPERTY()
	TObjectPtr<AHotPointVoiture> Voiture = nullptr;

	/** L'heure du serveur au début (AGameStateBase::GetServerWorldTimeSeconds) */
	UPROPERTY()
	double Debut = 0.0;

	/** Change à chaque geste (le même geste rejoué) */
	UPROPERTY()
	uint8 Numero = 0;
};

/** La doublure de « monter » : une copie du corps, seulement à l'écran (jamais répliquée) */
UCLASS(NotPlaceable, Transient)
class HOTPOINT_API AHotPointDoublureGeste : public AActor
{
	GENERATED_BODY()

public:
	AHotPointDoublureGeste();
	USkeletalMeshComponent* GetMeneur() const { return Meneur; }
	/** Recopie le corps de ce personnage (meneur, pièces, peau, corpulence) ; le nombre de pièces */
	int32 Copier(const ACharacter* Personnage);

private:
	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> Meneur;
};

/** Les gestes d'un personnage autour des voitures */
UCLASS(ClassGroup = (HotPoint))
class HOTPOINT_API UHotPointGestesVoiture : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointGestesVoiture();

	/** Serveur : le composant de ce personnage, créé à la première demande (répliqué) */
	static UHotPointGestesVoiture* Pour(ACharacter* Personnage);
	/** Le composant de ce personnage s'il en a un (toutes les machines) */
	static UHotPointGestesVoiture* De(const AActor* Personnage);

	/** Serveur : commence un geste (remplace le précédent) */
	void ServeurJouer(EHotPointGesteVoiture Geste, AHotPointVoiture* Voiture);
	/** Serveur : arrête le geste en cours (seulement s'il est SeulementSi, sauf Aucun : n'importe lequel) */
	void ServeurArreter(EHotPointGesteVoiture SeulementSi = EHotPointGesteVoiture::Aucun);

	const FHotPointGesteVoitureEtat& GetEtat() const { return Etat; }
	/** Ce qui est joué sur cette machine (essais) */
	EHotPointGesteVoiture GetGesteAffiche() const { return Affiche; }
	AActor* GetDoublure() const { return Doublure.Get(); }
	bool JoueUnMontage() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnRep_Etat();

	/** Montre l'état sur cette machine (rien sur un serveur dédié) */
	void Afficher();
	void Effacer(float Fondu);
	double HeureServeur() const;
	ACharacter* GetPersonnage() const;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	FHotPointGesteVoitureEtat Etat;

	EHotPointGesteVoiture Affiche = EHotPointGesteVoiture::Aucun;
	uint8 NumeroAffiche = 255;
	TWeakObjectPtr<UAnimMontage> MontageJoue;
	TWeakObjectPtr<AActor> Doublure;
	TWeakObjectPtr<AHotPointVoiture> AutoPorte;
	bool bPorteDroite = false;
	float DureePorte = 0.f;
	/** L'heure (du monde de cette machine) où l'affichage finit ; 0 : boucle, jusqu'au prochain état */
	double FinAffichage = 0.0;
};

/** Branche les événements du serveur (monter, descendre) sur les gestes */
UCLASS()
class HOTPOINT_API UHotPointGestesVoitureSysteme : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;

private:
	void SurMonte(AActor* Joueur, AActor* Voiture);
	void SurDescendu(AActor* Joueur, AActor* Voiture, bool bSaut);
};
