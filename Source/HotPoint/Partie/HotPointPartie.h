// Le chef d'orchestre de la partie (lot 01 du dossier TASKS/PRODUCTION-AAA ; atelier B, fiche TASKS/TR1-regles-atelier-b.md).
//
// Une seule horloge, tenue par le serveur, de la mise en place (-0:20) à la fermeture (46:00) ; les moments (police, SWAT à 20:00,
// armée à 30:00, extraction continue à 35:00, dernier convoi à 40:00, bouclage à 44:00, bilan à 45:00) et leurs heures sont dans
// Data/Partie/PartieMoments.csv ; les annonces dites à la seconde dans Data/Interface/Annonces.csv.
//
// C'est un service du monde (UTickableWorldSubsystem, Subsystems/WorldSubsystem.h:80), pas un mode de jeu : il marche sous
// AHotPointJeuGameMode comme sous le mode du pack que lance Tools/Jouer.bat. Les joueurs sont inscrits à leur arrivée
// (FGameModeEvents::OnGameModePostLoginEvent, GameModeBase.h:655), quel que soit le mode, et repérés par leur APlayerState.
//
// Les autres systèmes écoutent OnMoment (sur le serveur : changer les forces, ouvrir l'extraction… ; chez un client : l'interface)
// et OnAnnonce (la machine reçoit l'annonce qui la concerne). Le client n'a jamais le droit de décider l'heure ni le moment : toutes
// les fonctions « Serveur… » ne font rien sur un client (essai HotPoint.TR1.Partie.Tricheur).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointPartie.generated.h"

class AController;
class AGameModeBase;
class AHotPointPartieEtat;
class AHotPointPartieJoueur;
class APlayerController;
class APlayerState;

DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurMomentPartie, EHotPointMomentPartie /*Ancien*/, EHotPointMomentPartie /*Nouveau*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurAnnoncePartie, const FHotPointAnnonce& /*Annonce*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurAnnonceServeur, const FHotPointAnnonce& /*Annonce*/, const TArray<APlayerState*>& /*Destinataires*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurJoueurPartie, APlayerState* /*Joueur*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurAvancePartie, float /*HeureAvant*/, float /*HeureApres*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurCompteurPartie, const FHotPointCompteurCamps& /*Compteur*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurBilanPartie, const FHotPointBilanPartie& /*Bilan*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurRecherchesPartie, const TArray<FHotPointRecherche>& /*Liste*/);

UCLASS()
class UHotPointPartie : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointPartie* Get(const UObject* Contexte);

	// ---- L'horloge (toutes les machines) ----

	EHotPointMomentPartie GetMoment() const;
	/** L'heure de partie [s] (négative pendant la mise en place) ; chez un client, calculée depuis l'heure du serveur */
	float GetHeurePartieS() const;
	/** La partie est-elle jouée (0:00 au bouclage) ? */
	bool EstJouee() const { return HotPointPartie::EstJouee(GetMoment()); }
	/** Personne ne bouge (mise en place, bilan, fermeture) : la session Joueur coupe les gestes */
	bool EstGele() const;
	/** L'heure de fin réelle [s] (45:00, ou plus tôt si tous les voleurs sont sortis) ; < 0 avant la fin */
	float GetHeureFinS() const { return HeureFinS; }

	/** Sur chaque machine : la partie change de moment (dans l'ordre, un appel par moment franchi ; chez un client, à l'arrivée de
	 *  l'état : un joueur qui arrive en cours de partie reçoit une fois le moment en cours, Ancien = Attente) */
	FHotPointSurMomentPartie OnMoment;
	/** Sur la machine qui la reçoit : une annonce pour ce joueur (bandeau, voix) */
	FHotPointSurAnnoncePartie OnAnnonce;
	/** Serveur : une annonce part vers ces joueurs (journal, essais) */
	FHotPointSurAnnonceServeur OnAnnonceServeur;
	/** Serveur : l'horloge a avancé (chaque image, et dans les essais à chaque ServeurAvancer) : les délais des règles (remplacement,
	 *  réapparition…) se comptent en heure de partie, donc aussi en temps accéléré */
	FHotPointSurAvancePartie OnAvance;
	/** Sur chaque machine : le compteur des camps a changé (UHotPointCompteurPartie le tient, l'état le porte) */
	FHotPointSurCompteurPartie OnCompteur;
	/** Les plus recherchés présents, au début de la mise en place (serveur et joueurs ; écran : lot 07 n° 19) */
	FHotPointSurRecherchesPartie OnRecherches;
	/** Les plus recherchés présents (nom, prime, rang ; vide sans prime ou avant la mise en place) */
	TArray<FHotPointRecherche> GetRecherches() const;
	/** Sur la machine qui le reçoit : son bilan de fin de partie */
	FHotPointSurBilanPartie OnBilanRecu;
	/** Le compteur des camps sur cette machine */
	FHotPointCompteurCamps GetCompteur() const;

	// ---- Serveur : la conduite de la partie ----

	/** Démarre la partie (mise en place, puis 0:00) ; faux sur un client ou si elle est déjà en cours */
	bool ServeurDemarrer();
	/** Met la partie à cette heure [s] (commande HotPoint.Partie.AllerA, essais) ; démarre si besoin ; faux sur un client */
	bool ServeurAllerA(float HeurePartieS);
	/** Vitesse de l'horloge (1 = temps réel ; essais accélérés) ; faux sur un client */
	bool ServeurDefinirVitesse(float NouvelleVitesse);
	/** Fin plus tôt : le bilan s'ouvre dans DelaiS (fiche 01 B1 : plus aucun voleur en jeu après 15:00) ; faux si pas jouée */
	bool ServeurFinirTot(float DelaiS);
	/** Fait avancer la partie de DeltaS secondes réelles (le serveur le fait à chaque image ; les essais l'appellent) */
	void ServeurAvancer(float DeltaS);
	float GetVitesse() const { return Vitesse; }

	/** Dit l'annonce `Cle` (ligne sans heure de Annonces.csv) à ses destinataires ; JOUEUR : à `Joueur` seul ; {0} du texte remplacé
	 *  par `Argument`. Faux sur un client, clé inconnue, JOUEUR sans joueur, ou redite avant son intervalle_min_s */
	bool ServeurAnnoncer(FName Cle, APlayerState* Joueur = nullptr, const FString& Argument = FString());
	/** Dit l'annonce `Cle` (destinataires JOUEUR dans la table) à cette liste de joueurs (alerte d'un lieu : la police et le voleur) */
	bool ServeurAnnoncerA(FName Cle, const TArray<APlayerState*>& Joueurs, const FString& Argument = FString());

	// ---- Serveur : les joueurs ----

	/** Inscrit un joueur (appelé à son arrivée, quel que soit le mode de jeu ; les essais l'appellent). Un absent qui revient à
	 *  temps (UHotPointDeconnexionPartie) retrouve son camp et ses données */
	void ServeurInscrire(APlayerController* Controleur);
	/** Le départ d'un joueur (appelé à sa sortie, quel que soit le mode de jeu ; les essais l'appellent) : absent si sa place est
	 *  gardée (UHotPointDeconnexionPartie), sinon parti (OnJoueurParti) */
	void ServeurDepart(AController* Sortant);
	/** Fixe le camp d'un joueur (salon, mise en relation, pont du pack) ; sinon le camp vient d'AHotPointEtatJoueur s'il en est un */
	void ServeurDefinirCamp(APlayerState* Joueur, EHotPointEquipe Camp);
	EHotPointEquipe GetCamp(const APlayerState* Joueur) const;
	/** GD §9 bis « RENFORT » (serveur) : vrai si, quand son camp a été connu, ce camp avait MOINS de joueurs humains que l'autre.
	 *  Décidé une fois (gardé s'il se déconnecte et revient) ; les policiers IA ne comptent pas (ils ne sont pas inscrits) */
	bool EstRenfort(const APlayerState* Joueur) const;
	/** Le camp qui a aujourd'hui le moins d'humains (Aucune à égalité) : celui que l'écran du choix du camp marque RENFORT */
	EHotPointEquipe GetCampRenfort() const;
	/** Le bonus de renfort [%] (Data/Reanimation.csv, renfort_pct) */
	static int32 RenfortPct();
	/** Les joueurs inscrits (serveur) */
	TArray<APlayerState*> GetJoueurs() const;
	/** Le canal privé d'un joueur (serveur) ; chez un client : le sien (Joueur ignoré) */
	AHotPointPartieJoueur* GetCanal(const APlayerState* Joueur) const;

	FHotPointSurJoueurPartie OnJoueurInscrit;
	FHotPointSurJoueurPartie OnJoueurParti;
	/** Serveur : le camp d'un joueur vient d'être fixé */
	FHotPointSurJoueurPartie OnCampDefini;

	/** L'état répliqué (nul avant son arrivée chez un client) */
	AHotPointPartieEtat* GetEtat() const;

	/** Journal des annonces dites (serveur ; essais) : clé et nombre de destinataires */
	struct FAnnonceDite
	{
		FName Cle;
		float HeureS = 0.f;
		TArray<TWeakObjectPtr<APlayerState>> Destinataires;
	};
	const TArray<FAnnonceDite>& GetAnnoncesDites() const { return AnnoncesDites; }

	// ---- Appelés par les acteurs répliqués ----
	void EtatArrive(AHotPointPartieEtat* NouvelEtat);
	void CanalArrive(AHotPointPartieJoueur* Canal);
	void ClientMomentRecu(EHotPointMomentPartie NouveauMoment);

	//~ Begin USubsystem / UTickableWorldSubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~ End

private:
	struct FJoueur
	{
		TWeakObjectPtr<APlayerState> Etat;
		TWeakObjectPtr<AController> Controleur;
		TWeakObjectPtr<AHotPointPartieJoueur> Canal;
		EHotPointEquipe Camp = EHotPointEquipe::Aucune;
		bool bCampFixe = false;
		/** Renfort décidé (une fois, quand son camp est connu) */
		bool bRenfortDecide = false;
		bool bRenfort = false;
	};
	/** Décide le renfort des joueurs dont le camp vient d'être connu ; publie le camp en sous-nombre (serveur) */
	void DeciderRenforts();
	/** Le renfort décidé, par identité : retrouvé par qui revient à temps */
	TMap<FString, bool> RenfortsDecides;

	bool EstServeur() const;
	FJoueur* Trouver(const APlayerState* Joueur);
	const FJoueur* Trouver(const APlayerState* Joueur) const;
	void SurArrivee(AGameModeBase* Mode, APlayerController* Controleur);
	void SurDepart(AGameModeBase* Mode, AController* Sortant);

	/** Passe de l'heure Avant à l'heure Apres : moments franchis, annonces, fin plus tôt, fermeture */
	void Traiter(double Avant, double Apres, bool bSaut);
	void ChangerMoment(EHotPointMomentPartie Nouveau);
	void PublierEtat();
	void CalerForces();
	/** Dit une ligne d'annonce à ses destinataires */
	void Dire(const struct FHotPointAnnonce& Annonce, EHotPointDestinataires Destinataires, APlayerState* Joueur, const TArray<APlayerState*>* Liste = nullptr);

	EHotPointMomentPartie Moment = EHotPointMomentPartie::Attente;
	EHotPointMomentPartie MomentClient = EHotPointMomentPartie::Attente;
	double HeureS = 0.0;
	float Vitesse = 1.f;
	bool bEnMarche = false;
	/** T01 étape 4 (01.12) : carte de la ville sans joueur au départ du monde (serveur dédié) : la mise en place part au premier inscrit */
	bool bDepartAuPremier = false;
	/** T01 étape 4 (01.16) : la nouvelle partie demandée (une fois) après la fermeture */
	bool bNouvellePartieDemandee = false;
	/** Serveur : à la fermeture, recharge la carte pour une partie neuve (jeu seulement, pas dans l'éditeur ni les essais) */
	void ServeurNouvellePartie();
	double FinTotA = -1.0;
	float HeureFinS = -1.f;
	TSet<FName> AnnoncesFaites;
	TMap<FName, double> DerniereFois;
	TArray<FAnnonceDite> AnnoncesDites;
	TArray<FJoueur> Joueurs;

	TWeakObjectPtr<AHotPointPartieEtat> Etat;
	TWeakObjectPtr<AHotPointPartieJoueur> CanalLocal;
	FDelegateHandle HArrivee;
	FDelegateHandle HDepart;
};
