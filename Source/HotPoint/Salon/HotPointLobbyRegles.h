// TL3 (19/12) : les RÈGLES du lobby, sans monde ni réseau (fiche TASKS/TL3-lobby.md ; essai HotPoint.TL3.Regles).
// Qui est dans le lobby, dans quelle équipe, qui est prêt, qui part avec qui. Le service (HotPointLobby) les applique sur le serveur.
//
//   - Un joueur est toujours dans un GROUPE (seul au départ). Le plus ancien du groupe est le CHEF : il choisit le camp, la taille
//     (1 Solo, 2 Duo, 3 Trio, 4 Quatuor) et « compléter mon équipe ».
//   - Un groupe est LANCÉ quand tous ses membres présents au lobby sont prêts.
//   - Au départ, les groupes lancés deviennent des ÉQUIPES : deux groupes ne sont réunis que si les deux l'ont accepté et que le
//     total tient dans la plus petite des deux tailles voulues. Le groupe, lui, ne change pas : il se retrouve au retour.
//   - Chaque fonction rend la raison du refus, ou un texte vide si c'est fait.

#pragma once

#include "CoreMinimal.h"
#include "Core/HotPointTypes.h"

struct FHotPointLobbyRegles
{
	static constexpr int32 TailleMax = 4;

	struct FMembre
	{
		int32 Id = 0;
		/** Son identité, la même d'une partie à l'autre */
		FString Cle;
		int32 Groupe = 0;
		int32 Ordre = 0;
		int32 NiveauVoleur = 1;
		bool bPret = false;
		/** Parti en ville (il n'est plus au lobby) */
		bool bEnVille = false;
		/** Revenu au lobby pendant la partie : il attend la suivante */
		bool bAttendFin = false;
		/** L'équipe de la partie (0 : aucune) */
		int32 Equipe = 0;
	};
	struct FGroupe
	{
		int32 Id = 0;
		/** Reconnu d'une partie à l'autre */
		FString Cle;
		EHotPointEquipe Camp = EHotPointEquipe::Bandit;
		int32 Taille = 1;
		bool bCompleter = false;
	};
	struct FInvitation
	{
		int32 De = 0;
		int32 A = 0;
		int32 Groupe = 0;
	};

	TArray<FMembre> Membres;
	TArray<FGroupe> Groupes;
	TArray<FInvitation> Invitations;
	/** Niveau de voleur qui ouvre la police (Data/Progression.csv, niveau_deblocage_police) */
	int32 NiveauPolice = 12;

	FMembre* Membre(int32 Id) { return Membres.FindByPredicate([Id](const FMembre& M) { return M.Id == Id; }); }
	const FMembre* Membre(int32 Id) const { return Membres.FindByPredicate([Id](const FMembre& M) { return M.Id == Id; }); }
	FGroupe* Groupe(int32 Id) { return Groupes.FindByPredicate([Id](const FGroupe& G) { return G.Id == Id; }); }
	const FGroupe* Groupe(int32 Id) const { return Groupes.FindByPredicate([Id](const FGroupe& G) { return G.Id == Id; }); }
	const FGroupe* GroupeDe(int32 Joueur) const { const FMembre* M = Membre(Joueur); return M ? Groupe(M->Groupe) : nullptr; }
	TArray<int32> DuGroupe(int32 IdGroupe) const;
	int32 Chef(int32 IdGroupe) const;
	bool EstChef(int32 Joueur) const { const FMembre* M = Membre(Joueur); return M && Chef(M->Groupe) == Joueur; }
	const FInvitation* InvitationDe(int32 A) const { return Invitations.FindByPredicate([A](const FInvitation& I) { return I.A == A; }); }

	/** Il arrive ; `Souvenir` : son groupe d'avant (clé, camp, taille, compléter), repris s'il y a encore de la place */
	void Arriver(int32 Id, const FString& Cle, int32 NiveauVoleur, const FGroupe* Souvenir = nullptr);
	void Partir(int32 Id);

	FString DefinirCamp(int32 Id, EHotPointEquipe Camp);
	FString DefinirTaille(int32 Id, int32 Taille);
	FString DefinirCompleter(int32 Id, bool bCompleter);
	FString Inviter(int32 De, int32 A);
	FString Repondre(int32 A, bool bOui);
	FString QuitterGroupe(int32 Id);
	FString DefinirPret(int32 Id, bool bPret);

	/** Tous ses membres présents au lobby sont prêts (au moins un) */
	bool EstLance(int32 IdGroupe) const;
	/** Les joueurs au lobby qui peuvent encore lancer, et ceux qui ont lancé */
	int32 NbAuLobby() const;
	int32 NbPrets() const;
	int32 NbEnVille(EHotPointEquipe Camp) const;

	/** Le départ : rend ceux qui partent (équipe attribuée, marqués en ville) ; les places par camp sont respectées, équipe entière */
	TArray<int32> FairePartir(int32 PlacesVoleurs, int32 PlacesPolice = -1);
	/** Il revient au lobby ; bPartieEnCours : il attend la suivante */
	void Revenir(int32 Id, bool bPartieEnCours);

private:
	int32 NouveauGroupe(EHotPointEquipe Camp);
	void Nettoyer();
	void PlusPret(int32 IdGroupe);
	int32 Ordre = 0;
	int32 ProchainGroupe = 0;
	int32 ProchaineEquipe = 0;
};
