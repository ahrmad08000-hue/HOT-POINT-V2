#include "UI/HotPointGrandeCarte.h"

#include "HotPoint.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UI/HotPointTextes.h"

namespace HotPointGrandeCarteInterne
{
	TArray<FHotPointLieuCarte> GLieux;
	TArray<TPair<FString, FVector2D>> GQuartiers;
	bool bGLus = false;

	TArray<TArray<FString>> LireTable(const TCHAR* Chemin)
	{
		TArray<TArray<FString>> Table;
		TArray<FString> Lignes;
		if (!FFileHelper::LoadFileToStringArray(Lignes, *(FPaths::ProjectDir() / Chemin)))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Carte de la ville : %s absent"), Chemin);
		}
		for (int32 I = 1; I < Lignes.Num(); ++I)
		{
			TArray<FString> C;
			Lignes[I].ParseIntoArray(C, TEXT(","), false);
			for (FString& Case : C) { Case = Case.TrimStartAndEnd().TrimQuotes(); }
			if (C.Num() > 1) { Table.Add(MoveTemp(C)); }
		}
		return Table;
	}

	void Lire()
	{
		if (bGLus) { return; }
		bGLus = true;
		GLieux.Reset();
		GQuartiers.Reset();
		TMap<FString, TArray<FString>> Types;
		for (TArray<FString>& C : LireTable(TEXT("Data/Interface/CarteLieux.csv")))
		{
			if (C.Num() >= 5) { Types.Add(C[0], C); }
		}
		// Name,type,carte,x_m,y_m,…,nom_affiche
		for (const TArray<FString>& C : LireTable(TEXT("Data/VilleNeuve/Lieux_VilleNeuve.csv")))
		{
			if (C.Num() < 6) { continue; }
			const TArray<FString>* T = Types.Find(C[1]);
			FHotPointLieuCarte L;
			L.Lieu = FName(*C[0]);
			L.Nom = HotPointUI::Majuscules(T ? (*T)[1] : C.Last());
			L.Place = FVector2D(FCString::Atod(*C[3]), FCString::Atod(*C[4])) * 100.0;
			L.Rang = T ? FCString::Atoi(*(*T)[2]) : 3;
			L.bVoleurSeul = T && (*T)[3] == TEXT("VOLEUR");
			L.Teinte = T ? FName(*(*T)[4]) : FName(TEXT("BLANC"));
			// rang 0 : jamais un lieu fixe de la carte (les extractions n'y sont que lorsque le serveur les ouvre à ce camp)
			if (L.Rang > 0) { GLieux.Add(MoveTemp(L)); }
		}
		GLieux.StableSort([](const FHotPointLieuCarte& A, const FHotPointLieuCarte& B) { return A.Rang < B.Rang; });
		// Name,type,titre,polygone (« x:y|x:y » en mètres)
		for (const TArray<FString>& C : LireTable(TEXT("Data/VilleNeuve/Quartiers.csv")))
		{
			if (C.Num() < 4) { continue; }
			TArray<FString> Points;
			C[3].ParseIntoArray(Points, TEXT("|"), true);
			TArray<FVector2D> Poly;
			for (const FString& Pt : Points)
			{
				FString X, Y;
				if (Pt.Split(TEXT(":"), &X, &Y)) { Poly.Add(FVector2D(FCString::Atod(*X), FCString::Atod(*Y))); }
			}
			double Aire = 0.0;
			FVector2D Somme = FVector2D::ZeroVector;
			for (int32 I = 0; I < Poly.Num(); ++I)
			{
				const FVector2D& A = Poly[I];
				const FVector2D& B = Poly[(I + 1) % Poly.Num()];
				const double K = A.X * B.Y - B.X * A.Y;
				Aire += K;
				Somme += (A + B) * K;
			}
			// 26/12 : les petits squares ont le même nom plusieurs fois : la grande carte ne nomme que les vrais quartiers
			if (FMath::Abs(Aire) > 1.0 && !C[0].StartsWith(TEXT("SQUARE_"))) { GQuartiers.Emplace(HotPointUI::Majuscules(C[2]), Somme / (3.0 * Aire) * 100.0); }
		}
	}

	float Commun(const FBox2f& A, const FBox2f& B)
	{
		const float L = FMath::Min(A.Max.X, B.Max.X) - FMath::Max(A.Min.X, B.Min.X);
		const float H = FMath::Min(A.Max.Y, B.Max.Y) - FMath::Max(A.Min.Y, B.Min.Y);
		return L > 0.f && H > 0.f ? L * H : 0.f;
	}
}

const TArray<FHotPointLieuCarte>& HotPointGrandeCarte::Lieux() { HotPointGrandeCarteInterne::Lire(); return HotPointGrandeCarteInterne::GLieux; }
const TArray<TPair<FString, FVector2D>>& HotPointGrandeCarte::Quartiers() { HotPointGrandeCarteInterne::Lire(); return HotPointGrandeCarteInterne::GQuartiers; }
void HotPointGrandeCarte::Recharger() { HotPointGrandeCarteInterne::bGLus = false; }

FBox2f HotPointGrandeCarte::Fenetre() { return FBox2f(FVector2f(0.06f, 0.18f), FVector2f(0.94f, 0.75f)); }

FBox2f HotPointGrandeCarte::Cadre(FVector2f Ecran)
{
	const float S = FMath::Min(Ecran.Y / 900.f, Ecran.X / 1600.f);
	const FVector2f Part = Fenetre().GetSize();
	const FVector2f Taille(800.f * S * Part.X / Part.Y, 800.f * S);
	const FVector2f Coin = (Ecran - Taille - FVector2f(314.f * S, 0.f)) * .5f;
	return FBox2f(Coin, Coin + Taille);
}

FBox2f HotPointGrandeCarte::Naviguer(FBox2f Vue, FVector2f Ancre, float Crans, FVector2f Decalage)
{
	const FBox2f Limites = Fenetre();
	const float Zoom = FMath::Clamp(Limites.GetSize().X / Vue.GetSize().X * FMath::Pow(1.25f, Crans), 1.f, 6.f);
	if (Zoom <= 1.00001f) { return Limites; }
	const FVector2f Taille = Limites.GetSize() / Zoom;
	const FVector2f Candidat = Vue.Min + Ancre * (Vue.GetSize() - Taille) - Decalage * Taille;
	const FVector2f Debut = Candidat.ComponentMax(Limites.Min).ComponentMin(Limites.Max - Taille);
	return FBox2f(Debut, Debut + Taille);
}

FVector2D HotPointGrandeCarte::DansVille(FVector2f UV, FVector2D OrigineCm, double CoteCm)
{
	return OrigineCm + FVector2D(1. - UV.Y, UV.X) * CoteCm;
}

FVector2f HotPointGrandeCarte::DansImage(const FVector2D& PlaceCm, const FVector2D& OrigineCm, double CoteCm)
{
	return FVector2f((PlaceCm.Y - OrigineCm.Y) / CoteCm, (OrigineCm.X + CoteCm - PlaceCm.X) / CoteCm);
}

void HotPointGrandeCarte::Placer(TArray<FHotPointNomCarte>& Noms, const FBox2f& Cadre)
{
	// les points aussi se gardent : un nom ne cache pas le point d'un autre
	TArray<FBox2f> Pris;
	for (const FHotPointNomCarte& N : Noms)
	{
		if (!N.bCentre) { Pris.Add(FBox2f(N.Point - FVector2f(N.Ecart * 0.6f), N.Point + FVector2f(N.Ecart * 0.6f))); }
	}
	for (FHotPointNomCarte& N : Noms)
	{
		const FVector2f D = N.Taille * 0.5f;
		TArray<FVector2f, TInlineAllocator<24>> Centres;
		if (N.bCentre)
		{
			for (const float Pas : { 0.f, 1.f, -1.f, 2.f, -2.f, 3.f, -3.f })
			{
				Centres.Add(N.Point + FVector2f(0.f, Pas * N.Taille.Y));
				Centres.Add(N.Point + FVector2f(D.X * 0.6f, Pas * N.Taille.Y));
				Centres.Add(N.Point + FVector2f(-D.X * 0.6f, Pas * N.Taille.Y));
			}
		}
		else
		{
			for (const float E : { N.Ecart, N.Ecart + N.Taille.Y })
			{
				Centres.Add(N.Point + FVector2f(0.f, E + D.Y));
				Centres.Add(N.Point - FVector2f(0.f, E + D.Y));
				Centres.Add(N.Point + FVector2f(E + D.X, 0.f));
				Centres.Add(N.Point - FVector2f(E + D.X, 0.f));
				for (const float Cote : { 1.f, -1.f })
				{
					Centres.Add(N.Point + FVector2f(Cote * D.X * 0.8f, E + D.Y));
					Centres.Add(N.Point + FVector2f(Cote * D.X * 0.8f, -E - D.Y));
				}
			}
		}
		float Mieux = TNumericLimits<float>::Max();
		FBox2f Choix(N.Point - D, N.Point + D);
		for (FVector2f C : Centres)
		{
			C.X = FMath::Clamp(C.X, Cadre.Min.X + D.X, FMath::Max(Cadre.Min.X + D.X, Cadre.Max.X - D.X));
			C.Y = FMath::Clamp(C.Y, Cadre.Min.Y + D.Y, FMath::Max(Cadre.Min.Y + D.Y, Cadre.Max.Y - D.Y));
			const FBox2f B(C - D, C + D);
			float Perdu = 0.f;
			for (const FBox2f& P : Pris) { Perdu += HotPointGrandeCarteInterne::Commun(B, P); }
			if (Perdu < Mieux)
			{
				Mieux = Perdu;
				Choix = B;
				if (Perdu <= 0.f) { break; }
			}
		}
		N.Coin = Choix.Min;
		N.Recouvert = Mieux / FMath::Max(1.f, N.Taille.X * N.Taille.Y);
		// En zone dense, le point reste consultable au survol. Un nom masqué ne réserve aucune place.
		N.bLisible = N.Recouvert <= .02f;
		if (N.bLisible) { Pris.Add(Choix); }
	}
}
