// TM4 — circulation : outils des essais (plans de routes fabriqués, sorties, image vue du dessus).

#pragma once

#include "CoreMinimal.h"

#if WITH_AUTOMATION_TESTS

#include "Circulation/HotPointCirculationReseau.h"
#include "Circulation/HotPointCirculationSimulation.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace HotPointTM4Outils
{
	inline FString DossierData() { return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data")); }
	inline FString DossierSortie() { return FPaths::ProjectSavedDir() / TEXT("Claude/TM4"); }

	/** Un tronçon droit de A à B [m] (points tous les 10 m) au format de Graphe_VilleNeuve.json */
	inline FString Troncon(const FString& Nom, const FString& Type, const FVector2D& A, const FVector2D& B)
	{
		const double L = FVector2D::Distance(A, B);
		const int32 N = FMath::Max(1, FMath::CeilToInt(L / 10.0));
		FString P;
		for (int32 K = 0; K <= N; ++K)
		{
			const FVector2D Q = FMath::Lerp(A, B, static_cast<double>(K) / N);
			P += FString::Printf(TEXT("%s[%.1f,%.1f,0.0]"), K ? TEXT(",") : TEXT(""), Q.X, Q.Y);
		}
		return FString::Printf(TEXT("{\"nom\":\"%s\",\"type\":\"%s\",\"niveau\":\"SOL\",\"boucle\":false,\"points\":[%s]}"), *Nom, *Type, *P);
	}

	inline FString Arete(int32 De, int32 A, const FString& Troncon, const FString& Type, double L, int32 Voies, double ChausseeM, bool bSensUnique = false)
	{
		return FString::Printf(TEXT("{\"de\":%d,\"a\":%d,\"troncon\":\"%s\",\"type\":\"%s\",\"niveau\":\"SOL\",\"s_de\":0,\"s_a\":%.1f,\"longueur\":%.1f,")
			TEXT("\"largeur\":%.1f,\"chaussee\":%.1f,\"voies_par_sens\":%d,\"sens_unique\":%s,\"vitesse_kmh\":90}"),
			De, A, *Troncon, *Type, L, L, ChausseeM + 10.0, ChausseeM, Voies, bSensUnique ? TEXT("true") : TEXT("false"));
	}

	/**
	 * Une grille de N x N carrefours espacés de Pas [m], centrée sur l'origine, rues du type donné (voies par sens, chaussée [m]) ;
	 * chaque arête est son propre tronçon. Coins de degré 2, bords de degré 3, intérieur de degré 4.
	 */
	inline FString Grille(int32 N, double Pas, const FString& Type, int32 Voies, double ChausseeM)
	{
		FString Noeuds, Aretes, Troncons;
		const double Demi = 0.5 * Pas * (N - 1);
		auto Id = [N](int32 I, int32 J) { return I * N + J; };
		for (int32 I = 0; I < N; ++I)
		{
			for (int32 J = 0; J < N; ++J)
			{
				Noeuds += FString::Printf(TEXT("%s{\"id\":%d,\"x\":%.1f,\"y\":%.1f,\"z\":0.0}"), Noeuds.IsEmpty() ? TEXT("") : TEXT(","),
					Id(I, J), I * Pas - Demi, J * Pas - Demi);
			}
		}
		int32 T = 0;
		for (int32 I = 0; I < N; ++I)
		{
			for (int32 J = 0; J < N; ++J)
			{
				const FVector2D P(I * Pas - Demi, J * Pas - Demi);
				if (I + 1 < N)
				{
					const FString Nom = FString::Printf(TEXT("T%d"), T++);
					Troncons += (Troncons.IsEmpty() ? TEXT("") : TEXT(",")) + Troncon(Nom, Type, P, P + FVector2D(Pas, 0.0));
					Aretes += (Aretes.IsEmpty() ? TEXT("") : TEXT(",")) + Arete(Id(I, J), Id(I + 1, J), Nom, Type, Pas, Voies, ChausseeM);
				}
				if (J + 1 < N)
				{
					const FString Nom = FString::Printf(TEXT("T%d"), T++);
					Troncons += (Troncons.IsEmpty() ? TEXT("") : TEXT(",")) + Troncon(Nom, Type, P, P + FVector2D(0.0, Pas));
					Aretes += (Aretes.IsEmpty() ? TEXT("") : TEXT(",")) + Arete(Id(I, J), Id(I, J + 1), Nom, Type, Pas, Voies, ChausseeM);
				}
			}
		}
		return FString::Printf(TEXT("{\"carte\":\"ESSAI\",\"repere\":\"x nord\",\"noeuds\":[%s],\"aretes\":[%s],\"troncons\":[%s]}"),
			*Noeuds, *Aretes, *Troncons);
	}

	/** Une route droite de L m vers le nord (de -L/2 à +L/2), coupée en deux arêtes au milieu (degré 2) */
	inline FString RouteDroite(double L, const FString& Type, int32 Voies, double ChausseeM)
	{
		const FString Noeuds = FString::Printf(TEXT("{\"id\":0,\"x\":%.1f,\"y\":0.0,\"z\":0.0},{\"id\":1,\"x\":0.0,\"y\":0.0,\"z\":0.0},{\"id\":2,\"x\":%.1f,\"y\":0.0,\"z\":0.0}"),
			-0.5 * L, 0.5 * L);
		const FString Tr = Troncon(TEXT("A"), Type, FVector2D(-0.5 * L, 0.0), FVector2D(0.0, 0.0)) + TEXT(",")
			+ Troncon(TEXT("B"), Type, FVector2D(0.0, 0.0), FVector2D(0.5 * L, 0.0));
		const FString Ar = Arete(0, 1, TEXT("A"), Type, 0.5 * L, Voies, ChausseeM) + TEXT(",") + Arete(1, 2, TEXT("B"), Type, 0.5 * L, Voies, ChausseeM);
		return FString::Printf(TEXT("{\"carte\":\"ESSAI\",\"noeuds\":[%s],\"aretes\":[%s],\"troncons\":[%s]}"), *Noeuds, *Ar, *Tr);
	}

	/** Image vue du dessus (SVG) : les voies (gris), les raccords (bleu clair), les carrefours à feux (rouge), les voitures (points) */
	inline void EcrireSvg(const FString& Chemin, const FHotPointCirculationReseau& R, const FHotPointCirculationSimulation* Sim, const FString& Titre)
	{
		FBox2D B(ForceInit);
		for (const FHotPointCircVoie& V : R.Voies)
		{
			for (const FVector& P : V.Points)
			{
				B += FVector2D(P.Y, -P.X);
			}
		}
		const FVector2D Taille = B.GetSize();
		const double Echelle = 1600.0 / FMath::Max(1.0, FMath::Max(Taille.X, Taille.Y));
		auto Px = [&](const FVector& P) { return FVector2D((P.Y - B.Min.X) * Echelle + 20.0, (-P.X - B.Min.Y) * Echelle + 40.0); };
		FString S = FString::Printf(TEXT("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%lld\" height=\"%lld\" style=\"background:#1d2024\">\n"),
			FMath::CeilToInt(Taille.X * Echelle) + 40, FMath::CeilToInt(Taille.Y * Echelle) + 60);
		S += FString::Printf(TEXT("<text x=\"20\" y=\"24\" fill=\"#ddd\" font-family=\"sans-serif\" font-size=\"16\">%s</text>\n"), *Titre);
		for (const FHotPointCircVoie& V : R.Voies)
		{
			if (V.Points.Num() < 2 || V.Longueur <= 0.f)
			{
				continue;
			}
			FString L;
			for (const FVector& P : V.Points)
			{
				const FVector2D Q = Px(P);
				L += FString::Printf(TEXT("%.1f,%.1f "), Q.X, Q.Y);
			}
			S += FString::Printf(TEXT("<polyline points=\"%s\" fill=\"none\" stroke=\"%s\" stroke-width=\"%s\"/>\n"), *L,
				V.bRaccord ? TEXT("#4a7fa8") : TEXT("#6b7078"), V.bRaccord ? TEXT("0.6") : TEXT("1"));
		}
		for (const FHotPointCircCarrefour& K : R.Carrefours)
		{
			if (K.bFeux)
			{
				const FVector2D Q = Px(K.Centre);
				S += FString::Printf(TEXT("<circle cx=\"%.1f\" cy=\"%.1f\" r=\"3\" fill=\"#d84a3a\"/>\n"), Q.X, Q.Y);
			}
		}
		if (Sim)
		{
			for (const FHotPointCircAgent& G : Sim->Agents)
			{
				if (!G.bActif || G.Etat != EHotPointCircEtat::Roule)
				{
					continue;
				}
				FVector L, D;
				Sim->Pose(G, L, D);
				const FVector2D Q = Px(L);
				const TCHAR* Couleur = G.V < 30.f ? TEXT("#ffb020") : TEXT("#7ee07e");
				S += FString::Printf(TEXT("<circle cx=\"%.1f\" cy=\"%.1f\" r=\"2.4\" fill=\"%s\"/>\n"), Q.X, Q.Y, Couleur);
			}
		}
		S += TEXT("</svg>\n");
		FFileHelper::SaveStringToFile(S, *Chemin, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
}

#endif
