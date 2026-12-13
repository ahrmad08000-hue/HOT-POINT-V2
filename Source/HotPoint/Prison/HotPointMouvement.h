// Le déplacement à pied du personnage, avec la course et l'endurance (T08a, éléments A1 et A2 ; étude TASKS/JEU-arrestation.md 7.1).
//
// Pourquoi : avant T08a, la course n'était appliquée que chez le joueur (HotPointPersonnage.cpp, MaxWalkSpeed changé localement) ;
// en réseau, le serveur faisait marcher l'invité qui courait. Ici, la course passe par le déplacement d'Unreal :
//   - « je veux courir » voyage dans CHAQUE mouvement envoyé au serveur (drapeau FLAG_Custom_0 du mouvement enregistré) ;
//   - le joueur court tout de suite chez lui (prédiction) ; le serveur refait le même mouvement avec la même règle ;
//   - l'endurance baisse et remonte par le même calcul (HotPointEndurance) chez le joueur et sur le serveur ;
//   - le joueur envoie aussi sa réserve à la fin de chaque mouvement ; au-delà de l'écart toléré (Arrestation.csv), le serveur renvoie
//     la sienne dans sa correction, et le joueur rejoue ses mouvements à partir d'elle (méthode d'Epic, « Understanding Networked
//     Movement in the Character Movement Component » : « Extending Saved Move Data », « Handling Client Error and Corrections »).
//   - Un client qui triche (réserve pleine annoncée, course à vide) est ramené à la vérité du serveur, et c'est écrit au journal.
// Ce qui ralentit (objet lourd, mitrailleuse) vient du composant d'arrestation, répliqué : le joueur et le serveur l'appliquent pareil.
// Un policier IA a le même composant : son contrôleur (T07b) appelle DefinirVeutCourir sur le serveur.
//
// A20 (07/11) : s'accroupir, ramper, grimper, prédits de la même façon (fiche T08a, élément A20) :
//   - accroupi : celui d'Unreal (bWantsToCrouch, déjà dans chaque mouvement) ; ramper : la même capsule et un drapeau de plus (FLAG_Custom_1) ;
//   - grimper : décidé dans DoJump (Espace devant un obstacle de 0,6 à 2,5 m), chez le joueur ET sur le serveur, par les mêmes traces ;
//     le personnage est posé en haut par un mouvement guidé (FRootMotionSource_MoveToForce, RootMotionSource.h l.549-563) qu'Unreal
//     enregistre, envoie, rejoue et corrige comme le reste ; en mode vol pendant l'escalade, en marche à la fin.
//   - Les policiers IA ne rampent ni ne grimpent (GAME_DESIGN §3) : la détection ne vaut que pour un joueur.
//
// S5 (11/11, fiche T08a « Blessés », B3) : À TERRE, un joueur rampe lentement, prédit et corrigé comme le reste : la capsule couchée
// (accroupi forcé tant qu'il est à terre), sur le ventre vers l'avant (blesse_ventre_cm_s), sur le dos en se tirant en arrière face à la
// menace (blesse_dos_cm_s), sur le côté (blesse_cote_cm_s) ; ni vers l'arrière sur le ventre ni vers l'avant sur le dos
// (ConstrainInputAcceleration, CharacterMovementComponent.h l.2234, appliquée chez le joueur ET sur le serveur : .cpp l.6451 et l.10680).
// Figé (il tombe, se relève, est tenu, a les mains occupées à relever, menotter ou libérer) : immobile (UHotPointBlessure::EstFige).
// Un policier IA à terre ne rampe pas (GAME_DESIGN §3).
//
// Fonctions d'Unreal 5.8 vérifiées dans les en-têtes : Engine/Source/Runtime/Engine/Classes/GameFramework/CharacterMovementComponent.h
// (GetMaxSpeed l.1324, DoJump l.1468, CanAttemptJump l.1473, OnMovementUpdated l.2243, GetPredictionData_Client l.2343,
// ServerCheckClientError l.2439, UpdateFromCompressedFlags l.2462, ClientHandleMoveResponse l.2622, SetNetworkMoveDataContainer l.2702,
// SetMoveResponseDataContainer l.2728, FSavedMove_Character l.3084-3136, AllocateNewMove l.3257) et CharacterMovementReplication.h
// (FCharacterNetworkMoveData l.95, FCharacterNetworkMoveDataContainer l.174, FCharacterMoveResponseDataContainer l.343).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/CharacterMovementReplication.h"
#include "Prison/HotPointEndurance.h"
#include "Prison/HotPointLigneArrestation.h"
#include "HotPointMouvement.generated.h"

class UHotPointArrestation;
class UHotPointBlessure;

/** Ce que fait le personnage à pied (A20), lu par les gestes vus des autres (TA1) et par la vue des policiers IA */
UENUM(BlueprintType)
enum class EHotPointModeDeplacement : uint8
{
	Debout,
	Accroupi,
	Rampe,
	Grimpe
};

/** Une escalade : de quoi caler le geste sur chaque machine (Motion Warping, TA1) */
USTRUCT(BlueprintType)
struct FHotPointEscalade
{
	GENERATED_BODY()

	/** Début, en heure du serveur (AGameStateBase::GetServerWorldTimeSeconds) */
	UPROPERTY()
	double DebutS = 0.0;

	/** Les pieds au départ et à l'arrivée (monde) [cm] */
	UPROPERTY()
	FVector_NetQuantize10 Depart = FVector::ZeroVector;

	UPROPERTY()
	FVector_NetQuantize10 Arrivee = FVector::ZeroVector;

	/** Hauteur franchie [cm] et durée [s] */
	UPROPERTY()
	float HauteurCm = 0.f;

	UPROPERTY()
	float DureeS = 0.f;
};

/** Ce que le joueur envoie avec chaque mouvement, en plus de celui d'Unreal : sa réserve d'endurance à la fin du mouvement */
struct FHotPointDonneesMouvement : public FCharacterNetworkMoveData
{
	float Endurance = 0.f;

	virtual void ClientFillNetworkMoveData(const FSavedMove_Character& ClientMove, ENetworkMoveType MoveType) override;
	virtual bool Serialize(UCharacterMovementComponent& CharacterMovement, FArchive& Ar, UPackageMap* PackageMap, ENetworkMoveType MoveType) override;
};

/** Les trois paquets d'un envoi (nouveau mouvement, mouvement en attente, ancien mouvement important) avec nos données */
struct FHotPointConteneurMouvement : public FCharacterNetworkMoveDataContainer
{
	FHotPointConteneurMouvement();

	FHotPointDonneesMouvement Donnees[3];
};

/** La réponse du serveur : dans une correction, il ajoute son endurance (réserve, temps sans courir, épuisé) */
struct FHotPointReponseMouvement : public FCharacterMoveResponseDataContainer
{
	FHotPointEtatEndurance Endurance;

	virtual void ServerFillResponseData(const UCharacterMovementComponent& CharacterMovement, const FClientAdjustment& PendingAdjustment) override;
	virtual bool Serialize(UCharacterMovementComponent& CharacterMovement, FArchive& Ar, UPackageMap* PackageMap) override;
};

/**
 * Un mouvement enregistré chez le joueur (rejoué après une correction) : la demande de course, l'endurance au début (pour regrouper deux
 * mouvements : Unreal revient au début du plus ancien et refait les deux d'un coup) et la réserve à la fin (envoyée au serveur)
 */
class FHotPointMouvementEnregistre : public FSavedMove_Character
{
public:
	bool bVeutCourir = false;
	bool bVeutRamper = false;
	/** S5 : le soin en cours (0 : aucun ; 1 à 3 : UHotPointSoins::SoinsDuSac), drapeaux FLAG_Custom_2 et 3 */
	uint8 Soin = 0;
	float EnduranceFin = 0.f;
	FHotPointEtatEndurance EtatDebut;

	virtual void Clear() override;
	virtual uint8 GetCompressedFlags() const override;
	virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override;
	virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, class FNetworkPredictionData_Client_Character& ClientData) override;
	virtual void CombineWith(const FSavedMove_Character* OldMove, ACharacter* InCharacter, APlayerController* PC, const FVector& OldStartLocation) override;
	virtual void PostUpdate(ACharacter* C, EPostUpdateMode PostUpdateMode) override;
};

/** Fabrique nos mouvements enregistrés */
class FHotPointPredictionClient : public FNetworkPredictionData_Client_Character
{
public:
	explicit FHotPointPredictionClient(const UCharacterMovementComponent& Mouvement);

	virtual FSavedMovePtr AllocateNewMove() override;
};

UCLASS()
class UHotPointMouvement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UHotPointMouvement();

	// ---- La course ----

	/** Maj appuyée (joueur local, à chaque image) ou décision du contrôleur de l'IA (serveur) */
	void DefinirVeutCourir(bool bCourir) { bVeutCourir = bCourir; }
	bool VeutCourir() const { return bVeutCourir; }

	/** La vitesse de course [cm/s] (Joueur.csv) ; la marche est MaxWalkSpeed */
	void DefinirVitesseCourse(float VitesseCmS) { VitesseCourseCmS = VitesseCmS; }
	float GetVitesseCourse() const { return VitesseCourseCmS; }

	/** Vrai si la course est permise maintenant (demandée, endurance, pas d'objet lourd) */
	bool CourseAutorisee() const;

	// ---- S'accroupir, ramper, grimper (A20) ----

	/** Couché (le personnage s'accroupit aussi : même capsule) */
	void DefinirVeutRamper(bool bRamper) { bVeutRamper = bRamper; }
	bool VeutRamper() const { return bVeutRamper; }

	/** S5 (12/11) : le soin qui ralentit ce mouvement (0 : aucun ; UHotPointSoins::IndexDe). Chez le joueur : celui qu'il voit (prévu ou
	 *  confirmé), envoyé avec chaque mouvement ; sur le serveur, la vitesse retenue est la plus lente des deux (le sien, celui du serveur) */
	uint8 GetSoinMouvement() const { return SoinMouvement; }
	/** Un soin en cours pour ce mouvement : ni course ni saut */
	bool EstEnSoin() const;

	/** Debout, accroupi, couché ou en train de grimper (la valeur prédite chez le joueur, celle du serveur sur le serveur) */
	EHotPointModeDeplacement GetModeDeplacement() const;

	/** En train de grimper ; la dernière escalade */
	bool EstEnEscalade() const { return PhaseEscalade != 0; }
	const FHotPointEscalade& GetEscalade() const { return Escalade; }

	/** Y a-t-il devant ce personnage un obstacle qu'il peut grimper maintenant ? Remplit `Sortie` si oui */
	bool TrouverEscalade(FHotPointEscalade& Sortie) const;

	// ---- L'endurance ----

	/** La réserve actuelle [unités] et son plafond pour ce camp et cette version */
	float GetEndurance() const;
	float GetReserve() const;
	bool EstEpuise() const { return Etat.bEpuise; }
	const FHotPointEtatEndurance& GetEtatEndurance() const { return Etat; }

	/** Faux si la ligne d'Arrestation.csv manque : la course est alors libre, comme avant T08a */
	bool EnduranceActive() const;

	// ---- Pour les essais ----

	/** Écrit l'endurance : retour au début d'un mouvement regroupé (mouvement enregistré) ; essais (joueur tricheur, remise à plein) */
	void DefinirEtatEndurance(const FHotPointEtatEndurance& NouvelEtat) { Etat = NouvelEtat; }
	/** Corrections reçues par ce joueur (chez lui) et écarts d'endurance vus par le serveur */
	int32 GetCorrectionsRecues() const { return CorrectionsRecues; }
	int32 GetEcartsEnduranceServeur() const { return EcartsEnduranceServeur; }

	//~ Begin UCharacterMovementComponent interface
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual float GetMaxSpeed() const override;
	virtual bool DoJump(bool bReplayingMoves, float DeltaTime) override;
	virtual bool CanAttemptJump() const override;
	virtual FVector ConstrainInputAcceleration(const FVector& InputAcceleration) const override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
	virtual void ClientHandleMoveResponse(const FCharacterMoveResponseDataContainer& MoveResponse) override;
	//~ End UCharacterMovementComponent interface

protected:
	//~ Begin UCharacterMovementComponent interface
	virtual void PerformMovement(float DeltaTime) override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	virtual void UpdateCharacterStateAfterMovement(float DeltaSeconds) override;
	virtual void OnMovementUpdated(float DeltaSeconds, const FVector& OldLocation, const FVector& OldVelocity) override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual bool ServerCheckClientError(float ClientTimeStamp, float DeltaTime, const FVector& Accel, const FVector& ClientWorldLocation, const FVector& RelativeClientLocation, FMovementBaseInterfaceData* ClientMovementBaseInterfaceData, FName ClientBaseBoneName, uint8 ClientMovementMode) override;
	//~ End UCharacterMovementComponent interface

private:
	/** Le composant d'arrestation du personnage (version, objet lourd, arme en main) */
	const UHotPointArrestation* GetArrestation() const;

	/** S5 : le composant des blessés (à terre, sur le dos, figé) */
	const UHotPointBlessure* GetBlessure() const;

	/** S5 : à terre (santé) */
	bool EstATerre() const;

	/** S5 : la vitesse à terre pour cette demande (0 : pas de ramper, IA, figé) */
	float VitesseATerre(const FVector& Demande) const;



	/** Relit la ligne d'Arrestation.csv si la version a changé ; faux si elle manque */
	bool LigneAJour() const;

	/** Vrai si ce mouvement est de la course (permise, au sol, poussé, en mouvement) : c'est lui qui vide la réserve */
	bool CourtPendantCeMouvement() const;

	void AvancerEndurance(float DeltaS, bool bCourt);

	/** Commence une escalade trouvée par TrouverEscalade (chez le joueur et sur le serveur, dans le même mouvement) */
	void DemarrerEscalade(const FHotPointEscalade& Prevue, float DeltaTime);

	bool bVeutCourir = false;
	bool bVeutRamper = false;
	uint8 SoinMouvement = 0;
	/** S5 : la vitesse que laisse le soin (1 : normale ; 0 : immobile) */
	float FacteurSoin() const;
	/** Un mouvement guidé en ligne droite (Override), en `DureeS` */
	uint16 GuiderVers(const FVector& Cible, float DureeS, float DebutS = -1.f);

	uint16 IdEscalade = 0;
	/** 0 : pas d'escalade ; 1 : on monte le long du mur ; 2 : on avance sur le dessus */
	uint8 PhaseEscalade = 0;
	FVector CibleEscalade = FVector::ZeroVector;
	float DureeAvanceS = 0.f;
	FHotPointEscalade Escalade;
	/** Escalade décidée par DoJump, démarrée au début du déplacement du même mouvement (PerformMovement) */
	bool bEscaladeEnAttente = false;
	FHotPointEscalade EscaladeEnAttente;
	float VitesseCourseCmS = 600.f;
	FHotPointEtatEndurance Etat;

	// ---- Réseau ----
	FHotPointConteneurMouvement ConteneurMouvement;
	FHotPointReponseMouvement ReponseMouvement;
	int32 CorrectionsRecues = 0;
	int32 EcartsEnduranceServeur = 0;
	double DernierJournalEcart = -100.0;

	// ---- La ligne d'Arrestation.csv (cache : GetMaxSpeed est appelé très souvent) ----
	mutable FHotPointLigneArrestation Ligne;
	mutable FName VersionChargee;
	mutable bool bLigneValide = false;
	mutable TWeakObjectPtr<const UHotPointArrestation> ArrestationCache;
};
