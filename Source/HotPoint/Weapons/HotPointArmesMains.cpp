// T11 (19/12) : la tenue des armes du joueur neuf. Voir HotPointArmesMains.h

#include "Weapons/HotPointArmesMains.h"
#include "HotPoint.h"
#include "UI/HotPointTextes.h"

namespace
{
	TMap<FName, FHotPointArmeMains> Lire()
	{
		TMap<FName, FHotPointArmeMains> Tout;
		TArray<TMap<FString, FString>> Lignes;
		if (!HotPointUI::LireCsv(TEXT("Data/Armes_Mains.csv"), Lignes))
		{
			UE_LOG(LogHotPoint, Error, TEXT("Data/Armes_Mains.csv introuvable : aucune arme en main"));
			return Tout;
		}
		for (const TMap<FString, FString>& L : Lignes)
		{
			auto T = [&L](const TCHAR* Nom) { return HotPointUI::Chaine(L, Nom).TrimStartAndEnd(); };
			auto N = [&T](const TCHAR* Nom, float Defaut) { const FString V = T(Nom); return V.IsEmpty() ? Defaut : FCString::Atof(*V); };
			if (T(TEXT("Name")).IsEmpty())
			{
				continue;
			}
			FHotPointArmeMains A;
			A.Case = FMath::RoundToInt(N(TEXT("case"), 0.f));
			A.Classe = T(TEXT("classe"));
			A.Corps = T(TEXT("corps"));
			A.CorpsPlace = FVector(N(TEXT("corps_x"), 0.f), N(TEXT("corps_y"), 0.f), N(TEXT("corps_z"), 0.f));
			A.Echelle = N(TEXT("echelle"), 1.f);
			TArray<FString> Pieces;
			T(TEXT("pieces")).ParseIntoArray(Pieces, TEXT("|"), true);
			for (const FString& P : Pieces)
			{
				// « chemin@Os » ou « chemin@-@x/y/z »
				TArray<FString> M;
				P.ParseIntoArray(M, TEXT("@"), true);
				FHotPointPieceMains Q;
				Q.Maillage = M.Num() > 0 ? M[0] : FString();
				Q.Os = M.Num() > 1 && M[1] != TEXT("-") ? FName(*M[1]) : NAME_None;
				TArray<FString> V;
				if (M.Num() > 2 && M[2].ParseIntoArray(V, TEXT("/"), true) == 3)
				{
					Q.Place = FVector(FCString::Atof(*V[0]), FCString::Atof(*V[1]), FCString::Atof(*V[2]));
				}
				A.Pieces.Add(Q);
			}
			A.bMire = !T(TEXT("hausse_y")).IsEmpty() && !T(TEXT("guidon_y")).IsEmpty();
			A.Hausse = FVector(0.f, N(TEXT("hausse_y"), 0.f), N(TEXT("hausse_z"), 0.f));
			A.Guidon = FVector(0.f, N(TEXT("guidon_y"), 0.f), N(TEXT("guidon_z"), 0.f));
			A.bBouche = !T(TEXT("bouche_y")).IsEmpty();
			A.Bouche = FVector(0.f, N(TEXT("bouche_y"), 0.f), N(TEXT("bouche_z"), 0.f));
			A.bPoing = N(TEXT("poing"), 0.f) > 0.5f;
			A.GesteTir = T(TEXT("geste_tir"));
			A.SonTir = T(TEXT("son_tir"));
			A.SonHauteur = N(TEXT("son_hauteur"), 1.f);
			A.SonVolume = N(TEXT("son_volume"), 1.f);
			A.SonPorteeM = N(TEXT("son_portee_m"), 130.f);
			A.Eclair = T(TEXT("eclair"));
			A.TenueLieu = FVector(N(TEXT("tenue_x"), 0.f), N(TEXT("tenue_y"), 0.f), N(TEXT("tenue_z"), 0.f));
			A.TenueTour = FRotator(N(TEXT("tenue_tangage"), 0.f), N(TEXT("tenue_lacet"), 0.f), N(TEXT("tenue_roulis"), 0.f));
			Tout.Add(FName(*T(TEXT("Name"))), MoveTemp(A));
		}
		return Tout;
	}
}

const TMap<FName, FHotPointArmeMains>& HotPointArmesMains::Toutes()
{
	static const TMap<FName, FHotPointArmeMains> Tout = Lire();
	return Tout;
}

const FHotPointArmeMains* HotPointArmesMains::Trouver(FName Arme)
{
	return Arme.IsNone() ? nullptr : Toutes().Find(Arme);
}
