// La boutique du salon : voir HotPointBoutique.h

#include "Salon/HotPointBoutique.h"
#include "Carriere/HotPointCarriereTables.h"
#include "HotPoint.h"
#include "UI/HotPointTextes.h"

namespace
{
	TArray<FHotPointArticle>& TL1Articles()
	{
		static TArray<FHotPointArticle> Liste;
		return Liste;
	}

	TMap<FString, float>& TL1Reglages()
	{
		static TMap<FString, float> Valeurs;
		return Valeurs;
	}

	bool bTL1Lue = false;

	EHotPointCategorieArticle TL1Categorie(const FString& Texte)
	{
		if (Texte == TEXT("ARME")) { return EHotPointCategorieArticle::Arme; }
		if (Texte == TEXT("MUNITIONS")) { return EHotPointCategorieArticle::Munitions; }
		if (Texte == TEXT("GILET")) { return EHotPointCategorieArticle::Gilet; }
		if (Texte == TEXT("PLAQUE")) { return EHotPointCategorieArticle::Plaque; }
		if (Texte == TEXT("SOIN")) { return EHotPointCategorieArticle::Soin; }
		if (Texte == TEXT("OUTIL") || Texte == TEXT("MELEE") || Texte == TEXT("NON_LETAL")) { return EHotPointCategorieArticle::Outil; }
		if (Texte == TEXT("VOITURE")) { return EHotPointCategorieArticle::Voiture; }
		if (Texte == TEXT("MOD")) { return EHotPointCategorieArticle::Accessoire; }
		return EHotPointCategorieArticle::Inconnue;
	}

	void TL1Lire()
	{
		if (bTL1Lue)
		{
			return;
		}
		bTL1Lue = true;
		TArray<FHotPointArticle>& Liste = TL1Articles();
		Liste.Reset();
		TArray<TMap<FString, FString>> Lignes;
		HotPointUI::LireCsv(TEXT("Data/Boutique.csv"), Lignes);
		for (const TMap<FString, FString>& L : Lignes)
		{
			if (HotPointUI::Nombre(L, TEXT("pret"), 1.f) < 0.5f)
			{
				continue; // dans le catalogue, pas encore en jeu (T14)
			}
			FHotPointArticle A;
			A.Nom = FName(*HotPointUI::Chaine(L, TEXT("Name")));
			A.Categorie = TL1Categorie(HotPointUI::Chaine(L, TEXT("categorie")));
			if (A.Nom.IsNone() || A.Categorie == EHotPointCategorieArticle::Inconnue)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Boutique : ligne ignorée (%s)"), *A.Nom.ToString());
				continue;
			}
			const FString Camp = HotPointUI::Chaine(L, TEXT("camp"));
			A.Camp = Camp == TEXT("VOLEUR") ? 1 : (Camp == TEXT("POLICE") ? 2 : 0);
			A.Niveau = FMath::Max(1, FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("niveau"), 1.f)));
			A.Prix = FMath::Max(0, FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("prix"))));
			A.Valeur = FMath::Max(0, FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("valeur"), static_cast<float>(A.Prix))));
			A.bSale = HotPointUI::Chaine(L, TEXT("monnaie")) == TEXT("SALE");
			A.Objet = FName(*HotPointUI::Chaine(L, TEXT("objet")));
			A.Quantite = FMath::Max(1, FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("quantite"), 1.f)));
			A.bKit = HotPointUI::Nombre(L, TEXT("kit")) > 0.5f;
			A.NomAffiche = HotPointUI::Chaine(L, TEXT("nom"));
			Liste.Add(A);
		}
		TMap<FString, float>& Reglages = TL1Reglages();
		Reglages.Reset();
		HotPointUI::LireCsv(TEXT("Data/Salon.csv"), Lignes);
		for (const TMap<FString, FString>& L : Lignes)
		{
			const FString Nom = HotPointUI::Chaine(L, TEXT("Name"));
			if (!Nom.IsEmpty())
			{
				Reglages.Add(Nom, HotPointUI::Nombre(L, TEXT("valeur")));
			}
		}
	}
}

int32 FHotPointArticle::NiveauPour(bool bPolice) const
{
	int32 Grade = 0;
	if (bPolice) { HotPointCarriereTables::NomGrade(HotPointCarriereTables::GradeQuiOuvre(Objet), &Grade); }
	return FMath::Max(Niveau, Grade);
}

namespace HotPointBoutique
{
	const TArray<FHotPointArticle>& Articles()
	{
		TL1Lire();
		return TL1Articles();
	}

	const FHotPointArticle* Trouver(FName Nom)
	{
		for (const FHotPointArticle& A : Articles())
		{
			if (A.Nom == Nom)
			{
				return &A;
			}
		}
		return nullptr;
	}

	const FHotPointArticle* VoitureDeDepart(bool bPolice)
	{
		for (const FHotPointArticle& A : Articles())
		{
			if (A.Categorie == EHotPointCategorieArticle::Voiture && A.bKit && A.PourCamp(bPolice) && A.Camp != 0)
			{
				return &A;
			}
		}
		return nullptr;
	}

	int32 PeintureVoiture(FName Carrosserie)
	{
		TArray<TMap<FString, FString>> Lignes;
		HotPointUI::LireCsv(TEXT("Data/Lobby/PeintureVoitures.csv"), Lignes);
		for (const TMap<FString, FString>& L : Lignes)
		{
			if (FName(*HotPointUI::Chaine(L, TEXT("Name"))) == Carrosserie)
			{
				return FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("peinture")));
			}
		}
		return INDEX_NONE;
	}

	float Reglage(const TCHAR* Nom, float ParDefaut)
	{
		TL1Lire();
		const float* V = TL1Reglages().Find(Nom);
		return V ? *V : ParDefaut;
	}

	int32 Plafond(int32 Niveau)
	{
		const float Base = Reglage(TEXT("plafond_base"), 300.f);
		const float ParNiveau = Reglage(TEXT("plafond_par_niveau"), 100.f);
		const float Max = Reglage(TEXT("plafond_max"), 3000.f);
		return FMath::RoundToInt(FMath::Min(Max, Base + ParNiveau * FMath::Max(0, Niveau - 1)));
	}

	void Recharger()
	{
		bTL1Lue = false;
		TL1Lire();
	}

	FString NomCategorie(EHotPointCategorieArticle Categorie)
	{
		switch (Categorie)
		{
		case EHotPointCategorieArticle::Arme: return TEXT("ARME");
		case EHotPointCategorieArticle::Munitions: return TEXT("MUNITIONS");
		case EHotPointCategorieArticle::Gilet: return TEXT("GILET");
		case EHotPointCategorieArticle::Plaque: return TEXT("PLAQUE");
		case EHotPointCategorieArticle::Soin: return TEXT("SOIN");
		case EHotPointCategorieArticle::Outil: return TEXT("OUTIL");
		case EHotPointCategorieArticle::Voiture: return TEXT("VOITURE");
		case EHotPointCategorieArticle::Accessoire: return TEXT("MOD");
		default: return TEXT("INCONNUE");
		}
	}
}
