// Les tirs à la tête : voir HotPointTete.h

#include "Weapons/HotPointTete.h"
#include "HotPoint.h"
#include "UI/HotPointTextes.h"

namespace
{
	struct FTeteTables
	{
		float Rayon = 12.f;
		float SousSommet = 13.f;
		TMap<FName, float> Mult;
	};

	const FTeteTables& TeteTables()
	{
		static FTeteTables T;
		static bool bLues = false;
		if (!bLues)
		{
			bLues = true;
			TArray<TMap<FString, FString>> Csv;
			HotPointUI::LireCsv(TEXT("Data/TirTeteZone.csv"), Csv);
			for (const TMap<FString, FString>& L : Csv)
			{
				if (HotPointUI::Chaine(L, TEXT("Name")) == TEXT("ZONE"))
				{
					T.Rayon = HotPointUI::Nombre(L, TEXT("rayon_cm"), T.Rayon);
					T.SousSommet = HotPointUI::Nombre(L, TEXT("sous_sommet_cm"), T.SousSommet);
				}
			}
			UE_CLOG(Csv.Num() == 0, LogHotPoint, Error, TEXT("TETE : Data/TirTeteZone.csv illisible : chiffres par defaut"));
			Csv.Reset();
			HotPointUI::LireCsv(TEXT("Data/TirTete.csv"), Csv);
			for (const TMap<FString, FString>& L : Csv)
			{
				const FString Nom = HotPointUI::Chaine(L, TEXT("Name"));
				if (!Nom.IsEmpty())
				{
					T.Mult.Add(FName(*Nom), HotPointUI::Nombre(L, TEXT("tete_mult"), 1.f));
				}
			}
			UE_CLOG(Csv.Num() == 0, LogHotPoint, Error, TEXT("TETE : Data/TirTete.csv illisible : aucun bonus de tete"));
		}
		return T;
	}
}

float FHotPointTete::RayonCm()
{
	return TeteTables().Rayon;
}

float FHotPointTete::SousSommetCm()
{
	return TeteTables().SousSommet;
}

float FHotPointTete::Multiplicateur(FName Arme)
{
	const float* M = TeteTables().Mult.Find(Arme);
	return M ? *M : 1.f;
}

FVector FHotPointTete::Centre(const FVector& CentreCapsule, float DemiHauteur)
{
	return CentreCapsule + FVector(0.0, 0.0, DemiHauteur - SousSommetCm());
}

bool FHotPointTete::Touche(const FVector& A, const FVector& B, const FVector& CentreCapsule, float DemiHauteur, float RayonBalle)
{
	const FVector C = Centre(CentreCapsule, DemiHauteur);
	const FVector P = FMath::ClosestPointOnSegment(C, A, B);
	return FVector::Dist(P, C) <= RayonCm() + RayonBalle;
}
