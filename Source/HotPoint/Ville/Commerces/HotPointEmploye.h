// Un employé de la ville (T06c P1, TB1 B3 et B8) : gérant, caissier, pharmacien, guichetier, vigile. Un PNJ posté, piloté par
// son « rôle » (le commerce ou la banque, IHotPointRoleEmploye) : le serveur décide de son état, chaque machine en déduit sa place
// et son geste (aucun déplacement envoyé au repos ; endormi pour le réseau tant qu'il ne change pas).
//
// Un ACharacter : les balles des joueurs ne cherchent que des personnages avec une santé (Weapons/HotPointArmes.cpp l.598-610) ;
// la santé est celle des joueurs (UHotPointSante, S5) : « mis à terre » = mort pour un PNJ (règle commune des civils), il devient
// alors intouchable (UHotPointSante::ServeurDefinirIntouchable) ; ses gestes viennent du pack des commerçants reciblé sur Manny
// (Content/Animations/Reciblees/Vendors_And_Customers) et des animations de Manny (Content/Characters/Mannequins/Anims).
// En attendant la classe commune des civils (TM2, S11), c'est lui qui porte le rôle « commerce » (accord de pnj-civils du 06/11 :
// le rôle pilote le civil par une petite interface ; ici le civil et le rôle sont deux acteurs du même module).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "UObject/Interface.h"
#include "Player/HotPointInteractif.h"
#include "HotPointEmploye.generated.h"

class AHotPointEmploye;
class APawn;
class UAnimSequence;
class UHotPointSante;
class UPointLightComponent;
struct FHotPointCrime;

/** L'état d'un employé (répliqué) : sa place et son geste en découlent sur chaque machine */
UENUM()
enum class EHotPointEtatEmploye : uint8
{
	/** Pas là (commerce fermé, enfui, parti) : caché, sans collision */
	Absent,
	/** À son poste, au comptoir (ou au guet pour un vigile) */
	AuPoste,
	/** Il encaisse (achat) : geste court, puis AuPoste */
	Encaisse,
	/** Mains levées (menacé, braqué) */
	MainsLevees,
	/** Il remplit le sac du braqueur */
	Remplit,
	/** Caché derrière le comptoir (il a appuyé sur le bouton) */
	Cache,
	/** Couché (« À terre ! ») */
	Couche,
	/** Il court vers la porte de service */
	Fuite,
	/** Il tire (arme sortie) */
	Riposte,
	/** Il va frapper le voleur puis revient */
	Frappe,
	/** Tué : son corps reste FermetureCorpsS secondes */
	Mort
};

UINTERFACE(MinimalAPI)
class UHotPointRoleEmploye : public UInterface
{
	GENERATED_BODY()
};

/** Ce que fait l'employé pour son rôle (commerce, banque) : la touche E sur lui, et ce qui lui arrive */
class IHotPointRoleEmploye
{
	GENERATED_BODY()

public:
	virtual FHotPointInfoInteraction InfoSurEmploye(const AHotPointEmploye* Employe, const APawn* Acteur) const = 0;
	virtual void InteragirEmploye(AHotPointEmploye* Employe, APawn* Acteur) = 0;
	virtual void DebutMaintienEmploye(AHotPointEmploye* Employe, APawn* Acteur) {}
	virtual void FinMaintienEmploye(AHotPointEmploye* Employe, APawn* Acteur, bool bTermine) {}
	/** Serveur : un coup ou une balle l'a touché sans le tuer */
	virtual void EmployeTouche(AHotPointEmploye* Employe, AActor* Auteur) {}
	/** Serveur : il est mort */
	virtual void EmployeMort(AHotPointEmploye* Employe, AActor* Auteur) {}
};

UCLASS(NotBlueprintable)
class AHotPointEmploye : public ACharacter, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointEmploye(const FObjectInitializer& ObjectInitializer);

	/**
	 * Serveur : le pose. Groupe : CAISSIER, BARMAN, GUICHETIER, VIGILE (Commerces_Gestes.csv) ; Modele : maillage squelettique ;
	 * Poste : sa place (debout, regard vers le comptoir) ; Sortie : la porte de service (fuite).
	 */
	void Initialiser(AActor* InRole, FName InGroupe, const FString& InModele, const FTransform& InPoste, const FTransform& InSortie, FName InTitre);

	// ---- L'état (serveur) ----

	/** Change d'état ; Cible : qui il regarde, menace, frappe ou vise */
	void ServeurChangerEtat(EHotPointEtatEmploye Nouveau, AActor* InCible = nullptr);
	EHotPointEtatEmploye GetEtat() const { return Etat; }
	double GetDebutEtatS() const { return DebutEtatS; }
	AActor* GetCible() const { return Cible; }
	FName GetGroupe() const { return Groupe; }
	FName GetTitre() const { return Titre; }
	bool EstVivant() const { return Etat != EHotPointEtatEmploye::Mort; }
	/** Là et capable d'agir (ni absent, ni en fuite, ni mort) */
	bool EstPresent() const;
	const FTransform& GetPoste() const { return Poste; }

	/** Serveur : à son poste il regarde devant lui, puis derrière, en InRondeS secondes l'aller-retour (0 : immobile). TG1F, vigiles de nuit */
	void ServeurRonde(float InRondeS);
	/** De combien il est tourné (degrés, 0 devant, 180 derrière) à cette heure du serveur : la même sur toutes les machines */
	static float LacetRonde(double TempsS, float RondeS);

	/** Ses yeux (1,60 m) et la direction où il regarde */
	FVector Oeil() const;
	FVector DirectionRegard() const;
	/** Il voit ce point (règle 10 : cône, portée, ligne de vue) */
	bool Voit(const FVector& Point, float ConeDeg, float PorteeM, const AActor* Ignore = nullptr) const;

	/** Serveur : un tir vers la cible (précision en %) ; la ligne de tir est vérifiée (A7 : jamais si un autre est sur la ligne) ; vrai s'il a tiré */
	bool ServeurTirer(AActor* InCible, float PrecisionPct, float Degats);
	/** Serveur : un coup de poing à portée de main ; vrai s'il a touché */
	bool ServeurFrapper(AActor* InCible, float Degats, float PorteeM);

	/** Serveur : le corps disparaît (après le délai des corps) ; le rôle le rappelle plus tard (un proche reprend : S9) */
	void ServeurRetirerCorps();

	UHotPointSante* GetSante() const { return Sante; }

	/** Essais : le tirage des tirs */
	void SetGraine(int32 Graine) { Hasard.Initialize(Graine); }

	// IHotPointInteractif : la touche E sur l'employé passe à son rôle
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Acteur) const override;
	virtual void Interagir(APawn* Acteur) override;
	virtual void DebutMaintien(APawn* Acteur) override;
	virtual void FinMaintien(APawn* Acteur, bool bTermine) override;

	virtual void Tick(float DeltaS) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Etat();
	UFUNCTION()
	void OnRep_Modele();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastTir(FVector_NetQuantize Debut, FVector_NetQuantize Fin, bool bTouche);

	/** Chaque machine : la place et le geste d'après l'état */
	void AppliquerEtat();
	void AppliquerModele();
	void JouerGeste(FName NomEtat);
	FName NomGeste() const;
	/** La place voulue maintenant (au poste, en chemin, à la sortie, près de la cible) */
	FVector PositionVoulue(float& LacetOut) const;

	void SurCrime(const FHotPointCrime& Crime);
	void SurMisATerre(AActor* Victime, AActor* Auteur);

	IHotPointRoleEmploye* Role() const;

	UPROPERTY(VisibleAnywhere, Category = "Employe")
	TObjectPtr<UHotPointSante> Sante;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Eclair;

	UPROPERTY(Replicated)
	TObjectPtr<AActor> RoleActeur;

	UPROPERTY(Replicated)
	FName Groupe;

	UPROPERTY(Replicated)
	FName Titre;

	UPROPERTY(ReplicatedUsing = OnRep_Modele)
	FString Modele;

	UPROPERTY(Replicated)
	FTransform Poste;

	UPROPERTY(Replicated)
	FTransform Sortie;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	EHotPointEtatEmploye Etat = EHotPointEtatEmploye::Absent;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	double DebutEtatS = 0.0;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	float RondeS = 0.f;

	UPROPERTY(Replicated)
	TObjectPtr<AActor> Cible;

	/** Où il est mort (son corps reste là) */
	UPROPERTY(Replicated)
	FVector_NetQuantize LieuMort;

	/** Trajet du coup depuis le poste, figé au départ pour laisser la cible esquiver. */
	UPROPERTY(Replicated)
	FVector_NetQuantize AvanceFrappe = FVector::ZeroVector;

	/** Serveur uniquement. */
	bool bOuvertureTir = true;
	bool TirApresAnnonce(AActor* InCible, float PrecisionPct, float Degats);
	FName GesteJoue;
	float EclairRestantS = 0.f;
	FRandomStream Hasard;
	FDelegateHandle AbonnementCrime;
	FDelegateHandle AbonnementATerre;
};
