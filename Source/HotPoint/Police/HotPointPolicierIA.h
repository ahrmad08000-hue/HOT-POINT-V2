// Un policier IA à pied (T07a, module Police ; GAME_DESIGN §3 et §5) : le contrôleur d'un personnage (AHotPointPersonnage)
// créé par le central (UHotPointPolice). Machine à états en C++ (pas de StateTree au prototype, ARCHITECTURE.md §3) :
//   Arrivée   : marche vers le centre de la zone de recherche donnée par Heat (via le central) ;
//   Recherche : une fois dans la zone, va de point en point au hasard dans son rayon ;
//   Repérage  : un recherché est dans son cône de vision, assez près, rien ne bloque la vue : il s'arrête, le fixe, sa jauge monte
//               (1 s de près, 3 s de loin : Police.csv) ;
//   Vu        : jauge pleine : il dit « vu » au central (qui le dit à Heat par Core) et reste face au bandit. T07b : la poursuite.
// Hors de vue, la jauge redescend ; à zéro, « plus vu » et retour à la recherche.
//
// Le serveur décide : un contrôleur IA n'existe que sur le serveur ; les clients ne reçoivent que le personnage (répliqué) et,
// pour le bandit repéré, sa jauge dans son état de joueur (Core). Ne voit comme cible qu'un RECHERCHÉ (statut Core).
// Ne parle qu'au central (même module) ; jamais à Heat directement.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Data/HotPointLignesJeu.h"
#include "Police/HotPointForcesDonnees.h"
#include "Police/Voiture/HotPointVolantPolice.h"
#include "HotPointPolicierIA.generated.h"

class AHotPointEtatJoueur;
class AHotPointVoiture;
class APawn;
class UHotPointPolice;

UENUM()
enum class EHotPointEtatPolicier : uint8
{
	/** Marche vers le centre de la zone de recherche (ou attend une zone) */
	Arrivee,
	/** Parcourt la zone de point en point */
	Recherche,
	/** Un recherché est en vue : arrêté, le fixe, la jauge monte */
	Reperage,
	/** Jauge pleine : le recherché est « vu » (tant que la jauge n'est pas revenue à zéro) */
	Vu
};

/** Lot A (13/11) : ce que fait un agent face au recherché qu'il voit (GAME_DESIGN §5 « Posture ») */
UENUM()
enum class EHotPointActionPolicier : uint8
{
	Aucune,
	/** « à interpeller » : il court vers lui et le plaque */
	Interpeller,
	/** plaqué ou à terre : il le menotte (le temps des menottes de l'arrestation) */
	Menotter,
	/** « armé », trop loin : il avance */
	Avancer,
	/** « armé », sans jeton d'attaque : il se met à couvert */
	Couvrir,
	/** « armé », avec un jeton : il tire par rafales */
	Tirer,
	/** T37 : « armé » qui ne tire pas : il vient de crier et attend */
	Sommer,
	/** T37 : il va relever un civil blessé */
	Secourir
};

UCLASS()
class AHotPointPolicierIA : public AAIController
{
	GENERATED_BODY()

public:
	AHotPointPolicierIA();

	EHotPointEtatPolicier GetEtat() const { return Etat; }
	static const TCHAR* NomEtat(EHotPointEtatPolicier E);

	/** Jauge de repérage de ce policier, de 0 à 1, et le recherché qu'elle concerne (nul sans cible) */
	float GetJauge() const { return Jauge; }
	AActor* GetCible() const { return Cible.Get(); }

	/** Posé par un test ou par T07b hors du quota du central : ni compté, ni retiré par lui */
	bool EstHorsQuota() const { return bHorsQuota; }
	void DefinirHorsQuota(bool bHors) { bHorsQuota = bHors; }

	/** La zone de recherche à couvrir (centre et rayon en cm) : donnée par le central à chaque zone de Heat */
	void DefinirZone(const FVector& Centre, float RayonCm);
	/** T37 (serveur) : va voir à cet endroit (bruit entendu, renfort) en courant ; faux s'il est occupé, posté ou à terre */
	bool AllerVoir(const FVector& Lieu, float DureeS);
	bool VaVoir() const;
	const AActor* GetVictime() const;
	bool ZoneConnue() const { return bZoneConnue; }
	const FVector& GetZoneCentre() const { return ZoneCentre; }
	float GetZoneRayonCm() const { return ZoneRayonCm; }

	/** Le policier a-t-il déjà marché (une demande de chemin a été acceptée) ? (tests) */
	bool ADejaMarche() const { return bADejaMarche; }

	const FHotPointLignePolice& GetLigne() const { return Ligne; }

	/** S10 : la force de cet agent (Police par défaut ; SWAT, posé par l'état-major UHotPointForces) */
	EHotPointForce GetForce() const { return Force; }

	/** Serveur : cet agent est de cette force : sa vue et sa marche viennent de sa ligne de PoliceForces.csv (une valeur nulle garde
	 *  celle de Police.csv) ; le reste (repérage, recherche, « vu ») est celui de tous les policiers IA */
	void DefinirForce(EHotPointForce NouvelleForce, const FHotPointLigneForce& LigneDeLaForce);

	/** Le central retire ce policier : « plus vu » s'il voyait quelqu'un, le personnage et le contrôleur disparaissent */
	void Retirer();

	// ---- Lot A (13/11) : interpeller et combattre ----

	/** La ligne de sa force (Data/PoliceForces.csv), lue une fois : réglages du combat (jetons, rafales, couverture, course) */
	const FHotPointLigneForce& LireLigneCombat() const;

	/** Interpeller et combattre sont-ils permis ? HotPoint.Police.Combat : 0 jamais, 1 oui sauf pendant les essais automatiques des
	 *  autres tâches (ils ne s'y attendent pas), 2 toujours */
	static bool CombatPermis();

	EHotPointActionPolicier GetAction() const { return Action; }
	static const TCHAR* NomAction(EHotPointActionPolicier A);
	/** Tirs partis (essais) ; plaquages et menottes réussis par cet agent */
	int32 GetNbTirs() const { return NbTirs; }
	int32 GetNbPlaquages() const { return NbPlaquages; }
	int32 GetNbMenottes() const { return NbMenottes; }
	/** Le point de couverture visé (s'il en a un) */
	bool ACouverture(FVector& Out) const { Out = Couverture; return bCouverture; }

	// ---- 08.15 : au volant (HotPointPolicierIAVoiture.cpp ; fiche TASKS/T0815-police-voiture.md) ----

	/** La voiture qu'il conduit (nulle à pied) ; celle qu'il a laissée tout près et qu'il peut reprendre */
	AHotPointVoiture* GetVoiture() const;
	AHotPointVoiture* GetVoitureLaissee() const { return MaVoiture.Get(); }
	/** Serveur : il s'assoit au volant de cette voiture de police libre ; faux si c'est impossible (occupée, cassée, saisie, pas de la police) */
	bool MonterEnVoiture(AHotPointVoiture* Voiture);
	/** Serveur : il descend s'il est presque arrêté et qu'une place est libre à côté (bForcer : quoi qu'il arrive) ; faux sinon */
	bool DescendreDeVoiture(bool bForcer = false);
	/** Le conducteur qu'il est (POLICE_PALIER_2 à 4 de PiloteIA.csv) et sa place dans la poursuite (0 derrière, 1 à gauche, 2 à droite) */
	void DefinirConducteur(int32 Palier, int32 Rang);
	/** Il ne reprendra pas la voiture laissée */
	void OublierVoiture() { MaVoiture.Reset(); bRejoint = false; }
	const FHotPointVolantPolice& GetVolant() const { return Volant; }
	/** La cible est-elle visible en ce moment (au dernier regard) ? */
	bool VoitSaCible() const { return bCibleVisible; }

	//~ Begin AController interface
	virtual void OnPossess(APawn* Pion) override;
	virtual void OnUnPossess() override;
	//~ End AController interface

	//~ Begin AAIController interface
	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Resultat) override;
	//~ End AAIController interface

	//~ Begin AActor interface
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	//~ End AActor interface

private:
	/** Fait vivre le policier pendant `DeltaS` secondes : vision et jauge, puis marche */
	void Avancer(float DeltaS);
	void Voir(float DeltaS);
	void Marcher(float DeltaS);
	/** T37 : il cherche le bruit ; vrai tant que cela l'occupe */
	bool SuivreBruit(float DeltaS);
	/** T37 : un civil blessé tout près passe avant la poursuite, jamais sous la menace ; vrai tant que cela l'occupe */
	bool Secourir(float DeltaS);
	void SurTouche(class UHotPointSante* Sante, AActor* Auteur);
	void ChangerEtat(EHotPointEtatPolicier Nouveau);

	/** Ce personnage est-il une cible possible (recherché, pas un policier, pas caché dans une voiture) ? */
	bool EstUneCible(const APawn* Pion) const;

	/** La cible est-elle dans le cône de vision, à portée, et visible (aucun décor entre les yeux et elle) ? Donne la distance [cm] */
	bool PeutVoir(const APawn* Pion, float& DistanceCmOut) const;

	/** Le recherché visible le plus proche (nul s'il n'y en a pas) */
	APawn* ChoisirCible(float& DistanceCmOut) const;

	/** Le personnage est-il dans la zone (rayon de la zone ou rayon d'arrivée, le plus grand) ? */
	bool EstDansLaZone() const;

	/** La ligne du joueur du personnage, avec la vitesse de marche des policiers (Police.csv), appliquée une fois */
	void AppliquerVitesse();

	/** Remplace dans la ligne ce que la force change (vue, marche) */
	void AppliquerForce();

	void SignalerVu(bool bVu);
	UHotPointPolice* Central() const;

	// ---- 08.15 : au volant ----

	/** Sa cible change de corps (monte en voiture, en descend) sous ses yeux : il la garde */
	void SuivreSujet();
	/** Une image au volant : voir, choisir, conduire (rien d'autre) */
	void AvancerAuVolant(float DeltaS);
	void ChoisirConduite(double T);
	/** Le but de la conduite en cours */
	void DonnerVue(double T, struct FHotPointVueIA& Vue) const;
	/** Dix fois par seconde : la trajectoire décalée la moins gênée, et la vitesse qui permet de s'arrêter avant l'obstacle */
	void EviterObstacles();
	/** Rien pour une voiture entre ces deux points, et toujours sur la chaussée */
	bool LigneVoitureLibre(const FVector2D& A, const FVector2D& B);
	/** 27/12 : le chemin jusqu'à Vers [m] : par les rues, puis hors des rues jusqu'à lui (parc, place, plage) si une voiture passe */
	bool CheminVoiture(const FVector2D& Ici, const FVector2D& Nez, const FVector2D& Vers, TArray<FVector2D>& Out);
	/** À pied, il vient de le perdre : il court là où il l'a vu, puis regarde autour */
	void SuivreLaPiste();
	void ReglerSirene(bool bAllumee, double T);
	void PreparerPilote();
	/** À pied : il retourne à sa voiture si le recherché repart ou est perdu ; vrai tant que cela l'occupe */
	bool RejoindreVoiture(float DeltaS);

	/** Face à sa cible (état Vu) : menotter, interpeller ou combattre selon sa posture */
	void Combattre(float DeltaS);
	void Interpeller(APawn* C, class UHotPointArrestation* Arrestation, float DeltaS);
	void Menotter(APawn* C, class UHotPointArrestation* Arrestation, float DeltaS);
	void TirerSur(APawn* C, bool bPremierAnnonce = false);
	TWeakObjectPtr<APawn> CibleAnnoncee;
	/** Le meilleur point à couvert (bas caché de la cible, haut dégagé pour tirer), à portée de tir, sur le maillage ; faux sinon */
	bool ChercherCouverture(const APawn* C, FVector& Out) const;
	/** Rien entre ses yeux et la cible (ni décor, ni un autre personnage) */
	bool TirLibre(const APawn* C, const FVector& Oeil, const FVector& Vise) const;
	void DefinirCourse(bool bCourir);
	void SuivreA(AActor* But, float AcceptationCm);
	/** Sortie de l'état Vu (ou retrait) : rend le jeton, reprend la marche */
	void QuitterCombat();

	EHotPointEtatPolicier Etat = EHotPointEtatPolicier::Arrivee;
	FHotPointLignePolice Ligne;
	EHotPointForce Force = EHotPointForce::Police;
	FHotPointLigneForce LigneForce;
	bool bLigneForce = false;
	bool bLigneValide = false;
	bool bVitesseAppliquee = false;
	bool bHorsQuota = false;
	bool bADejaMarche = false;

	FVector ZoneCentre = FVector::ZeroVector;
	float ZoneRayonCm = 0.f;
	bool bZoneConnue = false;

	TWeakObjectPtr<AActor> Cible;
	float Jauge = 0.f;
	/** Temps avant la prochaine demande de chemin [s] (pause entre deux points, ou nouvel essai après un échec) */
	float PauseRestanteS = 0.f;

	FVector BruitLieu = FVector::ZeroVector;
	double BruitJusqua = 0.0;
	bool bCherche = false;
	// Début de l'inspection sur place. Réinitialisé à chaque nouvelle piste.
	double InspectionDepuis = -1.0;
	float CapInspection = 0.f;
	TWeakObjectPtr<class AHotPointCivil> Victime;
	float SecoursS = 0.f;
	float ChercheVictimeS = 0.f;

	EHotPointActionPolicier Action = EHotPointActionPolicier::Aucune;
	float DecisionS = 0.f;
	float SuivreS = 0.f;
	float MenotteS = 0.f;
	float CouvertureS = 0.f;
	double ProchainTir = 0.0;
	int32 RafaleRestante = 0;
	int32 NbTirs = 0;
	int32 NbPlaquages = 0;
	int32 NbMenottes = 0;
	bool bCourt = false;
	bool bCouverture = false;
	FVector Couverture = FVector::ZeroVector;
	/** 08.15 : l'état de joueur de sa cible (il la suit d'un corps à l'autre), celui qu'il a déclaré « vu » */
	TWeakObjectPtr<AHotPointEtatJoueur> CibleEtat;
	TWeakObjectPtr<AActor> SujetVu;
	bool bCibleVisible = false;
	/** Où, comment et quand il a vu sa cible pour la dernière fois ; depuis quand elle est à pied, et la voiture qu'elle a quittée */
	FVector DernierLieu = FVector::ZeroVector;
	FVector DerniereVitesse = FVector::ZeroVector;
	double VuLe = -1.0e9;
	double CibleAPiedLe = -1.0;
	TWeakObjectPtr<AActor> VoitureQuittee;
	FHotPointVolantPolice Volant;
	TWeakObjectPtr<AHotPointVoiture> MaVoiture;
	bool bRejoint = false;
	double RejointLe = 0.0;
	double DescenduLe = -1.0e9;
	/** 27/12 : sa voiture ne passait plus : il cherche à pied jusque-là [s] */
	double APiedJusqua = -1.0e9;
	float SansPionS = 0.f;

	mutable FHotPointLigneForce LigneCombat;
	mutable bool bLigneCombatLue = false;
};
