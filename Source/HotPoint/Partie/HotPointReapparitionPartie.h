// La réapparition, côté règles (atelier B, chose 4 ; règles : TASKS/PRODUCTION-AAA/01_partie-et-horloge.md B12 ; socle B, M4, M7, L32).
//
// Après une vie perdue (UHotPointViesPartie::OnViePerdue, s'il lui en reste) :
//   - POLICIER : réapparition à l'intérieur du commissariat après `reapparition_police_s` (10 s), sans écran de retour (M7) ;
//   - VOLEUR : l'écran « Retour en jeu : choisis dans ta réserve » s'ouvre tout de suite ; « Valider » est permis à `retour_min_s`
//     (10 s ; validé plus tôt, la réapparition a lieu à 10 s), réapparition d'office à `retour_max_s` (20 s) ; point tiré au hasard
//     à plus de 150 m de toute force de l'ordre et à plus de 200 m du lieu de sa mort ou de son arrestation. Le choix dans la réserve
//     (plafond, kit de base) est le lot 05 : il écoute OnRetourOuvert / OnReapparition.
//   - Protection après la réapparition : voleur 5 s, policier 10 s (EstProtege ; ServeurSignalerTir l'annule).
//
// Sans dépendre d'un personnage : les règles choisissent le POINT et l'HEURE ; un exécutant pose le personnage. Par défaut
// (`executer_reapparition` = 1) : son personnage est téléporté (AActor::TeleportTo), ou, s'il n'en a plus, le mode de jeu en cours en
// fait un nouveau (AGameModeBase::RestartPlayerAtTransform, GameModeBase.h:443) : marche sous notre mode comme sous celui du pack.
// À 0, OnReapparition seul (la session Joueur pose son personnage du pack elle-même).
//
// Les points : tout acteur de la carte portant l'étiquette `HotPoint.Reapparition.Voleur` ou `HotPoint.Reapparition.Police`, ou un
// APlayerStart dont le PlayerStartTag est `Voleur` ou `Police` (placement : lot 08). Les forces : les personnages des policiers
// joueurs et ceux des agents IA (AHotPointPolicierIA, AHotPointMilitaireIA).

#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointReapparitionPartie.generated.h"

class AActor;
class APlayerState;

DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurRetourOuvert, APlayerState* /*Joueur*/, const FHotPointRetour& /*Retour*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointSurReapparition, APlayerState* /*Joueur*/, const FTransform& /*Point*/, float /*ProtectionS*/);

UCLASS()
class UHotPointReapparitionPartie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointReapparitionPartie* Get(const UObject* Contexte);

	/** « Valider » sur l'écran de retour (appelé par le canal privé du joueur, intention du client) ; faux si refusé */
	bool ServeurValider(APlayerState* Joueur);
	/** Un absent revenu à temps (L10) : il réapparaît tout de suite par la règle normale, sans écran de retour ; faux s'il n'attend pas */
	bool ServeurReapparaitreSansEcran(APlayerState* Joueur);
	/** GD §9 bis : un voleur réanimé revient ICI (à côté du médecin), sans écran ; faux s'il n'attend pas son retour */
	bool ServeurReapparaitreIci(APlayerState* Joueur, const FTransform& Point);
	/** Il a tiré : sa protection s'arrête (lot 02) */
	void ServeurSignalerTir(APlayerState* Joueur);
	/** Est-il protégé (sans dégâts ni plaquage) ? Le lot 02 le demande avant d'appliquer des dégâts */
	bool EstProtege(const APlayerState* Joueur) const;
	/** Son retour en attente (serveur) */
	const FHotPointRetour* GetRetour(const APlayerState* Joueur) const;

	/** Le point qui serait choisi maintenant pour ce joueur (essais, journal) ; faux s'il n'y a aucun point de son camp */
	bool ChoisirPoint(APlayerState* Joueur, FTransform& Sortie, FString* Raison = nullptr);

	/** Le tirage au hasard (essais : graine fixe) */
	void DefinirGraine(int32 Graine) { Hasard.Initialize(Graine); }

	/** Serveur : l'écran de retour du voleur s'ouvre (lot 05 : proposer la réserve ; lot 07 : l'écran) */
	FHotPointSurRetourOuvert OnRetourOuvert;
	/** Serveur : il réapparaît à ce point, protégé tant de secondes (lot 05 : lui donner ce qu'il a choisi ; session Joueur si
	 *  executer_reapparition = 0 : poser son personnage) */
	FHotPointSurReapparition OnReapparition;

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End

private:
	struct FAttente
	{
		TWeakObjectPtr<APlayerState> Joueur;
		FHotPointRetour Retour;
		bool bVoleur = false;
		/** Où il a perdu sa vie (le voleur réapparaît à plus de 200 m) */
		FVector LieuPerte = FVector::ZeroVector;
		bool bLieuConnu = false;
	};

	bool EstServeur() const;
	FAttente* Trouver(const APlayerState* Joueur);
	const FAttente* Trouver(const APlayerState* Joueur) const;
	void Reapparaitre(FAttente& A, const FTransform* PointImpose = nullptr);
	void Envoyer(const FAttente& A);
	void Positions(TArray<FVector>& Forces) const;
	void Points(bool bVoleur, TArray<FTransform>& Sortie) const;

	void SurViePerdue(APlayerState* Joueur, EHotPointCauseVie Cause, int32 Restantes, const TArray<AActor*>& Auteurs);
	void SurAvance(float Avant, float Apres);
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);

	TArray<FAttente> Attentes;
	FRandomStream Hasard;
	FDelegateHandle HVie, HAvance, HMoment, HAbsent;
};
