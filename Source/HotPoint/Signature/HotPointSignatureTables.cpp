#include "Signature/HotPointSignatureTables.h"

#include "UI/HotPointTextes.h"

void FHotPointIntensites::Monter(const FHotPointIntensites& A)
{
	for (int32 C = 0; C < UE_ARRAY_COUNT(V); ++C) { V[C] = FMath::Max(V[C], A.V[C]); }
}

FString FHotPointIntensites::Decrire() const
{
	return FString::Printf(TEXT("bruit %d, vue %d, mouvement %d, chaleur %d, ondes %d"), V[0], V[1], V[2], V[3], V[4]);
}

namespace HotPointSignatureTables
{
	namespace SignatureInterne
	{
		using FLigne = TMap<FString, FString>;

		struct FTout
		{
			bool bLu = false;
			TMap<FName, FEmission> Emissions;
			TMap<FName, FName> TirDeLArme;
			TMap<FName, FHotPointIntensites> Masques;
			TMap<FName, FDetecteur> Detecteurs;
			TArray<FEveil> Eveils;
			TMap<FString, float> Reglages;
			TSet<FName> Canaux;
			TArray<FString> Erreurs;
		};

		FTout& Donnees()
		{
			static FTout T;
			return T;
		}

		const TCHAR* const Colonnes[] = { TEXT("bruit"), TEXT("vue"), TEXT("mouvement"), TEXT("chaleur"), TEXT("ondes") };
		static_assert(UE_ARRAY_COUNT(Colonnes) == static_cast<int32>(EHotPointCanal::Nombre));

		FString Texte(const FLigne& L, const TCHAR* C) { return HotPointUI::Chaine(L, C).TrimStartAndEnd(); }
		FName Nom(const FLigne& L, const TCHAR* C) { const FString S = Texte(L, C); return S.IsEmpty() ? NAME_None : FName(*S); }

		FHotPointIntensites Intensites(const FLigne& L)
		{
			FHotPointIntensites I;
			for (int32 C = 0; C < UE_ARRAY_COUNT(Colonnes); ++C) { I.V[C] = FMath::RoundToInt(HotPointUI::Nombre(L, Colonnes[C])); }
			return I;
		}

		void Lire(FTout& T, const TCHAR* Table, TFunctionRef<void(const FLigne&, FName)> Faire)
		{
			TArray<FLigne> Lignes;
			const FString Chemin = FString::Printf(TEXT("Data/Signature/%s.csv"), Table);
			if (!HotPointUI::LireCsv(Chemin, Lignes) || Lignes.Num() == 0) { T.Erreurs.Add(Chemin + TEXT(" absent ou vide")); }
			TSet<FName> Vus;
			for (const FLigne& L : Lignes)
			{
				const FName N = Nom(L, TEXT("Name"));
				if (N.IsNone() || Vus.Contains(N)) { T.Erreurs.Add(FString::Printf(TEXT("%s : nom vide ou en double (%s)"), *Chemin, *N.ToString())); continue; }
				Vus.Add(N);
				Faire(L, N);
			}
		}

		FTout& Lues()
		{
			FTout& T = Donnees();
			if (T.bLu) { return T; }
			T = FTout();
			T.bLu = true;
			Lire(T, TEXT("Canaux"), [&T](const FLigne&, FName N) { T.Canaux.Add(N); });
			Lire(T, TEXT("Emissions"), [&T](const FLigne& L, FName N)
			{
				FEmission E;
				E.Nom = N;
				E.NomAffiche = Texte(L, TEXT("nom"));
				E.I = Intensites(L);
				E.DureeS = HotPointUI::Nombre(L, TEXT("duree_s"));
				TArray<FString> Armes;
				Texte(L, TEXT("armes")).ParseIntoArray(Armes, TEXT(";"));
				for (const FString& A : Armes)
				{
					const FName Arme(*A.TrimStartAndEnd());
					if (T.TirDeLArme.Contains(Arme)) { T.Erreurs.Add(FString::Printf(TEXT("Emissions : l'arme %s a deux tirs"), *A)); }
					T.TirDeLArme.Add(Arme, N);
					E.Armes.Add(Arme);
				}
				T.Emissions.Add(N, MoveTemp(E));
			});
			Lire(T, TEXT("Masques"), [&T](const FLigne& L, FName N) { T.Masques.Add(N, Intensites(L)); });
			Lire(T, TEXT("Detecteurs"), [&T](const FLigne& L, FName N)
			{
				FDetecteur D;
				D.Nom = N;
				D.NomAffiche = Texte(L, TEXT("nom"));
				D.Camp = Nom(L, TEXT("camp"));
				const FString Canal = Texte(L, TEXT("canal")).ToLower();
				const int32 Indice = TArrayView<const TCHAR* const>(Colonnes).IndexOfByPredicate([&Canal](const TCHAR* C) { return Canal == C; });
				if (Indice == INDEX_NONE) { T.Erreurs.Add(FString::Printf(TEXT("Detecteurs : %s lit un canal inconnu (%s)"), *N.ToString(), *Canal)); return; }
				D.Canal = static_cast<EHotPointCanal>(Indice);
				D.PorteeM = HotPointUI::Nombre(L, TEXT("portee_m"));
				D.DureeS = HotPointUI::Nombre(L, TEXT("duree_s"));
				D.RepriseS = HotPointUI::Nombre(L, TEXT("reprise_s"));
				D.Emet = Nom(L, TEXT("emet"));
				D.PrecisionBaseM = HotPointUI::Nombre(L, TEXT("precision_base_m"));
				D.Signalement = Nom(L, TEXT("signalement"));
				D.Niveau = FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("niveau")));
				D.Prix = FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("prix")));
				T.Detecteurs.Add(N, MoveTemp(D));
			});
			Lire(T, TEXT("Eveil"), [&T](const FLigne& L, FName N)
			{
				FEveil E;
				E.Nom = N;
				E.NomAffiche = Texte(L, TEXT("nom"));
				E.Effet = Texte(L, TEXT("effet"));
				E.Min = FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("eveil_min")));
				E.Max = FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("eveil_max")));
				E.bGrandsLieux = Texte(L, TEXT("lieu_types")) == TEXT("GRANDS");
				T.Eveils.Add(MoveTemp(E));
			});
			Lire(T, TEXT("Reglages"), [&T](const FLigne& L, FName N) { T.Reglages.Add(N.ToString(), HotPointUI::Nombre(L, TEXT("valeur"))); });
			return T;
		}
	}

	using namespace SignatureInterne;

	const TMap<FName, FEmission>& Emissions() { return Lues().Emissions; }
	const FEmission* Emission(FName Action) { return Lues().Emissions.Find(Action); }
	const FEmission* Tir(FName Arme)
	{
		const FName* Action = Lues().TirDeLArme.Find(Arme);
		return Action ? Emission(*Action) : nullptr;
	}
	const FHotPointIntensites* Masque(FName ZoneOuTemps) { return Lues().Masques.Find(ZoneOuTemps); }
	const FDetecteur* Detecteur(FName Nom) { return Lues().Detecteurs.Find(Nom); }
	const TMap<FName, FDetecteur>& Detecteurs() { return Lues().Detecteurs; }

	const FEveil* Eveil(float Valeur, bool bGrandLieu)
	{
		const FEveil* Trouve = nullptr;
		for (const FEveil& E : Lues().Eveils)
		{
			if (Valeur >= E.Min && (bGrandLieu || !E.bGrandsLieux)) { Trouve = &E; }
		}
		return Trouve;
	}

	float Reglage(const TCHAR* Nom, float ParDefaut)
	{
		const float* V = Lues().Reglages.Find(Nom);
		return V ? *V : ParDefaut;
	}

	FHotPointIntensites Efficace(const FHotPointIntensites& Emise, TConstArrayView<FName> Masques)
	{
		FHotPointIntensites R = Emise;
		for (const FName M : Masques)
		{
			if (const FHotPointIntensites* I = Masque(M))
			{
				for (int32 C = 0; C < UE_ARRAY_COUNT(R.V); ++C) { R.V[C] += I->V[C]; }
			}
		}
		const int32 Max = FMath::RoundToInt(Reglage(TEXT("intensite_max"), 3.f));
		for (int32 C = 0; C < UE_ARRAY_COUNT(R.V); ++C)
		{
			R.V[C] = Emise.V[C] <= 0 ? 0 : FMath::Clamp(R.V[C], 0, Max);
		}
		return R;
	}

	float PrecisionM(const FDetecteur& D, int32 Intensite)
	{
		if (Intensite <= 0) { return -1.f; }
		const TCHAR* const Cle = Intensite == 1 ? TEXT("precision_intensite_1") : (Intensite == 2 ? TEXT("precision_intensite_2") : TEXT("precision_intensite_3"));
		return D.PrecisionBaseM * Reglage(Cle, 1.f);
	}

	int32 IntensiteBruit(float PorteeM)
	{
		return PorteeM >= Reglage(TEXT("bruit_3_m"), 81.f) ? 3 : (PorteeM >= Reglage(TEXT("bruit_2_m"), 31.f) ? 2 : (PorteeM >= Reglage(TEXT("bruit_1_m"), 10.f) ? 1 : 0));
	}

	void Recharger()
	{
		Donnees() = FTout();
		Lues();
	}

	void Verifier(TArray<FString>& Erreurs)
	{
		const FTout& T = Lues();
		Erreurs.Append(T.Erreurs);
		for (const TCHAR* C : Colonnes)
		{
			if (!T.Canaux.Contains(FName(C))) { Erreurs.Add(FString::Printf(TEXT("Canaux : il manque %s"), C)); }
		}
		const int32 Max = FMath::RoundToInt(Reglage(TEXT("intensite_max"), 0.f));
		for (const TPair<FName, FEmission>& P : T.Emissions)
		{
			for (const int32 I : P.Value.I.V)
			{
				if (I < 0 || I > Max) { Erreurs.Add(FString::Printf(TEXT("Emissions : %s hors de 0 à %d"), *P.Key.ToString(), Max)); break; }
			}
			if (P.Value.DureeS < 0.f || P.Value.NomAffiche.IsEmpty()) { Erreurs.Add(FString::Printf(TEXT("Emissions : %s mal remplie"), *P.Key.ToString())); }
		}
		// toute arme à balles, en jeu ou à venir, a son tir ; et un tir ne nomme que des armes connues
		TSet<FName> Armes;
		for (const TCHAR* Table : { TEXT("Data/Armes.csv"), TEXT("Data/Catalogue/Armes.csv") })
		{
			TArray<FLigne> Lignes;
			HotPointUI::LireCsv(Table, Lignes);
			for (const FLigne& L : Lignes)
			{
				const FName N = Nom(L, TEXT("Name"));
				Armes.Add(N);
				if (HotPointUI::Nombre(L, TEXT("chargeur")) > 0.f && !T.TirDeLArme.Contains(N)) { Erreurs.Add(FString::Printf(TEXT("Emissions : le tir de %s n'émet rien"), *N.ToString())); }
			}
		}
		for (const TPair<FName, FName>& P : T.TirDeLArme)
		{
			if (!Armes.Contains(P.Key)) { Erreurs.Add(FString::Printf(TEXT("Emissions : arme inconnue %s"), *P.Key.ToString())); }
		}
		for (const TPair<FName, FDetecteur>& P : T.Detecteurs)
		{
			const FDetecteur& D = P.Value;
			if (D.PorteeM <= 0.f) { Erreurs.Add(FString::Printf(TEXT("Detecteurs : %s sans portée"), *P.Key.ToString())); }
			if (!D.Emet.IsNone() && !T.Emissions.Contains(D.Emet)) { Erreurs.Add(FString::Printf(TEXT("Detecteurs : %s émet une action inconnue"), *P.Key.ToString())); }
			// jamais la position exacte : un détecteur qui signale a un rayon
			if (D.Signalement.IsNone() != (D.PrecisionBaseM <= 0.f)) { Erreurs.Add(FString::Printf(TEXT("Detecteurs : %s, signalement et précision ne vont pas ensemble"), *P.Key.ToString())); }
		}
		int32 Attendu = 0;
		for (const FEveil& E : T.Eveils)
		{
			if (E.Min != Attendu || E.Max < E.Min) { Erreurs.Add(FString::Printf(TEXT("Eveil : trou ou chevauchement à %s"), *E.Nom.ToString())); }
			Attendu = E.Max + 1;
		}
		if (Attendu != 101) { Erreurs.Add(TEXT("Eveil : ne couvre pas 0 à 100")); }
	}
}
