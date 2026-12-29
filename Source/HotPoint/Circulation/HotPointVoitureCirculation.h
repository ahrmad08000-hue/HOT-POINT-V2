// TM4 — circulation civile : une voiture de la circulation (fiche TASKS/TM4-circulation.md, éléments E2, E7, E8, E9, E10).
//
// Le serveur décide de tout : sa simulation (UHotPointCirculationSousSysteme) la fait avancer le long de sa voie et la pose ; la voiture
// n'a aucune fonction appelable par un client (aucun vol, aucune entrée : elle n'est ni volable ni conduisible, GAME_DESIGN §6).
// Réseau (étude §1.4, « estime à l'aveugle » du standard DIS IEEE 1278, comme la prédiction le long d'un rail des jeux de course) :
// le serveur n'envoie que (voie, voie suivante, abscisse, vitesse, accélération, décalage, instant du serveur) quand la prédiction du
// client s'écarterait de plus de 30 cm (ou qu'un feu, le klaxon ou le mode change) ; chaque client calcule la place le long du même
// réseau de voies (même fichier, même ordre) à chaque image, et lisse les écarts. Après un choc (physique), le serveur envoie lieu,
// rotation et vitesse ; le client suit en douceur. Coût mesuré : HotPoint.TM4.Charge.
// Ce qui se voit (tous sauf le serveur dédié) : le modèle du CSV, sa teinte, ses roues, et les données de matière (Custom Primitive Data,
// contrat avec voitures-3d TC1 E6) : 0-2 teinte, 3 saleté, 4 feux stop, 5 clignotant gauche, 6 clignotant droit, 7 phares.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "HotPointVoitureCirculation.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UPhysicalMaterial;
class UHotPointSonVoiture;
class FHotPointCirculationReseau;
struct FHotPointCircModele;

/** Ce que le serveur envoie : de quoi prédire la place de la voiture */
USTRUCT()
struct FHotPointEtatCirculation
{
	GENERATED_BODY()

	/** 0 sur sa voie, 1 en physique (choc), 2 accidentée */
	UPROPERTY() uint8 Mode = 0;
	UPROPERTY() int32 Voie = INDEX_NONE;
	UPROPERTY() int32 Suivante = INDEX_NONE;
	UPROPERTY() float S = 0.f;
	UPROPERTY() float V = 0.f;
	UPROPERTY() float A = 0.f;
	UPROPERTY() float Decalage = 0.f;
	UPROPERTY() float DecalageCible = 0.f;
	/** Instant du serveur de ces valeurs [s] (AGameStateBase::GetServerWorldTimeSeconds) */
	UPROPERTY() double Temps = 0.0;
	/** 1 feux stop, 2 clignotant gauche, 4 clignotant droit, 8 détresse */
	UPROPERTY() uint8 Feux = 0;
	/** Compteur de coups de klaxon */
	UPROPERTY() uint8 Klaxons = 0;
	/** En physique : lieu, rotation et vitesse du corps */
	UPROPERTY() FVector_NetQuantize10 Lieu = FVector::ZeroVector;
	UPROPERTY() FRotator Rotation = FRotator::ZeroRotator;
	UPROPERTY() FVector_NetQuantize10 Vitesse = FVector::ZeroVector;
};

/** Ce qui ne change pas : le modèle, la teinte, la saleté */
USTRUCT()
struct FHotPointApparenceCirculation
{
	GENERATED_BODY()

	/** Numéro unique de la voiture sur le serveur (journal, essais) */
	UPROPERTY() int32 Numero = INDEX_NONE;
	/** L'empreinte du réseau de voies du serveur (le client compare la sienne : repli si elles diffèrent) */
	UPROPERTY() uint32 Empreinte = 0;
	UPROPERTY() uint8 Modele = 0;
	/** 255 : la couleur du modèle */
	UPROPERTY() uint8 Teinte = 255;
	UPROPERTY() uint8 Salete = 0;
};

UCLASS(NotBlueprintable)
class HOTPOINT_API AHotPointVoitureCirculation : public AActor
{
	GENERATED_BODY()

public:
	AHotPointVoitureCirculation();

	// ---- serveur
	/** Avant FinishSpawning : son agent, son apparence et sa caisse (dimensions et masse du CSV) */
	void Preparer(int32 InAgent, const FHotPointApparenceCirculation& InApparence, const FHotPointCircModele& Modele, UPhysicalMaterial* Matiere);
	/** Le nouvel état à envoyer (le serveur le pose quand la prédiction du client dériverait) */
	void Publier(const FHotPointEtatCirculation& Nouvel);
	const FHotPointEtatCirculation& GetEtat() const { return Etat; }
	const FHotPointApparenceCirculation& GetApparence() const { return Apparence; }
	int32 GetAgent() const { return Agent; }
	UBoxComponent* GetCorps() const { return Corps; }
	UStaticMeshComponent* GetCarrosserie() const { return Carrosserie; }
	/** Le serveur la pose sur sa voie (hors physique) : lieu au sol et sens */
	void PoserSurVoie(const FVector& LieuSol, const FVector& Direction);
	/** Passe en physique (choc à venir) avec cette vitesse ; Revenir : de nouveau posée par la simulation */
	void PasserEnPhysique(const FVector& Vitesse);
	void RevenirSurVoie();
	bool EstEnPhysique() const { return bPhysique; }
	/** Demi-dimensions de la caisse [cm] */
	FVector GetDemiCaisse() const { return DemiCaisse; }

	// ---- toutes les machines
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** La place prédite à l'instant Maintenant [s du serveur] d'après un état reçu (voie, abscisse, vitesse) ; aussi utilisée par le
	 *  serveur pour savoir quand envoyer */
	static void Predire(const FHotPointCirculationReseau& Reseau, const FHotPointEtatCirculation& E, double Maintenant, int32& VoieOut,
		float& SOut, float& DecalageOut);

	/** Mesures (essais) : états reçus, plus grand saut d'une image à l'autre [cm] hors téléportation, coups de klaxon entendus */
	int32 NbEtatsRecus = 0;
	float SautMaxCm = 0.f;
	int32 KlaxonsEntendus = 0;
	/** Chocs prédits chez ce client (physique passée avant le serveur) */
	int32 ChocsPredits = 0;
	bool EstReseauDifferent() const { return bReseauDifferent; }
	bool EstEnPhysiqueLocale() const { return bPhysiqueLocale; }
	/** Le décalage de lissage en cours [cm] (essais) */
	FVector GetLissage() const { return Lissage; }

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Corps;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Carrosserie;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Roues;
	/** Le moteur (S1 : banque CIRC_* de la ligne du CSV, son_banque) ; aucun sur le serveur dédié */
	UPROPERTY(Transient) TObjectPtr<UHotPointSonVoiture> SonMoteur;

	UPROPERTY(ReplicatedUsing = OnRep_Etat) FHotPointEtatCirculation Etat;
	UPROPERTY(ReplicatedUsing = OnRep_Apparence) FHotPointApparenceCirculation Apparence;

	UFUNCTION() void OnRep_Etat();
	UFUNCTION() void OnRep_Apparence();
	UFUNCTION() void SurChoc(UPrimitiveComponent* Composant, AActor* Autre, UPrimitiveComponent* AutreComposant, FVector Impulsion, const FHitResult& Hit);

private:
	int32 Agent = INDEX_NONE;
	FVector DemiCaisse = FVector(225.f, 90.f, 72.f);
	float RayonRoue = 30.f;
	bool bPhysique = false;
	bool bApparencePosee = false;
	bool bAPose = false;
	/** Lissage chez le client : écart entre l'ancienne et la nouvelle prédiction, qui s'efface */
	FVector Lissage = FVector::ZeroVector;
	FRotator LissageRot = FRotator::ZeroRotator;
	FVector DernierLieuAffiche = FVector::ZeroVector;
	/** Hauteur du sol sous la voiture (rayon toutes les 0,2 s) et le moment du dernier rayon */
	float SolZ = 0.f;
	bool bSolConnu = false;
	double ProchainSol = 0.0;
	FVector DernierSolXY = FVector::ZeroVector;
	float TourRoues = 0.f;
	float EmpattementCm = 0.f;
	float BraquageDeg = 0.f;
	float DernierCap = 0.f;
	bool bCapConnu = false;
	double PeriodeSol = 0.2;
	float FrequenceReseau = 10.f;
	bool bReseauDifferent = false;
	bool bLisserDepuisIci = false;
	bool bPhysiqueLocale = false;
	float TempsPhysiqueLocale = 0.f;
	float FeuxAffiches[4] = { -1.f, -1.f, -1.f, -1.f };
	uint8 DerniersKlaxons = 0;
	FHotPointEtatCirculation EtatPrecedent;
	bool bEtatPrecedent = false;

	double MaintenantServeur() const;
	void AppliquerApparence();
	void MettreAJourVisuel(float DeltaSeconds);
	/** Pose les composants : lieu au sol, sens (avec la pente) */
	void Poser(const FVector& LieuSol, const FVector& Direction, ETeleportType Teleport);
	void CibleSurVoie(const FVector& LieuSol, const FVector& Direction, FVector& Centre, FRotator& Rot);
	void Placer(const FVector& Centre, const FRotator& Rot, ETeleportType Teleport);
	bool CibleDepuisEtat(double Maintenant, FVector& Centre, FRotator& Rot);
	void DetecterChocLocal();
	float HauteurSol(const FVector& Lieu);
	/** Place affichée d'après l'état reçu (client) */
	bool PlaceDepuisEtat(const FHotPointEtatCirculation& E, double Maintenant, FVector& LieuSol, FVector& Direction) const;
};
