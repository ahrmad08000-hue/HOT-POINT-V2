#include "Acces/HotPointSerrures.h"
#include "Competences/HotPointCompetences.h"

#include "Acces/HotPointCles.h"
#include "Crime/HotPointTraces.h"
#include "GameFramework/Pawn.h"
#include "HotPoint.h"
#include "Sac/HotPointSac.h"
#include "Sens/HotPointSens.h"
#include "Signature/HotPointSignature.h"
#include "UI/HotPointTextes.h"

namespace HotPointSerrures
{
	namespace SerruresInterne
	{
		using FLigne = TMap<FString, FString>;

		struct FTout
		{
			TMap<FName, FMethode> Methodes;
			TArray<FSerrure> Serrures;
			TArray<FString> Erreurs;
		};

		TArray<FName> Liste(const FString& Texte)
		{
			TArray<FString> Mots;
			Texte.ParseIntoArray(Mots, TEXT(";"));
			TArray<FName> R;
			for (const FString& M : Mots) { R.Add(FName(*M.TrimStartAndEnd())); }
			return R;
		}

		TArray<FLigne> Lire(FTout& T, const TCHAR* Fichier)
		{
			TArray<FLigne> L;
			if (!HotPointUI::LireCsv(FString(TEXT("Data/Acces/")) + Fichier, L) || L.IsEmpty()) { T.Erreurs.Add(FString(Fichier) + TEXT(" : illisible")); }
			return L;
		}

		/** « METHODE;METHODE=12 » : la durée fixée l'emporte ; sinon la dureté multiplie les méthodes qui la comptent ; une ligne redite remplace */
		void Ajouter(FTout& T, FSerrure& S, const FString& Texte, float Durete, const TSet<FName>& ComptentDurete)
		{
			TArray<FString> Mots;
			Texte.ParseIntoArray(Mots, TEXT(";"));
			for (const FString& Mot : Mots)
			{
				FString Nom = Mot, Fixe;
				Mot.Split(TEXT("="), &Nom, &Fixe);
				const FMethode* M = T.Methodes.Find(FName(*Nom.TrimStartAndEnd()));
				if (!M) { T.Erreurs.Add(FString::Printf(TEXT("%s : méthode %s inconnue"), *S.Nom.ToString(), *Nom)); continue; }
				const float Duree = Fixe.IsEmpty() ? M->DureeS * (ComptentDurete.Contains(M->Nom) ? Durete : 1.f) : FCString::Atof(*Fixe);
				S.Facons.RemoveAll([M](const FFacon& F) { return F.Methode == M; });
				S.Facons.Add({ M, FMath::Max(0.1f, Duree) });
			}
		}

		FTout Charger()
		{
			FTout T;
			TSet<FName> ComptentDurete;
			const TArray<FLigne> LM = Lire(T, TEXT("Methodes.csv"));
			T.Methodes.Reserve(LM.Num()); // les façons gardent l'adresse des méthodes : la table ne bouge plus après
			for (const FLigne& L : LM)
			{
				FMethode M;
				M.Nom = FName(*L.FindRef(TEXT("Name")));
				M.Affiche = L.FindRef(TEXT("nom"));
				M.DureeS = FCString::Atof(*L.FindRef(TEXT("duree_s")));
				M.BruitM = FCString::Atof(*L.FindRef(TEXT("bruit_m")));
				M.Son = FName(*L.FindRef(TEXT("son")));
				M.Trace = FName(*L.FindRef(TEXT("trace")));
				M.Emission = FName(*L.FindRef(TEXT("emission")));
				M.Objets = Liste(L.FindRef(TEXT("objets")));
				M.Joueurs = FCString::Atoi(*L.FindRef(TEXT("joueurs")));
				M.bAlarme = FCString::Atoi(*L.FindRef(TEXT("alarme"))) != 0;
				M.bTenirE = L.FindRef(TEXT("moteur")) == TEXT("E");
				M.bCle = M.Objets.Contains(TEXT("CLE_DE_LA_SERRURE"));
				if (FCString::Atoi(*L.FindRef(TEXT("durete_compte"))) != 0) { ComptentDurete.Add(M.Nom); }
				T.Methodes.Add(M.Nom, M);
			}
			TMap<FName, FString> Types;
			for (const FLigne& L : Lire(T, TEXT("TypesSerrure.csv"))) { Types.Add(FName(*L.FindRef(TEXT("Name"))), L.FindRef(TEXT("methodes"))); }
			for (const FLigne& L : Lire(T, TEXT("Serrures.csv")))
			{
				FSerrure S;
				S.Nom = FName(*L.FindRef(TEXT("Name")));
				S.Affiche = L.FindRef(TEXT("nom"));
				S.TypeLieu = FName(*L.FindRef(TEXT("type_lieu")));
				S.Type = FName(*L.FindRef(TEXT("type")));
				S.Objectif = FName(*L.FindRef(TEXT("objectif")));
				S.Niveau = FCString::Atoi(*L.FindRef(TEXT("niveau")));
				S.Cles = Liste(L.FindRef(TEXT("cles")));
				S.Porteurs = Liste(L.FindRef(TEXT("porteurs")));
				const FString* DuType = Types.Find(S.Type);
				if (!DuType) { T.Erreurs.Add(FString::Printf(TEXT("%s : type %s inconnu"), *S.Nom.ToString(), *S.Type.ToString())); continue; }
				const float Durete = FMath::Max(0.1f, FCString::Atof(*L.FindRef(TEXT("durete"))));
				Ajouter(T, S, *DuType, Durete, ComptentDurete);
				Ajouter(T, S, L.FindRef(TEXT("methodes_en_plus")), Durete, ComptentDurete);
				T.Serrures.Add(MoveTemp(S));
			}
			for (const FString& E : T.Erreurs) { UE_LOG(LogHotPoint, Error, TEXT("Serrures : %s"), *E); }
			return T;
		}

		const FTout& Donnees()
		{
			static const FTout T = Charger();
			return T;
		}

		bool Porte(const FMethode& M, const FSerrure& Serrure, const APawn* Acteur, FName Lieu)
		{
			if (M.Objets.IsEmpty()) { return true; }
			const UHotPointSac* Sac = UHotPointSac::De(Acteur);
			if (M.bCle) { return Sac && HotPointCles::Choisir(Sac->GetContenu().Cles, Serrure, Lieu, HotPointCles::Nuit(Acteur)) != INDEX_NONE; }
			return Sac && M.Objets.ContainsByPredicate([Sac](FName O) { return Sac->GetContenu().Combien(O) > 0; });
		}
	}

	const TArray<FSerrure>& Toutes() { return SerruresInterne::Donnees().Serrures; }
	const TArray<FString>& Erreurs() { return SerruresInterne::Donnees().Erreurs; }
	const FMethode* Methode(FName Nom) { return SerruresInterne::Donnees().Methodes.Find(Nom); }

	const FSerrure* Trouver(FName Nom)
	{
		return Nom.IsNone() ? nullptr : Toutes().FindByPredicate([Nom](const FSerrure& S) { return S.Nom == Nom; });
	}

	const FSerrure* DuPoint(FName TypeLieu, FName Objectif)
	{
		if (TypeLieu.IsNone() || Objectif.IsNone()) { return nullptr; }
		return Toutes().FindByPredicate([=](const FSerrure& S) { return S.Objectif == Objectif && S.TypeLieu == TypeLieu; });
	}

	FFacon Choisir(const FSerrure& Serrure, const APawn* Acteur, bool bForte, FName Lieu)
	{
		FFacon Mieux;
		for (const FFacon& F : Serrure.Facons)
		{
			const FMethode& M = *F.Methode;
			if (!M.bTenirE || M.Joueurs > 1 || M.bAlarme != bForte || !SerruresInterne::Porte(M, Serrure, Acteur, Lieu)) { continue; }
			// en force, l'outil qu'il a pris la peine de porter passe avant ses mains ; sinon la plus rapide
			const bool bOutil = !M.Objets.IsEmpty();
			const bool bOutilMieux = Mieux.Methode && !Mieux.Methode->Objets.IsEmpty();
			if (!Mieux.Methode || (bForte && bOutil != bOutilMieux ? bOutil : F.DureeS < Mieux.DureeS)) { Mieux = F; }
		}
		// T13 : crocheter va plus vite avec la main (jamais une clé, jamais la force)
		if (Mieux.Methode && !bForte && !Mieux.Methode->bCle) { Mieux.DureeS = HotPointCompetences::DureeCrochetage(Acteur, Mieux.DureeS); }
		return Mieux;
	}

	FString Secondes(float S)
	{
		const float Arrondi = FMath::RoundToFloat(S);
		return FMath::IsNearlyEqual(S, Arrondi, 0.05f) ? FString::FromInt(FMath::RoundToInt(S)) : FString::Printf(TEXT("%.1f"), S).Replace(TEXT("."), TEXT(","));
	}

	FString Invite(const FFacon& Calme, const FFacon& Forte, bool bSonne)
	{
		TArray<FString> L;
		if (Calme.Methode) { L.Add(FString::Printf(TEXT("E — %s (%s s)"), *Calme.Methode->Affiche, *Secondes(Calme.DureeS))); }
		if (Forte.Methode) { L.Add(FString::Printf(TEXT("Maj + E — %s (%s s%s)"), *Forte.Methode->Affiche, *Secondes(Forte.DureeS), bSonne ? TEXT(", alarme") : TEXT(""))); }
		return FString::Join(L, TEXT("\n"));
	}

	void ServeurDebut(const FMethode& M, APawn* Acteur, const FVector& Lieu)
	{
		if (!Acteur || !Acteur->HasAuthority()) { return; }
		if (!M.Emission.IsNone()) { UHotPointSignature::ServeurTenir(Acteur, M.Emission, true); }
		if (!M.bAlarme) { return; }
		if (UHotPointOuie* Ouie = M.Son.IsNone() ? nullptr : UHotPointOuie::Get(Acteur)) { Ouie->ServeurBruit(M.Son, Lieu, Acteur, M.BruitM * 100.f); }
		if (UHotPointTraces* Traces = UHotPointTraces::Get(Acteur)) { Traces->ServeurPoser(M.Trace, Acteur, Lieu); }
	}

	bool ServeurPayer(FName Nom, const FSerrure* Serrure, APawn* Acteur, FName Lieu)
	{
		const FMethode* M = Methode(Nom);
		if (!M || !M->bCle || !Serrure) { return true; }
		UHotPointSac* Sac = UHotPointSac::De(Acteur);
		return Sac && Sac->ServeurUserCle(*Serrure, Lieu);
	}

	void ServeurFin(const FMethode& M, APawn* Acteur, const FVector& Lieu, bool bOuverte)
	{
		if (!Acteur || !Acteur->HasAuthority()) { return; }
		if (!M.Emission.IsNone()) { UHotPointSignature::ServeurTenir(Acteur, M.Emission, false); }
		// AUCUNE, JOURNAL et TEMOIN ne sont pas des traces au sol : ServeurPoser ne les connaît pas et ne pose rien
		if (UHotPointTraces* Traces = bOuverte && !M.bAlarme ? UHotPointTraces::Get(Acteur) : nullptr) { Traces->ServeurPoser(M.Trace, Acteur, Lieu); }
	}
}
