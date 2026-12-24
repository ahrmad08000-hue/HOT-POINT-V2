#include "Carriere/HotPointCarriereTables.h"

#include "HotPoint.h"
#include "Progression/HotPointProgression.h"
#include "UI/HotPointTextes.h"

namespace HotPointCarriereTables
{
	namespace CarriereInterne
	{
		using FLigne = TMap<FString, FString>;

		struct FTout
		{
			bool bLu = false;
			TArray<FMotivation> Motivations;
			TArray<FObjectif> Objectifs;
			TArray<FMesure> Mesures;
			TArray<FRang> Rangs;
			TArray<FGrade> Grades;
			TArray<FSourceNotoriete> Notoriete;
			TArray<FPalierNotoriete> Paliers;
			TArray<FSourceMerite> Merite;
			TArray<FPlan> Plans;
			TArray<FSignature> Signatures;
			TArray<FCommande> Commandes;
			TArray<FLegendeDepart> Legende;
			TArray<FBilan> Bilans;
			TMap<FString, float> Reglages;
			TArray<FString> Erreurs;
		};

		FTout& Donnees()
		{
			static FTout T;
			return T;
		}

		FString Texte(const FLigne& L, const TCHAR* C) { return HotPointUI::Chaine(L, C).TrimStartAndEnd(); }
		FName Nom(const FLigne& L, const TCHAR* C) { const FString S = Texte(L, C); return S.IsEmpty() ? NAME_None : FName(*S); }
		int32 Entier(const FLigne& L, const TCHAR* C) { return FMath::RoundToInt(HotPointUI::Nombre(L, C)); }
		bool Oui(const FLigne& L, const TCHAR* C) { return Entier(L, C) != 0; }
		TArray<FName> Liste(const FLigne& L, const TCHAR* C)
		{
			TArray<FString> Morceaux;
			Texte(L, C).ParseIntoArray(Morceaux, TEXT(";"));
			TArray<FName> R;
			for (const FString& M : Morceaux) { R.Add(FName(*M.TrimStartAndEnd())); }
			return R;
		}

		/** Lit un fichier de Data/ ; chaque ligne nommée passe à Faire ; note les fichiers absents et les noms en double */
		void Lire(FTout& T, const TCHAR* Fichier, TFunctionRef<void(const FLigne&, FName)> Faire)
		{
			TArray<FLigne> Lignes;
			const FString Chemin = FString::Printf(TEXT("Data/%s.csv"), Fichier);
			if (!HotPointUI::LireCsv(Chemin, Lignes) || Lignes.Num() == 0)
			{
				T.Erreurs.Add(FString::Printf(TEXT("%s absent ou vide"), *Chemin));
				return;
			}
			TSet<FName> Vus;
			for (const FLigne& L : Lignes)
			{
				const FName N = Nom(L, TEXT("Name"));
				if (N.IsNone()) { continue; }
				if (Vus.Contains(N)) { T.Erreurs.Add(FString::Printf(TEXT("%s : %s en double"), *Chemin, *N.ToString())); }
				Vus.Add(N);
				Faire(L, N);
			}
		}

		ECamp Camp(FTout& T, const TCHAR* Fichier, const FLigne& L, FName N)
		{
			const FString C = Texte(L, TEXT("camp"));
			if (C == TEXT("VOLEUR")) { return ECamp::Voleur; }
			if (C == TEXT("POLICE")) { return ECamp::Police; }
			if (C != TEXT("TOUS")) { T.Erreurs.Add(FString::Printf(TEXT("%s.csv : %s, camp « %s » inconnu"), Fichier, *N.ToString(), *C)); }
			return ECamp::Tous;
		}

		void ToutLire(FTout& T)
		{
			T = FTout();
			T.bLu = true;
			Lire(T, TEXT("Carriere"), [&T](const FLigne& L, FName N) { T.Reglages.Add(N.ToString(), HotPointUI::Nombre(L, TEXT("valeur"))); });
			Lire(T, TEXT("Motivations"), [&T](const FLigne& L, FName N)
			{
				FMotivation& M = T.Motivations.AddDefaulted_GetRef();
				M.Nom = N;
				M.Camp = Camp(T, TEXT("Motivations"), L, N);
				M.NomAffiche = Texte(L, TEXT("nom"));
				M.Histoire = Texte(L, TEXT("histoire"));
				M.BonusType = Nom(L, TEXT("bonus_type"));
				M.BonusValeur = HotPointUI::Nombre(L, TEXT("bonus_valeur"));
				M.BonusParties = Entier(L, TEXT("bonus_parties"));
				M.OptionPression = Nom(L, TEXT("option_pression"));
			});
			Lire(T, TEXT("ObjectifsVie"), [&T](const FLigne& L, FName N)
			{
				FObjectif& O = T.Objectifs.AddDefaulted_GetRef();
				O.Nom = N;
				O.Motivation = Nom(L, TEXT("motivation"));
				O.Mesure = Nom(L, TEXT("type_mesure"));
				O.Palier = Entier(L, TEXT("palier"));
				O.Seuil = HotPointUI::Nombre(L, TEXT("seuil"));
				O.Titre = Texte(L, TEXT("titre"));
				O.Recompense = Nom(L, TEXT("recompense"));
				O.RecompenseValeur = Entier(L, TEXT("recompense_valeur"));
			});
			Lire(T, TEXT("Mesures"), [&T](const FLigne& L, FName N)
			{
				FMesure& M = T.Mesures.AddDefaulted_GetRef();
				M.Nom = N;
				M.Camp = Camp(T, TEXT("Mesures"), L, N);
				const FString Mode = Texte(L, TEXT("mode"));
				M.Mode = Mode == TEXT("MAX") ? EMode::Max : (Mode == TEXT("SERIE") ? EMode::Serie : EMode::Somme);
				if (M.Mode == EMode::Somme && Mode != TEXT("SOMME")) { T.Erreurs.Add(FString::Printf(TEXT("Mesures.csv : %s, mode « %s » inconnu"), *N.ToString(), *Mode)); }
			});
			Lire(T, TEXT("Rangs"), [&T](const FLigne& L, FName N)
			{
				FRang& R = T.Rangs.AddDefaulted_GetRef();
				R.Nom = N;
				R.Camp = Camp(T, TEXT("Rangs"), L, N);
				R.NiveauMin = Entier(L, TEXT("niveau_min"));
				R.NiveauMax = Entier(L, TEXT("niveau_max"));
				R.NomAffiche = Texte(L, TEXT("nom"));
				R.Description = Texte(L, TEXT("description"));
			});
			Lire(T, TEXT("Grades"), [&T](const FLigne& L, FName N)
			{
				FGrade& G = T.Grades.AddDefaulted_GetRef();
				G.Nom = N;
				G.PointsIntuition = Entier(L, TEXT("points_intuition"));
				G.Objets = Liste(L, TEXT("ouvre_objets"));
				G.Pouvoirs = Liste(L, TEXT("ouvre_pouvoirs"));
				G.Armoire = Liste(L, TEXT("ouvre_armoire"));
			});
			Lire(T, TEXT("Notoriete"), [&T](const FLigne& L, FName N)
			{
				FSourceNotoriete& S = T.Notoriete.AddDefaulted_GetRef();
				S.Nom = N;
				S.Valeur = HotPointUI::Nombre(L, TEXT("valeur_pct"));
				S.ParUnite = HotPointUI::Nombre(L, TEXT("par_unite_pct"));
				S.PlafondPartie = HotPointUI::Nombre(L, TEXT("plafond_partie_pct"));
				S.bImmediat = Oui(L, TEXT("immediat"));
			});
			Lire(T, TEXT("NotorietePaliers"), [&T](const FLigne& L, FName N)
			{
				FPalierNotoriete& P = T.Paliers.AddDefaulted_GetRef();
				P.Nom = N;
				P.NomAffiche = Texte(L, TEXT("nom"));
				P.SeuilMin = HotPointUI::Nombre(L, TEXT("seuil_min_pct"));
				P.TemoinS = HotPointUI::Nombre(L, TEXT("temoin_s"));
				P.MenaceS = HotPointUI::Nombre(L, TEXT("menace_s"));
				P.RabaisPct = HotPointUI::Nombre(L, TEXT("rabais_pct"));
				P.bTenuePrecise = Oui(L, TEXT("tenue_precise"));
				P.bPrimeVisible = Oui(L, TEXT("prime_visible"));
				P.bTableauHonneur = Oui(L, TEXT("tableau_honneur"));
				P.PointsChaudsPalier4 = Entier(L, TEXT("points_chauds_palier4"));
			});
			Lire(T, TEXT("MeritePolice"), [&T](const FLigne& L, FName N)
			{
				FSourceMerite& S = T.Merite.AddDefaulted_GetRef();
				S.Nom = N;
				S.Valeur = HotPointUI::Nombre(L, TEXT("valeur"));
				S.ParUnite = HotPointUI::Nombre(L, TEXT("par_unite"));
				S.PctPartie = HotPointUI::Nombre(L, TEXT("pct_partie"));
				S.PlafondPartie = HotPointUI::Nombre(L, TEXT("plafond_partie"));
			});
			Lire(T, TEXT("Plans"), [&T](const FLigne& L, FName N)
			{
				FPlan& P = T.Plans.AddDefaulted_GetRef();
				P.Nom = N;
				P.Camp = Camp(T, TEXT("Plans"), L, N);
				P.NomAffiche = Texte(L, TEXT("nom"));
				P.Condition = Nom(L, TEXT("condition"));
				P.Titre = Texte(L, TEXT("titre"));
				P.Description = Texte(L, TEXT("description"));
				P.Seuil = HotPointUI::Nombre(L, TEXT("seuil"));
				P.SeuilParNiveau = HotPointUI::Nombre(L, TEXT("seuil_par_niveau"));
				P.JoueursMin = FMath::Max(1, Entier(L, TEXT("joueurs_min")));
				P.BonusNotorietePct = HotPointUI::Nombre(L, TEXT("bonus_notoriete_pct"));
				P.NotorietePlus = HotPointUI::Nombre(L, TEXT("notoriete_plus_pct"));
				P.BonusXpPct = HotPointUI::Nombre(L, TEXT("bonus_xp_pct"));
				P.PrixPct = HotPointUI::Nombre(L, TEXT("prix_pct"));
				P.bPret = Oui(L, TEXT("pret"));
			});
			Lire(T, TEXT("Signatures"), [&T](const FLigne& L, FName N)
			{
				FSignature& S = T.Signatures.AddDefaulted_GetRef();
				S.Nom = N;
				S.NomAffiche = Texte(L, TEXT("nom"));
				S.Description = Texte(L, TEXT("description"));
				S.bSale = Texte(L, TEXT("monnaie")) == TEXT("SALE");
				S.Cout = Entier(L, TEXT("cout"));
				S.NiveauMin = Entier(L, TEXT("niveau_min"));
				S.EffetRayonPct = HotPointUI::Nombre(L, TEXT("effet_rayon_pct"));
				S.DureeMin = HotPointUI::Nombre(L, TEXT("duree_min"));
			});
			Lire(T, TEXT("Commandes"), [&T](const FLigne& L, FName N)
			{
				FCommande& C = T.Commandes.AddDefaulted_GetRef();
				C.Nom = N;
				C.Objet = Nom(L, TEXT("objet"));
				C.NomAffiche = Texte(L, TEXT("nom"));
				C.TypeLieu = Nom(L, TEXT("lieu_type"));
				C.BonusPct = HotPointUI::Nombre(L, TEXT("bonus_pct"));
				C.NiveauMin = Entier(L, TEXT("niveau_min"));
				C.Description = Texte(L, TEXT("description"));
			});
			Lire(T, TEXT("LegendeDepart"), [&T](const FLigne& L, FName N)
			{
				FLegendeDepart& D = T.Legende.AddDefaulted_GetRef();
				D.Nom = N;
				D.bGarde = Oui(L, TEXT("garde"));
				D.Valeur = Entier(L, TEXT("valeur"));
				if (D.bGarde == Oui(L, TEXT("perd"))) { T.Erreurs.Add(FString::Printf(TEXT("LegendeDepart.csv : %s doit être gardé OU perdu"), *N.ToString())); }
			});
			Lire(T, TEXT("Bilan"), [&T](const FLigne& L, FName N)
			{
				FBilan& B = T.Bilans.AddDefaulted_GetRef();
				B.Nom = N;
				B.bPartieGagnee = Oui(L, TEXT("partie_gagnee"));
				const int32 P = Entier(L, TEXT("plan_reussi"));
				B.Plan = P < 0 ? EPlan::Aucun : (P > 0 ? EPlan::Reussi : EPlan::Rate);
				B.Titre = Texte(L, TEXT("titre_bilan"));
				B.Phrase = Texte(L, TEXT("phrase"));
				B.bGardeRecompensePlan = Oui(L, TEXT("garde_recompense_plan"));
			});
			T.Paliers.StableSort([](const FPalierNotoriete& A, const FPalierNotoriete& B) { return A.SeuilMin < B.SeuilMin; });
			for (const FString& E : T.Erreurs)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Carrière : %s"), *E);
			}
		}

		const FTout& Lues()
		{
			FTout& T = Donnees();
			if (!T.bLu) { ToutLire(T); }
			return T;
		}

		template <typename F>
		const F* ParNom(const TArray<F>& Table, FName N)
		{
			return Table.FindByPredicate([N](const F& X) { return X.Nom == N; });
		}
	}
	using namespace CarriereInterne;

	const TArray<FMotivation>& Motivations() { return Lues().Motivations; }
	const TArray<FObjectif>& Objectifs() { return Lues().Objectifs; }
	const TArray<FMesure>& Mesures() { return Lues().Mesures; }
	const TArray<FRang>& Rangs() { return Lues().Rangs; }
	const TArray<FGrade>& Grades() { return Lues().Grades; }
	const TArray<FSourceNotoriete>& Notoriete() { return Lues().Notoriete; }
	const TArray<FPalierNotoriete>& PaliersNotoriete() { return Lues().Paliers; }
	const TArray<FSourceMerite>& Merite() { return Lues().Merite; }
	const TArray<FPlan>& Plans() { return Lues().Plans; }
	const TArray<FSignature>& Signatures() { return Lues().Signatures; }
	const TArray<FCommande>& Commandes() { return Lues().Commandes; }
	const TArray<FLegendeDepart>& LegendeDepart() { return Lues().Legende; }
	const TArray<FBilan>& Bilans() { return Lues().Bilans; }

	const FMotivation* Motivation(FName Nom) { return ParNom(Motivations(), Nom); }
	const FMesure* Mesure(FName Nom) { return ParNom(Mesures(), Nom); }

	const FObjectif* Objectif(FName Mobile, int32 Palier)
	{
		return Objectifs().FindByPredicate([Mobile, Palier](const FObjectif& O) { return O.Motivation == Mobile && O.Palier == Palier; });
	}

	const FRang* Rang(bool bPolice, int32 Niveau)
	{
		const FRang* Dernier = nullptr;
		for (const FRang& R : Rangs())
		{
			if (PourCamp(R.Camp, bPolice) && Niveau >= R.NiveauMin && (!Dernier || R.NiveauMin > Dernier->NiveauMin)) { Dernier = &R; }
		}
		return Dernier;
	}

	int32 NumeroGrade(int32 NiveauPolice)
	{
		const FRang* R = Rang(true, NiveauPolice);
		return R ? 1 + Grades().IndexOfByPredicate([R](const FGrade& G) { return G.Nom == R->Nom; }) : 0;
	}

	int32 GradeQuiOuvre(FName Quoi)
	{
		return 1 + Grades().IndexOfByPredicate([Quoi](const FGrade& G) { return G.Objets.Contains(Quoi) || G.Pouvoirs.Contains(Quoi) || G.Armoire.Contains(Quoi); });
	}

	FString NomGrade(int32 Numero, int32* NiveauMin)
	{
		if (!Grades().IsValidIndex(Numero - 1)) { return FString(); }
		const FName Nom = Grades()[Numero - 1].Nom;
		const FRang* R = Rangs().FindByPredicate([Nom](const FRang& X) { return X.Nom == Nom; });
		if (NiveauMin) { *NiveauMin = R ? R->NiveauMin : 1; }
		return R ? R->NomAffiche : Nom.ToString();
	}

	FString LibelleNiveau(bool bPolice, int32 Niveau)
	{
		const FRang* R = bPolice ? Rang(true, Niveau) : nullptr;
		return R ? FString::Printf(TEXT("%s · niv. %d"), *R->NomAffiche, Niveau) : FString::Printf(TEXT("Niveau %d"), Niveau);
	}

	const FPalierNotoriete* PalierNotoriete(float Pct)
	{
		const FPalierNotoriete* Trouve = nullptr;
		for (const FPalierNotoriete& P : PaliersNotoriete())
		{
			if (Pct >= P.SeuilMin) { Trouve = &P; }
		}
		return Trouve;
	}

	int32 RangGrandCoup(FName TypeLieu)
	{
		static TMap<FName, int32> Rangs;
		if (Rangs.IsEmpty())
		{
			TArray<TMap<FString, FString>> Lignes;
			HotPointUI::LireCsv(TEXT("Data/GrandsCoups.csv"), Lignes);
			for (const TMap<FString, FString>& L : Lignes) { Rangs.Add(FName(*HotPointUI::Chaine(L, TEXT("Name"))), FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("rang")))); }
		}
		const int32* R = Rangs.Find(TypeLieu);
		return R ? *R : -1;
	}

	const FBilan* Bilan(bool bPartieGagnee, EPlan Plan)
	{
		return Bilans().FindByPredicate([=](const FBilan& B) { return B.bPartieGagnee == bPartieGagnee && B.Plan == Plan; });
	}

	float Reglage(const TCHAR* Nom, float ParDefaut)
	{
		const float* V = Lues().Reglages.Find(Nom);
		return V ? *V : ParDefaut;
	}

	void Recharger() { ToutLire(Donnees()); }

	bool Verifier(TArray<FString>& Erreurs)
	{
		const FTout& T = Lues();
		Erreurs.Append(T.Erreurs);
		const auto Dire = [&Erreurs](const FString& S) { Erreurs.Add(S); };
		const int32 NiveauMax = FMath::RoundToInt(HotPointProgression::Reglage(TEXT("niveau_max"), 30.f));

		// chaque mobile : 4 paliers, dans l'ordre, sur des mesures connues de son camp
		for (const FMotivation& M : T.Motivations)
		{
			const FObjectif* Avant = nullptr;
			for (int32 P = 1; P <= 4; ++P)
			{
				const FObjectif* O = Objectif(M.Nom, P);
				if (!O) { Dire(FString::Printf(TEXT("%s : palier %d absent de ObjectifsVie.csv"), *M.Nom.ToString(), P)); continue; }
				const FMesure* Me = Mesure(O->Mesure);
				if (!Me) { Dire(FString::Printf(TEXT("%s : mesure %s inconnue"), *O->Nom.ToString(), *O->Mesure.ToString())); }
				else if (Me->Camp != ECamp::Tous && Me->Camp != M.Camp) { Dire(FString::Printf(TEXT("%s : mesure de l'autre camp"), *O->Nom.ToString())); }
				if (O->Seuil <= 0.0) { Dire(FString::Printf(TEXT("%s : seuil nul"), *O->Nom.ToString())); }
				if (O->Titre.IsEmpty()) { Dire(FString::Printf(TEXT("%s : titre vide"), *O->Nom.ToString())); }
				if (O->Recompense != TEXT("XP") && O->Recompense != TEXT("POINT_COMPETENCE")) { Dire(FString::Printf(TEXT("%s : récompense inconnue"), *O->Nom.ToString())); }
				if (Avant && Avant->Mesure == O->Mesure && O->Seuil <= Avant->Seuil) { Dire(FString::Printf(TEXT("%s : seuil pas plus haut que le palier d'avant"), *O->Nom.ToString())); }
				Avant = O;
			}
		}
		for (const FObjectif& O : T.Objectifs)
		{
			if (!Motivation(O.Motivation)) { Dire(FString::Printf(TEXT("%s : mobile %s inconnu"), *O.Nom.ToString(), *O.Motivation.ToString())); }
		}
		// chaque niveau a un rang et un seul, dans chaque camp ; chaque rang de police a sa ligne de Grades.csv
		for (int32 C = 0; C < 2; ++C)
		{
			for (int32 N = 1; N <= NiveauMax; ++N)
			{
				int32 Combien = 0;
				for (const FRang& R : T.Rangs) { Combien += (PourCamp(R.Camp, C == 1) && N >= R.NiveauMin && N <= R.NiveauMax) ? 1 : 0; }
				if (Combien != 1) { Dire(FString::Printf(TEXT("Rangs.csv : niveau %d %s : %d rang(s)"), N, C ? TEXT("police") : TEXT("voleur"), Combien)); }
			}
		}
		for (const FRang& R : T.Rangs)
		{
			if (R.Camp == ECamp::Police && !ParNom(T.Grades, R.Nom)) { Dire(FString::Printf(TEXT("Grades.csv : %s absent"), *R.Nom.ToString())); }
		}
		// les grades se suivent du plus bas au plus haut : leur place dans le fichier est leur numéro (T36)
		for (int32 G = 0, Avant = 0; G < T.Grades.Num(); ++G)
		{
			int32 Min = 0;
			NomGrade(G + 1, &Min);
			if (Min <= Avant) { Dire(FString::Printf(TEXT("Grades.csv : %s n'est pas à sa place"), *T.Grades[G].Nom.ToString())); }
			Avant = Min;
		}
		if (T.Paliers.Num() == 0 || T.Paliers[0].SeuilMin != 0.f) { Dire(TEXT("NotorietePaliers.csv : le premier palier doit partir de 0")); }
		for (const FSourceNotoriete& S : T.Notoriete)
		{
			if (S.PlafondPartie <= 0.f) { Dire(FString::Printf(TEXT("Notoriete.csv : %s sans plafond par partie"), *S.Nom.ToString())); }
		}
		// les 6 issues du bilan, une fois chacune
		for (const bool bGagnee : { true, false })
		{
			for (const EPlan P : { EPlan::Aucun, EPlan::Rate, EPlan::Reussi })
			{
				if (!Bilan(bGagnee, P)) { Dire(FString::Printf(TEXT("Bilan.csv : issue absente (gagnée %d, plan %d)"), bGagnee ? 1 : 0, static_cast<int32>(P))); }
			}
		}
		// une commande demande un objet qui se trouve vraiment dans ce type de lieu
		TArray<FLigne> Butin;
		HotPointUI::LireCsv(TEXT("Data/Butin.csv"), Butin);
		for (const FCommande& C : T.Commandes)
		{
			const bool bTrouve = Butin.ContainsByPredicate([&C](const FLigne& L) { return Nom(L, TEXT("lieu")) == C.TypeLieu && Nom(L, TEXT("objet")) == C.Objet; });
			if (!bTrouve) { Dire(FString::Printf(TEXT("Commandes.csv : %s, aucun %s dans un lieu %s"), *C.Nom.ToString(), *C.Objet.ToString(), *C.TypeLieu.ToString())); }
		}
		if (!T.Signatures.ContainsByPredicate([](const FSignature& S) { return S.Cout == 0 && S.NiveauMin <= 1; })) { Dire(TEXT("Signatures.csv : aucune signature gratuite au niveau 1")); }
		return Erreurs.Num() == 0;
	}
}
