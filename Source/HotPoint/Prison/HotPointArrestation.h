// Le composant d'arrestation d'un personnage (T08a, module Prison ; fiche TASKS/T08a-arrestation.md).
//
// Lot 1 : ce dont la course a besoin chez le joueur ET sur le serveur, répliqué à tous :
//   - la version des chiffres (ligne d'Arrestation.csv) : la réserve d'endurance en dépend ;
//   - les facteurs de vitesse : objet lourd porté à deux mains (ni course ni saut, marche × facteur ; argent-sac, `OnObjetLourd`)
//     et arme en main (mitrailleuse × 0,70 ; Weapons, `OnArmeEnMain`). Les abonnés de ces événements, quand Core les aura (liste unique
//     pour Ibrahim), appelleront ServeurDefinirObjetLourd et ServeurDefinirFacteurArme.
//
// Lot 2 : l'état « plaqué » ou « menotté » de ce personnage, et les réponses à E d'un policier (éléments A3 à A7) :
//   - « E — Plaquer » : un policier à pied, debout, à 1,5 m au plus d'un recherché à pied, debout, non protégé. Le serveur mesure la
//     distance à l'instant où le policier le voyait (historique des positions de T05b, borné par rembobinage_max_s de Tir.csv).
//     Plaqué : au sol 5 s, ni déplacement ni action ; sans menottes, il se relève protégé 5 s (aucun nouveau plaquage).
//   - « E — Menotter (4 s) » : E maintenu sur un recherché plaqué ou à terre ; le personnage du policier chronomètre (serveur).
//     À la fin : l'arrestation (`OnArrestation`, Core), le bandit reste menotté sur place.
//
// S5 (11/11 ; GAME_DESIGN §8 et §9, décision du créateur du 08/11 : ni fourgon ni prison ; fiche T08a, L1 à L6) :
//   - menotté SUR PLACE, à genoux, 2 min 30 (arrete_sur_place_s), intouchable, vu de tous avec son compte à rebours ;
//   - « E — Libérer (5 s) » pour n'importe quel voleur à 2 m : l'arrestation est annulée, il se relève avec 50, reste recherché,
//     ne peut pas être plaqué pendant 10 s (`OnLiberation`, Core ; `OnLiberationArrete`, Prison) ;
//   - pas libéré à temps : il SUCCOMBE (poupée de chiffon), l'arrestation est confirmée pour les policiers qui l'ont tenu
//     (`OnArrestationConfirmee`, Prison : prime, points, chaleur) ; il perd 90 % de son butin, saisi par la police, et garde 10 % et ses
//     armes équipées (décision du créateur du 11/11 : rien ne tombe au sol) ; il choisit ensuite de regarder ses alliés
//     ou de retourner au QG (une planque, sous-système).
// Le serveur décide : seules les fonctions Serveur... écrivent ; les fins (plaqué, protection, sur place) sont des heures du serveur
// répliquées, lues avec AGameStateBase::GetServerWorldTimeSeconds (GameStateBase.h l.72) : chaque écran affiche le même compte à rebours.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Player/HotPointInteractif.h"
#include "HotPointArrestation.generated.h"

/** Où en est ce personnage face à la police */
UENUM()
enum class EHotPointEtatArrestation : uint8
{
	/** Libre (éventuellement protégé après un plaquage) */
	Libre,
	/** Plaqué : au sol, immobile, peut être menotté */
	Plaque,
	/** Arrêté : menotté sur place, à genoux (arrete_sur_place_s) ; un voleur peut le libérer */
	Menotte,
	/** Pas libéré à temps, sur une carte sans cellule : il a succombé (corps au sol) ; il regarde ses alliés ou retourne au QG */
	Succombe,
	/** T133 : en cellule au commissariat : il marche dans la cage, sans arme ni coups reçus, jusqu'à la fin de sa peine ou l'évasion */
	Cellule
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointArrestation : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointArrestation();

	// ---- Lot 1 : version et vitesse ----

	/** La version des chiffres de ce personnage (FACILE, MOYEN ou DUR) */
	FName GetVersion() const;

	/** Vrai s'il porte un objet lourd à deux mains : ni course ni saut */
	bool PorteObjetLourd() const { return bObjetLourd; }

	/** Le facteur de sa vitesse à pied : objet lourd × arme en main (1 = aucun effet) */
	float GetFacteurVitesse() const;

	// ---- Lot 2 : l'état ----

	EHotPointEtatArrestation GetEtat() const { return Etat; }
	bool EstPlaque() const { return Etat == EHotPointEtatArrestation::Plaque; }
	bool EstMenotte() const { return Etat == EHotPointEtatArrestation::Menotte; }
	bool EstSuccombe() const { return Etat == EHotPointEtatArrestation::Succombe; }
	bool EstEnCellule() const { return Etat == EHotPointEtatArrestation::Cellule; }
	/** Plaqué, menotté ou succombé : le déplacement est coupé et le corps ne tourne plus (en cellule, il marche) */
	bool EstBloqueSurPlace() const { return EstPlaque() || EstMenotte() || EstSuccombe(); }

	/** Menotté : le début (heure du serveur), s'il était au sol à ce moment (il se redresse à genoux), s'il peut être libéré */
	double GetDebutSurPlace() const { return DebutSurPlaceS; }
	bool EstMenotteDepuisLeSol() const { return bMenotteDepuisSol; }
	bool EstLiberable() const { return bLiberable; }

	/** Plaqué, menotté ou en cellule : ni arme, ni action (la santé dit, elle, s'il est à terre) */
	bool EstImmobilise() const { return Etat != EHotPointEtatArrestation::Libre; }

	/** Protégé contre un plaquage (après un plaquage sans arrestation) */
	bool EstProtege() const;

	/** Les fins, en heure du serveur (0 s'il n'y en a pas) : comptes à rebours (T09a) */
	double GetFinPlaque() const { return FinPlaqueS; }
	double GetFinProtection() const { return FinProtectionS; }
	double GetFinSurPlace() const { return FinSurPlaceS; }
	/** Fin de la peine en cellule, en heure du serveur (0 hors de la cellule) */
	double GetFinCellule() const { return FinCelluleS; }

	/** T133 lot 2, l'évasion au crochet (connus du seul détenu) : goupilles levées, heure du clic attendu, heure où le crochet est utilisable */
	int32 GetCrochetCrans() const { return CrochetCrans; }
	double GetCrochetClic() const { return CrochetClicS; }
	double GetCrochetReprise() const { return CrochetRepriseS; }
	void ServeurDefinirCrochet(int32 Crans, double ClicS, double RepriseS);
	/** Le détenu appuie (heure serveur vue chez lui) ; la cellule juge */
	UFUNCTION(Server, Reliable)
	void ServerCrocheter(double HeureS);

	// ---- Lot 2 : les questions (le client pour l'affichage, le serveur pour décider) ----

	/**
	 * Ce policier peut-il plaquer ce personnage maintenant ? `bDistance` : vérifier aussi la portée sur les positions actuelles
	 * (affichage) ; le serveur la vérifie lui-même sur la position rejouée. `Raison` (facultatif) dit pourquoi pas.
	 */
	bool PeutEtrePlaquePar(const AActor* Policier, bool bDistance, FString* Raison = nullptr) const;

	/** Ce policier peut-il menotter ce personnage (recherché plaqué ou à terre) ? */
	bool PeutEtreMenottePar(const AActor* Policier, FString* Raison = nullptr) const;

	/** Ce voleur peut-il libérer ce personnage menotté (à 2 m, à pied, debout) ? `bDistance` : vérifier aussi la portée */
	bool PeutEtreLiberePar(const AActor* Voleur, bool bDistance, FString* Raison = nullptr) const;

	/** Ce que ferait E d'un autre personnage sur celui-ci : « E — Plaquer », « E — Menotter (4 s) », « E — Libérer (5 s) » ; rien sinon */
	FHotPointInfoInteraction InfoInteraction(const AActor* Autre) const;

	// ---- Lot 2 : serveur seulement ----

	/** E d'un policier (fin du maintien pour les menottes) : plaquer ou menotter selon l'état ; faux si rien n'est permis */
	bool ServeurInteragir(AActor* Policier, double TempsVue);

	/** Plaque ce personnage, la distance mesurée à l'instant `TempsVue` (heure du serveur, bornée) ; faux (écrit au journal) sinon */
	bool ServeurPlaquer(AActor* Policier, double TempsVue);
	/**
	 * 02.11 (04/12) : le même plaquage avec les chiffres du joueur du pack (Data/Menottes.csv : portée + marge du réseau, 10 s au sol,
	 * 5 s de protection) ; l'ancien personnage garde ceux d'Arrestation.csv (appel ci-dessus).
	 */
	bool ServeurPlaquerAvec(AActor* Policier, double TempsVue, float PorteeCm, float AuSolS, float ProtectionS);

	/** Fin des menottes : l'arrestation ; faux si ce n'est pas permis. `bPeutEtreLibere` faux : arrêté par les militaires (GAME_DESIGN §9) */
	bool ServeurMenotter(AActor* Policier, bool bPeutEtreLibere = true);

	/** Fin du maintien d'un voleur : l'arrêté est libéré (GAME_DESIGN §9) ; faux si ce n'est pas permis (écrit au journal) */
	bool ServeurLibererPar(AActor* Voleur);

	/** Sur une carte sans cellule : il succombe, l'arrestation est confirmée */
	void ServeurSuccomber();

	/** T133 : fin du délai menotté, reddition ou départ : il part en cellule (arrestation confirmée) ; sans cellule, il succombe */
	void ServeurConfirmerArrestation();

	/** T133 : la cellule l'enferme pour `DureeS` secondes ; renvoie la fin de la peine (heure du serveur) */
	double ServeurEnfermer(float DureeS);

	/** Essais et réglage du créateur : il reste `S` secondes menotté sur place (le minuteur est recalé) */
	void ServeurDefinirResteSurPlace(float S);

	/** 08.15 : personne ne le plaque pendant S secondes (sorti de force de sa voiture saisie) */
	void ServeurProteger(float S);

	/** Remet libre, sans protection (réapparition d'un personnage d'essai, essais) */
	void ServeurLiberer();

	/**
	 * S5 (12/11, note de S10) : arrêté par les militaires (44:00, GAME_DESIGN §1 et §9 ; UHotPointForces::OnArreteParMilitaires) : menotté à
	 * genoux, intouchable, sans compte à rebours, sans libération ni confirmation (il est hors de la partie ; les sacs s'en chargent)
	 */
	void ServeurMenotterParMilitaires(AActor* Militaire);
	bool EstArreteParMilitaires() const { return bParMilitaires; }

	// ---- Serveur seulement (lot 1) ----

	void ServeurDefinirVersion(FName NouvelleVersion);

	/** Prend (bPorte) ou lâche un objet lourd ; `Facteur` : sa marche (0,75 pour une caisse, 1 pour un tableau : colonne de Sac.csv) */
	void ServeurDefinirObjetLourd(bool bPorte, float Facteur);

	/** L'arme en main ralentit (0,70 pour la mitrailleuse, Armes.csv) ; 1 = aucun effet */
	void ServeurDefinirFacteurArme(float Facteur);

	/** Déplacement coupé (plaqué, menotté, succombé) ou rendu : chez tout le monde (le personnage le rappelle s'il le faut) ; le corps
	 *  joue ses gestes par le composant des blessés (HotPointBlessure) */
	void AppliquerPosture();

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UActorComponent interface

private:
	bool EstServeur() const;

	/** L'heure du serveur (chez un client : son estimation) */
	double HeureServeur() const;

	/** La ligne d'Arrestation.csv de la version de ce personnage (relue si la version change) */
	bool Ligne(struct FHotPointLigneArrestation& LigneOut) const;

	/** Ce que demandent tous les gestes de la police : un policier debout, à pied ; un recherché à pied */
	bool PolicierEtCibleValides(const AActor* Policier, FString* Raison) const;

	/** Fin du plaquage sans menottes : il se relève, protégé */
	void SurFinPlaque();

	/** Fin des secondes menotté sur place : il succombe */
	void SurFinSurPlace();

	/** Les policiers qui ont tenu ce bandit (plaqué, menotté) et ceux à moins de 20 m à la confirmation */
	TArray<AActor*> Gardiens() const;

	UFUNCTION()
	void OnRep_Etat();

	UPROPERTY(Replicated)
	FName Version;

	UPROPERTY(Replicated)
	bool bObjetLourd = false;

	UPROPERTY(Replicated)
	float FacteurObjetLourd = 1.f;

	UPROPERTY(Replicated)
	float FacteurArme = 1.f;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	EHotPointEtatArrestation Etat = EHotPointEtatArrestation::Libre;

	UPROPERTY(Replicated)
	double FinPlaqueS = 0.0;

	UPROPERTY(Replicated)
	double FinProtectionS = 0.0;

	UPROPERTY(Replicated)
	double FinSurPlaceS = 0.0;

	/** T133 : fin de la peine en cellule */
	UPROPERTY(Replicated)
	double FinCelluleS = 0.0;

	UPROPERTY(Replicated)
	uint8 CrochetCrans = 0;

	UPROPERTY(Replicated)
	double CrochetClicS = 0.0;

	UPROPERTY(Replicated)
	double CrochetRepriseS = 0.0;

	UPROPERTY(Replicated)
	double DebutSurPlaceS = 0.0;

	UPROPERTY(Replicated)
	bool bMenotteDepuisSol = false;

	UPROPERTY(Replicated)
	bool bLiberable = true;

	/** Arrêté par les militaires (hors de la partie) */
	UPROPERTY(Replicated)
	bool bParMilitaires = false;

	/** Le policier qui l'a menotté (serveur) */
	TWeakObjectPtr<AActor> Menotteur;

	/** Le policier qui l'a plaqué (serveur : crédité dans les mesures) */
	TWeakObjectPtr<AActor> Plaqueur;

	FTimerHandle MinuteurPlaque;
	FTimerHandle MinuteurSurPlace;
	/** 02.11 : la protection donnée à la fin de ce plaquage [s] ; négative : celle d'Arrestation.csv */
	float ProtectionApresPlaque = -1.f;
};
