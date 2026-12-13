// Un sac au sol (S6 ; fiche TASKS/T06s-argent-sac-rangement.md, S2, S3, D-S6-4 à D-S6-8) : posé (G), lancé (G maintenu), lâché par
// un voleur tué ou par un joueur qui part.
//   - E maintenu 1 s : un voleur le ramasse (ce qui ne tient pas reste dedans : le sac reste, ouvert) ; un policier le saisit (scellés).
//     Un seul joueur à la fois (le premier qui commence ; T06a E4).
//   - 5 min sans preneur (4 min pour le sac d'un voleur tué), ou tombé dans l'eau : il part aux scellés (nuage P_LuggagePoof).
//   - Lancé : un mouvement de projectile (rebonds, frottement ; GameFramework/ProjectileMovementComponent.h l.32-212) déplace sa
//     boîte sur le serveur seulement, la position est répliquée ; pas de physique : rien à corriger chez les clients, et le sac ne
//     pousse jamais une voiture. Un sac en vol ne se prend pas.
//   - Posé ou atterri, il ne bloque ni les personnages ni les voitures (sa boîte ne répond qu'aux questions de la touche E et à la
//     trajectoire). Les maillages du pack n'ont aucune collision simple (relevé du 11/11) : la boîte est la nôtre.
// Le serveur décide : le contenu n'existe que sur le serveur ; les machines reçoivent le modèle, la taille, l'état et la valeur
// arrondie pour le message E (« ≈ 450 $ »).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/HotPointInteractif.h"
#include "Sac/HotPointSacContenu.h"
#include "Sac/HotPointSacModeles.h"
#include "HotPointSacAuSol.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class APawn;
class APlayerState;
class UProjectileMovementComponent;

UCLASS()
class AHotPointSacAuSol : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointSacAuSol();

	/**
	 * Serveur : pose un sac avec ce contenu sur le sol sous `Ou` ; `bAbime` : tombé d'un voleur mis à terre ; `Poseur` : le joueur qui l'a
	 * posé avec G (un sac posé à la fois par joueur) ; `ModeleDos` : son sac à dos, montré si le sac ne contient que de l'équipement.
	 * Nul si le contenu est vide.
	 */
	static AHotPointSacAuSol* Poser(UWorld* Monde, const FVector& Ou, float Lacet, FHotPointContenuSac&& Contenu, bool bAbime,
		APlayerState* Poseur = nullptr, EHotPointModeleSac ModeleDos = EHotPointModeleSac::SacADos01, float DureeS = -1.f,
		const FVector& Vitesse = FVector::ZeroVector);

	// ---- Lecture (toutes les machines) ----

	EHotPointModeleSac GetModele() const { return static_cast<EHotPointModeleSac>(Modele); }
	bool EstOuvert() const { return bOuvert; }
	bool EstAbime() const { return bAbime; }
	bool EstEnVol() const { return bEnVol; }
	uint8 GetTaille() const { return Taille; }
	/** La valeur du butin, arrondie à 50 $ (message E) */
	int32 GetValeurAffichee() const { return ValeurAffichee; }
	/** L'heure du serveur à laquelle il part aux scellés */
	double GetFinS() const { return FinS; }
	/** 0 : au sol ; sinon sa fin (1 ramassé, 2 saisi, 3 scellés, 4 eau) */
	uint8 GetFin() const { return Fin; }
	/** Le joueur qui le tient (E maintenu), nul sinon */
	APawn* GetOccupant() const { return Occupant; }
	UStaticMeshComponent* GetMaillage() const { return Maillage; }

	// ---- Serveur ----

	const FHotPointContenuSac& GetContenu() const { return Contenu; }

	/** Le joueur qui l'a posé avec G (serveur ; nul pour un sac tombé) */
	APlayerState* GetPoseur() const { return Poseur.Get(); }

	/** Part aux scellés maintenant (délai, eau, essais) */
	void ServeurAuxScelles(FName Raison);

	/** Serveur : le sac a été fouillé en partie (il reste quelque chose) : il se montre ouvert */
	void ServeurMarquerOuvert();

	/** Essais : avance l'heure de la fin */
	void ServeurDefinirFin(double FinServeurS) { FinS = FinServeurS; }

	//~ Begin IHotPointInteractif interface
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const override;
	virtual void Interagir(AHotPointPersonnage* Acteur) override;
	virtual void DebutMaintien(AHotPointPersonnage* Acteur) override;
	virtual void FinMaintien(AHotPointPersonnage* Acteur, bool bTermine) override;
	//~ End IHotPointInteractif interface

	//~ Begin AActor interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void Tick(float Delta) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End AActor interface

private:
	double HeureServeur() const;

	/** Serveur : modèle, taille, valeur affichée d'après le contenu */
	void Actualiser();

	/** Toutes les machines : maillage, matière et boîte d'après le modèle répliqué */
	void AppliquerModele();

	/** Serveur : la fin du sac (ramassé, saisi, scellés) ; il se cache et disparaît un peu après (le temps que la fin arrive aux machines) */
	void Finir(uint8 Raison);

	/** Serveur : le pose sur le sol sous lui */
	void PoserAuSol();

	UFUNCTION()
	void OnRep_Apparence();

	/** Le bruit de la chute (et un peu de poussière pour un sac lancé qui atterrit ou tombé d'un tué), chez chaque machine qui affiche */
	void EffetsDeChute(bool bPoussiere) const;

	/** Serveur : fin d'un vol (immobile) */
	void Atterrir();

	UFUNCTION()
	void SurArret(const FHitResult& Impact);

	UFUNCTION()
	void OnRep_EnVol();

	UFUNCTION()
	void OnRep_Fin();

	/** Sons et effets de la fin, chez chaque machine qui affiche */
	void EffetsDeFin() const;

	UPROPERTY(VisibleAnywhere, Category = "Sac")
	TObjectPtr<UBoxComponent> Boite;

	UPROPERTY(VisibleAnywhere, Category = "Sac")
	TObjectPtr<UStaticMeshComponent> Maillage;

	UPROPERTY(VisibleAnywhere, Category = "Sac")
	TObjectPtr<UProjectileMovementComponent> Vol;

	UPROPERTY(ReplicatedUsing = OnRep_EnVol)
	bool bEnVol = false;

	/** Serveur : depuis quand il vole */
	float EnVolS = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_Apparence)
	uint8 Modele = 2;

	UPROPERTY(ReplicatedUsing = OnRep_Apparence)
	bool bOuvert = false;

	UPROPERTY(ReplicatedUsing = OnRep_Apparence)
	bool bAbime = false;

	UPROPERTY(ReplicatedUsing = OnRep_Apparence)
	uint8 Taille = 0;

	UPROPERTY(Replicated)
	int32 ValeurAffichee = 0;

	UPROPERTY(Replicated)
	double FinS = 0.0;

	/** L'heure du serveur de la pose (une machine qui le reçoit tard ne rejoue pas le bruit de la chute) */
	UPROPERTY(Replicated)
	double PoseLeS = 0.0;

	/** 0 : au sol ; sinon la fin : 1 ramassé, 2 saisi, 3 scellés (délai), 4 scellés (eau ou hors du monde) */
	UPROPERTY(ReplicatedUsing = OnRep_Fin)
	uint8 Fin = 0;

	UPROPERTY(Replicated)
	TObjectPtr<APawn> Occupant;

	/** Le contenu : serveur seulement */
	FHotPointContenuSac Contenu;

	/** Serveur : qui l'a posé avec G ; le sac à dos du porteur (sac d'équipement seul) */
	TWeakObjectPtr<APlayerState> Poseur;
	EHotPointModeleSac ModeleDosPorteur = EHotPointModeleSac::SacADos01;

	int32 ModeleApplique = -1;
	int32 OuvertApplique = -1;
	int32 AbimeApplique = -1;
};
