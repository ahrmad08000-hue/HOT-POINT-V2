// Les textes de l'interface : voir HotPointTextes.h

#include "UI/HotPointTextes.h"
#include "HotPoint.h"
#include "Internationalization/Internationalization.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// ============================================================================================================
// Lecture d'un CSV
// ============================================================================================================

namespace HotPointUI
{
	/** Coupe le texte en lignes de cellules (RFC 4180 : guillemets doublés, virgules et retours à la ligne dans les guillemets) */
	static void Decouper(const FString& Texte, TArray<TArray<FString>>& Sortie)
	{
		TArray<FString> Ligne;
		FString Cellule;
		bool bGuillemets = false;
		const int32 N = Texte.Len();
		for (int32 I = 0; I < N; ++I)
		{
			const TCHAR C = Texte[I];
			if (bGuillemets)
			{
				if (C == TEXT('"'))
				{
					if (I + 1 < N && Texte[I + 1] == TEXT('"'))
					{
						Cellule.AppendChar(TEXT('"'));
						++I;
					}
					else
					{
						bGuillemets = false;
					}
				}
				else
				{
					Cellule.AppendChar(C);
				}
				continue;
			}
			if (C == TEXT('"'))
			{
				bGuillemets = true;
			}
			else if (C == TEXT(','))
			{
				Ligne.Add(MoveTemp(Cellule));
				Cellule.Reset();
			}
			else if (C == TEXT('\n') || C == TEXT('\r'))
			{
				if (C == TEXT('\r') && I + 1 < N && Texte[I + 1] == TEXT('\n'))
				{
					++I;
				}
				Ligne.Add(MoveTemp(Cellule));
				Cellule.Reset();
				if (!(Ligne.Num() == 1 && Ligne[0].IsEmpty()))
				{
					Sortie.Add(MoveTemp(Ligne));
				}
				Ligne.Reset();
			}
			else
			{
				Cellule.AppendChar(C);
			}
		}
		if (!Cellule.IsEmpty() || Ligne.Num() > 0)
		{
			Ligne.Add(MoveTemp(Cellule));
			Sortie.Add(MoveTemp(Ligne));
		}
	}

	bool LireCsv(const FString& CheminDepuisProjet, TArray<TMap<FString, FString>>& Lignes)
	{
		Lignes.Reset();
		FString Texte;
		const FString Chemin = FPaths::Combine(FPaths::ProjectDir(), CheminDepuisProjet);
		if (!FFileHelper::LoadFileToString(Texte, *Chemin))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Interface : %s introuvable"), *Chemin);
			return false;
		}
		TArray<TArray<FString>> Cellules;
		Decouper(Texte, Cellules);
		if (Cellules.Num() == 0)
		{
			return true;
		}
		const TArray<FString>& Entete = Cellules[0];
		for (int32 L = 1; L < Cellules.Num(); ++L)
		{
			TMap<FString, FString>& Ligne = Lignes.AddDefaulted_GetRef();
			for (int32 C = 0; C < Entete.Num(); ++C)
			{
				Ligne.Add(Entete[C].TrimStartAndEnd(), Cellules[L].IsValidIndex(C) ? Cellules[L][C] : FString());
			}
		}
		return true;
	}

	float Nombre(const TMap<FString, FString>& Ligne, const TCHAR* Colonne, float ParDefaut)
	{
		const FString* V = Ligne.Find(Colonne);
		if (!V || V->TrimStartAndEnd().IsEmpty())
		{
			return ParDefaut;
		}
		return FCString::Atof(*V->TrimStartAndEnd());
	}

	FString Chaine(const TMap<FString, FString>& Ligne, const TCHAR* Colonne)
	{
		const FString* V = Ligne.Find(Colonne);
		return V ? V->TrimStartAndEnd() : FString();
	}

	static TMap<FString, float>& TableReglages()
	{
		static TMap<FString, float> Valeurs;
		static bool bLue = false;
		if (!bLue)
		{
			bLue = true;
			TArray<TMap<FString, FString>> Lignes;
			LireCsv(TEXT("Data/Interface.csv"), Lignes);
			for (const TMap<FString, FString>& L : Lignes)
			{
				const FString Nom = Chaine(L, TEXT("Name"));
				if (!Nom.IsEmpty())
				{
					Valeurs.Add(Nom, Nombre(L, TEXT("valeur")));
				}
			}
		}
		return Valeurs;
	}

	float Reglage(const TCHAR* Nom, float ParDefaut)
	{
		const float* V = TableReglages().Find(Nom);
		return V ? *V : ParDefaut;
	}

	void RechargerReglages()
	{
		TMap<FString, float>& Valeurs = TableReglages();
		Valeurs.Reset();
		TArray<TMap<FString, FString>> Lignes;
		LireCsv(TEXT("Data/Interface.csv"), Lignes);
		for (const TMap<FString, FString>& L : Lignes)
		{
			const FString Nom = Chaine(L, TEXT("Name"));
			if (!Nom.IsEmpty())
			{
				Valeurs.Add(Nom, Nombre(L, TEXT("valeur")));
			}
		}
	}
}

// ============================================================================================================
// Les textes
// ============================================================================================================

namespace
{
	/** Colonne du CSV de chaque langue (même ordre que Langues()) */
	const TCHAR* const TU1ColonnesLangues[] = { TEXT("fr"), TEXT("en"), TEXT("zh"), TEXT("ru"), TEXT("es") };

	struct TU1FTableTextes
	{
		bool bLue = false;
		/** clé → texte dans chaque langue (5 cases) */
		TMap<FString, TArray<FString>> Textes;
		TArray<FString> Ordre;
		FString Langue = TEXT("fr");
		uint32 Version = 1;
	};

	TU1FTableTextes& TU1Table()
	{
		static TU1FTableTextes T;
		return T;
	}

	int32 TU1IndexLangue(const FString& Code)
	{
		return FHotPointTextes::Langues().IndexOfByKey(Code);
	}
}

const TArray<FString>& FHotPointTextes::Langues()
{
	static const TArray<FString> Codes = { TEXT("fr"), TEXT("en"), TEXT("zh-Hans"), TEXT("ru"), TEXT("es") };
	return Codes;
}

FText FHotPointTextes::NomLangue(const FString& Code)
{
	if (Code == TEXT("fr")) { return FText::FromString(TEXT("Français")); }
	if (Code == TEXT("en")) { return FText::FromString(TEXT("English")); }
	if (Code == TEXT("zh-Hans")) { return FText::FromString(TEXT("简体中文")); }
	if (Code == TEXT("ru")) { return FText::FromString(TEXT("Русский")); }
	if (Code == TEXT("es")) { return FText::FromString(TEXT("Español")); }
	return FText::FromString(Code);
}

void FHotPointTextes::Assurer()
{
	TU1FTableTextes& T = TU1Table();
	if (T.bLue)
	{
		return;
	}
	T.bLue = true;
	T.Textes.Reset();
	T.Ordre.Reset();
	TArray<TMap<FString, FString>> Lignes;
	HotPointUI::LireCsv(TEXT("Data/Interface_Textes.csv"), Lignes);
	for (const TMap<FString, FString>& Ligne : Lignes)
	{
		const FString Cle = HotPointUI::Chaine(Ligne, TEXT("cle"));
		if (Cle.IsEmpty())
		{
			continue;
		}
		TArray<FString>& Dans = T.Textes.FindOrAdd(Cle);
		Dans.SetNum(UE_ARRAY_COUNT(TU1ColonnesLangues));
		for (int32 L = 0; L < UE_ARRAY_COUNT(TU1ColonnesLangues); ++L)
		{
			const FString* V = Ligne.Find(TU1ColonnesLangues[L]);
			// « \n » écrit dans le CSV = retour à la ligne
			Dans[L] = V ? V->Replace(TEXT("\\n"), TEXT("\n")) : FString();
		}
		T.Ordre.Add(Cle);
	}
}

void FHotPointTextes::Recharger()
{
	TU1Table().bLue = false;
	++TU1Table().Version;
	Assurer();
}

const FString& FHotPointTextes::Langue()
{
	return TU1Table().Langue;
}

bool FHotPointTextes::DefinirLangue(const FString& Code)
{
	if (TU1IndexLangue(Code) == INDEX_NONE)
	{
		return false;
	}
	TU1FTableTextes& T = TU1Table();
	if (T.Langue != Code)
	{
		T.Langue = Code;
		++T.Version;
	}
	return true;
}

FString FHotPointTextes::LangueDuSysteme()
{
	const FString Systeme = FInternationalization::Get().GetDefaultLanguage()->GetName();
	if (Systeme.StartsWith(TEXT("zh")))
	{
		return TEXT("zh-Hans");
	}
	for (const FString& Code : Langues())
	{
		if (Systeme.StartsWith(Code.Left(2)))
		{
			return Code;
		}
	}
	return TEXT("en");
}

uint32 FHotPointTextes::Version()
{
	return TU1Table().Version;
}

FString FHotPointTextes::Brut(const FString& Cle, const FString& Code)
{
	Assurer();
	const int32 L = TU1IndexLangue(Code);
	const TArray<FString>* Dans = TU1Table().Textes.Find(Cle);
	return (Dans && Dans->IsValidIndex(L)) ? (*Dans)[L] : FString();
}

TArray<FString> FHotPointTextes::Cles()
{
	Assurer();
	return TU1Table().Ordre;
}

FText FHotPointTextes::T(const FString& Cle)
{
	Assurer();
	const TArray<FString>* Dans = TU1Table().Textes.Find(Cle);
	if (!Dans)
	{
		return FText::FromString(FString::Printf(TEXT("[%s]"), *Cle));
	}
	const int32 L = TU1IndexLangue(TU1Table().Langue);
	if (Dans->IsValidIndex(L) && !(*Dans)[L].IsEmpty())
	{
		return FText::FromString((*Dans)[L]);
	}
	return FText::FromString((*Dans)[0]);
}

FText FHotPointTextes::F(const FString& Cle, const FFormatOrderedArguments& Valeurs)
{
	return FText::Format(FTextFormat(T(Cle)), Valeurs);
}

FText FHotPointTextes::Nombre(int64 Valeur)
{
	const FCulturePtr Culture = FInternationalization::Get().GetCulture(TU1Table().Langue);
	return FText::AsNumber(Valeur, nullptr, Culture);
}

FText FHotPointTextes::Temps(float Secondes)
{
	const int32 Total = FMath::Max(0, FMath::CeilToInt(Secondes));
	return FText::FromString(FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60));
}

FText FHotPointTextes::TraduireMessage(const FText& Message)
{
	if (TU1Table().Langue == TEXT("fr"))
	{
		return Message;
	}
	Assurer();
	const FString Cle = FString(TEXT("fr:")) + Message.ToString();
	if (TU1Table().Textes.Contains(Cle))
	{
		return T(Cle);
	}
	return Message;
}
