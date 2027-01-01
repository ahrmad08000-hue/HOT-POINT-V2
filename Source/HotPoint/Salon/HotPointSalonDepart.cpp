// TL3 (19/12) : le départ équipé, ce qui revient et ce qui est perdu (fiche TASKS/TL3-lobby.md, décisions (c) ; GD §7.3).
// Suite de HotPointSalon.cpp : même composant, séparée parce qu'elle ne sert qu'au joueur neuf (AHotPointJoueurFPS) et au lobby.
//
//   - Au lancement, le joueur reçoit exactement ce qu'il a choisi ; l'arme, le gilet et les objets sortent de sa réserve (voleur).
//   - Parti par l'extraction : tout ce qu'il porte encore revient, moins le kit gratuit (sinon lancer puis sortir fabriquerait des soins).
//   - Mort, arrêté, ou encore en ville à 45:00 : perdu, sauf la poche sûre.
//   - Policier : rien n'est perdu (l'armoire du commissariat), donc rien ne sort de sa réserve.

#include "Salon/HotPointSalon.h"
#include "Competences/HotPointCompetences.h"

#include "Carriere/HotPointCarriere.h"
#include "Core/HotPointEtatJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Equipement/HotPointArmure.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "Player/HotPointJoueurFPS.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacTables.h"
#include "Salon/HotPointBoutique.h"
#include "UI/HotPointTextes.h"
#include "UObject/UnrealType.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointSante.h"
#include "Weapons/HotPointArmesMains.h"

namespace HotPointSalonDepart
{
	const FName Pistolet(TEXT("PISTOLET"));
	const FName PlaqueRenforcee(TEXT("PLAQUE_RENFORCEE"));
	const FName PlaqueRechange(TEXT("PLAQUE_RECHANGE"));

	/** Le kit gratuit du sac (Data/Sac.csv : « CROCHETS_1:1;PANSEMENT:2 ») */
	TMap<FName, int32> Kit(bool bPolice)
	{
		const FHotPointLigneSac& R = HotPointSacTables::Reglages();
		TMap<FName, int32> K;
		TArray<FString> Morceaux;
		FString(bPolice ? R.kit_police : R.kit_voleur).ParseIntoArray(Morceaux, TEXT(";"), true);
		for (const FString& M : Morceaux)
		{
			FString Nom = M, Nb = TEXT("1");
			M.Split(TEXT(":"), &Nom, &Nb);
			K.FindOrAdd(FName(*Nom.TrimStartAndEnd())) += FMath::Max(0, FCString::Atoi(*Nb));
		}
		// les soins offerts à chaque apparition complètent le sac jusqu'à ces nombres (UHotPointSoins::ServeurRemplirReserve)
		static TMap<FString, TMap<FString, FString>> Soins;
		if (Soins.IsEmpty())
		{
			TArray<TMap<FString, FString>> Lignes;
			HotPointUI::LireCsv(TEXT("Data/SoinsDepart.csv"), Lignes);
			for (const TMap<FString, FString>& L : Lignes) { Soins.Add(HotPointUI::Chaine(L, TEXT("Name")), L); }
		}
		if (const TMap<FString, FString>* L = Soins.Find(bPolice ? TEXT("POLICE") : TEXT("BANDIT")))
		{
			static const TPair<const TCHAR*, FName> Colonnes[] = { { TEXT("pansement"), FName(TEXT("PANSEMENT")) }, { TEXT("autoinjecteur"), FName(TEXT("AUTOINJECTEUR")) },
				{ TEXT("trousse_soins"), FName(TEXT("TROUSSE_SOINS")) } };
			for (const TPair<const TCHAR*, FName>& Col : Colonnes)
			{
				if (const int32 N = FMath::RoundToInt(HotPointUI::Nombre(*L, Col.Key)); N > 0)
				{
					int32& Deja = K.FindOrAdd(Col.Value);
					Deja = FMath::Max(Deja, N);
				}
			}
		}
		return K;
	}

	/** L'article qui se range dans la réserve pour cet objet (jamais le kit) */
	const FHotPointArticle* ArticleDe(FName Objet, EHotPointCategorieArticle Categorie, bool bPolice)
	{
		return HotPointBoutique::Articles().FindByPredicate([&](const FHotPointArticle& A)
		{
			return A.Objet == Objet && A.Categorie == Categorie && !A.bKit && A.PourCamp(bPolice);
		});
	}

	void Compter(TArray<FHotPointStock>& Liste, FName Article, int32 Quantite)
	{
		if (Article.IsNone() || Quantite <= 0)
		{
			return;
		}
		if (FHotPointStock* S = Liste.FindByPredicate([Article](const FHotPointStock& X) { return X.Article == Article; }))
		{
			S->Quantite += Quantite;
			return;
		}
		FHotPointStock& S = Liste.AddDefaulted_GetRef();
		S.Article = Article;
		S.Quantite = Quantite;
	}

	int32 Combien(const TArray<FHotPointStock>& Liste, FName Article)
	{
		const FHotPointStock* S = Liste.FindByPredicate([Article](const FHotPointStock& X) { return X.Article == Article; });
		return S ? S->Quantite : 0;
	}

	FString Ecrire(const TArray<FHotPointStock>& Liste)
	{
		TArray<FString> M;
		for (const FHotPointStock& S : Liste) { M.Add(FString::Printf(TEXT("%sx%d"), *S.Article.ToString(), S.Quantite)); }
		return M.Num() ? FString::Join(M, TEXT(", ")) : FString(TEXT("rien"));
	}
}

// ---- Au lobby ------------------------------------------------------------------------------------------------

TMap<FName, int32> UHotPointSalon::KitOffert() const
{
	TMap<FName, int32> K = HotPointSalonDepart::Kit(EstPolicier());
	if (const int32 N = FMath::RoundToInt(HotPointCompetences::Bonus(GetOwner(), TEXT("SOINS_DEPART"))); N > 0) { K.FindOrAdd(TEXT("PANSEMENT")) += N; }
	return K;
}

void UHotPointSalon::DonnerOfferts(APawn* Personnage) const
{
	UHotPointSac* Sac = UHotPointSac::De(Personnage);
	const int32 N = FMath::RoundToInt(HotPointCompetences::Bonus(GetOwner(), TEXT("SOINS_DEPART")));
	if (Sac && N > 0) { Sac->RecevoirObjet(TEXT("PANSEMENT"), N, 0); }
	if (UHotPointSante* S = Personnage ? Personnage->FindComponentByClass<UHotPointSante>() : nullptr) { S->ServeurSoigner(S->GetSanteMax()); }
}

int32 UHotPointSalon::CasesSac(const FHotPointChoixSalon& Quoi, int32* Places) const
{
	if (Places)
	{
		const UHotPointCarriere* Carriere = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointCarriere>() : nullptr;
		*Places = FMath::Max(1, HotPointSacTables::Reglages().emplacements) + (EstPolicier() || !Carriere ? 0 : Carriere->PlacesSac());
	}
	// le kit et les objets choisis se rangent par piles : la même règle que le vrai sac (FHotPointContenuSac)
	TMap<FName, int32> Tout = KitOffert();
	for (const FHotPointStock& O : Quoi.Objets)
	{
		const FHotPointArticle* A = HotPointBoutique::Trouver(O.Article);
		if (A && (A->Categorie == EHotPointCategorieArticle::Soin || A->Categorie == EHotPointCategorieArticle::Outil))
		{
			Tout.FindOrAdd(A->Objet) += A->Quantite * O.Quantite;
		}
	}
	int32 Cases = 0;
	for (const TPair<FName, int32>& O : Tout)
	{
		FHotPointLigneSacObjet Ligne;
		const int32 Pile = HotPointSacTables::Objet(O.Key, Ligne) ? FMath::Max(1, Ligne.pile) : 1;
		Cases += FMath::DivideAndRoundUp(FMath::Max(0, O.Value), Pile);
	}
	return Cases;
}

bool UHotPointSalon::ServeurEquiper(FName Article, int32 Delta, FString* Raison)
{
	const FHotPointArticle* A = HotPointBoutique::Trouver(Article);
	if (!GetOwner() || !GetOwner()->HasAuthority() || !A || Delta == 0)
	{
		Repondre(false, TEXT("article inconnu"), Raison);
		return false;
	}
	FHotPointChoixSalon Q = Choix;
	const bool bMettre = Delta > 0;
	switch (A->Categorie)
	{
	case EHotPointCategorieArticle::Arme:
		// le pistolet est toujours là : le choisir, c'est partir sans deuxième arme
		Q.Arme = bMettre && A->Objet != HotPointSalonDepart::Pistolet ? A->Nom : NAME_None;
		break;
	case EHotPointCategorieArticle::Gilet:
		Q.Gilet = bMettre ? A->Nom : NAME_None;
		if (!bMettre) { Q.Plaques = 0; }
		break;
	case EHotPointCategorieArticle::Voiture:
		Q.Voiture = bMettre ? A->Nom : NAME_None;
		break;
	default:
		if (A->Nom == HotPointSalonDepart::PlaqueRenforcee)
		{
			Q.Plaques = FMath::Max(0, Q.Plaques + Delta);
			break;
		}
		{
			const int32 I = Q.Objets.IndexOfByPredicate([Article](const FHotPointStock& S) { return S.Article == Article; });
			const int32 N = FMath::Max(0, (I == INDEX_NONE ? 0 : Q.Objets[I].Quantite) + Delta);
			if (I != INDEX_NONE)
			{
				Q.Objets.RemoveAt(I);
			}
			if (N > 0)
			{
				FHotPointStock S;
				S.Article = Article;
				S.Quantite = N;
				Q.Objets.Insert(S, I == INDEX_NONE ? Q.Objets.Num() : I);
			}
			int32 Places = 0;
			if (bMettre && CasesSac(Q, &Places) > Places)
			{
				Repondre(false, FString::Printf(TEXT("sac plein (%d cases)"), Places), Raison);
				return false;
			}
		}
		break;
	}
	if (!ServeurChoisir(Q, Raison))
	{
		return false;
	}
	Repondre(true, FString::Printf(TEXT("%s : %s"), bMettre ? TEXT("pris") : TEXT("posé"), *A->NomAffiche), Raison);
	return true;
}

bool UHotPointSalon::ServeurDefinirPocheSure(FName Article, FString* Raison)
{
	FHotPointChoixSalon Q = Choix;
	Q.PocheSure = Article;
	if (!ServeurChoisir(Q, Raison))
	{
		return false;
	}
	const FHotPointArticle* A = HotPointBoutique::Trouver(Article);
	Repondre(true, A ? FString::Printf(TEXT("poche sûre : %s"), *A->NomAffiche) : FString(TEXT("poche sûre vide")), Raison);
	return true;
}

void UHotPointSalon::ServeurAlignerCamp()
{
	if (GetOwner() && GetOwner()->HasAuthority() && bChoixDePolice != EstPolicier())
	{
		Swap(Choix, ChoixAutreCamp);
		bChoixDePolice = EstPolicier();
		ServeurEcourterChoix();
		ServeurSauver();
	}
}

void UHotPointSalon::ServeurEcourterChoix()
{
	// ce qui n'est plus possédé sort du choix, le reste est gardé
	auto Garder = [this](FName& Article) { if (!Article.IsNone() && (Possede(Article) < 1 || EstAbimee(Article))) { Article = NAME_None; } };
	Garder(Choix.Arme);
	Garder(Choix.Gilet);
	Garder(Choix.Voiture);
	Choix.Plaques = Choix.Gilet.IsNone() ? 0 : FMath::Min(Choix.Plaques, Possede(HotPointSalonDepart::PlaqueRenforcee));
	for (int32 I = Choix.Objets.Num() - 1; I >= 0; --I)
	{
		FHotPointStock& O = Choix.Objets[I];
		O.Quantite = FMath::Min(O.Quantite, Possede(O.Article));
		if (O.Quantite <= 0)
		{
			Choix.Objets.RemoveAt(I);
		}
	}
	if (!Choix.PocheSure.IsNone() && Possede(Choix.PocheSure) <= HotPointSalonDepart::Combien(Choix.Objets, Choix.PocheSure))
	{
		Choix.PocheSure = NAME_None;
	}
	FString Motif;
	if (!Verifier(Choix, Motif))
	{
		const FName Voiture = Choix.Voiture;
		Choix = FHotPointChoixSalon();
		Choix.Voiture = Voiture;
	}
}

void UHotPointSalon::ServeurReprendreDernier()
{
	if (GetOwner() && GetOwner()->HasAuthority() && bDernierDepart && bDernierDepartPolice == EstPolicier())
	{
		Choix = DernierDepart;
		bChoixDePolice = EstPolicier();
		ServeurEcourterChoix();
		ServeurSauver();
	}
}

// ---- En ville ------------------------------------------------------------------------------------------------

bool UHotPointSalon::ServeurEquiperJoueur(APawn* Personnage)
{
	using namespace HotPointSalonDepart;
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Personnage || !bDepartDemande || bApplique || Personnage == PionAuLancer.Get())
	{
		return false;
	}
	// le pack pose d'abord ses composants et son kit (HotPointJoueurPack) : on attend qu'il ait fini
	UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Personnage);
	UHotPointSac* Sac = UHotPointSac::De(Personnage);
	UHotPointArmure* Armure = UHotPointArmure::De(Personnage);
	if (!Personnage->GetController() || !Mu || !Sac || !Armure || !Armure->bDejaEquipeParServeur)
	{
		return false;
	}
	const bool bPolice = EstPolicier();
	FString Pourquoi;
	if (!Verifier(Choix, Pourquoi))
	{
		Repondre(false, FString::Printf(TEXT("départ avec le kit de base : %s"), *Pourquoi), nullptr);
		Choix = FHotPointChoixSalon();
	}
	DernierDepart = Choix;
	bDernierDepart = true;
	bDernierDepartPolice = bPolice;
	Emportes.Reset();
	MontagesSortis.Reset();

	// les mains : seulement le pistolet du kit, puis l'arme choisie
	Mu->ServeurPerdre();
	Mu->ServeurDonnerDepart();
	DonnerMains(Personnage, Choix);
	// T22, T13 : les places de sac de sa carrière d'abord : ce qu'il emporte doit y tenir
	if (!bPolice) { AgrandirSac(Personnage); }
	DonnerOfferts(Personnage);
	// le voleur : ce qu'il emporte sort de sa réserve ; le policier ne perd rien
	DonnerEquipement(Personnage, Choix, !bPolice, bPolice ? nullptr : &Emportes);
	if (const FHotPointArticle* P = HotPointBoutique::Trouver(Choix.PocheSure))
	{
		FHotPointLigneSacObjet Ligne;
		if (HotPointSacTables::Objet(P->Objet, Ligne) && Ligne.butin == 0)
		{
			FHotPointContenuSac C = Sac->GetContenu();
			C.PocheSure.Objet = P->Objet;
			C.PocheSure.Quantite = 1;
			C.PocheSure.ValeurUnitaire = 0;
			C.PocheSure.Charge = Ligne.charge;
			C.PocheSure.Pile = FMath::Max(1, Ligne.pile);
			C.PocheSure.bButin = false;
			Sac->ServeurDefinirContenu(C);
			if (!bPolice && Retirer(P->Nom, 1))
			{
				PocheEmportee = P->Nom;
			}
		}
	}
	bApplique = true;
	bDepartDemande = false;
	bEquipementClos = false;
	bVoitureFigee = bGiletAbime = false;
	EtatService = EHotPointEtatGarage::Bonne;
	UE_LOG(LogHotPoint, Warning, TEXT("LOBBY DEPART : %s (%s) part avec : arme %s, gilet %s +%d plaques, objets %s, poche sure %s, voiture %s ; sorti de la reserve : %s"),
		*CaseSauvegarde(), bPolice ? TEXT("police") : TEXT("voleur"), *Choix.Arme.ToString(), *Choix.Gilet.ToString(), Choix.Plaques, *Ecrire(Choix.Objets),
		*Choix.PocheSure.ToString(), *Choix.Voiture.ToString(), *Ecrire(Emportes));
	const FName Voiture = Choix.Voiture;
	if (!bPolice)
	{
		ServeurEcourterChoix();
		Choix.Voiture = Voiture; // la voiture est posée juste après (PreparerDepart) : même abîmée plus tard, elle reste son choix
	}
	ServeurSauver();
	return true;
}

void UHotPointSalon::AgrandirSac(APawn* Personnage) const
{
	const UHotPointCarriere* Carriere = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointCarriere>() : nullptr;
	UHotPointSac* Sac = UHotPointSac::De(Personnage);
	if (Sac && Carriere && Carriere->PlacesSac() > 0)
	{
		Sac->ServeurDefinirEmplacements(Sac->GetContenu().NbEmplacements + Carriere->PlacesSac());
	}
}

void UHotPointSalon::ServeurReequiperPolicier(APawn* Personnage)
{
	// 2e vie du policier : l'armoire du commissariat lui redonne ce qu'il avait emporté (GD §7.3)
	UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Personnage);
	if (Mu && bDernierDepart && bDernierDepartPolice && bApplique && EstPolicier())
	{
		const FHotPointArticle* Principale = HotPointBoutique::Trouver(DernierDepart.Arme);
		PoserAccessoires(Personnage, Principale ? Principale->Objet : FName());
		Mu->ServeurPerdre();
		Mu->ServeurDonnerDepart();
		DonnerMains(Personnage, DernierDepart);
		DonnerOfferts(Personnage);
		DonnerEquipement(Personnage, DernierDepart, false, nullptr);
		UE_LOG(LogHotPoint, Warning, TEXT("LOBBY DEPART : %s (police) reequipe au commissariat"), *CaseSauvegarde());
	}
}

int32 UHotPointSalon::ServeurReprendreArmoire(APawn* Personnage, bool bSoins, bool bGilet, bool bOutils)
{
	using namespace HotPointSalonDepart;
	if (!GetOwner() || !GetOwner()->HasAuthority() || !EstPolicier()) { return 0; }
	const bool bParti = bDernierDepart && bDernierDepartPolice && bApplique;
	int32 Donnes = 0;
	if (UHotPointSac* Sac = UHotPointSac::De(Personnage))
	{
		// ce qu'il avait en partant : le kit gratuit et ses achats ; seulement ce qui manque, donc jamais plus qu'au départ
		TMap<FName, int32> Voulus[2];
		for (const TPair<FName, int32>& K : KitOffert())
		{
			Voulus[ArticleDe(K.Key, EHotPointCategorieArticle::Outil, true) ? 1 : 0].FindOrAdd(K.Key) += K.Value;
		}
		for (const FHotPointStock& O : bParti ? DernierDepart.Objets : TArray<FHotPointStock>())
		{
			const FHotPointArticle* A = HotPointBoutique::Trouver(O.Article);
			const bool bOutil = A && A->Categorie == EHotPointCategorieArticle::Outil;
			if (bOutil || (A && A->Categorie == EHotPointCategorieArticle::Soin)) { Voulus[bOutil ? 1 : 0].FindOrAdd(A->Objet) += O.Quantite * FMath::Max(1, A->Quantite); }
		}
		for (int32 I = 0; I < 2; ++I)
		{
			if (!(I ? bOutils : bSoins)) { continue; }
			for (const TPair<FName, int32>& V : Voulus[I])
			{
				int32 Manque = V.Value;
				for (const FHotPointCaseSac& Case : Sac->GetContenu().Cases) { if (!Case.EstVide() && Case.Objet == V.Key) { Manque -= Case.Quantite; } }
				if (Manque > 0) { Donnes += FMath::Max(0, Manque - Sac->RecevoirObjet(V.Key, Manque, 0)); }
			}
		}
	}
	UHotPointArmure* Armure = bGilet ? UHotPointArmure::De(Personnage) : nullptr;
	if (Armure)
	{
		const FHotPointArticle* A = bParti ? HotPointBoutique::Trouver(DernierDepart.Gilet) : nullptr;
		const FName Gilet = A ? A->Objet : Armure->GetGilet();
		if (!Gilet.IsNone() && (Armure->GetGilet() != Gilet || Armure->GetArmure() < Armure->GetArmureMax()))
		{
			Armure->ServeurEquiperGilet(Gilet, A ? DernierDepart.Plaques : Armure->GetPlaquesRenforcees());
			++Donnes;
		}
		if (const int32 Manque = (bParti ? Combien(DernierDepart.Objets, PlaqueRechange) : 0) - Armure->GetPlaquesRechange(); Manque > 0)
		{
			Armure->ServeurAjouterPlaquesRechange(Manque);
			Donnes += Manque;
		}
	}
	return Donnes;
}

void UHotPointSalon::DonnerMains(APawn* Personnage, const FHotPointChoixSalon& Quoi)
{
	using namespace HotPointSalonDepart;
	UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Personnage);
	const FHotPointArticle* A = HotPointBoutique::Trouver(Quoi.Arme);
	// T16 : les accessoires d'abord : un chargeur étendu agrandit le chargeur donné
	PoserAccessoires(Personnage, A ? A->Objet : NAME_None);
	Mu->ServeurDonnerArme(Pistolet);
	ArmeVoulue = Pistolet;
	FHotPointLigneArme Ligne;
	if (A && A->Objet != Pistolet && HotPointTablesJeu::TrouverArme(A->Objet, Ligne) && Mu->ServeurDonnerArme(A->Objet))
	{
		// une arme vient avec son chargeur plein et quelques chargeurs offerts ; le reste s'achète
		Mu->ServeurDonner(Ligne.calibre, Ligne.chargeur * FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("chargeurs_offerts"), 2.f)));
		ArmeVoulue = A->Objet;
	}
	EssaisArme = 0;
}

void UHotPointSalon::ServeurSuivreArme(APawn* Personnage)
{
	// l'arme choisie en main : le joueur neuf change de case par sa propre porte serveur (il refuse s'il est occupé : on redemande)
	AHotPointJoueurFPS* FPS = Cast<AHotPointJoueurFPS>(Personnage);
	if (ArmeVoulue.IsNone() || !FPS || EssaisArme > 80)
	{
		return;
	}
	// T60 : un voleur part les mains vides (son arme est sur lui, touche 1) ; en main dehors, elle le rendrait recherché dès la première seconde
	if (const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(FPS); Etat && Etat->GetEquipe() != EHotPointEquipe::Police)
	{
		ArmeVoulue = NAME_None;
		return;
	}
	++EssaisArme;
	if (FPS->LigneFPS() == ArmeVoulue)
	{
		ArmeVoulue = NAME_None;
		return;
	}
	if (const FHotPointArmeMains* Tenue = HotPointArmesMains::Trouver(ArmeVoulue))
	{
		if (UFunction* F = FPS->FindFunction(TEXT("ServeurCaseFPS")))
		{
			struct { int32 Indice; } Parametres = { Tenue->Case };
			FPS->ProcessEvent(F, &Parametres);
		}
	}
}

void UHotPointSalon::DonnerEquipement(APawn* Personnage, const FHotPointChoixSalon& Quoi, bool bRetirer, TArray<FHotPointStock>* Donnes)
{
	using namespace HotPointSalonDepart;
	auto Sortir = [&](FName Article, int32 N)
	{
		const FHotPointArticle* A = HotPointBoutique::Trouver(Article);
		if (A && !A->bKit && N > 0 && (!bRetirer || Retirer(Article, N)) && Donnes)
		{
			Compter(*Donnes, Article, N);
		}
	};
	if (const FHotPointArticle* A = HotPointBoutique::Trouver(Quoi.Arme))
	{
		Sortir(A->Nom, 1);
	}
	UHotPointArmure* Armure = UHotPointArmure::De(Personnage);
	if (const FHotPointArticle* A = HotPointBoutique::Trouver(Quoi.Gilet); A && Armure)
	{
		Armure->ServeurEquiperGilet(A->Objet, Quoi.Plaques);
		Sortir(A->Nom, 1);
		Sortir(PlaqueRenforcee, Quoi.Plaques);
	}
	UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Personnage);
	UHotPointSac* Sac = UHotPointSac::De(Personnage);
	for (const FHotPointStock& O : Quoi.Objets)
	{
		const FHotPointArticle* A = HotPointBoutique::Trouver(O.Article);
		if (!A || O.Quantite <= 0)
		{
			continue;
		}
		int32 N = 0;
		const int32 Lot = FMath::Max(1, A->Quantite);
		if (A->Categorie == EHotPointCategorieArticle::Munitions && Mu)
		{
			// au-delà du plafond de balles, la boîte reste dans la réserve
			N = FMath::DivideAndRoundUp(Mu->ServeurDonner(A->Objet, Lot * O.Quantite), Lot);
		}
		else if (A->Categorie == EHotPointCategorieArticle::Plaque && Armure)
		{
			Armure->ServeurAjouterPlaquesRechange(Lot * O.Quantite);
			N = O.Quantite;
		}
		else if (Sac)
		{
			const int32 PasTenu = Sac->RecevoirObjet(A->Objet, Lot * O.Quantite, 0);
			N = FMath::Clamp(O.Quantite - FMath::DivideAndRoundUp(PasTenu, Lot), 0, O.Quantite);
		}
		Sortir(A->Nom, N);
	}
}

// ---- La sortie -----------------------------------------------------------------------------------------------

void UHotPointSalon::ServeurRendreEquipement(APawn* Personnage)
{
	using namespace HotPointSalonDepart;
	if (!GetOwner() || !GetOwner()->HasAuthority() || !bApplique || bEquipementClos)
	{
		return;
	}
	bEquipementClos = true;
	ServeurFigerVoiture();
	RendusFin.Reset();
	PerdusFin.Reset();
	const bool bPolice = EstPolicier();
	if (bPolice)
	{
		ServeurSauver();
		return;
	}
	if (const UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Personnage))
	{
		TArray<FName> Sorties;
		Mu->GetRegistre().Chargeurs.GetKeys(Sorties);
		PerdreMontages(Sorties);
		for (const TPair<FName, int32>& C : Mu->GetRegistre().Chargeurs)
		{
			if (const FHotPointArticle* A = ArticleDe(C.Key, EHotPointCategorieArticle::Arme, bPolice))
			{
				Compter(RendusFin, A->Nom, FMath::Min(1, Combien(Emportes, A->Nom)));
			}
		}
		for (const TPair<FName, int32>& R : Mu->GetRegistre().Reserve)
		{
			if (const FHotPointArticle* A = ArticleDe(R.Key, EHotPointCategorieArticle::Munitions, bPolice))
			{
				// des boîtes entières, pas plus que ce qu'il avait acheté (les balles offertes ne se revendent pas)
				Compter(RendusFin, A->Nom, FMath::Min(R.Value / FMath::Max(1, A->Quantite), Combien(Emportes, A->Nom)));
			}
		}
	}
	if (const UHotPointArmure* Armure = UHotPointArmure::De(Personnage))
	{
		if (const FHotPointArticle* A = ArticleDe(Armure->GetGilet(), EHotPointCategorieArticle::Gilet, bPolice))
		{
			Compter(RendusFin, A->Nom, 1);
			bGiletAbime = Armure->GetArmure() < Armure->GetArmureMax();
			Compter(RendusFin, PlaqueRenforcee, FMath::Min(Armure->GetPlaquesRenforcees(), Combien(Emportes, PlaqueRenforcee)));
		}
		Compter(RendusFin, PlaqueRechange, Armure->GetPlaquesRechange());
	}
	bool bPocheLa = false;
	if (const UHotPointSac* Sac = UHotPointSac::De(Personnage))
	{
		TMap<FName, int32> Gratuits = KitOffert(); // les pansements offerts ne se gardent pas : sinon ils s'entasseraient dans la réserve
		const FHotPointContenuSac& C = Sac->GetContenu();
		for (const FHotPointCaseSac& Case : C.Cases)
		{
			if (Case.EstVide() || Case.bButin)
			{
				continue;
			}
			int32 N = Case.Quantite;
			int32& G = Gratuits.FindOrAdd(Case.Objet);
			const int32 Moins = FMath::Min(G, N);
			G -= Moins;
			N -= Moins;
			const FHotPointArticle* A = ArticleDe(Case.Objet, EHotPointCategorieArticle::Soin, bPolice);
			A = A ? A : ArticleDe(Case.Objet, EHotPointCategorieArticle::Outil, bPolice);
			if (A)
			{
				Compter(RendusFin, A->Nom, N / FMath::Max(1, A->Quantite));
			}
		}
		const FHotPointArticle* P = HotPointBoutique::Trouver(PocheEmportee);
		bPocheLa = P && C.PocheSure.Objet == P->Objet;
	}
	if (bPocheLa)
	{
		Compter(RendusFin, PocheEmportee, 1);
	}
	PocheEmportee = NAME_None;
	for (const FHotPointStock& E : Emportes)
	{
		Compter(PerdusFin, E.Article, E.Quantite - Combien(RendusFin, E.Article));
	}
	for (const FHotPointStock& R : RendusFin)
	{
		Ajouter(R.Article, R.Quantite);
	}
	UE_LOG(LogHotPoint, Warning, TEXT("LOBBY RETOUR : %s sorti : revient %s ; utilise ou perdu %s"), *CaseSauvegarde(), *Ecrire(RendusFin), *Ecrire(PerdusFin));
	ServeurSauver();
}

void UHotPointSalon::ServeurPerdreEquipement(APawn* Personnage)
{
	using namespace HotPointSalonDepart;
	if (!GetOwner() || !GetOwner()->HasAuthority() || !bApplique || bEquipementClos)
	{
		return;
	}
	bEquipementClos = true;
	ServeurFigerVoiture();
	RendusFin.Reset();
	PerdusFin = Emportes;
	if (!EstPolicier()) { PerdreMontages({}); }
	if (!EstPolicier() && !PocheEmportee.IsNone())
	{
		// la poche sûre revient, sauf si son objet a servi ou a été pris (le sac est encore là pour le dire)
		const FHotPointArticle* P = HotPointBoutique::Trouver(PocheEmportee);
		const UHotPointSac* Sac = UHotPointSac::De(Personnage);
		if (P && (!Sac || Sac->GetContenu().PocheSure.Objet == P->Objet))
		{
			Ajouter(PocheEmportee, 1);
			Compter(RendusFin, PocheEmportee, 1);
		}
		else
		{
			Compter(PerdusFin, PocheEmportee, 1);
		}
	}
	PocheEmportee = NAME_None;
	UE_LOG(LogHotPoint, Warning, TEXT("LOBBY RETOUR : %s pas sorti : revient %s ; perdu %s"), *CaseSauvegarde(), *Ecrire(RendusFin), *Ecrire(PerdusFin));
	ServeurSauver();
}

FString UHotPointSalon::DecrireSurLui(const APawn* Personnage) const
{
	TArray<FString> M;
	if (const AHotPointJoueurFPS* FPS = Cast<AHotPointJoueurFPS>(Personnage)) { M.Add(FString::Printf(TEXT("en main %s"), *FPS->LigneFPS().ToString())); }
	if (const UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Personnage))
	{
		for (const TPair<FName, int32>& C : Mu->GetRegistre().Chargeurs) { M.Add(FString::Printf(TEXT("%s %d balles"), *C.Key.ToString(), C.Value)); }
		for (const TPair<FName, int32>& R : Mu->GetRegistre().Reserve) { M.Add(FString::Printf(TEXT("reserve %s %d"), *R.Key.ToString(), R.Value)); }
	}
	if (const UHotPointArmure* Ar = UHotPointArmure::De(Personnage)) { M.Add(FString::Printf(TEXT("gilet %s +%d, rechange %d"), *Ar->GetGilet().ToString(), Ar->GetPlaquesRenforcees(), Ar->GetPlaquesRechange())); }
	if (const UHotPointSac* Sac = UHotPointSac::De(Personnage))
	{
		for (const FHotPointCaseSac& C : Sac->GetContenu().Cases) { if (!C.EstVide()) { M.Add(FString::Printf(TEXT("sac %sx%d"), *C.Objet.ToString(), C.Quantite)); } }
		M.Add(FString::Printf(TEXT("poche sure %s"), *Sac->GetContenu().PocheSure.Objet.ToString()));
	}
	return FString::Join(M, TEXT(" ; "));
}

float UHotPointSalon::DistanceVoiture(const APawn* Personnage) const
{
	const AHotPointVoiture* V = GetVoitureDePartie();
	return V && Personnage ? static_cast<float>(FVector::Dist(V->GetActorLocation(), Personnage->GetActorLocation()) / 100.0) : -1.f;
}
