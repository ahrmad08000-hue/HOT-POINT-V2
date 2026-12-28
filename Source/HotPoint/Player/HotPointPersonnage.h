// Le joueur à pied (T02c) : première personne, marche, course, saut, interaction avec E, monter et descendre des voitures.
//
// Réseau (ARCHITECTURE.md §2) : le serveur décide. Le client demande « E appuyé » / « E relâché » sur la cible regardée
// (ServeurDebutInteraction / ServeurFinInteraction) ; le serveur vérifie la portée et la disponibilité, chronomètre les actions
// longues et exécute. Monter, descendre, sauter d'une voiture et la perte de santé n'existent que sur le serveur.
// Le déplacement est celui d'ACharacter (prédiction et correction d'Unreal), par notre composant de mouvement (T08a, Prison/HotPointMouvement) :
// la course et l'endurance voyagent avec chaque mouvement, le serveur les refait et corrige (avant T08a, la course n'existait que chez le joueur).
// S5 (11/11, fiche T08a « Blessés » et « Libération ») : le composant des blessés (Prison/HotPointBlessure) joue les gestes du pack IRAP
// (touché, à terre, ramper, se relever, relever un autre, dose, menotter, libérer, menotté à genoux) et la poupée de chiffon ; E sur un
// arrêté : « Libérer » (voleur) ; menotté, la vue passe à la troisième personne ; après avoir succombé : E = retour au QG, Espace = suivre
// un allié (le serveur décide de la vue, donc de ce que le client reçoit).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Data/HotPointLigneJoueur.h"
#include "HotPointInteractif.h"
#include "Prison/HotPointMouvement.h"
#include "HotPointPersonnage.generated.h"

class UCameraComponent;
class AHotPointVoiture;
class UHotPointSante;
class UHotPointArmes;
class UHotPointArrestation;
class UHotPointMouvement;
class UHotPointBlessure;
class UHotPointSoins;

// T05a : le personnage répond lui-même à E (un allié le relève quand il est à terre) ; T08a y ajoute le plaquage et les menottes (lot 2).
UCLASS()
class AHotPointPersonnage : public ACharacter, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	/** T08a : le déplacement est notre composant (course et endurance prédites, décidées par le serveur) */
	AHotPointPersonnage(const FObjectInitializer& ObjectInitializer);

	// ---- Réglages (Data/Joueur.csv) ----

	const FHotPointLigneJoueur& GetLigne() const { return Ligne; }
	bool EstLigneValide() const { return bLigneValide; }

	/** Remplace la ligne (panneau F10, tests) : effet immédiat sur le corps, la vue et le déplacement */
	void AppliquerLigne(const FHotPointLigneJoueur& NouvelleLigne);

	// ---- État ----

	/** Santé et « à terre » : tenues par le composant santé (T05a, Weapons) ; le serveur décide */
	float GetSante() const;
	float GetSanteMax() const { return Ligne.sante_max; }
	bool EstATerre() const;

	/** T08a : à terre, plaqué ou menotté : ni action maintenue, ni E, ni voiture (la fouille s'en sert : « neutralisé ») */
	bool EstNeutralise() const;
	UHotPointSante* GetComposantSante() const { return ComposantSante; }
	UHotPointArmes* GetArmes() const { return Armes; }
	/** T08a : l'arrestation (version des chiffres, ce qui ralentit ; plaqué et menottes au lot 2) et le déplacement avec l'endurance */
	UHotPointArrestation* GetArrestation() const { return ComposantArrestation; }
	/** S5 : les blessés (gestes IRAP, ramper à terre, figé, poupée de chiffon) */
	UHotPointBlessure* GetBlessure() const { return ComposantBlessure; }
	/** S5 (12/11) : les soins du sac (touche H : pansement, auto-injecteur, trousse ; GAME_DESIGN §6) */
	UHotPointSoins* GetSoins() const { return ComposantSoins; }
	/** S5 : une action maintenue (E) est en cours (serveur) : pas de soin en même temps */
	bool EstEnMaintien() const { return CibleMaintenue.IsValid(); }

	/** S5 : la vue à la troisième personne (menotté, succombé) chez le joueur local */
	bool EstVueExterieure() const { return bVueExterieure; }

	/** S5 : succombé, il retourne au QG (une planque) : demande au serveur (touche E) */
	void DemanderRetourQG();

	/** S5 : succombé, il suit l'allié suivant (touche Espace) : demande au serveur */
	void DemanderSuivreAllie();
	UHotPointMouvement* GetMouvement() const;

	/** A20 : debout, accroupi, couché ou en train de grimper, sur toutes les machines (gestes vus des autres : TA1 ; vue des policiers IA) */
	EHotPointModeDeplacement GetModeDeplacement() const;

	/** A20 : la dernière escalade (début en heure du serveur, départ, arrivée, hauteur, durée), sur toutes les machines */
	const FHotPointEscalade& GetEscalade() const;

	/** A20 : touches C et X (bascules) ; publiques pour les essais */
	void BasculerAccroupi();
	void BasculerRamper();
	UCameraComponent* GetCamera() const { return Camera; }

	/** La voiture dans laquelle le joueur est assis (nul à pied) */
	AHotPointVoiture* GetVoiture() const { return VoitureActuelle; }
	bool EstEnVoiture() const { return VoitureActuelle != nullptr; }

	// ---- Entrées ----

	/** Simule les touches de déplacement (tests) : avant -1 à 1, droite -1 à 1, course */
	void DefinirEntreesTest(float Avant, float Droite, bool bCourse);
	void CesserEntreesTest();

	// ---- Interaction (touche E) ----

	/** La chose regardée à moins de la portée de E qui réagit à E ; nul s'il n'y en a pas */
	AActor* TrouverCibleInteraction() const;

	/** Ce que ferait E sur la cible regardée (non disponible s'il n'y a rien) ; mis à jour à chaque image chez le joueur local */
	const FHotPointInfoInteraction& GetInfoCible() const { return InfoCible; }

	/** Avancement de l'action longue en cours, 0 à 1 (barre de progression) ; -1 s'il n'y en a pas */
	float GetProgressionMaintien() const;

	/** E appuyé (joueur local) : demande au serveur d'agir sur la cible regardée */
	void DebutInteraction();

	/** E relâché (joueur local) : annule une action longue en cours (sauf en « appui simple » : HotPoint.Interaction.AppuiSimple) */
	void FinInteraction();

	/** T08a, demande de la fouille : Maj tenue avec E (forcer) ; pendant un maintien, la valeur gardée par le serveur, sinon la touche locale */
	bool EstForcageDemande() const;

	/**
	 * Serveur : coupe l'action maintenue en cours, comme un E relâché (la cible reçoit FinMaintien(this, false)) ; rien s'il n'y en a pas.
	 * Demande de la fouille pour les commerces (06/11) : un gérant qui frappe un bandit qui force ou crochète coupe sa barre.
	 */
	void CouperMaintien();

	/** La chose dont l'action est en cours de maintien (serveur ; nul sinon) */
	AActor* GetCibleMaintenue() const { return CibleMaintenue.Get(); }

	/** L'instant (heure du serveur) où ce joueur voyait sa cible quand il a appuyé sur E : le plaquage rejoue la cible à cet instant (serveur) */
	double GetTempsVueInteraction() const { return TempsVueInteraction; }

	// ---- Côté serveur ----

	/** Monte dans la voiture (libre ou volée) ; renvoie faux si c'est impossible */
	bool MonterDans(AHotPointVoiture* Voiture);

	/** Descend de la voiture : sortie normale sous la vitesse du CSV, saut au-dessus (perte de santé) */
	void QuitterVoiture();
	/** Trouve la place de sortie à côté d'une voiture : le côté conducteur, puis l'autre, puis derrière, puis au-dessus (faux : aucune
	 *  place libre au sol) */
	bool TrouverPlaceDeSortie(const AHotPointVoiture* Voiture, FVector& Position, FVector& CoteDeSortie) const;

	/** Perd de la santé sans auteur (saut d'une voiture) ; à zéro, mis à terre (T05a) */
	void RecevoirDegats(float Degats);

	//~ Begin IHotPointInteractif interface (T05a : « E — Relever » pour un allié d'un personnage à terre)
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Pion) const override;
	virtual void Interagir(APawn* Pion) override;
	/** S5 : celui qui maintient E fait son geste (relever, dose, menotter, libérer) ; ce personnage est « tenu » (il ne rampe plus) */
	virtual void DebutMaintien(APawn* Pion) override;
	virtual void FinMaintien(APawn* Pion, bool bTermine) override;
	//~ End IHotPointInteractif interface

	//~ Begin AActor interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void Tick(float Delta) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End AActor interface

	//~ Begin APawn interface
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
private:
	int32 IndexInteraction = INDEX_NONE;
public:
	void ActualiserToucheAction();

	/** Les yeux = la caméra à la première personne (les coups de T05a et la vue de l'IA partent de là) */
	virtual FVector GetPawnViewLocation() const override;
	/** S5 : figé (il tombe, se relève, est tenu, a les mains occupées) ou immobilisé : le corps ne tourne plus avec la souris */
	virtual void FaceRotation(FRotator NewControlRotation, float DeltaTime = 0.f) override;
	//~ End APawn interface

	//~ Begin ACharacter interface (A20 : le corps posé au sol, accroupi comme debout)
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	//~ End ACharacter interface

protected:
	UFUNCTION(Server, Reliable)
	void ServeurDebutInteraction(AActor* Cible, bool bForcer, double TempsVue);

	UFUNCTION(Server, Reliable)
	void ServeurFinInteraction();

	UFUNCTION(Server, Reliable)
	void ServeurRetourQG();

	UFUNCTION(Server, Reliable)
	void ServeurSuivreAllie();

	void DebutSaut();
	void FinSaut();

	/** Regard vertical à la souris : souris vers le haut = regard vers le haut */
	void RegarderVerticalement(float Valeur);

	/** Mode vol d'exploration (touche F7 ; V est la vue 1re/3e personne depuis le 12/11), pour survoler la carte ; absent des versions finales */
	void BasculerSurvol();

private:
	/** Vrai tant que le joueur survole la carte (touche F7) */
	bool bSurvol = false;

	bool ChargerLigne();
	void AppliquerReglages();

	/** Le corps : les pieds au bas de la capsule (debout : Joueur.csv ; accroupi : relevé de `Decalage`) ; le lissage du réseau suit */
	void PoserCorps(float Decalage);

	/** La cible est-elle à portée (marge comprise) ? Le serveur et le client posent la même question */
	bool EstAPortee(const AActor* Cible, float Marge) const;

	/** Touches de déplacement (joueur local) */
	void LireClavier(float& Avant, float& Droite, bool& bCourse) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> Camera;

	/** T05a : la santé et les armes vivent dans deux composants du module Weapons */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHotPointSante> ComposantSante;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHotPointArmes> Armes;

	/** T08a : le composant d'arrestation (module Prison) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHotPointArrestation> ComposantArrestation;

	/** S5 : les blessés (module Prison) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHotPointBlessure> ComposantBlessure;

	/** S5 (12/11) : les soins (module Prison) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHotPointSoins> ComposantSoins;

	/** S5 : touche H (soin) */
	void DemanderSoin();

	/** S5 : vue à la troisième personne (joueur local), et le message de son propre état (menotté, à terre, succombé) */
	bool bVueExterieure = false;
	void MettreAJourVue(float Delta);
	bool MessageEtat(FHotPointInfoInteraction& Info) const;
	/** S5 : l'allié suivi après avoir succombé (serveur) */
	int32 IndexAllieSuivi = -1;

	FHotPointLigneJoueur Ligne;
	bool bLigneValide = false;

	/** Chez les autres joueurs aussi, le personnage assis dans une voiture n'a plus de collision (T02z : sinon sa capsule, attachée
	 *  dans la caisse, pousse la copie de la voiture sans fin) */
	/** A20 : ce que les autres machines voient du déplacement (écrit par le serveur à chaque image, envoyé quand il change) */
	UPROPERTY(Replicated)
	EHotPointModeDeplacement ModeDeplacementReplique = EHotPointModeDeplacement::Debout;

	UPROPERTY(Replicated)
	FHotPointEscalade EscaladeReplique;

	/** A20 : la vue du joueur, couché plus bas qu'accroupi (caméra locale) */
	float HauteurCameraDebout = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_VoitureActuelle)
	TObjectPtr<AHotPointVoiture> VoitureActuelle;

	UFUNCTION()
	void OnRep_VoitureActuelle();

	// ---- Entrées simulées ----
	bool bEntreesTest = false;
	float AvantTest = 0.f;
	float DroiteTest = 0.f;
	bool bCourseTest = false;

	// ---- Interaction : côté joueur local (affichage) ----
	FHotPointInfoInteraction InfoCible;
	bool bMaintienLocal = false;
	double DebutMaintienLocal = 0.0;
	float DureeMaintienLocale = 0.f;

	// ---- Interaction : côté serveur (c'est lui qui chronomètre) ----
	TWeakObjectPtr<AActor> CibleMaintenue;
	/** T08a : Maj tenue avec E (forcer), l'instant vu, et ce qu'il faut pour annuler des menottes (coup reçu, message changé) */
	bool bForcageServeur = false;
	/** Vrai pendant que le serveur traite une demande de E : « forcer » vient alors de la demande reçue, jamais du clavier du serveur */
	bool bTraitementDemande = false;
	double TempsVueInteraction = 0.0;
	bool bMaintienMenottes = false;
	/** S5 : une action maintenue sur un autre personnage (relever, menotter, libérer) : un coup reçu l'annule (GAME_DESIGN §6 et §9) */
	bool bMaintienSurPersonnage = false;
	float SanteDebutMaintien = 0.f;
	FString MessageMaintien;

	/**
	 * Arrête l'action maintenue en cours (serveur), en disant pourquoi (RELACHE, TOUCHE, ELOIGNE, RELEVE, AUTRE) ; la cible reçoit
	 * FinMaintien(this, false) (demande de la fouille, 06/11 : une fin pour chaque début)
	 */
	void AnnulerMaintien(FName Raison);
	double DebutMaintienServeur = 0.0;
	float DureeMaintienServeur = 0.f;
};
