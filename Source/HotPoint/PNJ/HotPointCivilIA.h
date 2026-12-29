// Le cerveau d'un civil (S11), sur le serveur seulement (ARCHITECTURE.md §2) : un contrôleur IA comme celui des policiers à pied
// (Police/HotPointPolicierIA), machine à états en C++. Il ne fait que décider ; le corps et les gestes suivent par la réplication.
//
//   Promenade  : de point en point sur les trottoirs (UHotPointFoule) ; de temps en temps une activité : téléphone, pause, flâner,
//                lacets, photo (touriste), ou une scène proche (banc, abribus) ; deux civils qui se croisent peuvent se saluer et parler.
//   Réaction   : un coup de feu, un coup, un vol entendus ou vus : après un court délai (0,2 à 1,2 s), fuir, se cacher accroupi, se
//                coucher, appeler la police ou rester curieux (part de chacun : Foule.csv ; Watch Dogs 2, Hitman, contre Cyberpunk) ;
//                la panique gagne les voisins (contagion) ; peur 30 s, puis méfiance.
//   Menace     : une arme à feu braquée sur lui à 8 m au plus : mains levées ; 6 s : il donne (événement OnCivilCede) ; l'arme
//                baissée 3 s : il fuit et appelle (GAME_DESIGN §4, règle « menacer l'employé » pour tous).
//   Touché     : à terre (geste de S5), relevé 2 à 4 s plus tard, il fuit puis appelle ; sa vie à zéro : mort (poupée de chiffon).
//   Bousculé   : un joueur qui court le heurte : il est bousculé (geste dans le bon sens).
//   Voiture    : une voiture de joueur fonce sur lui : pas de côté ; trop près : il fuit.
//   Commerçant : posté au comptoir (salue, encaisse, sert) ; braqué : mains levées, il donne ; coup de feu : il se cache.
//   Volé       : parfois il frappe le voleur ou sort une arme et tire (GAME_DESIGN §6), puis il fuit et appelle.
//   « À terre ! » : couché tant qu'un bandit armé reste là, sans appeler ; 10 s après son départ, il se relève, fuit et appelle.
//   Corps      : un corps vu de près : il fuit et appelle (CORPS_TROUVE).
//   Distributeur : il s'arrête retirer (T06d D10) ; un bandit devant lui : il renonce ; derrière lui tout le retrait : code vu.
//   Appeler demande un téléphone (le sien ou celui de son sac à main) : sans téléphone, il n'appelle pas.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "PNJ/HotPointCivil.h"
#include "HotPointCivilIA.generated.h"

UENUM()
enum class EHotPointModeCivil : uint8
{
	Promenade,
	VersScene,
	Activite,
	Discussion,
	Fuite,
	Cache,
	Couche,
	Appel,
	Curieux,
	Menace,
	Touche,
	Bouscule,
	Ecart,
	Poste,
	Client,
	Sortie,
	VersDistributeur,
	Distributeur,
	Riposte,
	Mort
};

UCLASS()
class AHotPointCivilIA : public AAIController
{
	GENERATED_BODY()

public:
	AHotPointCivilIA();

	EHotPointModeCivil GetMode() const { return Mode; }
	static const TCHAR* NomMode(EHotPointModeCivil M);

	/** Il réagit déjà à un danger (fuite, caché, couché, appel, menacé, touché) */
	bool EstEnAlerte() const;

	// ---- Appelé par le civil et la foule (serveur) ----

	/** Un danger entendu ou vu : tir (bTir) ou coup, à `Lieu`, par `Auteur` ; bVictime : c'est lui la victime (vol) */
	void Entendre(const FVector& Lieu, AActor* Auteur, bool bTir, bool bVictime);

	/** Un voisin panique (contagion) */
	void Contagion(const FVector& Lieu, AActor* Auteur);

	/** Touché sans mourir */
	void SurTouche(AActor* Auteur, float Degats, bool bBalle = false);
	void SurMort();

	/** Une activité sur place (groupe de Gestes.csv), pour `DureeS` ; `Ou` et `Lacet` : une place précise (banc, abribus) */
	void CommencerActivite(FName Groupe, float DureeS);
	/** Une discussion avec un autre civil (il le regarde) ; `Graine` partagée : les deux font le même salut */
	void CommencerDiscussion(AHotPointCivil* Autre, float DureeS, int32 Graine = -1);
	/** Commerçant : posté là, groupe de repos (POSTE ou SERVIR) */
	void DefinirPoste(const FVector& Ou, float LacetDeg, FName GroupeRepos);
	/** Client posé au comptoir (CLIENT), pour `DureeS`, puis il sort */
	void DevenirClient(float DureeS);

	/** « À terre ! » d'un bandit armé (GAME_DESIGN §6) : couché, sans appeler, tant qu'il reste ; 10 s après : fuite, puis appel */
	void OrdreATerre(AActor* Bandit);
	/** Volé : il frappe le voleur (bTir faux) ou sort une arme et tire, puis fuit et appelle */
	void Riposter(AActor* Voleur, bool bTir);
	/** Une voiture lente l'a heurté : bousculé du bon côté */
	void SurPoussee(const AActor* Voiture);
	/** Un commerçant posté quitte son poste (terrasse fermée) : fin de son geste, puis il s'en va comme un passant */
	void QuitterPoste();
	/** Cherche une scène proche (banc, abribus) et y va ; vrai s'il en a trouvé une */
	bool ChercherScene();

	/** Un appel à la police est prévu ou en cours (la foule ne le retire pas) */
	bool AppelPrevu() const { return bAppelerApres || Mode == EHotPointModeCivil::Appel; }
	/** La source de son appel pour la piste (Civils.csv, source_temoin ; CORPS_TROUVE pour un corps) */
	FName GetSourceAppel() const { return SourceAppel; }

	/** Essais : force une réaction (Fuite, Cache, Couche, Appel, Curieux) de `DureeS` secondes */
	void ReagirPourEssai(EHotPointModeCivil Reaction, const FVector& Lieu, float DureeS);
	/** Essais : le mode en cours se termine maintenant (fin d'une scène, d'un appel) */
	void FixerGrainePourEssai(int32 Graine) { Tirage.Initialize(Graine); }
	void FinirModePourEssai() { FinModeS = Maintenant(); }
	/** La source du prochain appel (CORPS_TROUVE après un corps, sinon celle du civil) */
	FName GetSourceProchainAppel() const { return SourceCourante.IsNone() ? SourceAppel : SourceCourante; }

	/** Serveur : celui qui le menace (nul si personne) et depuis combien de temps (essais) */
	AActor* GetMenaceur() const { return Menaceur.Get(); }
	float GetMenaceS() const { return MenaceS; }

	//~ Begin AController interface
	virtual void OnPossess(APawn* Pion) override;
	//~ End AController interface

	//~ Begin AAIController interface
	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Resultat) override;
	//~ End AAIController interface

	//~ Begin AActor interface
	virtual void Tick(float DeltaTime) override;
	//~ End AActor interface

private:
	AHotPointCivil* Civil() const;
	double Maintenant() const;

	void Changer(EHotPointModeCivil Nouveau, EHotPointEtatCivil Etat, FName Groupe, double DureeS);
	/** Joue la FIN du groupe en cours (si elle existe), puis passe à `Suite` */
	void FinirPuis(EHotPointModeCivil Suite);
	void Promener();
	void AllerVers(const FVector& Ou, float AcceptationCm);
	void Fuir(const FVector& Danger, double DureeS, bool bAppelerEnsuite, bool bAccroupi = false);
	/** Appelle la police s'il a un téléphone, sinon reprend sa route (méfiant) */
	void Appeler();
	void Curieux(const FVector& Lieu, double DureeS);
	void Reagir();
	void ApresMode();

	void VerifierMenace(float DeltaS);
	void VerifierBousculade();
	void VerifierVoitures();
	void VerifierCommerce();
	void VerifierCorps();
	/** T60 : une arme à feu en main sous ses yeux : pointée, tout de suite ; baissée, après 3 s */
	void VerifierArmeVue();
	/** Il se soumet (couché, mains levées, figé) tant que le bandit armé reste là ; 10 s après, il fuit et appelle */
	void SeSoumettre(AActor* Bandit, EHotPointEtatCivil Etat, FName Groupe);
	void VerifierDistributeur();
	void SuivreRiposte();
	void SuivreOrdreATerre();

	/** La durée d'un groupe joué une fois (début + une boucle × répétitions) ou de sa fin [s] */
	static double DureeGroupe(FName Groupe, bool bFin);

	EHotPointModeCivil Mode = EHotPointModeCivil::Promenade;
	EHotPointModeCivil ModeApresFin = EHotPointModeCivil::Promenade;
	/** Heure du serveur où le mode en cours s'arrête (0 : pas de limite) */
	double FinModeS = 0.0;
	bool bEnFin = false;
	FName GroupeEnCours;
	double ProchaineActiviteS = 0.0;
	double MefianceJusquaS = 0.0;

	// promenade
	int32 Voie = INDEX_NONE;
	int32 IndexPoint = 0;
	int32 Sens = 1;
	int32 EchecsChemin = 0;
	bool bEnMarche = false;

	// scène réservée (banc, abribus)
	int32 Scene = INDEX_NONE;
	FVector PlaceScene = FVector::ZeroVector;
	float LacetScene = 0.f;
	FName GroupeScene;

	// réaction prévue
	double ReactionS = 0.0;
	FVector ReactionLieu = FVector::ZeroVector;
	TWeakObjectPtr<AActor> ReactionAuteur;
	bool bReactionTir = false;
	bool bReactionContagion = false;
	bool bAppelerApres = false;
	FVector DernierDanger = FVector::ZeroVector;
	TWeakObjectPtr<AActor> DernierAuteur;

	// menace
	TWeakObjectPtr<AActor> Menaceur;
	float MenaceS = 0.f;
	float NonViseS = 0.f;
	bool bADonne = false;

	// commerçant
	FVector Poste = FVector::ZeroVector;
	float LacetPoste = 0.f;
	FName GroupeRepos;
	double ProchainSalutS = 0.0;

	// bousculade, voitures
	double ProchaineBousculadeS = 0.0;

	// menace : le braquage est déclaré une fois (chaleur) ; le geste de donner : 0 rien, 1 donne, 2 fin du geste, 3 mains levées
	bool bBraquageDeclare = false;
	int32 PhaseDonner = 0;

	// fuite accroupie (tir tout près) jusqu'à
	double AccroupiJusquaS = 0.0;

	// appel : sa source habituelle (Civils.csv) et celle de l'appel en cours (CORPS_TROUVE)
	FName SourceAppel;
	FName SourceCourante;

	// riposte
	TWeakObjectPtr<AActor> RiposteCible;
	double RiposteDebutS = 0.0;
	int32 RiposteCoups = 0;
	bool bRiposteTir = false;

	// « À terre ! »
	TWeakObjectPtr<AActor> OrdreBandit;
	double OrdreFinS = 0.0;

	// corps déjà vus
	TArray<TWeakObjectPtr<AActor>> CorpsVus;
	double ProchainCorpsS = 0.0;

	// arme vue
	double ProchaineArmeS = 0.0;
	float ArmeVueS = 0.f;
	float ArmePointeeS = 0.f;
	/** Couché par « À terre ! » : il y reste, on ne le braque plus. Couché de peur : on peut encore le dévaliser */
	bool bCoucheSurOrdre = false;

	// distributeur (T06d D10)
	TWeakObjectPtr<AActor> Distributeur;
	FVector PlaceDistributeur = FVector::ZeroVector;
	float LacetDistributeur = 0.f;
	double ProchainDistributeurS = 0.0;
	/** Les bandits derrière lui depuis le début du retrait (code vu à la fin) */
	TArray<TWeakObjectPtr<AActor>> Derriere;

	FRandomStream Tirage;
};
