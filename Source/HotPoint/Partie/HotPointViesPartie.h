// Les vies (atelier B, chose 2 ; règles : TASKS/PRODUCTION-AAA/01_partie-et-horloge.md B2, B3 ; socle B, L8, L10, M7).
//
// 4 vies par joueur et par partie, voleur comme policier (Data/Partie/Partie.csv, `vies`). Une vie se perd par une MORT (fin de
// l'agonie, abandon, décor) ou une ARRESTATION CONFIRMÉE (menotté non délivré, se rendre, mort par le décor près d'une force,
// déconnexion tenue). Relevé ou délivré : rien. À zéro : éliminé. Un policier éliminé ou parti rend sa place à l'IA après
// `remplacement_joueur_s` (novice avant 20:00, SWAT après, militaire après 30:00 ; l'IA elle-même est le lot 03).
//
// Entrées (le lot 02 les appelle, sur le serveur ; une seule vie par incident : un joueur qui attend sa réapparition n'en perd pas
// une autre) : ServeurSignalerMort, ServeurSignalerArrestationConfirmee, ServeurRetourEnJeu (la réapparition), ServeurSignalerParti
// (convoi), ServeurSignalerHorsPartie (bouclage). En attendant le lot 02, deux ponts lisent les événements existants (réglables) :
// UHotPointPrison::OnArrestationConfirmee (ancienne prison) et UHotPointForces::OnArreteParMilitaires (bouclage, voleurs seulement).
//
// Sorties : OnViePerdue, OnElimine, OnPlaceRendueIA, OnEtatChange (serveur) ; chaque joueur reçoit ses vies et la liste de son camp
// par son canal privé (AHotPointPartieJoueur::GetVies, GetEquipe). Le client ne décide jamais d'une vie.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointViesPartie.generated.h"

class AActor;
class APawn;
class APlayerState;
struct FHotPointAbsence;

DECLARE_MULTICAST_DELEGATE_FourParams(FHotPointSurViePerdue, APlayerState* /*Joueur*/, EHotPointCauseVie /*Cause*/, int32 /*ViesRestantes*/, const TArray<AActor*>& /*Auteurs*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurElimine, APlayerState* /*Joueur*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurPlaceRendueIA, APlayerState* /*AncienJoueur*/, EHotPointRemplacant /*Remplacant*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointSurEtatVie, APlayerState* /*Joueur*/, EHotPointEtatVie /*Ancien*/, EHotPointEtatVie /*Nouveau*/);

UCLASS()
class UHotPointViesPartie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointViesPartie* Get(const UObject* Contexte);

	// ---- Entrées (serveur) ----

	/** Mort (Agonie, Abandon, Decor) ; faux si refusée (pas en jeu, partie pas jouée, autre cause, client) */
	bool ServeurSignalerMort(APlayerState* Joueur, EHotPointCauseVie Cause, AActor* Auteur = nullptr);
	/** Arrestation confirmée d'un voleur (ArrestationConfirmee, SeRendre, DecorPresForce, DeconnexionTenue) par ces forces (joueurs ou IA) */
	bool ServeurSignalerArrestationConfirmee(APlayerState* Voleur, const TArray<AActor*>& Forces, EHotPointCauseVie Cause = EHotPointCauseVie::ArrestationConfirmee);
	/** Il est revenu en jeu (réapparition faite) */
	bool ServeurRetourEnJeu(APlayerState* Joueur);
	/** Voleur parti avec le convoi : sa partie est finie, sans vie perdue */
	bool ServeurSignalerParti(APlayerState* Voleur);
	/** Arrêté par les militaires du bouclage ou retiré de la partie : hors jeu, sans vie perdue */
	bool ServeurSignalerHorsPartie(APlayerState* Joueur);
	/** Retiré de la partie (inactif, arrivée refusée, départ) : hors jeu sans vie perdue ; un policier rend sa place à l'IA */
	void ServeurRetirer(APlayerState* Joueur) { SurParti(Joueur); }
	/** §9 bis : un voleur en attente de réanimation est réanimé (UHotPointReanimation a tout vérifié) : une vie, AttenteRetour ;
	 *  le retour sur place est ensuite celui de UHotPointReapparitionPartie::ServeurReapparaitreIci. Faux s'il n'attendait pas. */
	bool ServeurReanimer(APlayerState* Voleur);
	/** §9 bis : plus de réanimation possible (40:00, ou plus aucun voleur en jeu) : tous ceux qui attendent sont éliminés */
	void ServeurEliminerAttentes(const TCHAR* Raison);

	// ---- Lecture (serveur) ----

	int32 GetVies(const APlayerState* Joueur) const;
	EHotPointEtatVie GetEtat(const APlayerState* Joueur) const;
	/** Encore en jeu : au moins une vie, ni parti ni hors partie (l'attente de réapparition compte) */
	bool EstEnJeu(const APlayerState* Joueur) const;
	/** Voleurs encore en jeu (compteur des camps, fin plus tôt) */
	int32 NbEnJeu(EHotPointEquipe Camp) const;
	/** Les vies de départ de ce joueur selon son camp (§9 bis : vies_voleur 1, vies_police 2 ; sans camp : vies) */
	static int32 ViesDeDepart(EHotPointEquipe Camp);
	/** Vies perdues par ce joueur dans la partie (bilan) */
	int32 GetViesPerdues(const APlayerState* Joueur) const;
	/** Places de policiers joueurs éliminés ou partis, pas encore reprises par l'IA (compteur : ni joueur ni IA debout) */
	int32 NbPlacesVacantes() const { return Remplacements.Num(); }

	FHotPointSurViePerdue OnViePerdue;
	FHotPointSurElimine OnElimine;
	FHotPointSurPlaceRendueIA OnPlaceRendueIA;
	FHotPointSurEtatVie OnEtatChange;

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	//~ End

private:
	struct FVie
	{
		TWeakObjectPtr<APlayerState> Joueur;
		int32 Vies = 0;
		int32 Perdues = 0;
		EHotPointEtatVie Etat = EHotPointEtatVie::EnJeu;
	};
	struct FRemplacement
	{
		TWeakObjectPtr<APlayerState> Joueur;
		double A = 0.0;
		/** Policier absent (L10) : son identité, pour annuler le remplacement s'il revient avant */
		FString Identite;
	};
	/** Les vies d'un absent, rangées sous son identité (L10) */
	struct FVieAbsente
	{
		int32 Vies = 0;
		int32 Perdues = 0;
	};
	TMap<FString, FVieAbsente> Absents;
	void SurAbsent(APlayerState* Joueur, const FHotPointAbsence& A);
	void SurRevenu(APlayerState* Joueur, const FHotPointAbsence& A);
	void SurAbsentTenu(const FHotPointAbsence& A);
	void SurAbsenceFinie(const FHotPointAbsence& A, bool bElimine);

	bool EstServeur() const;
	FVie* Trouver(const APlayerState* Joueur);
	const FVie* Trouver(const APlayerState* Joueur) const;
	bool PerdreVie(APlayerState* Joueur, EHotPointCauseVie Cause, const TArray<AActor*>& Auteurs);
	void ChangerEtat(FVie& V, EHotPointEtatVie Nouveau);
	void PrevoirRemplacement(APlayerState* Policier);
	void Publier();

	void SurInscrit(APlayerState* Joueur);
	void SurCamp(APlayerState* Joueur);
	void SurParti(APlayerState* Joueur);
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);
	void SurAvance(float Avant, float Apres);
	void SurPrisonConfirmee(AActor* Bandit, const TArray<AActor*>& Policiers, int32 ValeurSaisie);
	void SurArreteParMilitaires(APlayerState* Etat, APawn* Joueur, APawn* Militaire);

	TArray<FVie> Vies;
	TArray<FRemplacement> Remplacements;
	FDelegateHandle HCamp, HInscrit, HParti, HMoment, HAvance, HPrison, HMilitaires, HAbsent, HRevenu, HAbsentTenu, HAbsenceFinie;
};
