// TL3 (19/12) : le LOBBY (fiche TASKS/TL3-lobby.md). Le joueur y choisit son camp, son équipe (Solo, Duo, Trio, Quatuor), son
// équipement et sa voiture, puis lance la partie. Il y revient après, avec ses gains et ses pertes.
//
// C'est une pièce du MÊME serveur que la ville : la partie reste en attente tant que personne n'a lancé, et le joueur n'a pas de
// personnage tant qu'il est au lobby (AHotPointJeuGameMode::RestartPlayer le demande ici). Rien n'est transmis d'une machine à une
// autre : ce que le serveur a vérifié au lobby est ce qu'il donne en ville.
//
//   UHotPointLobby        : le service (serveur) ; il applique FHotPointLobbyRegles et décide du départ et du retour ;
//   AHotPointLobbyEtat    : la liste publique (qui est là, dans quelle équipe, prêt ou non, compte à rebours) ;
//   AHotPointLobbyJoueur  : le canal privé d'un joueur (possédé par son contrôleur) : ses demandes montent, ses réponses descendent ;
//   UHotPointLobbyMemoire : ce qui survit au rechargement de la carte entre deux parties (groupes, dernier bilan).
// Allumé par -Titre (lanceur du créateur) ou -Lobby (serveur, essais) ; -SansLobby l'éteint. Éteint : rien ne change dans le jeu.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Partie/HotPointPartieTypes.h"
#include "Progression/HotPointProgression.h"
#include "Salon/HotPointLobbyRegles.h"
#include "Salon/HotPointSalon.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "HotPointLobby.generated.h"

class APlayerController;
class APlayerState;

/** Un joueur vu par tous au lobby */
USTRUCT()
struct FHotPointLobbyMembre
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<APlayerState> Joueur;
	UPROPERTY()
	FString Nom;
	UPROPERTY()
	EHotPointEquipe Camp = EHotPointEquipe::Bandit;
	UPROPERTY()
	int32 Groupe = 0;
	UPROPERTY()
	uint8 Taille = 1;
	UPROPERTY()
	uint8 Niveau = 1;
	UPROPERTY()
	bool bCompleter = false;
	UPROPERTY()
	bool bChef = false;
	UPROPERTY()
	bool bPret = false;
	UPROPERTY()
	bool bEnVille = false;
	UPROPERTY()
	bool bAttendFin = false;

	bool operator==(const FHotPointLobbyMembre& O) const
	{
		return Joueur == O.Joueur && Nom == O.Nom && Camp == O.Camp && Groupe == O.Groupe && Taille == O.Taille && Niveau == O.Niveau
			&& bCompleter == O.bCompleter && bChef == O.bChef && bPret == O.bPret && bEnVille == O.bEnVille && bAttendFin == O.bAttendFin;
	}
};

/** Comment la dernière partie s'est finie pour lui */
UENUM()
enum class EHotPointIssueLobby : uint8
{
	Aucune,
	/** Voleur sorti par l'extraction */
	Sorti,
	/** Voleur mort, arrêté ou resté en ville */
	Perdu,
	/** Policier : fin de service */
	Service
};

/** « Ta dernière partie » : envoyé à lui seul */
USTRUCT()
struct FHotPointBilanLobby
{
	GENERATED_BODY()

	UPROPERTY()
	EHotPointIssueLobby Issue = EHotPointIssueLobby::Aucune;
	/** Change à chaque bilan : l'écran ne montre chacun qu'une fois */
	UPROPERTY()
	int32 Numero = 0;
	UPROPERTY()
	int32 Dollars = 0;
	UPROPERTY()
	int32 Xp = 0;
	UPROPERTY()
	int32 NiveauAvant = 1;
	UPROPERTY()
	int32 NiveauApres = 1;
	UPROPERTY()
	TArray<FHotPointStock> Rendus;
	UPROPERTY()
	TArray<FHotPointStock> Perdus;
	/** T15 : sa planque : objets gardés, travaux finis… */
	UPROPERTY()
	TArray<FString> Nouvelles;
	/** T102 : d'où vient l'argent, et ce que la partie a coûté */
	UPROPERTY()
	TArray<FHotPointLigneFacture> Facture;
};

UCLASS()
class AHotPointLobbyEtat : public AInfo
{
	GENERATED_BODY()

public:
	AHotPointLobbyEtat();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated)
	TArray<FHotPointLobbyMembre> Membres;
	/** Heure du serveur où le départ tombe (0 : pas de compte à rebours) */
	UPROPERTY(Replicated)
	double DepartA = 0.0;
	/** On peut encore entrer dans la partie (pas commencée, ou avant 15:00) */
	UPROPERTY(Replicated)
	bool bEntreeOuverte = true;
};

/** Une demande du joueur (un seul appel : les mêmes contrôles pour toutes) */
UENUM()
enum class EHotPointDemandeLobby : uint8
{
	Camp,           // Nombre : 1 voleur, 2 police
	Taille,         // Nombre : 1 à 4
	Completer,      // Nombre : 0 ou 1
	Inviter,        // Joueur
	Repondre,       // Nombre : 0 ou 1
	QuitterGroupe,
	Pret,           // Nombre : 0 ou 1 (le bouton LANCER)
	Acheter,        // Article
	Equiper,        // Article, Nombre : +1 ou -1
	PocheSure,      // Article (vide : rien)
	RemettreEnEtat, // Article
	AcheterExpress, // Article (une voiture, livrée tout de suite)
	Revendre,       // Article
	Assurer,        // Article, Nombre : 0 ou 1
	RetourLobby,    // en ville, quand sa partie est finie
	Monter,         // Article : « ARME|MOD » (T16)
	Demonter        // Article : « ARME|MOD » (T16)
};

UCLASS()
class AHotPointLobbyJoueur : public AInfo
{
	GENERATED_BODY()

public:
	AHotPointLobbyJoueur();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Le canal du joueur local de ce monde (nul : pas de lobby, ou pas encore arrivé) */
	static AHotPointLobbyJoueur* Local(const UWorld* Monde);

	/** Une intention : le serveur vérifie tout et répond par Message */
	UFUNCTION(Server, Reliable)
	void ServerDemander(EHotPointDemandeLobby Quoi, FName Article, int32 Nombre, APlayerState* Joueur);

	UFUNCTION(Server, Reliable)
	void ServerEntrer(bool bPolice, const FHotPointApparence& Apparence, const FHotPointChoixSalon& Equipement);

	UFUNCTION(Client, Reliable)
	void ClientRetourQG();
	/** Serveur : au plus 20 demandes par seconde, chacune peut écrire le profil sur le disque */
	double FenetreDemandesS = 0.0;
	int32 DemandesDansFenetre = 0;

	UPROPERTY(Replicated)
	TObjectPtr<APlayerState> EtatJoueur;
	/** Il est au lobby (l'écran est ouvert) */
	UPROPERTY(Replicated)
	bool bAuLobby = true;
	/** Sa partie est finie : il peut revenir au lobby */
	UPROPERTY(Replicated)
	bool bPeutRevenir = false;
	UPROPERTY(Replicated)
	FString Message;
	UPROPERTY(Replicated)
	bool bMessageBon = true;
	/** Augmente à chaque réponse : deux réponses pareilles se voient */
	UPROPERTY(Replicated)
	int32 NumeroMessage = 0;
	/** Qui l'invite (vide : personne) */
	UPROPERTY(Replicated)
	FString InvitePar;
	UPROPERTY(Replicated)
	FHotPointBilanLobby Bilan;
};

/** Serveur : ce qui survit au rechargement de la carte entre deux parties */
UCLASS()
class UHotPointLobbyMemoire : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	struct FSouvenir
	{
		FHotPointLobbyRegles::FGroupe Groupe;
		FHotPointBilanLobby Bilan;
	};
	TMap<FString, FSouvenir> Souvenirs;
};

UCLASS()
class UHotPointLobby : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointLobby* Get(const UObject* Contexte);

	/** Le lobby est-il allumé dans ce monde (serveur ou partie seule) ? */
	static bool Actif(const UWorld* Monde);
	/** Essais : l'allume ou l'éteint sans ligne de commande (vide : la ligne de commande) */
	static void ForcerActif(TOptional<bool> Valeur);
	/** Ce joueur est au lobby : pas de personnage pour lui maintenant (demandé par le mode de jeu) */
	static bool Retient(const AController* Joueur);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Serveur : une demande d'un joueur ; rend la raison du refus (vide : fait) */
	FString ServeurDemander(APlayerState* Joueur, EHotPointDemandeLobby Quoi, FName Article, int32 Nombre, APlayerState* Autre);

	const FHotPointLobbyRegles& GetRegles() const { return Regles; }
	AHotPointLobbyEtat* GetEtat() const;
	AHotPointLobbyJoueur* GetCanal(const APlayerState* Joueur) const;
	/** Son équipe dans la partie (0 : aucune) : une seule entrée en ville, les clés de voiture partagées, l'extraction ensemble */
	int32 EquipeDe(const APlayerState* Joueur) const;

	/** Le joueur neuf peut-il tenir cette arme ? (les autres : « BIENTÔT ») */
	static bool ArmeTenable(FName Objet);
	/** T11 : les armes du camp sont prêtées pour un essai (HotPoint.Lobby.ArmesOuvertes, serveur) : choisies sans achat, jamais perdues ni gardées */
	static bool EstPretee(const FHotPointArticle& Article);
	/** Essais automatiques seulement : ouvre (ou ferme) le canal de ce joueur dans un monde sans lobby */
	void EssaiCanal(APlayerState* Qui, bool bOuvrir);

private:
	void Suivre();
	void Compter(float DeltaS);
	void Partir();
	void Revenir(APlayerState* Joueur);
	void FaireBilans();
	void Publier();
	void Essayer(float DeltaS);
	void Retenir(int32 Id);
	APlayerController* Controleur(const APlayerState* Joueur) const;
	APlayerState* Joueur(int32 Id) const;
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);
	void SurFeuilles(const TArray<FHotPointXpPartie>& Feuilles);
	void SurParti(APlayerState* Voleur, int32 Point);

	TSet<FString> Elimines;
	FHotPointLobbyRegles Regles;
	UPROPERTY(Transient)
	TObjectPtr<AHotPointLobbyEtat> Etat;
	TMap<int32, TWeakObjectPtr<AHotPointLobbyJoueur>> Canaux;
	TMap<int32, TWeakObjectPtr<APlayerState>> Joueurs;
	/** XP totale, niveau avant, niveau après */
	TMap<int32, FIntVector> XpRecue;
	/** Partis par l'extraction : retour tout seul au lobby à cette heure du monde */
	TMap<int32, double> RetourA;
	TSet<int32> Sortis;
	float Attente = 0.f;
	float CompteS = -1.f;
	float EssaiS = 0.f;
	double BilansA = -1.0;
	bool bQuelquunEstParti = false;
	FDelegateHandle HMoment, HFeuilles, HParti;
};
