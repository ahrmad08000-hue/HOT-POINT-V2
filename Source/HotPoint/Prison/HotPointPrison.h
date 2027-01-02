// Le sous-système de l'arrestation (T08a, module Prison ; fiche TASKS/T08a-arrestation.md).
//
// Lot 1 : la VERSION des chiffres de la partie (ligne FACILE, MOYEN ou DUR de Data/Arrestation.csv, élément A16).
//   - Le serveur la tient ; chaque personnage la reçoit par son composant d'arrestation (répliqué), pour que le joueur prédise sa course
//     avec la même réserve que le serveur.
//   - La commande commune `HotPoint.Version` est écrite par la session piste (accord du 06/11) : elle appellera DefinirVersion.
//
// Lot 2 (serveur seulement) :
//   - la RÉAPPARITION du bandit arrêté (A12) : une planque tirée au hasard parmi celles où aucun policier (humain ou IA, gardes postés
//     compris) n'est à moins de 50 m ; s'il n'y en a aucune, celle dont le policier le plus proche est le plus loin ; sans planque, le
//     point de départ de la carte (écrit au journal). Jamais au commissariat (accord du 06/11 : aucune planque n'y est).
//     Les planques viennent de la session fouille (lignes PLANQUE de DT_Lieux) : elle les donne par AjouterPlanque ; en attendant, un
//     acteur de la carte qui porte l'étiquette « Planque » en est une.
//   - le DÉPART d'un bandit plaqué, menotté, ou à terre avec un policier à moins de 50 m (A15, réponses 3 et 6 du créateur) : c'est une
//     arrestation, le policier le plus proche est crédité. Sinon rien ici (fuyard : règle d'argent-sac, sac au sol).
//   - des événements de T08a pour les mesures (lot 4) et les autres sessions, EN ATTENDANT que Core ait `OnPlaque` (liste unique pour
//     Ibrahim). L'arrestation elle-même passe déjà par Core (`OnArrestation`).
//
// S5 (11/11 ; GAME_DESIGN §8 et §9) : l'arrêté reste menotté sur place 90 s ; deux événements de plus (en attendant Core) :
//   - OnLiberationArrete(Arrete, Voleur) : un voleur l'a libéré (mesures, Loyauté du profil) ; Core diffuse aussi OnLiberation(Arrete) ;
//   - OnArrestationConfirmee(Bandit, Policiers, ValeurSaisie) : il a succombé, l'arrestation est confirmée : la piste remet sa chaleur à 0,
//     la prime et les points de service vont aux policiers de la liste (plaqueur, menotteur, ceux à moins de 20 m). Juste avant, la police
//     SAISIT tout ce qu'il porte (saisie_arrestation_pct) : seule la poche sûre revient, rien ne tombe au sol (créateur, 15/11,
//     GAME_DESIGN §1, §8, §9). Ensuite il choisit de regarder ses alliés ou de retourner au QG (ReapparaitreApresArrestation :
//     le corps reste corps_s ; sa poche sûre passe au nouveau personnage).
// T133 (02/01/2027, GDD maître §5) : l'arrêté non délivré ne succombe plus : il part en cellule (HotPointCellule) ; il ne perd pas de
// vie. OnArrestationConfirmee part à l'entrée en cellule ; OnSortieDeCellule à la sortie (peine finie ou grille forcée).
// Les doses de relevage (GAME_DESIGN §6) sont dans le sac (session sacs) : elle branche CompterDoses et ConsommerDose ; sans elles, la
// commande `HotPoint.Blesses.DosesEssai 1` donne une dose sans fin à chaque voleur (essai du créateur).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointPrison.generated.h"

class AController;
class AGameModeBase;
class AHotPointCellule;
class APawn;

DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointPrisonSurGeste, AActor* /*Bandit*/, AActor* /*Policier*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointPrisonSurAnnulation, AActor* /*Bandit*/, AActor* /*Policier*/, FName /*Raison*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointPrisonSurReapparition, AActor* /*Personnage*/, FName /*Planque*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointPrisonSurRefus, AActor* /*Demandeur*/, AActor* /*Cible*/, const FString& /*Raison*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointPrisonSurLiberation, AActor* /*Arrete*/, AActor* /*Voleur*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointPrisonSurConfirmation, AActor* /*Bandit*/, const TArray<AActor*>& /*Policiers*/, int32 /*ValeurSaisie*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointPrisonSurSortieDeCellule, APawn* /*Detenu*/, bool /*bEvasion*/);

/** Une planque où un bandit arrêté peut réapparaître */
struct FHotPointPlanque
{
	FName Nom;
	FTransform Ou;
};

UCLASS()
class UHotPointPrison : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Le sous-système du monde de `Contexte` (nul hors d'une partie) */
	static UHotPointPrison* Get(const UObject* Contexte);

	// ---- La version (lot 1) ----

	/** La version courante (MOYEN par défaut) ; sur un client, c'est celle du composant d'arrestation qui compte */
	FName GetVersion() const;

	/**
	 * Serveur seulement : change la version pour tous les personnages, ceux qui sont là et ceux qui viendront.
	 * Renvoie faux (et l'écrit dans le journal) sur un client ou pour une version inconnue.
	 */
	bool DefinirVersion(FName NouvelleVersion);

	// ---- Les événements de T08a (serveur seulement), en attendant Core ----

	/** Un bandit est plaqué */
	FHotPointPrisonSurGeste OnPlaque;
	/** Un bandit plaqué se relève sans avoir été menotté */
	FHotPointPrisonSurGeste OnPlaquageSansArrestation;
	/** Des menottes commencées sont annulées (raison : RELACHE, TOUCHE, ELOIGNE, RELEVE, COUPE, AUTRE) */
	FHotPointPrisonSurAnnulation OnMenottesAnnulees;
	/** Un bandit arrêté réapparaît (à une planque, ou NAME_None : au point de départ) */
	FHotPointPrisonSurReapparition OnReapparition;
	/** Une demande d'un client est refusée (trop loin, pas recherché, protégé...) : écrite au journal et comptée */
	FHotPointPrisonSurRefus OnRefus;
	/** S5 : un voleur libère un arrêté */
	FHotPointPrisonSurLiberation OnLiberationArrete;
	/** S5 : l'arrêté a succombé : l'arrestation est confirmée pour ces policiers */
	FHotPointPrisonSurConfirmation OnArrestationConfirmee;

	// ---- T133 : la cellule du commissariat (serveur) ----

	/** La cellule posée sur la carte (nul : pas de cellule, l'arrêté succombe comme avant) */
	AHotPointCellule* GetCellule() const;
	void DefinirCellule(AHotPointCellule* Nouvelle);
	/** Un détenu sort (peine finie ou grille forcée) : le joueur du pack lui rend son kit de base */
	FHotPointPrisonSurSortieDeCellule OnSortieDeCellule;

	void SignalerLiberation(AActor* Arrete, AActor* Voleur);
	void SignalerArrestationConfirmee(AActor* Bandit, const TArray<AActor*>& Policiers, int32 ValeurSaisie);

	// ---- L'arrestation confirmée : 90 % saisis, 10 % et les armes équipées gardés (branchés par S6 sacs et Weapons) ----

	/**
	 * Saisit `PartSaisie` (0,9) du butin de ce bandit (argent et objets volés) ; l'équipement et les armes équipées restent ; renvoie la
	 * valeur saisie (elle va aux scellés du commissariat). Branché par la session sacs (le sac contient le butin) ; nul : rien n'est saisi
	 */
	TFunction<int32(AActor* /*Bandit*/, float /*PartSaisie*/)> SaisirButin;

	/**
	 * Il retourne au QG : ce qu'il a gardé (10 % du butin, équipement, armes équipées) passe de l'ancien corps au nouveau personnage.
	 * Branché par la session sacs (le sac) et par Weapons (les armes) : plusieurs abonnés possibles
	 */
	TArray<TFunction<void(AActor* /*Ancien*/, AActor* /*Nouveau*/)>> TransferAuQG;

	/** Appelé par l'arrestation à la confirmation : saisit la part du CSV ; renvoie la valeur saisie */
	int32 SaisirALaConfirmation(AActor* Bandit);

	/** Libérations et confirmations depuis le début (essais) */
	int32 GetNbLiberations() const { return NbLiberations; }
	int32 GetNbConfirmations() const { return NbConfirmations; }

	// ---- Les doses de relevage (GAME_DESIGN §6) : branchées par la session des sacs (le sac les contient) ----

	/** Combien de doses ce personnage porte (nul : aucune source branchée) */
	TFunction<int32(const AActor* /*Porteur*/)> CompterDoses;
	/** Retire une dose au porteur (serveur) ; faux s'il n'en a plus */
	TFunction<bool(AActor* /*Porteur*/)> ConsommerDose;

	/** Ce personnage a-t-il une dose de relevage maintenant ? (source branchée, sinon la commande d'essai) */
	bool ADose(const AActor* Porteur) const;
	/** Utilise une dose (serveur) */
	bool UtiliserDose(AActor* Porteur);

	void SignalerPlaque(AActor* Bandit, AActor* Policier);
	void SignalerPlaquageSansArrestation(AActor* Bandit, AActor* Policier);
	void SignalerMenottesAnnulees(AActor* Bandit, AActor* Policier, FName Raison);
	void SignalerRefus(AActor* Demandeur, AActor* Cible, const FString& Raison);

	/** Demandes refusées depuis le début (essais) */
	int32 GetNbRefus() const { return NbRefus; }

	// ---- Les planques et la réapparition (lot 2) ----

	void AjouterPlanque(FName Nom, const FTransform& Ou);
	void ViderPlanques() { Planques.Reset(); }

	/** Les planques connues (celles données par AjouterPlanque, sinon les acteurs étiquetés « Planque ») */
	TArray<FHotPointPlanque> GetPlanques() const;

	/** Choisit la planque de réapparition selon la règle A12 ; faux s'il n'y en a aucune */
	bool ChoisirPlanque(FHotPointPlanque& PlanqueOut) const;

	/** Le policier (humain ou IA, à pied ou en voiture) le plus proche de `Position` ; nul s'il n'y en a pas */
	AActor* PolicierLePlusProche(const FVector& Position, float* DistanceCmOut = nullptr) const;

	/**
	 * Le bandit arrêté réapparaît (après avoir succombé, il a choisi le QG) : nouveau personnage à la planque (équipement de départ, santé et
	 * endurance pleines, chaleur à 0) ; l'ancien corps reste au sol corps_s secondes (Arrestation.csv)
	 */
	void ReapparaitreApresArrestation(APawn* Bandit);

	/** Ce joueur part (déconnexion) : arrestation s'il est tenu (A15) ; renvoie vrai si c'en est une */
	bool TraiterDepart(APawn* Pion);

	/** Arrestations faites par TraiterDepart (essais) */
	int32 GetNbArrestationsAuDepart() const { return NbArrestationsAuDepart; }

	//~ Begin USubsystem interface
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	/** S5 (12/11) : arrêté par les militaires (S10, UHotPointForces) : à genoux, menotté, hors de la partie */
	void SurArreteParMilitaires(APlayerState* EtatJoueur, APawn* Joueur, APawn* Militaire);
	FDelegateHandle HMilitaires;
	TWeakObjectPtr<class UHotPointForces> Forces;

public:
	//~ End USubsystem interface

private:
	bool EstServeur() const;

	/** Un joueur quitte la partie (avant le nettoyage de son contrôleur : son personnage est encore là) */
	void SurDepart(AGameModeBase* Mode, AController* Partant);

	TWeakObjectPtr<AHotPointCellule> Cellule;
	FName Version;
	TArray<FHotPointPlanque> Planques;
	FDelegateHandle HDepart;
	int32 NbRefus = 0;
	int32 NbArrestationsAuDepart = 0;
	int32 NbLiberations = 0;
	int32 NbConfirmations = 0;
};
