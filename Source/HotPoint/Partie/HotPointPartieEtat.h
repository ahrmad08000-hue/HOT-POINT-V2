// Ce que les clients reçoivent de la partie (le serveur décide, les clients affichent) :
//   - AHotPointPartieEtat : public, envoyé à tous (toujours pertinent) : le moment et l'horloge (heure de partie à une heure du serveur ;
//     chaque écran calcule son chrono avec AGameStateBase::GetServerWorldTimeSeconds, GameStateBase.h:72).
//   - AHotPointPartieJoueur : privé, un par joueur, possédé par son contrôleur et envoyé à lui seul (bOnlyRelevantToOwner, Actor.h:329) :
//     ses annonces (appel Client fiable), et plus tard ses vies et son écran de retour. Un voleur ne reçoit donc jamais une annonce de la
//     police : elle n'est pas envoyée à sa machine (L22).
// Ces acteurs ne dépendent d'aucun mode de jeu : ils marchent sous AHotPointJeuGameMode comme sous le mode du pack que lance Jouer.bat.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Partie/HotPointPartieTypes.h"
#include "Salon/HotPointSalon.h"
#include "HotPointPartieEtat.generated.h"

class APlayerState;

UCLASS(NotPlaceable)
class AHotPointPartieEtat : public AInfo
{
	GENERATED_BODY()

public:
	AHotPointPartieEtat();

	EHotPointMomentPartie GetMoment() const { return Moment; }

	/** L'heure de partie [s] sur cette machine, calée sur l'heure du serveur */
	float GetHeurePartieS() const;

	/** Vrai si l'horloge avance (de la mise en place à la fermeture) */
	bool HorlogeEnMarche() const { return bEnMarche; }

	/** Le compteur des camps (tout le monde le voit) */
	const FHotPointCompteurCamps& GetCompteur() const { return Compteur; }
	void ServeurDefinirCompteur(const FHotPointCompteurCamps& Nouveau);
	/** Les plus recherchés présents (lot 01 n° 12) : envoyés aux deux camps */
	const TArray<FHotPointRecherche>& GetRecherches() const { return Recherches; }
	void ServeurDefinirRecherches(const TArray<FHotPointRecherche>& Nouvelles);
	/** GD §9 bis : le camp qui a le moins d'humains (Aucune à égalité), marqué RENFORT à l'écran du choix du camp */
	EHotPointEquipe GetCampRenfort() const { return CampRenfort; }
	void ServeurDefinirCampRenfort(EHotPointEquipe Camp);

	// ---- Serveur ----
	void ServeurDefinir(EHotPointMomentPartie NouveauMoment, float HeurePartieS, bool bMarche);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker) override;

private:
	/** L'heure du serveur sur cette machine (heure du monde sans état du jeu : monde d'essai) */
	double HeureServeur() const;

	/** 01.1 (06/12) : heure du serveur au moment de l'envoi (posée par le serveur avant chaque envoi, 4 fois par seconde).
	 *  Le moteur estime l'heure du serveur par une moyenne qui garde ~25 s les relevés en retard reçus pendant le chargement
	 *  (écart mesuré 0,73 s entre deux joueurs). Ici : le retard ne peut que rajeunir un relevé, donc on garde le plus grand
	 *  décalage (serveur - local) des 10 dernières secondes. */
	UFUNCTION()
	void OnRep_HeureEnvoi();

	UPROPERTY(ReplicatedUsing = OnRep_HeureEnvoi)
	double HeureServeurEnvoiS = 0.0;

	/** Client : décalages reçus (heure locale de réception, serveur - local) */
	TArray<TPair<double, double>> Decalages;
	double DecalageClient = 0.0;
	bool bDecalageClient = false;

	UFUNCTION()
	void OnRep_Moment();

	UPROPERTY(ReplicatedUsing = OnRep_Moment)
	EHotPointMomentPartie Moment = EHotPointMomentPartie::Attente;

	/** L'heure de partie à l'heure du serveur HeureServeurReferenceS */
	UPROPERTY(Replicated)
	float HeurePartieReferenceS = 0.f;

	UPROPERTY(Replicated)
	double HeureServeurReferenceS = 0.0;

	/** Vitesse de l'horloge (1 ; plus pour les essais accélérés) */
	UPROPERTY(Replicated)
	float Vitesse = 1.f;

	UPROPERTY(Replicated)
	bool bEnMarche = false;

	UFUNCTION()
	void OnRep_Compteur();

	UPROPERTY(ReplicatedUsing = OnRep_Compteur)
	FHotPointCompteurCamps Compteur;

	UFUNCTION()
	void OnRep_Recherches();

	UPROPERTY(ReplicatedUsing = OnRep_Recherches)
	TArray<FHotPointRecherche> Recherches;

	UPROPERTY(Replicated)
	EHotPointEquipe CampRenfort = EHotPointEquipe::Aucune;

	friend class UHotPointPartie;
};

UCLASS(NotPlaceable)
class AHotPointPartieJoueur : public AInfo
{
	GENERATED_BODY()

public:
	AHotPointPartieJoueur();

	/** L'état du joueur à qui ce canal appartient (répliqué à lui seul) */
	APlayerState* GetEtatJoueur() const { return EtatJoueur; }

	/** Serveur : dit une annonce à ce joueur seul */
	void ServeurDire(const FHotPointAnnonce& Annonce);

	/** Les annonces reçues sur cette machine (essais, interface qui arrive en retard) */
	const TArray<FHotPointAnnonce>& GetRecues() const { return Recues; }

	/** Ses vies et son état (sa machine seulement) */
	uint8 GetVies() const { return Vies; }
	EHotPointEtatVie GetEtatVie() const { return EtatVie; }
	/** Les joueurs de son camp, lui compris (liste Tab ; jamais l'autre camp) */
	const TArray<FHotPointVieJoueur>& GetEquipe() const { return Equipe; }

	/** Le bilan reçu à la fin (totaux, gagnant, sa ligne) ; ABilan() faux avant */
	const FHotPointBilanPartie& GetBilan() const { return Bilan; }
	bool ABilan() const { return bBilanRecu; }
	/** Serveur : envoie son bilan à ce joueur */
	void ServeurEnvoyerBilan(const FHotPointBilanPartie& SonBilan);

	/** Son retour en jeu (minuteur de l'écran de retour, protection) */
	const FHotPointRetour& GetRetour() const { return Retour; }
	void ServeurDefinirRetour(const FHotPointRetour& Nouveau);

	/** Le joueur appuie sur « Valider » (écran de retour) : une INTENTION ; le serveur décide (UHotPointReapparitionPartie) */
	UFUNCTION(Server, Reliable)
	void ServerValiderRetour();

	/** 05.7 bis : son choix dans la réserve, sur l'écran de retour : une INTENTION ; le serveur vérifie tout (UHotPointSalon::ServeurChoisirRetour).
	 *  Par ce canal (possédé par son contrôleur) : l'appel du salon, posé sur l'état du joueur, n'était pas envoyé au serveur (essai du 09/12) */
	UFUNCTION(Server, Reliable)
	void ServerChoisirRetour(const FHotPointChoixSalon& Choix);

	/** Éliminé : « Regarder mon camp » (vrai) ou « Retour au salon » (faux) : une INTENTION ; le serveur décide (UHotPointFinPartie) */
	UFUNCTION(Server, Reliable)
	void ServerApresElimination(bool bRegarder);
	/** Spectateur : regarder ce joueur (refusé s'il n'est pas de son camp ou plus en jeu) */
	UFUNCTION(Server, Reliable)
	void ServerRegarder(APlayerState* Cible);

	/** Spectateur : le joueur de son camp qu'il regarde (nul : il ne regarde personne) */
	APlayerState* GetCibleSpectateur() const { return CibleSpectateur; }
	/** GD §9 bis : son bonus de renfort [%] (0 : aucun), décidé par le serveur quand son camp a été connu */
	int32 GetRenfortPct() const { return RenfortPct; }
	void ServeurDefinirRenfort(int32 Pct);
	void ServeurDefinirCibleSpectateur(APlayerState* Cible);

	/** Serveur : ses vies, son état et la liste de son camp */
	void ServeurDefinirVies(uint8 NouvellesVies, EHotPointEtatVie NouvelEtat, const TArray<FHotPointVieJoueur>& NouvelleEquipe);

	/** GD §9 bis : médecins, morts réanimables et prix, sa réanimation en cours (voleurs seulement) */
	const FHotPointReanimationVue& GetReanimation() const { return Reanimation; }
	void ServeurDefinirReanimation(const FHotPointReanimationVue& Nouvelle);
	/** E tenu (bDebut) ou lâché près d'un médecin : réanimer ce voleur mort ; une INTENTION, le serveur vérifie tout (UHotPointReanimation) */
	UFUNCTION(Server, Reliable)
	void ServerReanimer(APlayerState* Mort, bool bDebut);

	/** Son extraction en cours (barre de 30 s, pause, « Partir » possible) ; Point < 0 : aucune */
	const FHotPointEtatExtraction& GetExtraction() const { return Extraction; }
	void ServeurDefinirExtraction(const FHotPointEtatExtraction& Nouvelle);
	/** T01 : les points d'extraction ouverts, vus par ce joueur (voleur : place exacte ; police : zone) */
	const TArray<FHotPointPointOuvert>& GetPointsOuverts() const { return PointsOuverts; }
	void ServeurDefinirPointsOuverts(const TArray<FHotPointPointOuvert>& Nouveaux);
	/** « Partir » (E maintenu 2 s à la fin de l'extraction) : une INTENTION ; le serveur décide (UHotPointExtractionPartie) */
	UFUNCTION(Server, Reliable)
	void ServerPartirExtraction();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

protected:
	UFUNCTION(Client, Reliable)
	void ClientAnnonce(const FHotPointAnnonce& Annonce);

	UFUNCTION(Client, Reliable)
	void ClientBilan(const FHotPointBilanPartie& SonBilan);

private:
	UPROPERTY(Replicated)
	TObjectPtr<APlayerState> EtatJoueur;

	UPROPERTY(Replicated)
	FHotPointEtatExtraction Extraction;
	UPROPERTY(Replicated)
	TArray<FHotPointPointOuvert> PointsOuverts;

	UPROPERTY(Replicated)
	uint8 Vies = 0;

	UPROPERTY(Replicated)
	EHotPointEtatVie EtatVie = EHotPointEtatVie::EnJeu;

	UPROPERTY(Replicated)
	TArray<FHotPointVieJoueur> Equipe;

	UPROPERTY(Replicated)
	FHotPointRetour Retour;

	UPROPERTY(Replicated)
	TObjectPtr<APlayerState> CibleSpectateur;

	UPROPERTY(Replicated)
	FHotPointReanimationVue Reanimation;

	UPROPERTY(Replicated)
	uint8 RenfortPct = 0;

	TArray<FHotPointAnnonce> Recues;
	FHotPointBilanPartie Bilan;
	bool bBilanRecu = false;

	friend class UHotPointPartie;
};
