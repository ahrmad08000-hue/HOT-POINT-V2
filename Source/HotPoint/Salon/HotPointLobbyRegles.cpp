// Les règles du lobby : voir HotPointLobbyRegles.h

#include "Salon/HotPointLobbyRegles.h"

TArray<int32> FHotPointLobbyRegles::DuGroupe(int32 IdGroupe) const
{
	TArray<const FMembre*> Trouves;
	for (const FMembre& M : Membres)
	{
		if (M.Groupe == IdGroupe)
		{
			Trouves.Add(&M);
		}
	}
	Trouves.Sort([](const FMembre& A, const FMembre& B) { return A.Ordre < B.Ordre; });
	TArray<int32> R;
	for (const FMembre* M : Trouves)
	{
		R.Add(M->Id);
	}
	return R;
}

int32 FHotPointLobbyRegles::Chef(int32 IdGroupe) const
{
	const TArray<int32> Tous = DuGroupe(IdGroupe);
	return Tous.Num() ? Tous[0] : 0;
}

int32 FHotPointLobbyRegles::NouveauGroupe(EHotPointEquipe Camp)
{
	FGroupe& G = Groupes.AddDefaulted_GetRef();
	G.Id = ++ProchainGroupe;
	G.Cle = FGuid::NewGuid().ToString();
	G.Camp = Camp;
	return G.Id;
}

void FHotPointLobbyRegles::Nettoyer()
{
	Groupes.RemoveAll([this](const FGroupe& G) { return !Membres.ContainsByPredicate([&G](const FMembre& M) { return M.Groupe == G.Id; }); });
	Invitations.RemoveAll([this](const FInvitation& I) { return !Membre(I.De) || !Membre(I.A) || !Groupe(I.Groupe) || Membre(I.A)->bEnVille; });
}

void FHotPointLobbyRegles::PlusPret(int32 IdGroupe)
{
	for (FMembre& M : Membres)
	{
		if (M.Groupe == IdGroupe)
		{
			M.bPret = false;
		}
	}
}

void FHotPointLobbyRegles::Arriver(int32 Id, const FString& Cle, int32 NiveauVoleur, const FGroupe* Souvenir)
{
	if (Membre(Id))
	{
		return;
	}
	int32 Mien = 0;
	if (Souvenir)
	{
		if (const FGroupe* Deja = Groupes.FindByPredicate([Souvenir](const FGroupe& G) { return G.Cle == Souvenir->Cle; }))
		{
			Mien = DuGroupe(Deja->Id).Num() < Deja->Taille ? Deja->Id : 0;
		}
		else
		{
			Mien = NouveauGroupe(Souvenir->Camp);
			FGroupe* G = Groupe(Mien);
			G->Cle = Souvenir->Cle;
			G->Taille = FMath::Clamp(Souvenir->Taille, 1, TailleMax);
			G->bCompleter = Souvenir->bCompleter;
		}
	}
	if (Mien == 0)
	{
		Mien = NouveauGroupe(EHotPointEquipe::Bandit);
	}
	FMembre& M = Membres.AddDefaulted_GetRef();
	M.Id = Id;
	M.Cle = Cle;
	M.Groupe = Mien;
	M.Ordre = ++Ordre;
	M.NiveauVoleur = NiveauVoleur;
	// un groupe policier ne reprend pas quelqu'un qui n'a pas (ou plus) le niveau
	if (FGroupe* G = Groupe(Mien); G->Camp == EHotPointEquipe::Police && NiveauVoleur < NiveauPolice)
	{
		G->Camp = EHotPointEquipe::Bandit;
	}
}

void FHotPointLobbyRegles::Partir(int32 Id)
{
	Membres.RemoveAll([Id](const FMembre& M) { return M.Id == Id; });
	Nettoyer();
}

FString FHotPointLobbyRegles::DefinirCamp(int32 Id, EHotPointEquipe Camp)
{
	const FMembre* M = Membre(Id);
	FGroupe* G = M ? Groupe(M->Groupe) : nullptr;
	if (!G || M->bEnVille || (Camp != EHotPointEquipe::Bandit && Camp != EHotPointEquipe::Police))
	{
		return TEXT("impossible maintenant");
	}
	if (!EstChef(Id))
	{
		return TEXT("le chef de l'équipe choisit le camp");
	}
	if (G->Camp == Camp)
	{
		return FString();
	}
	const TArray<int32> Tous = DuGroupe(G->Id);
	for (const int32 J : Tous)
	{
		const FMembre* X = Membre(J);
		if (X->bEnVille)
		{
			return TEXT("un équipier est encore en ville");
		}
		if (Camp == EHotPointEquipe::Police && X->NiveauVoleur < NiveauPolice)
		{
			return J == Id ? FString::Printf(TEXT("la police s'ouvre au niveau %d de voleur"), NiveauPolice)
				: FString::Printf(TEXT("un équipier n'a pas le niveau %d de voleur"), NiveauPolice);
		}
	}
	G->Camp = Camp;
	PlusPret(G->Id);
	return FString();
}

FString FHotPointLobbyRegles::DefinirTaille(int32 Id, int32 Taille)
{
	const FMembre* M = Membre(Id);
	FGroupe* G = M ? Groupe(M->Groupe) : nullptr;
	if (!G || M->bEnVille || Taille < 1 || Taille > TailleMax)
	{
		return TEXT("impossible maintenant");
	}
	if (!EstChef(Id))
	{
		return TEXT("le chef de l'équipe choisit la taille");
	}
	const int32 Nb = DuGroupe(G->Id).Num();
	if (Taille < Nb)
	{
		return FString::Printf(TEXT("vous êtes déjà %d dans l'équipe"), Nb);
	}
	if (G->Taille != Taille)
	{
		G->Taille = Taille;
		// compléter : oui d'office, sauf en solo (il le coche lui-même s'il veut)
		G->bCompleter = Taille > 1;
		PlusPret(G->Id);
	}
	return FString();
}

FString FHotPointLobbyRegles::DefinirCompleter(int32 Id, bool bCompleter)
{
	const FMembre* M = Membre(Id);
	FGroupe* G = M ? Groupe(M->Groupe) : nullptr;
	if (!G || M->bEnVille)
	{
		return TEXT("impossible maintenant");
	}
	if (!EstChef(Id))
	{
		return TEXT("le chef de l'équipe choisit");
	}
	if (bCompleter && G->Taille <= 1)
	{
		return TEXT("en solo, personne ne te rejoint : choisis Duo, Trio ou Quatuor");
	}
	G->bCompleter = bCompleter;
	return FString();
}

FString FHotPointLobbyRegles::Inviter(int32 De, int32 A)
{
	const FMembre* M = Membre(De);
	const FMembre* Cible = Membre(A);
	FGroupe* G = M ? Groupe(M->Groupe) : nullptr;
	if (!G || !Cible || De == A || M->bEnVille)
	{
		return TEXT("ce joueur n'est pas au lobby");
	}
	if (!EstChef(De))
	{
		return TEXT("le chef de l'équipe invite");
	}
	if (Cible->bEnVille)
	{
		return TEXT("ce joueur est en ville");
	}
	if (Cible->Groupe == M->Groupe)
	{
		return TEXT("il est déjà dans ton équipe");
	}
	if (DuGroupe(G->Id).Num() >= TailleMax)
	{
		return TEXT("ton équipe est complète (4)");
	}
	Invitations.RemoveAll([A](const FInvitation& I) { return I.A == A; });
	Invitations.Add({ De, A, G->Id });
	return FString();
}

FString FHotPointLobbyRegles::Repondre(int32 A, bool bOui)
{
	FMembre* M = Membre(A);
	const FInvitation* I = InvitationDe(A);
	if (!M || !I)
	{
		return TEXT("plus d'invitation");
	}
	const int32 Vers = I->Groupe;
	Invitations.RemoveAll([A](const FInvitation& X) { return X.A == A; });
	FGroupe* G = Groupe(Vers);
	if (!bOui)
	{
		return FString();
	}
	if (!G || M->bEnVille)
	{
		return TEXT("cette équipe n'est plus là");
	}
	const int32 Nb = DuGroupe(Vers).Num();
	if (Nb >= TailleMax)
	{
		return TEXT("cette équipe est complète (4)");
	}
	if (G->Camp == EHotPointEquipe::Police && M->NiveauVoleur < NiveauPolice)
	{
		return FString::Printf(TEXT("cette équipe joue la police : niveau %d de voleur requis"), NiveauPolice);
	}
	M->Groupe = Vers;
	M->Ordre = ++Ordre;
	if (Nb + 1 > G->Taille)
	{
		G->Taille = Nb + 1;
		G->bCompleter = false;
	}
	PlusPret(Vers);
	Nettoyer();
	return FString();
}

FString FHotPointLobbyRegles::QuitterGroupe(int32 Id)
{
	FMembre* M = Membre(Id);
	if (!M || M->bEnVille || DuGroupe(M->Groupe).Num() < 2)
	{
		return TEXT("tu n'es dans l'équipe de personne");
	}
	const int32 Ancien = M->Groupe;
	const EHotPointEquipe Camp = Groupe(Ancien)->Camp;
	const int32 Neuf = NouveauGroupe(Camp);
	M = Membre(Id);
	M->Groupe = Neuf;
	M->bPret = false;
	PlusPret(Ancien);
	Nettoyer();
	return FString();
}

FString FHotPointLobbyRegles::DefinirPret(int32 Id, bool bPret)
{
	FMembre* M = Membre(Id);
	if (!M || M->bEnVille)
	{
		return TEXT("impossible maintenant");
	}
	M->bPret = bPret;
	return FString();
}

bool FHotPointLobbyRegles::EstLance(int32 IdGroupe) const
{
	int32 Presents = 0;
	for (const FMembre& M : Membres)
	{
		if (M.Groupe == IdGroupe && !M.bEnVille)
		{
			++Presents;
			if (!M.bPret || M.bAttendFin)
			{
				return false;
			}
		}
	}
	return Presents > 0;
}

int32 FHotPointLobbyRegles::NbAuLobby() const
{
	int32 N = 0;
	for (const FMembre& M : Membres)
	{
		N += !M.bEnVille && !M.bAttendFin ? 1 : 0;
	}
	return N;
}

int32 FHotPointLobbyRegles::NbPrets() const
{
	int32 N = 0;
	for (const FGroupe& G : Groupes)
	{
		if (EstLance(G.Id))
		{
			for (const FMembre& M : Membres)
			{
				N += M.Groupe == G.Id && !M.bEnVille ? 1 : 0;
			}
		}
	}
	return N;
}

int32 FHotPointLobbyRegles::NbEnVille(EHotPointEquipe Camp) const
{
	int32 N = 0;
	for (const FMembre& M : Membres)
	{
		const FGroupe* G = Groupe(M.Groupe);
		N += M.bEnVille && G && G->Camp == Camp ? 1 : 0;
	}
	return N;
}

TArray<int32> FHotPointLobbyRegles::FairePartir(int32 PlacesVoleurs, int32 PlacesPolice)
{
	struct FEquipe
	{
		TArray<int32> Qui;
		int32 Taille = 1;
		bool bCompleter = false;
	};
	TArray<int32> Partis;
	for (const EHotPointEquipe Camp : { EHotPointEquipe::Bandit, EHotPointEquipe::Police })
	{
		TArray<FEquipe> Equipes;
		for (const FGroupe& G : Groupes)
		{
			if (G.Camp != Camp || !EstLance(G.Id))
			{
				continue;
			}
			FEquipe E;
			E.Taille = G.Taille;
			E.bCompleter = G.bCompleter;
			for (const int32 J : DuGroupe(G.Id))
			{
				if (!Membre(J)->bEnVille)
				{
					E.Qui.Add(J);
				}
			}
			Equipes.Add(E);
		}
		// les plus grandes d'abord : elles ont le moins de façons d'être complétées
		Equipes.StableSort([](const FEquipe& A, const FEquipe& B) { return A.Qui.Num() > B.Qui.Num(); });
		for (int32 I = 0; I < Equipes.Num(); ++I)
		{
			for (int32 J = I + 1; J < Equipes.Num(); ++J)
			{
				FEquipe& A = Equipes[I];
				const FEquipe& B = Equipes[J];
				if (A.bCompleter && B.bCompleter && A.Qui.Num() + B.Qui.Num() <= FMath::Min(A.Taille, B.Taille))
				{
					A.Qui.Append(B.Qui);
					A.Taille = FMath::Min(A.Taille, B.Taille);
					Equipes.RemoveAt(J);
					--J;
				}
			}
		}
		const int32 Capacite = Camp == EHotPointEquipe::Police && PlacesPolice >= 0 ? PlacesPolice : PlacesVoleurs;
		int32 Places = Capacite - NbEnVille(Camp);
		for (const FEquipe& E : Equipes)
		{
			if (E.Qui.Num() > Places)
			{
				continue; // l'équipe entière ou personne : elle reste prête pour la partie suivante
			}
			Places -= E.Qui.Num();
			const int32 Numero = ++ProchaineEquipe;
			for (const int32 J : E.Qui)
			{
				FMembre* M = Membre(J);
				M->Equipe = Numero;
				M->bPret = false;
				Partis.Add(J);
			}
		}
	}
	// marqués après les deux camps : NbEnVille reste juste pendant le calcul
	for (const int32 J : Partis)
	{
		Membre(J)->bEnVille = true;
	}
	Nettoyer();
	return Partis;
}

void FHotPointLobbyRegles::Revenir(int32 Id, bool bPartieEnCours)
{
	if (FMembre* M = Membre(Id))
	{
		M->bEnVille = false;
		M->bPret = false;
		M->bAttendFin = bPartieEnCours;
	}
}
