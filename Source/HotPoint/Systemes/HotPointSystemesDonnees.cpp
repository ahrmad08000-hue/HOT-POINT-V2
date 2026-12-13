// Données et calculs de S16 : voir HotPointSystemesDonnees.h

#include "Systemes/HotPointSystemesDonnees.h"
#include "Data/HotPointTableCsv.h"
#include "Misc/PackageName.h"

namespace HotPointSystemes
{
	FHotPointTableCsv& TablePas()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Pas.DT_Pas"), TEXT("Data/Pas.csv"), &FHotPointLignePas::StaticStruct);
		return Instance;
	}

	FHotPointTableCsv& TablePasAllures()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Pas_Allures.DT_Pas_Allures"), TEXT("Data/Pas_Allures.csv"),
			&FHotPointLignePasAllure::StaticStruct);
		return Instance;
	}

	FHotPointTableCsv& TableChute()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Chute.DT_Chute"), TEXT("Data/Chute.csv"), &FHotPointLigneChute::StaticStruct);
		return Instance;
	}

	UScriptStruct* StructurePas() { return FHotPointLignePas::StaticStruct(); }
	UScriptStruct* StructurePasAllure() { return FHotPointLignePasAllure::StaticStruct(); }
	UScriptStruct* StructureChute() { return FHotPointLigneChute::StaticStruct(); }

	FHotPointLigneChute LireChute()
	{
		FHotPointLigneChute Ligne;
		TableChute().TrouverLigne(TEXT("JOUEUR"), &Ligne);
		return Ligne;
	}

	const TCHAR* NomSol(EHotPointSolPas Sol)
	{
		switch (Sol)
		{
		case EHotPointSolPas::Terre: return TEXT("TERRE");
		case EHotPointSolPas::Metal: return TEXT("METAL");
		case EHotPointSolPas::Bois:  return TEXT("BOIS");
		default:                     return TEXT("BETON");
		}
	}

	const TCHAR* NomAllure(EHotPointAllurePas Allure)
	{
		switch (Allure)
		{
		case EHotPointAllurePas::Marche:       return TEXT("MARCHE");
		case EHotPointAllurePas::Course:       return TEXT("COURSE");
		case EHotPointAllurePas::Accroupi:     return TEXT("ACCROUPI");
		case EHotPointAllurePas::Rampe:        return TEXT("RAMPE");
		case EHotPointAllurePas::Saut:         return TEXT("SAUT");
		case EHotPointAllurePas::Atterrissage: return TEXT("ATTERRISSAGE");
		case EHotPointAllurePas::Mains:        return TEXT("MAINS");
		default:                               return TEXT("AUCUNE");
		}
	}

	EHotPointSolPas SolDepuisNoms(const FString& Noms)
	{
		const auto Contient = [&Noms](std::initializer_list<const TCHAR*> Mots)
		{
			for (const TCHAR* Mot : Mots)
			{
				if (Noms.Contains(Mot, ESearchCase::IgnoreCase))
				{
					return true;
				}
			}
			return false;
		};
		// l'ordre compte : « Metal_Grille_Herbe » est une grille posée sur l'herbe, on marche sur le métal
		if (Contient({ TEXT("Metal"), TEXT("Steel"), TEXT("_Tole"), TEXT("Tole_"), TEXT("Tôle"), TEXT("Container"), TEXT("Conteneur"), TEXT("Grille"), TEXT("Grate"),
			TEXT("Ladder"), TEXT("Echelle"), TEXT("Échelle"), TEXT("Voiture"), TEXT("Vehic"), TEXT("_Iron"), TEXT("Iron_"), TEXT("Fer_") }))
		{
			return EHotPointSolPas::Metal;
		}
		if (Contient({ TEXT("Bois"), TEXT("Wood"), TEXT("Plank"), TEXT("Planche"), TEXT("Ponton"), TEXT("Parquet"), TEXT("Deck"), TEXT("Palette") }))
		{
			return EHotPointSolPas::Bois;
		}
		if (Contient({ TEXT("Grass"), TEXT("Herbe"), TEXT("Gazon"), TEXT("Pelouse"), TEXT("Dirt"), TEXT("Terre"), TEXT("Mud"), TEXT("Boue"),
			TEXT("Gravel"), TEXT("Gravier"), TEXT("Sand"), TEXT("Sable"), TEXT("Soil"), TEXT("Jardin"), TEXT("Parc_") }))
		{
			return EHotPointSolPas::Terre;
		}
		return EHotPointSolPas::Beton;
	}

	EHotPointAllurePas AllureDepuis(float VitesseSolCmS, bool bAccroupi, bool bRampe, float VitesseMarcheMin, float VitesseCourseMin)
	{
		if (VitesseSolCmS < VitesseMarcheMin)
		{
			return EHotPointAllurePas::Aucune;
		}
		if (bRampe)
		{
			return EHotPointAllurePas::Rampe;
		}
		if (bAccroupi)
		{
			return EHotPointAllurePas::Accroupi;
		}
		return VitesseSolCmS >= VitesseCourseMin ? EHotPointAllurePas::Course : EHotPointAllurePas::Marche;
	}

	float HauteurEquivalenteM(float VitesseVerticaleCmS, float GraviteCmS2)
	{
		const float G = FMath::Abs(GraviteCmS2);
		if (G < KINDA_SMALL_NUMBER)
		{
			return 0.f;
		}
		return FMath::Square(VitesseVerticaleCmS) / (2.f * G) / 100.f;
	}

	float DegatsDeChute(float HauteurM, float SanteMax, const FHotPointLigneChute& Ligne)
	{
		const float H0 = FMath::Max(0.f, Ligne.hauteur_sans_degats_m);
		const float H1 = FMath::Max(H0 + 0.1f, Ligne.hauteur_a_terre_m);
		if (HauteurM <= H0)
		{
			return 0.f;
		}
		return SanteMax * FMath::Clamp((HauteurM - H0) / (H1 - H0), 0.f, 1.f);
	}

	float FouleeCm(const FHotPointLignePasAllure& Allure, float VitesseSolCmS)
	{
		if (Allure.cadence_max_pas_s <= 0.f || VitesseSolCmS <= 0.f)
		{
			return 0.f;
		}
		const float Plage = FMath::Max(1.f, Allure.vitesse_max_cm_s - Allure.vitesse_min_cm_s);
		const float Part = FMath::Clamp((VitesseSolCmS - Allure.vitesse_min_cm_s) / Plage, 0.f, 1.f);
		const float Cadence = FMath::Max(0.2f, FMath::Lerp(Allure.cadence_min_pas_s, Allure.cadence_max_pas_s, Part));
		return VitesseSolCmS / Cadence;
	}

	TArray<FString> CheminsSons(const FHotPointLignePas& Ligne)
	{
		TArray<FString> Sortie;
		TArray<FString> Morceaux;
		Ligne.sons.ParseIntoArray(Morceaux, TEXT("|"), true);
		for (FString M : Morceaux)
		{
			M.TrimStartAndEndInline();
			if (M.IsEmpty())
			{
				continue;
			}
			if (M.Contains(TEXT("##")))
			{
				for (int32 I = 1; I <= Ligne.nombre; ++I)
				{
					const FString Nom = M.Replace(TEXT("##"), *FString::Printf(TEXT("%02d"), I));
					const FString Court = FPackageName::GetShortName(Nom);
					Sortie.Add(Nom + TEXT(".") + Court);
				}
			}
			else
			{
				Sortie.Add(M.Contains(TEXT(".")) ? M : M + TEXT(".") + FPackageName::GetShortName(M));
			}
		}
		return Sortie;
	}
}
