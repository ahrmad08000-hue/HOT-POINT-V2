#include "Partie/HotPointPartieDonnees.h"

#include "HotPoint.h"
#include "UI/HotPointTextes.h"

namespace HotPointPartieDonnees
{
	namespace
	{
		struct FTables
		{
			bool bLues = false;
			TMap<FString, FString> Reglages;
			TMap<FString, FString> Extraction;
			TArray<FMoment> Moments;
			TArray<FLigneAnnonce> Annonces;
			TArray<FString> Erreurs;
		};

		FTables& Tables()
		{
			static FTables T;
			return T;
		}

		bool DestinatairesDepuisNom(const FString& Nom, EHotPointDestinataires& Sortie)
		{
			const FString N = Nom.TrimStartAndEnd().ToUpper();
			if (N == TEXT("TOUS")) { Sortie = EHotPointDestinataires::Tous; return true; }
			if (N == TEXT("VOLEURS")) { Sortie = EHotPointDestinataires::Voleurs; return true; }
			if (N == TEXT("POLICE")) { Sortie = EHotPointDestinataires::Police; return true; }
			if (N == TEXT("JOUEUR")) { Sortie = EHotPointDestinataires::Joueur; return true; }
			return false;
		}

		void Lire()
		{
			FTables& T = Tables();
			T = FTables();
			T.bLues = true;

			TArray<TMap<FString, FString>> Lignes;
			if (!HotPointUI::LireCsv(TEXT("Data/Partie/Partie.csv"), Lignes))
			{
				T.Erreurs.Add(TEXT("Data/Partie/Partie.csv introuvable"));
			}
			for (const TMap<FString, FString>& L : Lignes)
			{
				const FString Nom = HotPointUI::Chaine(L, TEXT("Name")).TrimStartAndEnd();
				if (!Nom.IsEmpty())
				{
					T.Reglages.Add(Nom, HotPointUI::Chaine(L, TEXT("valeur")).TrimStartAndEnd());
				}
			}

			Lignes.Reset();
			if (!HotPointUI::LireCsv(TEXT("Data/Partie/Extraction.csv"), Lignes))
			{
				T.Erreurs.Add(TEXT("Data/Partie/Extraction.csv introuvable"));
			}
			for (const TMap<FString, FString>& L : Lignes)
			{
				const FString Nom = HotPointUI::Chaine(L, TEXT("Name")).TrimStartAndEnd();
				if (!Nom.IsEmpty())
				{
					T.Extraction.Add(Nom, HotPointUI::Chaine(L, TEXT("valeur")).TrimStartAndEnd());
				}
			}

			Lignes.Reset();
			if (!HotPointUI::LireCsv(TEXT("Data/Partie/PartieMoments.csv"), Lignes))
			{
				T.Erreurs.Add(TEXT("Data/Partie/PartieMoments.csv introuvable"));
			}
			for (const TMap<FString, FString>& L : Lignes)
			{
				const FString Nom = HotPointUI::Chaine(L, TEXT("Name")).TrimStartAndEnd();
				if (Nom.IsEmpty())
				{
					continue;
				}
				FMoment M;
				if (!HotPointPartie::MomentDepuisNom(Nom, M.Moment) || M.Moment == EHotPointMomentPartie::Attente)
				{
					T.Erreurs.Add(FString::Printf(TEXT("PartieMoments.csv : moment inconnu « %s »"), *Nom));
					continue;
				}
				M.DebutS = HotPointUI::Nombre(L, TEXT("debut_s"));
				T.Moments.Add(M);
			}
			T.Moments.StableSort([](const FMoment& A, const FMoment& B) { return A.Moment < B.Moment; });

			Lignes.Reset();
			if (!HotPointUI::LireCsv(TEXT("Data/Interface/Annonces.csv"), Lignes))
			{
				T.Erreurs.Add(TEXT("Data/Interface/Annonces.csv introuvable"));
			}
			for (const TMap<FString, FString>& L : Lignes)
			{
				const FString Nom = HotPointUI::Chaine(L, TEXT("Name")).TrimStartAndEnd();
				if (Nom.IsEmpty())
				{
					continue;
				}
				FLigneAnnonce A;
				A.Cle = FName(*Nom);
				const FString Moment = HotPointUI::Chaine(L, TEXT("moment")).TrimStartAndEnd();
				if (!Moment.IsEmpty())
				{
					A.bALHeure = HotPointPartie::MomentDepuisNom(Moment, A.Moment) && A.Moment != EHotPointMomentPartie::Attente;
					if (!A.bALHeure)
					{
						T.Erreurs.Add(FString::Printf(TEXT("Annonces.csv : %s vers un moment inconnu « %s »"), *Nom, *Moment));
					}
				}
				A.DecalageS = HotPointUI::Nombre(L, TEXT("decalage_s"));
				if (!DestinatairesDepuisNom(HotPointUI::Chaine(L, TEXT("destinataires")), A.Destinataires))
				{
					T.Erreurs.Add(FString::Printf(TEXT("Annonces.csv : %s, destinataires inconnus"), *Nom));
				}
				if (A.bALHeure && A.Destinataires == EHotPointDestinataires::Joueur)
				{
					T.Erreurs.Add(FString::Printf(TEXT("Annonces.csv : %s est dite à l'heure, elle ne peut pas viser un seul joueur"), *Nom));
				}
				A.BandeauS = HotPointUI::Nombre(L, TEXT("bandeau_s"));
				const FString Voix = HotPointUI::Chaine(L, TEXT("voix")).TrimStartAndEnd();
				A.Voix = Voix.IsEmpty() ? NAME_None : FName(*Voix);
				A.IntervalleMinS = HotPointUI::Nombre(L, TEXT("intervalle_min_s"));
				A.Titre = HotPointUI::Chaine(L, TEXT("titre")).TrimStartAndEnd();
				A.Texte = HotPointUI::Chaine(L, TEXT("texte")).TrimStartAndEnd();
				T.Annonces.Add(A);
			}
			for (const FString& E : T.Erreurs)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Partie : %s"), *E);
			}
		}

		FTables& Lues()
		{
			FTables& T = Tables();
			if (!T.bLues)
			{
				Lire();
			}
			return T;
		}
	}

	float FLigneAnnonce::Instant() const
	{
		return Debut(Moment) + DecalageS;
	}

	float Reglage(const TCHAR* Nom, float ParDefaut)
	{
		const FString* V = Lues().Reglages.Find(Nom);
		if (!V || V->IsEmpty())
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Partie : réglage %s absent de Data/Partie/Partie.csv, %g pris"), Nom, ParDefaut);
			return ParDefaut;
		}
		return FCString::Atof(**V);
	}

	float ReglageExtraction(const TCHAR* Nom, float ParDefaut)
	{
		const FString* V = Lues().Extraction.Find(Nom);
		if (!V || V->IsEmpty())
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Partie : réglage %s absent de Data/Partie/Extraction.csv, %g pris"), Nom, ParDefaut);
			return ParDefaut;
		}
		return FCString::Atof(**V);
	}

	FString ReglageExtractionTexte(const TCHAR* Nom)
	{
		const FString* V = Lues().Extraction.Find(Nom);
		return V ? *V : FString();
	}

	FString ReglageTexte(const TCHAR* Nom)
	{
		const FString* V = Lues().Reglages.Find(Nom);
		return V ? *V : FString();
	}

	const TArray<FMoment>& Moments()
	{
		return Lues().Moments;
	}

	float Debut(EHotPointMomentPartie Moment)
	{
		for (const FMoment& M : Moments())
		{
			if (M.Moment == Moment)
			{
				return M.DebutS;
			}
		}
		return Moment == EHotPointMomentPartie::Attente ? -UE_BIG_NUMBER : UE_BIG_NUMBER;
	}

	EHotPointMomentPartie MomentA(float HeureS)
	{
		EHotPointMomentPartie R = EHotPointMomentPartie::MiseEnPlace;
		for (const FMoment& M : Moments())
		{
			if (HeureS + KINDA_SMALL_NUMBER >= M.DebutS)
			{
				R = M.Moment;
			}
		}
		return R;
	}

	const TArray<FLigneAnnonce>& Annonces()
	{
		return Lues().Annonces;
	}

	const FLigneAnnonce* Annonce(FName Cle)
	{
		return Annonces().FindByPredicate([Cle](const FLigneAnnonce& A) { return A.Cle == Cle; });
	}

	void Recharger()
	{
		Lire();
	}

	namespace
	{
		TOptional<bool>& ForcageRegles()
		{
			static TOptional<bool> F;
			return F;
		}
	}

	bool ReglesActives()
	{
		if (ForcageRegles().IsSet())
		{
			return ForcageRegles().GetValue();
		}
		return Reglage(TEXT("regles_actives"), 1.f) > 0.5f;
	}

	void ForcerReglesActives(TOptional<bool> Valeur)
	{
		ForcageRegles() = Valeur;
	}

	bool Verifier(TArray<FString>& Erreurs)
	{
		const FTables& T = Lues();
		Erreurs.Append(T.Erreurs);
		// chaque moment après Attente une fois, dans l'ordre des heures
		const UEnum* Enum = StaticEnum<EHotPointMomentPartie>();
		for (int64 V = static_cast<int64>(EHotPointMomentPartie::MiseEnPlace); V <= static_cast<int64>(EHotPointMomentPartie::Fermee); ++V)
		{
			const EHotPointMomentPartie M = static_cast<EHotPointMomentPartie>(V);
			int32 N = 0;
			for (const FMoment& L : T.Moments)
			{
				N += L.Moment == M ? 1 : 0;
			}
			if (N != 1)
			{
				Erreurs.Add(FString::Printf(TEXT("PartieMoments.csv : %s présent %d fois (une attendue)"), *HotPointPartie::NomMoment(M).ToString(), N));
			}
		}
		for (int32 I = 1; I < T.Moments.Num(); ++I)
		{
			if (!(T.Moments[I].DebutS > T.Moments[I - 1].DebutS))
			{
				Erreurs.Add(FString::Printf(TEXT("PartieMoments.csv : %s ne commence pas après %s"),
					*HotPointPartie::NomMoment(T.Moments[I].Moment).ToString(), *HotPointPartie::NomMoment(T.Moments[I - 1].Moment).ToString()));
			}
		}
		// Une extraction après le bilan ou une prime à une autre heure que l'annonce est injuste.
		if (ReglageExtraction(TEXT("fermeture_s"), -1.f) != Debut(EHotPointMomentPartie::Bilan)
			|| ReglageExtraction(TEXT("bonus_convoi_s"), -1.f) != Debut(EHotPointMomentPartie::Swat)
			|| ReglageExtraction(TEXT("dernier_appel_s"), -1.f) < Debut(EHotPointMomentPartie::Convoi)
			|| ReglageExtraction(TEXT("dernier_appel_s"), -1.f) >= Debut(EHotPointMomentPartie::Armee))
		{
			Erreurs.Add(TEXT("Extraction.csv : vérifier la fermeture, la prime et le dernier appel avec PartieMoments.csv"));
		}
		if (T.Moments.Num() > 0 && T.Moments[0].DebutS > 0.f)
		{
			Erreurs.Add(TEXT("PartieMoments.csv : la mise en place doit commencer avant ou à 0:00"));
		}
		TSet<FName> Cles;
		for (const FLigneAnnonce& A : T.Annonces)
		{
			if (Cles.Contains(A.Cle))
			{
				Erreurs.Add(FString::Printf(TEXT("Annonces.csv : %s en double"), *A.Cle.ToString()));
			}
			Cles.Add(A.Cle);
			if (A.Texte.IsEmpty())
			{
				Erreurs.Add(FString::Printf(TEXT("Annonces.csv : %s sans texte"), *A.Cle.ToString()));
			}
		}
		(void)Enum;
		return Erreurs.Num() == 0;
	}
}

namespace HotPointPartie
{
	namespace
	{
		struct FNomMoment { EHotPointMomentPartie Moment; const TCHAR* Nom; };
		static const FNomMoment NomsMoments[] = {
			{ EHotPointMomentPartie::MiseEnPlace, TEXT("MISE_EN_PLACE") },
			{ EHotPointMomentPartie::Police, TEXT("POLICE") },
			{ EHotPointMomentPartie::Swat, TEXT("SWAT") },
			{ EHotPointMomentPartie::Armee, TEXT("ARMEE") },
			{ EHotPointMomentPartie::GrosCoups, TEXT("GROS_COUPS") },
			{ EHotPointMomentPartie::Convoi, TEXT("CONVOI") },
			{ EHotPointMomentPartie::Bouclage, TEXT("BOUCLAGE") },
			{ EHotPointMomentPartie::Bilan, TEXT("BILAN") },
			{ EHotPointMomentPartie::Fermee, TEXT("FERMEE") },
		};
	}

	FName NomMoment(EHotPointMomentPartie Moment)
	{
		for (const FNomMoment& N : NomsMoments)
		{
			if (N.Moment == Moment)
			{
				return FName(N.Nom);
			}
		}
		return Moment == EHotPointMomentPartie::Attente ? FName(TEXT("ATTENTE")) : NAME_None;
	}

	bool MomentDepuisNom(const FString& Nom, EHotPointMomentPartie& Sortie)
	{
		const FString N = Nom.TrimStartAndEnd().ToUpper();
		if (N == TEXT("ATTENTE"))
		{
			Sortie = EHotPointMomentPartie::Attente;
			return true;
		}
		for (const FNomMoment& M : NomsMoments)
		{
			if (N == M.Nom)
			{
				Sortie = M.Moment;
				return true;
			}
		}
		return false;
	}

	bool LireHeure(const FString& Texte, float& Sortie)
	{
		const FString T = Texte.TrimStartAndEnd();
		if (T.IsEmpty())
		{
			return false;
		}
		FString Minutes;
		FString Secondes;
		if (T.Split(TEXT(":"), &Minutes, &Secondes))
		{
			if (!Minutes.IsNumeric() && !(Minutes.StartsWith(TEXT("-")) && Minutes.RightChop(1).IsNumeric()))
			{
				return false;
			}
			if (!Secondes.IsNumeric())
			{
				return false;
			}
			const float M = FCString::Atof(*Minutes);
			const float S = FCString::Atof(*Secondes);
			Sortie = M < 0.f || Minutes.StartsWith(TEXT("-")) ? -(FMath::Abs(M) * 60.f + S) : M * 60.f + S;
			return true;
		}
		if (!T.IsNumeric())
		{
			return false;
		}
		Sortie = FCString::Atof(*T);
		return true;
	}

	FString EcrireHeure(float HeureS)
	{
		const int32 Total = FMath::FloorToInt(FMath::Abs(HeureS));
		return FString::Printf(TEXT("%s%d:%02d"), HeureS < 0.f ? TEXT("-") : TEXT(""), Total / 60, Total % 60);
	}
}
