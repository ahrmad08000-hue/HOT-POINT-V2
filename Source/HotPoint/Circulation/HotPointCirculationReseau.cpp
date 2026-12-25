// TM4 — circulation civile : construction du réseau des voies (voir l'en-tête).

#include "Circulation/HotPointCirculationReseau.h"

#include "Circulation/HotPointCirculationDonnees.h"
#include "Algo/BinarySearch.h"
#include "Algo/Reverse.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace HotPointCircReseauCalc
{
	constexpr float PasVoieCm = 250.f;
	constexpr float RayonDroit = 1.e8f;

	struct FTroncon
	{
		FName Nom;
		FName Type;
		bool bBoucle = false;
		TArray<FVector> P;
		TArray<float> S;
		float L = 0.f;
	};

	struct FArete
	{
		int32 De = INDEX_NONE, A = INDEX_NONE;
		int32 Troncon = INDEX_NONE;
		FName Type;
		int32 Voies = 1;
		bool bSensUnique = false;
		float ChausseeCm = 800.f;
		float SDebut = 0.f, SFin = 0.f;
	};

	/** Un groupe de voies : une arête dans un sens */
	struct FGroupe
	{
		int32 Arete = INDEX_NONE;
		bool bInverse = false;
		int32 NoeudDebut = INDEX_NONE, NoeudFin = INDEX_NONE;
		TArray<int32> Voies; // par rang depuis la droite
	};

	FVector2D Plan(const FVector& V) { return FVector2D(V.X, V.Y); }

	float Lacet(const FVector& D) { return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); }

	/** Abscisse du point de la ligne le plus proche de X (dans le plan) */
	float ProjeterS(const TArray<FVector>& P, const TArray<float>& S, const FVector& X, float* DistOut = nullptr)
	{
		float Meilleur = TNumericLimits<float>::Max();
		float SOut = 0.f;
		for (int32 I = 0; I + 1 < P.Num(); ++I)
		{
			const FVector2D A = Plan(P[I]), B = Plan(P[I + 1]), Q = Plan(X);
			const FVector2D AB = B - A;
			const float L2 = AB.SizeSquared();
			const float T = L2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(Q - A, AB) / L2, 0.f, 1.f) : 0.f;
			const float D = FVector2D::Distance(A + AB * T, Q);
			if (D < Meilleur)
			{
				Meilleur = D;
				SOut = FMath::Lerp(S[I], S[I + 1], T);
			}
		}
		if (DistOut)
		{
			*DistOut = Meilleur;
		}
		return SOut;
	}

	/** Point de la ligne à l'abscisse S (une boucle reprend au début au-delà de sa longueur) */
	FVector PointA(const FTroncon& T, float S)
	{
		if (T.bBoucle && T.L > 0.f)
		{
			S = FMath::Fmod(S, T.L);
			if (S < 0.f)
			{
				S += T.L;
			}
		}
		S = FMath::Clamp(S, 0.f, T.L);
		int32 I = Algo::UpperBound(T.S, S) - 1;
		I = FMath::Clamp(I, 0, T.P.Num() - 2);
		const float Seg = T.S[I + 1] - T.S[I];
		const float F = Seg > KINDA_SMALL_NUMBER ? (S - T.S[I]) / Seg : 0.f;
		return FMath::Lerp(T.P[I], T.P[I + 1], FMath::Clamp(F, 0.f, 1.f));
	}

	/** Les points de la ligne entre S0 et S1 (S1 > S0 ; au-delà de la longueur pour une boucle), bouts compris */
	void Extraire(const FTroncon& T, float S0, float S1, TArray<FVector>& Out)
	{
		Out.Reset();
		Out.Add(PointA(T, S0));
		const int32 Tours = T.bBoucle ? 2 : 1;
		for (int32 Tour = 0; Tour < Tours; ++Tour)
		{
			const float Base = Tour * T.L;
			for (int32 I = 0; I < T.P.Num(); ++I)
			{
				const float SI = Base + T.S[I];
				if (SI > S0 + 1.f && SI < S1 - 1.f)
				{
					Out.Add(T.P[I]);
				}
			}
		}
		Out.Add(PointA(T, S1));
	}

	/** Catmull-Rom centripète simple (uniforme) : repasse par les points, un point tous les Pas cm */
	void Lisser(const TArray<FVector>& In, float Pas, TArray<FVector>& Out)
	{
		Out.Reset();
		if (In.Num() < 2)
		{
			Out = In;
			return;
		}
		for (int32 I = 0; I + 1 < In.Num(); ++I)
		{
			const FVector P0 = In[FMath::Max(I - 1, 0)];
			const FVector P1 = In[I];
			const FVector P2 = In[I + 1];
			const FVector P3 = In[FMath::Min(I + 2, In.Num() - 1)];
			const float L = FVector::Dist(P1, P2);
			const int32 N = FMath::Max(1, FMath::CeilToInt(L / Pas));
			for (int32 K = 0; K < N; ++K)
			{
				const float T = static_cast<float>(K) / N;
				const float T2 = T * T, T3 = T2 * T;
				Out.Add(0.5f * ((2.f * P1) + (-P0 + P2) * T + (2.f * P0 - 5.f * P1 + 4.f * P2 - P3) * T2 + (-P0 + 3.f * P1 - 3.f * P2 + P3) * T3));
			}
		}
		Out.Add(In.Last());
	}

	FVector DirectionAu(const TArray<FVector>& P, int32 I)
	{
		const int32 A = FMath::Max(I - 1, 0);
		const int32 B = FMath::Min(I + 1, P.Num() - 1);
		FVector D = P[B] - P[A];
		D.Z = 0.f;
		return D.GetSafeNormal();
	}

	/** Décale la ligne de D cm vers la droite du sens de marche (dans le plan ; la hauteur reste) */
	void Decaler(const TArray<FVector>& In, float D, TArray<FVector>& Out)
	{
		// points doublés retirés d'abord (fiche TC1, 06/12 : le giratoire des noeuds 126-128 a un point en double au sommet de
		// l'arête 101 ; chaque copie prenait la direction d'un seul côté, la voie intérieure revenait sur elle-même : lacet +283°)
		TArray<FVector> P;
		P.Reserve(In.Num());
		for (const FVector& Q : In)
		{
			if (P.Num() == 0 || FVector::DistSquared2D(Q, P.Last()) > 1.f)
			{
				P.Add(Q);
			}
		}
		Out.SetNum(P.Num());
		for (int32 I = 0; I < P.Num(); ++I)
		{
			const FVector Dir = DirectionAu(P, I);
			const FVector Droite(-Dir.Y, Dir.X, 0.f);
			Out[I] = P[I] + Droite * D;
		}
	}

	/** Coupe A cm au début et B cm à la fin de la ligne */
	void Couper(TArray<FVector>& P, float A, float B)
	{
		auto CouperDebut = [](TArray<FVector>& Q, float Longueur)
		{
			while (Longueur > 0.f && Q.Num() >= 2)
			{
				const float Seg = FVector::Dist(Q[0], Q[1]);
				if (Seg > Longueur)
				{
					Q[0] = FMath::Lerp(Q[0], Q[1], Longueur / Seg);
					return;
				}
				Longueur -= Seg;
				Q.RemoveAt(0);
			}
		};
		CouperDebut(P, A);
		Algo::Reverse(P);
		CouperDebut(P, B);
		Algo::Reverse(P);
	}

	float LongueurLigne(const TArray<FVector>& P)
	{
		float L = 0.f;
		for (int32 I = 0; I + 1 < P.Num(); ++I)
		{
			L += FVector::Dist(P[I], P[I + 1]);
		}
		return L;
	}

	/** Courbe de Bézier de P0 (sens T0) à P1 (sens T1), 10 points */
	// 25/12 (ville D) : au-delà, le raccord devient une épingle (quai du pont Est de l'île, 134°) que la voiture finit en reculant ; avant : 150
	constexpr float VirageMax = 125.f;

	void Bezier(const FVector& P0, const FVector& T0, const FVector& P1, const FVector& T1, TArray<FVector>& Out)
	{
		const float D = FVector::Dist2D(P0, P1);
		const FVector C1 = P0 + T0 * D * 0.4f;
		const FVector C2 = P1 - T1 * D * 0.4f;
		constexpr int32 N = 10;
		Out.Reset();
		for (int32 K = 0; K <= N; ++K)
		{
			const float T = static_cast<float>(K) / N;
			const float U = 1.f - T;
			FVector Q = U * U * U * P0 + 3.f * U * U * T * C1 + 3.f * U * T * T * C2 + T * T * T * P1;
			Q.Z = FMath::Lerp(P0.Z, P1.Z, T);
			Out.Add(Q);
		}
	}

	bool SegmentsSeCoupent(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D)
	{
		auto Cote = [](const FVector2D& P, const FVector2D& Q, const FVector2D& R) { return FVector2D::CrossProduct(Q - P, R - P); };
		const float D1 = Cote(C, D, A), D2 = Cote(C, D, B), D3 = Cote(A, B, C), D4 = Cote(A, B, D);
		return ((D1 > 0.f) != (D2 > 0.f)) && ((D3 > 0.f) != (D4 > 0.f));
	}

	bool LignesSeCoupent(const TArray<FVector>& A, const TArray<FVector>& B)
	{
		// les bouts sont exclus (deux raccords qui partent de la même voie se touchent au départ sans se gêner)
		for (int32 I = 0; I + 1 < A.Num(); ++I)
		{
			for (int32 J = 0; J + 1 < B.Num(); ++J)
			{
				if (SegmentsSeCoupent(Plan(A[I]), Plan(A[I + 1]), Plan(B[J]), Plan(B[J + 1])))
				{
					return true;
				}
			}
		}
		return false;
	}

	float DistancePointSegment(const FVector2D& P, const FVector2D& A, const FVector2D& B)
	{
		const FVector2D AB = B - A;
		const double L2 = AB.SizeSquared();
		const double T = L2 > 1e-6 ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / L2, 0.0, 1.0) : 0.0;
		return static_cast<float>(FVector2D::Distance(A + AB * T, P));
	}

	/** Le plus petit écart entre deux lignes (dans le plan, entre leurs segments) */
	float EcartLignes(const TArray<FVector>& A, const TArray<FVector>& B)
	{
		float M = TNumericLimits<float>::Max();
		for (int32 I = 0; I + 1 < A.Num(); ++I)
		{
			for (int32 J = 0; J + 1 < B.Num(); ++J)
			{
				const FVector2D A0 = Plan(A[I]), A1 = Plan(A[I + 1]), B0 = Plan(B[J]), B1 = Plan(B[J + 1]);
				M = FMath::Min(M, FMath::Min(FMath::Min(DistancePointSegment(A0, B0, B1), DistancePointSegment(A1, B0, B1)),
					FMath::Min(DistancePointSegment(B0, A0, A1), DistancePointSegment(B1, A0, A1))));
			}
		}
		return M;
	}
}

void FHotPointCirculationReseau::Echantillonner(FHotPointCircVoie& V)
{
	using namespace HotPointCircReseauCalc;
	const int32 N = V.Points.Num();
	V.S.SetNum(N);
	V.Rayon.SetNum(N);
	float Cumul = 0.f;
	for (int32 I = 0; I < N; ++I)
	{
		if (I > 0)
		{
			Cumul += FVector::Dist(V.Points[I - 1], V.Points[I]);
		}
		V.S[I] = Cumul;
	}
	V.Longueur = Cumul;
	for (int32 I = 0; I < N; ++I)
	{
		if (I == 0 || I == N - 1)
		{
			V.Rayon[I] = RayonDroit;
			continue;
		}
		// rayon du cercle par trois points (pris à ~5 m de part et d'autre pour lisser)
		const int32 A = FMath::Max(0, I - 2), B = FMath::Min(N - 1, I + 2);
		const FVector2D P = Plan(V.Points[A]), Q = Plan(V.Points[I]), R = Plan(V.Points[B]);
		const float Ab = FVector2D::Distance(P, Q), Bc = FVector2D::Distance(Q, R), Ca = FVector2D::Distance(R, P);
		const float Aire2 = FMath::Abs(FVector2D::CrossProduct(Q - P, R - P));
		V.Rayon[I] = Aire2 > 1.f ? (Ab * Bc * Ca) / (2.f * Aire2) : RayonDroit;
	}
	if (N >= 3)
	{
		V.Rayon[0] = V.Rayon[1];
		V.Rayon[N - 1] = V.Rayon[N - 2];
	}
}

bool FHotPointCirculationReseau::ConstruireDepuisDossier(const FString& DossierData, const FHotPointCircDonnees& Donnees, FString& Erreur)
{
	FString Json;
	const FString CheminGraphe = DossierData / TEXT("VilleNeuve/Graphe_VilleNeuve.json");
	if (!FFileHelper::LoadFileToString(Json, *CheminGraphe))
	{
		Erreur = FString::Printf(TEXT("plan des routes absent : %s"), *CheminGraphe);
		return false;
	}
	TArray<FVector> Feux;
	TArray<float> Lacets;
	TArray<TMap<FString, FString>> Lignes;
	FString ErreurMobilier;
	if (HotPointCircCsv::Lire(DossierData / TEXT("VilleNeuve/Mobilier_VilleNeuve.csv"), Lignes, ErreurMobilier))
	{
		for (const TMap<FString, FString>& L : Lignes)
		{
			if (HotPointCircCsv::Champ(L, TEXT("type")) == TEXT("FEU"))
			{
				Feux.Add(FVector(HotPointCircCsv::Nombre(L, TEXT("x_m"), 0.f), HotPointCircCsv::Nombre(L, TEXT("y_m"), 0.f),
					HotPointCircCsv::Nombre(L, TEXT("z_m"), 0.f)) * 100.f);
				Lacets.Add(HotPointCircCsv::Nombre(L, TEXT("lacet_deg"), 0.f));
			}
		}
	}
	const bool bOk = Construire(Json, Donnees, Feux, Erreur);
	FeuxLieux = Feux;
	FeuxLacets = Lacets;
	return bOk;
}

bool FHotPointCirculationReseau::Construire(const FString& Json, const FHotPointCircDonnees& Donnees, const TArray<FVector>& Feux, FString& Erreur)
{
	using namespace HotPointCircReseauCalc;
	Voies.Reset();
	Carrefours.Reset();
	NomsTypes.Reset();
	VoiesApparition.Reset();
	Grille.Reset();
	PoidsTotal = 0.f;
	NbNoeuds = NbAretesRoulables = NbVoiesSansSuite = 0;

	TSharedPtr<FJsonObject> Racine;
	const TSharedRef<TJsonReader<TCHAR>> Lecteur = TJsonReaderFactory<TCHAR>::Create(Json);
	if (!FJsonSerializer::Deserialize(Lecteur, Racine) || !Racine.IsValid())
	{
		Erreur = TEXT("Graphe_VilleNeuve.json illisible");
		return false;
	}

	// ---- noeuds, tronçons, arêtes
	TArray<FVector> Noeuds;
	for (const TSharedPtr<FJsonValue>& V : Racine->GetArrayField(TEXT("noeuds")))
	{
		const TSharedPtr<FJsonObject>& O = V->AsObject();
		const int32 Id = static_cast<int32>(O->GetNumberField(TEXT("id")));
		if (Noeuds.Num() <= Id)
		{
			Noeuds.SetNum(Id + 1);
		}
		Noeuds[Id] = FVector(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("y")), O->GetNumberField(TEXT("z"))) * 100.0;
	}
	NbNoeuds = Noeuds.Num();
	TArray<FTroncon> Troncons;
	TMap<FName, int32> TronconParNom;
	for (const TSharedPtr<FJsonValue>& V : Racine->GetArrayField(TEXT("troncons")))
	{
		const TSharedPtr<FJsonObject>& O = V->AsObject();
		FTroncon T;
		T.Nom = FName(*O->GetStringField(TEXT("nom")));
		T.Type = FName(*O->GetStringField(TEXT("type")));
		T.bBoucle = O->GetBoolField(TEXT("boucle"));
		for (const TSharedPtr<FJsonValue>& PV : O->GetArrayField(TEXT("points")))
		{
			const TArray<TSharedPtr<FJsonValue>>& C = PV->AsArray();
			if (C.Num() >= 3)
			{
				T.P.Add(FVector(C[0]->AsNumber(), C[1]->AsNumber(), C[2]->AsNumber()) * 100.0);
			}
		}
		if (T.bBoucle && T.P.Num() >= 2 && FVector::Dist(T.P[0], T.P.Last()) > 1.f)
		{
			T.P.Add(T.P[0]);
		}
		T.S.SetNum(T.P.Num());
		float Cumul = 0.f;
		for (int32 I = 0; I < T.P.Num(); ++I)
		{
			if (I > 0)
			{
				Cumul += FVector::Dist2D(T.P[I - 1], T.P[I]);
			}
			T.S[I] = Cumul;
		}
		T.L = Cumul;
		if (T.P.Num() >= 2)
		{
			TronconParNom.Add(T.Nom, Troncons.Num());
			Troncons.Add(MoveTemp(T));
		}
	}
	TArray<FArete> Aretes;
	for (const TSharedPtr<FJsonValue>& V : Racine->GetArrayField(TEXT("aretes")))
	{
		const TSharedPtr<FJsonObject>& O = V->AsObject();
		FArete A;
		A.De = static_cast<int32>(O->GetNumberField(TEXT("de")));
		A.A = static_cast<int32>(O->GetNumberField(TEXT("a")));
		const int32* T = TronconParNom.Find(FName(*O->GetStringField(TEXT("troncon"))));
		A.Troncon = T ? *T : INDEX_NONE;
		A.Type = FName(*O->GetStringField(TEXT("type")));
		A.Voies = FMath::Max(1, static_cast<int32>(O->GetNumberField(TEXT("voies_par_sens"))));
		A.bSensUnique = O->GetBoolField(TEXT("sens_unique"));
		A.ChausseeCm = static_cast<float>(O->GetNumberField(TEXT("chaussee"))) * 100.f;
		Aretes.Add(A);
	}
	if (Noeuds.Num() == 0 || Aretes.Num() == 0)
	{
		Erreur = TEXT("Graphe_VilleNeuve.json : ni noeud ni arête");
		return false;
	}

	// ---- degré des noeuds, largeur de chaussée la plus grande, et le recul de la ligne d'arrêt
	TArray<int32> Degre;
	Degre.SetNumZeroed(Noeuds.Num());
	TArray<float> ChausseeMax;
	ChausseeMax.SetNumZeroed(Noeuds.Num());
	for (const FArete& A : Aretes)
	{
		if (!Noeuds.IsValidIndex(A.De) || !Noeuds.IsValidIndex(A.A))
		{
			continue;
		}
		++Degre[A.De];
		++Degre[A.A];
		ChausseeMax[A.De] = FMath::Max(ChausseeMax[A.De], A.ChausseeCm);
		ChausseeMax[A.A] = FMath::Max(ChausseeMax[A.A], A.ChausseeCm);
	}
	const float MargeArret = Donnees.Valeur(TEXT("carrefour_marge_m"), 1.5f) * 100.f;
	const float RayonFeu = Donnees.Valeur(TEXT("feu_rayon_m"), 14.f) * 100.f;

	// ---- les lignes du milieu de chaque arête roulable (dans le sens des tronçons) ; les giratoires tournent à gauche (conduite à droite)
	struct FAreteCalc
	{
		TArray<FVector> Milieu;  // lissée, dans le sens de marche « avant »
		int32 NoeudDebut = INDEX_NONE, NoeudFin = INDEX_NONE;
		bool bRoulable = false;
		const FHotPointCircTypeRoute* Type = nullptr;
	};
	TArray<FAreteCalc> Calc;
	Calc.SetNum(Aretes.Num());
	TMap<int32, bool> BoucleInverse; // tronçon -> parcourir à l'envers
	for (int32 E = 0; E < Aretes.Num(); ++E)
	{
		const FArete& A = Aretes[E];
		FAreteCalc& C = Calc[E];
		C.Type = Donnees.TypeRoute(A.Type);
		if (!C.Type || !C.Type->bCirculation || A.Troncon == INDEX_NONE || !Noeuds.IsValidIndex(A.De) || !Noeuds.IsValidIndex(A.A))
		{
			continue;
		}
		const FTroncon& T = Troncons[A.Troncon];
		float S0 = ProjeterS(T.P, T.S, Noeuds[A.De]);
		float S1 = ProjeterS(T.P, T.S, Noeuds[A.A]);
		int32 NDebut = A.De, NFin = A.A;
		if (T.bBoucle)
		{
			if (A.De == A.A)
			{
				S1 = S0 + T.L;
			}
			else if (S1 <= S0 + 1.f)
			{
				S1 += T.L;
			}
		}
		else if (S1 < S0)
		{
			Swap(S0, S1);
			Swap(NDebut, NFin);
		}
		if (S1 - S0 < 200.f)
		{
			continue;
		}
		TArray<FVector> Brut, Lisse;
		Extraire(T, S0, S1, Brut);
		// un carrefour du plan peut être jusqu'à ~25 m du bout de son tronçon (arrivée en T sur le bord d'une large route, points
		// fusionnés) : la ligne est prolongée jusqu'au noeud, pour que la ligne d'arrêt soit mesurée depuis le centre du carrefour
		{
			const FVector& ND = Noeuds[NDebut];
			const FVector& NF = Noeuds[NFin];
			// seulement dans le prolongement de la ligne (fiche TC1, 06/12) : une route qui passe à côté de son noeud (la corniche au
			// noeud 6, à 16-20 m sur le côté) n'est pas tordue vers lui, sinon ses voies se croisent avec celles de l'arête suivante
			auto Prolonge = [](const FVector& N, const FVector& Bout, const FVector& Avant)
			{
				const FVector2D Vers = FVector2D(N - Bout).GetSafeNormal();
				const FVector2D Ligne = FVector2D(Bout - Avant).GetSafeNormal();
				return FVector2D::Distance(FVector2D(N), FVector2D(Bout)) > 100.f && (Ligne.IsNearlyZero() || FVector2D::DotProduct(Vers, Ligne) > 0.7f);
			};
			if (Prolonge(ND, Brut[0], Brut.Num() > 1 ? Brut[1] : Brut[0]))
			{
				Brut.Insert(FVector(ND.X, ND.Y, Brut[0].Z), 0);
			}
			if (Prolonge(NF, Brut.Last(), Brut.Num() > 1 ? Brut[Brut.Num() - 2] : Brut.Last()))
			{
				Brut.Add(FVector(NF.X, NF.Y, Brut.Last().Z));
			}
		}
		Lisser(Brut, PasVoieCm, Lisse);
		bool bInverse = false;
		if (A.bSensUnique && T.bBoucle)
		{
			// sens de l'anneau : à gauche (sens inverse des aiguilles d'une montre vu du dessus, nord en haut, est à droite)
			if (const bool* Deja = BoucleInverse.Find(A.Troncon))
			{
				bInverse = *Deja;
			}
			else
			{
				double Aire = 0.0;
				for (int32 I = 0; I + 1 < T.P.Num(); ++I)
				{
					// x = est (Y d'Unreal), y = nord (X d'Unreal)
					Aire += T.P[I].Y * T.P[I + 1].X - T.P[I + 1].Y * T.P[I].X;
				}
				bInverse = Aire < 0.0;
				BoucleInverse.Add(A.Troncon, bInverse);
			}
		}
		if (bInverse)
		{
			Algo::Reverse(Lisse);
			Swap(NDebut, NFin);
		}
		C.Milieu = MoveTemp(Lisse);
		C.NoeudDebut = NDebut;
		C.NoeudFin = NFin;
		C.bRoulable = C.Milieu.Num() >= 2;
		if (C.bRoulable)
		{
			++NbAretesRoulables;
		}
	}

	// recul de la ligne d'arrêt, pour chaque bout d'arête : là où sa chaussée se sépare de celles des autres routes du noeud.
	// Route qui croise (angle >= 90°) : la demi-chaussée de l'autre ; route en biais (bretelle, Y, angle < 90°) : (demi-chaussée de
	// l'une + de l'autre) / sin(angle) (le point de la route à cette distance est hors de l'autre chaussée) ; + la marge ; 80 m au plus.
	// Raccord de deux tronçons dans le prolongement : 0 s'ils sont pareils, sinon 6 m de transition.
	TArray<float> ReculDe, ReculA;
	ReculDe.SetNumZeroed(Aretes.Num());
	ReculA.SetNumZeroed(Aretes.Num());
	{
		// le sens de chaque arête en partant de son noeud N (d'après son tronçon, 10 m vers l'intérieur)
		auto Partant = [&](int32 E, int32 N) -> FVector
		{
			const FArete& A = Aretes[E];
			if (A.Troncon == INDEX_NONE)
			{
				return FVector::ZeroVector;
			}
			const FTroncon& T = Troncons[A.Troncon];
			const float S0 = ProjeterS(T.P, T.S, Noeuds[A.De]);
			float S1 = ProjeterS(T.P, T.S, Noeuds[A.A]);
			if (T.bBoucle && (A.De == A.A || S1 <= S0 + 1.f))
			{
				S1 = A.De == A.A ? S0 + T.L : S1 + T.L;
			}
			const float Sens = S1 >= S0 ? 1.f : -1.f;
			const float SN = N == A.De ? S0 : S1;
			const float Pas = FMath::Min(1000.f, FMath::Abs(S1 - S0) * 0.5f) * (N == A.De ? Sens : -Sens);
			return (PointA(T, SN + Pas) - Noeuds[N]).GetSafeNormal2D();
		};
		TArray<TArray<int32>> AretesDuNoeud;
		AretesDuNoeud.SetNum(Noeuds.Num());
		for (int32 E = 0; E < Aretes.Num(); ++E)
		{
			if (Noeuds.IsValidIndex(Aretes[E].De) && Noeuds.IsValidIndex(Aretes[E].A))
			{
				AretesDuNoeud[Aretes[E].De].Add(E);
				if (Aretes[E].A != Aretes[E].De)
				{
					AretesDuNoeud[Aretes[E].A].Add(E);
				}
			}
		}
		for (int32 N = 0; N < Noeuds.Num(); ++N)
		{
			const TArray<int32>& Ici = AretesDuNoeud[N];
			if (Ici.Num() < 2)
			{
				continue;
			}
			TArray<FVector> Dirs;
			for (int32 E : Ici)
			{
				Dirs.Add(Partant(E, N));
			}
			bool bAligne = false;
			if (Degre[N] == 2 && Ici.Num() == 2)
			{
				bAligne = Dirs[0].IsNearlyZero() || Dirs[1].IsNearlyZero() || FVector::DotProduct(Dirs[0], Dirs[1]) < -0.906f;
			}
			for (int32 I = 0; I < Ici.Num(); ++I)
			{
				const FArete& EI = Aretes[Ici[I]];
				float R = 0.f;
				if (bAligne)
				{
					const FArete& Autre = Aretes[Ici[1 - I]];
					const bool bPareils = EI.Type == Autre.Type && EI.Voies == Autre.Voies && EI.bSensUnique == Autre.bSensUnique;
					R = bPareils ? 0.f : 600.f;
				}
				else
				{
					for (int32 J = 0; J < Ici.Num(); ++J)
					{
						if (J == I)
						{
							continue;
						}
						const FArete& EJ = Aretes[Ici[J]];
						const float Cos = FMath::Clamp(static_cast<float>(FVector::DotProduct(Dirs[I], Dirs[J])), -1.f, 1.f);
						const float Angle = FMath::RadiansToDegrees(FMath::Acos(Cos));
						// recul pour que le bord de I sorte de la chaussée de J : (demi-chaussée de J) / sin + (demi-chaussée de I) / tan
						// (fiche TC1, 06/12 : l'ancienne somme des deux / sin sautait de 50 % juste sous 90° ; à 87° le port avait 25 m
						// au lieu de 17, l'arête 13-50 devenait intérieure et la grappe avait des raccords de 93 à 148 m : 9 bloquées)
						const float Rad = FMath::DegreesToRadians(FMath::Max(Angle, 8.f));
						const float Besoin = Angle >= 90.f ? EJ.ChausseeCm * 0.5f
							: EJ.ChausseeCm * 0.5f / FMath::Sin(Rad) + EI.ChausseeCm * 0.5f / FMath::Tan(Rad);
						R = FMath::Max(R, Besoin);
					}
					R = FMath::Min(R + MargeArret, 8000.f);
				}
				if (EI.De == N)
				{
					ReculDe[Ici[I]] = R;
				}
				if (EI.A == N)
				{
					ReculA[Ici[I]] = R;
				}
			}
		}
	}

	// ---- grappes : deux carrefours reliés par une arête trop courte pour qu'une voiture s'y arrête (moins de 12 m une fois les lignes
	// d'arrêt reculées) n'en font qu'un (l'arête devient intérieure : ses raccords vont d'un bout à l'autre) ; jamais l'anneau d'un giratoire
	TArray<int32> Parent;
	Parent.SetNum(Noeuds.Num());
	for (int32 N = 0; N < Noeuds.Num(); ++N)
	{
		Parent[N] = N;
	}
	auto Chef = [&Parent](int32 N)
	{
		while (Parent[N] != N)
		{
			Parent[N] = Parent[Parent[N]];
			N = Parent[N];
		}
		return N;
	};
	TArray<bool> Interieure;
	Interieure.SetNumZeroed(Aretes.Num());
	for (int32 E = 0; E < Aretes.Num(); ++E)
	{
		const FArete& A = Aretes[E];
		if (!Calc[E].bRoulable || A.De == A.A || A.Type == TEXT("GIRATOIRE"))
		{
			continue;
		}
		const float Utile = LongueurLigne(Calc[E].Milieu) - ReculDe[E] - ReculA[E];
		if (Utile < 1200.f)
		{
			Interieure[E] = true;
			const int32 RA = Chef(A.De), RB = Chef(A.A);
			if (RA != RB)
			{
				Parent[RA] = RB;
			}
		}
	}
	// une arête courte (moins de 80 m) dont les deux bouts sont dans la même grappe est aussi intérieure : pas de voie au milieu d'un
	// carrefour (elle serait croisée par les raccords de la grappe : interblocage)
	for (int32 E = 0; E < Aretes.Num(); ++E)
	{
		const FArete& A = Aretes[E];
		if (!Interieure[E] && Calc[E].bRoulable && A.De != A.A && A.Type != TEXT("GIRATOIRE") && Chef(A.De) == Chef(A.A)
			&& LongueurLigne(Calc[E].Milieu) < 8000.f)
		{
			Interieure[E] = true;
		}
	}
	TArray<TArray<int32>> Membres;
	Membres.SetNum(Noeuds.Num());
	TArray<int32> DegreGrappe;
	DegreGrappe.SetNumZeroed(Noeuds.Num());
	for (int32 N = 0; N < Noeuds.Num(); ++N)
	{
		Membres[Chef(N)].Add(N);
		DegreGrappe[Chef(N)] += Degre[N];
	}
	for (int32 E = 0; E < Aretes.Num(); ++E)
	{
		if (Interieure[E])
		{
			DegreGrappe[Chef(Aretes[E].De)] -= 2;
		}
	}

	// ---- les voies : pour chaque arête roulable, N voies dans chaque sens permis
	TArray<FGroupe> Groupes;
	for (int32 E = 0; E < Aretes.Num(); ++E)
	{
		const FAreteCalc& C = Calc[E];
		if (!C.bRoulable || Interieure[E])
		{
			continue;
		}
		const FArete& A = Aretes[E];
		const FHotPointCircTypeRoute& Type = *C.Type;
		int32 IndexType = NomsTypes.Find(Type.Nom);
		if (IndexType == INDEX_NONE)
		{
			IndexType = NomsTypes.Add(Type.Nom);
		}
		const float W = Type.LargeurVoieM * 100.f;
		const float Mediane = Type.TerrePleinM * 100.f;
		const int32 N = A.Voies;
		const float LongueurMilieu = LongueurLigne(C.Milieu);
		for (int32 Sens = 0; Sens < (A.bSensUnique ? 1 : 2); ++Sens)
		{
			FGroupe G;
			G.Arete = E;
			G.bInverse = Sens == 1;
			G.NoeudDebut = G.bInverse ? C.NoeudFin : C.NoeudDebut;
			G.NoeudFin = G.bInverse ? C.NoeudDebut : C.NoeudFin;
			TArray<FVector> Milieu = C.Milieu;
			if (G.bInverse)
			{
				Algo::Reverse(Milieu);
			}
			const float ReculDebut = G.NoeudDebut == A.De ? ReculDe[E] : ReculA[E];
			const float ReculFin = G.NoeudFin == A.A ? ReculA[E] : ReculDe[E];
			const float CoupeDebut = FMath::Min(ReculDebut, LongueurMilieu * 0.45f);
			const float CoupeFin = FMath::Min(ReculFin, LongueurMilieu * 0.45f);
			TArray<FHotPointCircVoie> Nouvelles;
			for (int32 Rang = 0; Rang < N; ++Rang)
			{
				const float Decalage = A.bSensUnique ? (N * 0.5f - 0.5f - Rang) * W : Mediane * 0.5f + (N - 0.5f - Rang) * W;
				FHotPointCircVoie V;
				Decaler(Milieu, Decalage, V.Points);
				// recul au même angle sur chaque voie (fiche TC1, 06/12) : sur une courbe la voie intérieure est plus courte que le
				// milieu ; la même longueur coupée partout la réduisait à 3,6 m (giratoire 127-126) et mettait les lignes d'arrêt de biais
				const float Echelle = LongueurMilieu > 1.f ? LongueurLigne(V.Points) / LongueurMilieu : 1.f;
				Couper(V.Points, CoupeDebut * Echelle, CoupeFin * Echelle);
				if (V.Points.Num() < 2)
				{
					break;
				}
				V.Arete = E;
				V.NoeudDebut = G.NoeudDebut;
				V.NoeudFin = G.NoeudFin;
				V.Rang = Rang;
				V.NbVoiesSens = N;
				V.Largeur = W;
				V.TypeRoute = IndexType;
				V.VitesseMax = Type.VitesseKmh / 0.036f;
				V.Surface = Donnees.IndexSurface(Type.Surface);
				Echantillonner(V);
				if (V.Longueur < 100.f)
				{
					break;
				}
				V.PoidsApparition = Type.PoidsApparition * V.Longueur;
				Nouvelles.Add(MoveTemp(V));
			}
			// une voie trop courte : le groupe entier est laissé (pas de voie isolée)
			if (Nouvelles.Num() == N)
			{
				for (FHotPointCircVoie& V : Nouvelles)
				{
					G.Voies.Add(Voies.Add(MoveTemp(V)));
				}
				Groupes.Add(G);
			}
		}
	}
	// voisines (même sens) et voie d'en face
	for (const FGroupe& G : Groupes)
	{
		for (int32 R = 0; R < G.Voies.Num(); ++R)
		{
			Voies[G.Voies[R]].VoisineDroite = R > 0 ? G.Voies[R - 1] : INDEX_NONE;
			Voies[G.Voies[R]].VoisineGauche = R + 1 < G.Voies.Num() ? G.Voies[R + 1] : INDEX_NONE;
		}
		for (const FGroupe& H : Groupes)
		{
			if (H.Arete == G.Arete && H.bInverse != G.bInverse && H.Voies.Num() > 0)
			{
				for (int32 Idx : G.Voies)
				{
					Voies[Idx].EnFace = H.Voies.Last();
				}
			}
		}
	}

	// ---- carrefours et raccords
	TMap<int32, int32> CarrefourDuNoeud;
	TArray<TArray<int32>> Entrants, Sortants; // groupes par noeud
	Entrants.SetNum(Noeuds.Num());
	Sortants.SetNum(Noeuds.Num());
	for (int32 G = 0; G < Groupes.Num(); ++G)
	{
		Entrants[Chef(Groupes[G].NoeudFin)].Add(G);
		Sortants[Chef(Groupes[G].NoeudDebut)].Add(G);
	}
	auto FinVoie = [this](int32 Idx, FVector& P, FVector& D)
	{
		const FHotPointCircVoie& V = Voies[Idx];
		P = V.Points.Last();
		D = HotPointCircReseauCalc::DirectionAu(V.Points, V.Points.Num() - 1);
	};
	auto DebutVoie = [this](int32 Idx, FVector& P, FVector& D)
	{
		const FHotPointCircVoie& V = Voies[Idx];
		P = V.Points[0];
		D = HotPointCircReseauCalc::DirectionAu(V.Points, 0);
	};
	const int32 NbVoiesRoutes = Voies.Num();
	for (int32 N = 0; N < Noeuds.Num(); ++N)
	{
		if (Entrants[N].Num() == 0 || Sortants[N].Num() == 0)
		{
			continue;
		}
		const bool bCarrefour = DegreGrappe[N] >= 3;
		int32 IndexCarrefour = INDEX_NONE;
		if (bCarrefour)
		{
			FHotPointCircCarrefour K;
			K.Noeud = N;
			K.Centre = FVector::ZeroVector;
			for (int32 M : Membres[N])
			{
				K.Centre += Noeuds[M] / static_cast<double>(Membres[N].Num());
				for (const FVector& F : Feux)
				{
					if (FVector::Dist2D(F, Noeuds[M]) < ChausseeMax[M] * 0.5f + RayonFeu)
					{
						K.bFeux = true;
					}
				}
			}
			IndexCarrefour = Carrefours.Add(K);
			CarrefourDuNoeud.Add(N, IndexCarrefour);
		}
		// phases : deux au plus, comme la plupart des carrefours à feux (l'axe de la route la plus large, puis l'axe en travers) : chaque
		// approche va à l'axe dont son sens est le plus proche (à 45° près, sens opposés confondus) ; cycle de 60 s
		if (bCarrefour && Carrefours[IndexCarrefour].bFeux)
		{
			TArray<int32> Ordre = Entrants[N];
			Ordre.Sort([&](int32 A, int32 B) { return Aretes[Groupes[A].Arete].ChausseeCm > Aretes[Groupes[B].Arete].ChausseeCm; });
			TMap<int32, int32> PhaseDuGroupe;
			FVector P0, D0;
			FinVoie(Groupes[Ordre[0]].Voies[0], P0, D0);
			const float Axe = Lacet(D0);
			int32 Phases = 1;
			for (int32 G : Ordre)
			{
				FVector P, D;
				FinVoie(Groupes[G].Voies[0], P, D);
				float Rel = FRotator::NormalizeAxis(Lacet(D) - Axe);
				if (Rel > 90.f)
				{
					Rel -= 180.f;
				}
				else if (Rel < -90.f)
				{
					Rel += 180.f;
				}
				const int32 Phase = FMath::Abs(Rel) < 45.f ? 0 : 1;
				Phases = FMath::Max(Phases, Phase + 1);
				PhaseDuGroupe.Add(G, Phase);
			}
			Carrefours[IndexCarrefour].NbPhases = Phases;
			for (const TPair<int32, int32>& Paire : PhaseDuGroupe)
			{
				for (int32 Idx : Groupes[Paire.Key].Voies)
				{
					Voies[Idx].Phase = Paire.Value;
				}
			}
		}
		for (int32 GE : Entrants[N])
		{
			for (int32 Idx : Groupes[GE].Voies)
			{
				Voies[Idx].Carrefour = IndexCarrefour;
			}
		}
		const int32 PremierRaccord = Voies.Num();
		// relie la voie entrante VIn à la voie sortante VOut : directement si elles se touchent, sinon par un raccord
		auto Relier = [&](int32 VIn, int32 VOut, int32 Virage, int32 NOut, bool bDemiTour)
		{
			FVector A, Da, B, Db;
			FinVoie(VIn, A, Da);
			DebutVoie(VOut, B, Db);
			if (!bDemiTour && FVector::Dist(A, B) < 20.f)
			{
				Voies[VIn].Suivantes.AddUnique(VOut);
				Voies[VOut].Precedentes.AddUnique(VIn);
				return;
			}
			FHotPointCircVoie R;
			if (bDemiTour)
			{
				// demi-tour en bout de route (la route continue en piste ou en ruelle) : boucle de ~8 m
				const float D = FMath::Max(800.f, FVector::Dist2D(A, B));
				TArray<FVector> Q;
				Q.Add(A);
				Q.Add(A + Da * D * 0.6f);
				Q.Add(B - Db * D * 0.6f);
				Q.Add(B);
				Lisser(Q, 150.f, R.Points);
			}
			else
			{
				Bezier(A, Da, B, Db, R.Points);
			}
			R.bRaccord = true;
			R.Virage = Virage;
			R.Carrefour = IndexCarrefour;
			R.NoeudDebut = R.NoeudFin = N;
			R.Phase = Voies[VIn].Phase;
			R.Largeur = Voies[VIn].Largeur;
			R.TypeRoute = Voies[VIn].TypeRoute;
			R.Surface = Voies[VIn].Surface;
			R.VitesseMax = FMath::Min(Voies[VIn].VitesseMax, Voies[VOut].VitesseMax);
			R.Rang = Voies[VOut].Rang;
			R.NbVoiesSens = NOut;
			Echantillonner(R);
			R.Suivantes.Add(VOut);
			R.Precedentes.Add(VIn);
			const int32 IdxR = Voies.Add(MoveTemp(R));
			Voies[VIn].Suivantes.Add(IdxR);
			Voies[VOut].Precedentes.Add(IdxR);
		};
		for (int32 GE : Entrants[N])
		{
			const FGroupe& In = Groupes[GE];
			const int32 NIn = In.Voies.Num();
			int32 Meilleure = INDEX_NONE; // la sortie la plus droite devant (secours des voies restées sans suite)
			float MeilleurTheta = 1000.f;
			int32 DemiTour = INDEX_NONE;
			for (int32 GS : Sortants[N])
			{
				const FGroupe& Out = Groupes[GS];
				if (In.Arete == Out.Arete && In.bInverse != Out.bInverse)
				{
					DemiTour = GS;
					continue; // pas de demi-tour, sauf en bout de route (plus bas)
				}
				FVector PIn, DIn, POut, DOut;
				FinVoie(In.Voies[0], PIn, DIn);
				DebutVoie(Out.Voies[0], POut, DOut);
				const float Theta = FRotator::NormalizeAxis(Lacet(DOut) - Lacet(DIn));
				if (FMath::Abs(Theta) > VirageMax)
				{
					continue;
				}
				if (FMath::Abs(Theta) < MeilleurTheta)
				{
					MeilleurTheta = FMath::Abs(Theta);
					Meilleure = GS;
				}
				const int32 NOut = Out.Voies.Num();
				// la suite du même tronçon (anneau d'un giratoire, rue en boucle) est « tout droit », même si elle tourne
				const bool bMemeRoute = Aretes[In.Arete].Troncon != INDEX_NONE && Aretes[In.Arete].Troncon == Aretes[Out.Arete].Troncon;
				int32 Virage = 0;
				if (!bMemeRoute && bCarrefour && Theta > 35.f)
				{
					Virage = 1;
				}
				else if (!bMemeRoute && bCarrefour && Theta < -35.f)
				{
					Virage = -1;
				}
				const bool bAnneau = Aretes[In.Arete].Type == TEXT("GIRATOIRE");
				if (Virage == 0)
				{
					for (int32 R = 0; R < NIn; ++R)
					{
						Relier(In.Voies[R], Out.Voies[FMath::Min(R, NOut - 1)], 0, NOut, false);
					}
				}
				else if (Virage == 1)
				{
					// à droite depuis la voie de droite ; dans un giratoire, depuis chaque voie (on ne change pas de voie sur l'anneau)
					for (int32 R = 0; R < (bAnneau ? NIn : 1); ++R)
					{
						Relier(In.Voies[R], Out.Voies[0], 1, NOut, false);
					}
				}
				else
				{
					Relier(In.Voies[NIn - 1], Out.Voies[NOut - 1], -1, NOut, false);
				}
			}
			// les voies restées sans suite (par exemple la voie du milieu quand il n'y a ni tout droit ni autre choix) : vers la sortie la
			// plus droite devant ; en bout de route : demi-tour
			for (int32 R = 0; R < NIn; ++R)
			{
				const int32 VIn = In.Voies[R];
				if (Voies[VIn].Suivantes.Num() > 0)
				{
					continue;
				}
				if (Meilleure != INDEX_NONE)
				{
					const FGroupe& Out = Groupes[Meilleure];
					FVector PIn, DIn, POut, DOut;
					FinVoie(VIn, PIn, DIn);
					DebutVoie(Out.Voies[0], POut, DOut);
					const float Theta = FRotator::NormalizeAxis(Lacet(DOut) - Lacet(DIn));
					const int32 Virage = (bCarrefour && Theta > 35.f) ? 1 : ((bCarrefour && Theta < -35.f) ? -1 : 0);
					Relier(VIn, Out.Voies[FMath::Min(R, Out.Voies.Num() - 1)], Virage, Out.Voies.Num(), false);
				}
				else if (DemiTour != INDEX_NONE)
				{
					const FGroupe& Out = Groupes[DemiTour];
					Relier(VIn, Out.Voies.Last(), -1, Out.Voies.Num(), true);
				}
			}
		}
		// chaque voie qui part du carrefour a au moins une entrée (sinon la voie du milieu d'une avenue qui commence sur un carrefour
		// sans « tout droit » ne serait jamais prise) : depuis l'approche la plus droite devant elle
		for (int32 GS : Sortants[N])
		{
			const FGroupe& Out = Groupes[GS];
			for (int32 R = 0; R < Out.Voies.Num(); ++R)
			{
				const int32 VOut = Out.Voies[R];
				if (Voies[VOut].Precedentes.Num() > 0)
				{
					continue;
				}
				int32 MeilleurGE = INDEX_NONE;
				float MeilleurTheta = 1000.f, ThetaGE = 0.f;
				for (int32 GE : Entrants[N])
				{
					const FGroupe& In = Groupes[GE];
					if (In.Arete == Out.Arete && In.bInverse != Out.bInverse)
					{
						continue;
					}
					FVector PIn, DIn, POut, DOut;
					FinVoie(In.Voies[0], PIn, DIn);
					DebutVoie(VOut, POut, DOut);
					const float Theta = FRotator::NormalizeAxis(Lacet(DOut) - Lacet(DIn));
					if (FMath::Abs(Theta) <= VirageMax && FMath::Abs(Theta) < MeilleurTheta)
					{
						MeilleurTheta = FMath::Abs(Theta);
						ThetaGE = Theta;
						MeilleurGE = GE;
					}
				}
				if (MeilleurGE != INDEX_NONE)
				{
					const FGroupe& In = Groupes[MeilleurGE];
					const bool bMemeRoute = Aretes[In.Arete].Troncon != INDEX_NONE && Aretes[In.Arete].Troncon == Aretes[Out.Arete].Troncon;
					const int32 Virage = (!bMemeRoute && bCarrefour && ThetaGE > 35.f) ? 1 : ((!bMemeRoute && bCarrefour && ThetaGE < -35.f) ? -1 : 0);
					const int32 NIn = In.Voies.Num();
					const int32 RangIn = Virage == 1 ? 0 : (Virage == -1 ? NIn - 1 : FMath::Min(R, NIn - 1));
					Relier(In.Voies[RangIn], VOut, Virage, Out.Voies.Num(), false);
				}
			}
		}
		// conflits entre raccords du même noeud
		for (int32 I = PremierRaccord; I < Voies.Num(); ++I)
		{
			if (IndexCarrefour != INDEX_NONE)
			{
				Carrefours[IndexCarrefour].Raccords.Add(I);
			}
			for (int32 J = I + 1; J < Voies.Num(); ++J)
			{
				FHotPointCircVoie& A = Voies[I];
				FHotPointCircVoie& B = Voies[J];
				if (A.Precedentes[0] == B.Precedentes[0])
				{
					continue; // même voie de départ : l'un derrière l'autre
				}
				const bool bMemeArrivee = A.Suivantes[0] == B.Suivantes[0];
				const bool bConflit = bMemeArrivee || LignesSeCoupent(A.Points, B.Points) || EcartLignes(A.Points, B.Points) < 200.f;
				if (bConflit)
				{
					A.Conflits.Add(J);
					B.Conflits.Add(I);
				}
			}
		}
	}
	// recul de la ligne d'arrêt : dans une grappe (plusieurs noeuds en un carrefour), un raccord d'un noeud peut passer sur la fin d'une
	// voie qui arrive à un noeud voisin ; une voiture arrêtée à cette ligne serait sur sa trajectoire (raccord 1464 sur la voie 294,
	// HotPoint.TM4.Simulation.Ville du 13/11). On recule la ligne jusqu'où le raccord est à plus d'une demi-voie + 1 m.
	for (int32 IV = 0; IV < Voies.Num(); ++IV)
	{
		FHotPointCircVoie& V = Voies[IV];
		if (V.bRaccord || !Carrefours.IsValidIndex(V.Carrefour) || V.Points.Num() < 2)
		{
			continue;
		}
		const FVector Fin = V.Points.Last();
		for (int32 IR : Carrefours[V.Carrefour].Raccords)
		{
			const FHotPointCircVoie& Rc = Voies[IR];
			if (Rc.Points.Num() < 2 || FVector::Dist2D(Rc.Points[0], Fin) < V.Largeur * 1.5f || (Rc.Precedentes.Num() > 0 && Rc.Precedentes[0] == IV))
			{
				continue; // ses propres raccords et ceux des voies voisines du même sens (ils partent de la même ligne)
			}
			for (int32 K = V.Points.Num() - 1; K >= 0 && V.Longueur - V.S[K] < 2000.f; --K)
			{
				const FVector2D P(V.Points[K].X, V.Points[K].Y);
				float DMin = 1.e9f;
				for (int32 J = 0; J + 1 < Rc.Points.Num(); ++J)
				{
					const FVector2D A(Rc.Points[J].X, Rc.Points[J].Y), B(Rc.Points[J + 1].X, Rc.Points[J + 1].Y);
					const FVector2D AB = B - A;
					const double L2 = AB.SizeSquared();
					const double T = L2 > 1.0 ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / L2, 0.0, 1.0) : 0.0;
					DMin = FMath::Min(DMin, static_cast<float>(FVector2D::Distance(A + AB * T, P)));
				}
				if (DMin < V.Largeur * 0.5f + 100.f)
				{
					V.ReculLigne = FMath::Max(V.ReculLigne, V.Longueur - V.S[K] + 100.f);
				}
			}
		}
		V.ReculLigne = FMath::Min(V.ReculLigne, FMath::Max(0.f, V.Longueur - 600.f));
	}
	// décalage des cycles de feux (le même partout : tiré du numéro du noeud)
	for (FHotPointCircCarrefour& K : Carrefours)
	{
		K.Decalage = static_cast<float>((static_cast<uint32>(K.Noeud) * 2654435761u) % 1000u) * 0.06f;
	}

	// ---- raccords qui sortent de la chaussée (08.15) : le plus grand écart de leur milieu au bord de la route la plus proche
	{
		TArray<float> DemiChaussee;
		TArray<FBox2D> Boites;
		DemiChaussee.SetNumZeroed(Troncons.Num());
		for (const FArete& A : Aretes)
		{
			if (Troncons.IsValidIndex(A.Troncon))
			{
				DemiChaussee[A.Troncon] = FMath::Max(DemiChaussee[A.Troncon], A.ChausseeCm * 0.5f);
			}
		}
		for (int32 T = 0; T < Troncons.Num(); ++T)
		{
			FBox2D Boite(ForceInit);
			for (const FVector& P : Troncons[T].P)
			{
				Boite += Plan(P);
			}
			Boites.Add(Boite.ExpandBy(DemiChaussee[T] + 2000.0));
		}
		for (FHotPointCircVoie& V : Voies)
		{
			for (int32 K = 0; V.bRaccord && K < V.Points.Num(); ++K)
			{
				float Bord = 2000.f;
				for (int32 T = 0; T < Troncons.Num() && Bord > 0.f; ++T)
				{
					if (Boites[T].IsInside(Plan(V.Points[K])))
					{
						float Dist = 0.f;
						ProjeterS(Troncons[T].P, Troncons[T].S, V.Points[K], &Dist);
						Bord = FMath::Min(Bord, Dist - DemiChaussee[T]);
					}
				}
				V.HorsChaussee = FMath::Max(V.HorsChaussee, Bord);
			}
		}
	}

	// ---- voies d'apparition, contrôles
	for (int32 I = 0; I < Voies.Num(); ++I)
	{
		FHotPointCircVoie& V = Voies[I];
		if (V.Longueur <= 0.f)
		{
			continue;
		}
		if (V.Suivantes.Num() == 0)
		{
			++NbVoiesSansSuite;
		}
		if (!V.bRaccord && V.Longueur > 2000.f && I < NbVoiesRoutes)
		{
			VoiesApparition.Add(I);
			PoidsTotal += V.PoidsApparition;
		}
	}
	if (VoiesApparition.Num() == 0)
	{
		Erreur = TEXT("aucune voie roulable (CirculationRoutes.csv : aucun type avec circulation = 1 ?)");
		return false;
	}
	RemplirGrille();
	{
		TArray<int32> Signature;
		Signature.Reserve(Voies.Num() * 3 + 1);
		Signature.Add(Voies.Num());
		for (const FHotPointCircVoie& V : Voies)
		{
			Signature.Add(FMath::RoundToInt(V.Longueur / 100.f));
			Signature.Add(V.Suivantes.Num() * 31 + V.Conflits.Num());
			Signature.Add(V.Carrefour);
		}
		Empreinte = FCrc::MemCrc32(Signature.GetData(), Signature.Num() * sizeof(int32));
	}
	return true;
}

void FHotPointCirculationReseau::RemplirGrille()
{
	Grille.Reset();
	for (int32 I = 0; I < Voies.Num(); ++I)
	{
		const FHotPointCircVoie& V = Voies[I];
		for (int32 K = 0; K + 1 < V.Points.Num(); ++K)
		{
			const FVector& A = V.Points[K];
			const FVector& B = V.Points[K + 1];
			const int32 X0 = FMath::FloorToInt(FMath::Min(A.X, B.X) / CaseCm), X1 = FMath::FloorToInt(FMath::Max(A.X, B.X) / CaseCm);
			const int32 Y0 = FMath::FloorToInt(FMath::Min(A.Y, B.Y) / CaseCm), Y1 = FMath::FloorToInt(FMath::Max(A.Y, B.Y) / CaseCm);
			for (int32 X = X0; X <= X1; ++X)
			{
				for (int32 Y = Y0; Y <= Y1; ++Y)
				{
					Grille.FindOrAdd(FIntPoint(X, Y)).Add(FIntPoint(I, K));
				}
			}
		}
	}
}

void FHotPointCirculationReseau::Position(int32 IndexVoie, float S, float Decalage, FVector& Lieu, FVector& Direction) const
{
	const FHotPointCircVoie& V = Voies[IndexVoie];
	const int32 N = V.Points.Num();
	S = FMath::Clamp(S, 0.f, V.Longueur);
	int32 I = Algo::UpperBound(V.S, S) - 1;
	I = FMath::Clamp(I, 0, N - 2);
	const float Seg = V.S[I + 1] - V.S[I];
	const float F = Seg > KINDA_SMALL_NUMBER ? FMath::Clamp((S - V.S[I]) / Seg, 0.f, 1.f) : 0.f;
	const FVector P = FMath::Lerp(V.Points[I], V.Points[I + 1], F);
	// sens lissé entre les points (direction de chaque point, mélangée), avec la pente du segment
	const FVector DA = HotPointCircReseauCalc::DirectionAu(V.Points, I);
	const FVector DB = HotPointCircReseauCalc::DirectionAu(V.Points, I + 1);
	FVector Plat = FMath::Lerp(DA, DB, F).GetSafeNormal2D();
	if (Plat.IsNearlyZero())
	{
		Plat = (V.Points[I + 1] - V.Points[I]).GetSafeNormal2D();
	}
	const FVector Segment = V.Points[I + 1] - V.Points[I];
	const float Long2D = FVector::Dist2D(V.Points[I + 1], V.Points[I]);
	const float Pente = Long2D > 1.f ? Segment.Z / Long2D : 0.f;
	Direction = (Plat + FVector(0.f, 0.f, Pente)).GetSafeNormal();
	const FVector Droite(-Plat.Y, Plat.X, 0.f);
	Lieu = P + Droite * Decalage;
}

float FHotPointCirculationReseau::RayonMin(int32 IndexVoie, float S, float Distance) const
{
	const FHotPointCircVoie& V = Voies[IndexVoie];
	float R = HotPointCircReseauCalc::RayonDroit;
	const int32 Debut = FMath::Max(0, static_cast<int32>(Algo::UpperBound(V.S, S)) - 1);
	for (int32 I = Debut; I < V.Points.Num() && V.S[I] <= S + Distance; ++I)
	{
		R = FMath::Min(R, V.Rayon[I]);
	}
	return R;
}

bool FHotPointCirculationReseau::Projeter(const FVector& Lieu, float RayonMaxCm, int32& VoieOut, float& SOut, float& DecalageOut,
	const FVector& Direction) const
{
	const int32 X0 = FMath::FloorToInt((Lieu.X - RayonMaxCm) / CaseCm), X1 = FMath::FloorToInt((Lieu.X + RayonMaxCm) / CaseCm);
	const int32 Y0 = FMath::FloorToInt((Lieu.Y - RayonMaxCm) / CaseCm), Y1 = FMath::FloorToInt((Lieu.Y + RayonMaxCm) / CaseCm);
	const FVector Dir = Direction.GetSafeNormal2D();
	float Meilleur = RayonMaxCm;
	bool bTrouve = false;
	for (int32 X = X0; X <= X1; ++X)
	{
		for (int32 Y = Y0; Y <= Y1; ++Y)
		{
			const TArray<FIntPoint>* Case = Grille.Find(FIntPoint(X, Y));
			if (!Case)
			{
				continue;
			}
			for (const FIntPoint& VS : *Case)
			{
				const FHotPointCircVoie& V = Voies[VS.X];
				const FVector& A = V.Points[VS.Y];
				const FVector& B = V.Points[VS.Y + 1];
				const FVector2D AB(B.X - A.X, B.Y - A.Y);
				const float L2 = AB.SizeSquared();
				if (L2 < 1.f)
				{
					continue;
				}
				const float T = FMath::Clamp(FVector2D::DotProduct(FVector2D(Lieu.X - A.X, Lieu.Y - A.Y), AB) / L2, 0.f, 1.f);
				const FVector Q = FMath::Lerp(A, B, T);
				const float D = FVector::Dist2D(Q, Lieu);
				if (D >= Meilleur || FMath::Abs(Q.Z - Lieu.Z) > 400.f)
				{
					continue;
				}
				const FVector2D Seg = AB / FMath::Sqrt(L2);
				if (!Dir.IsNearlyZero() && FVector2D::DotProduct(Seg, FVector2D(Dir.X, Dir.Y)) < 0.5f)
				{
					continue;
				}
				Meilleur = D;
				bTrouve = true;
				VoieOut = VS.X;
				SOut = FMath::Lerp(V.S[VS.Y], V.S[VS.Y + 1], T);
				// à droite : positif
				const FVector2D Rel(Lieu.X - Q.X, Lieu.Y - Q.Y);
				const FVector2D Droite(-Seg.Y, Seg.X);
				DecalageOut = FVector2D::DotProduct(Rel, Droite);
			}
		}
	}
	return bTrouve;
}

EHotPointCircFeu FHotPointCirculationReseau::Feu(int32 IndexVoie, double Temps, float VertS, float JauneS, float DegagementS) const
{
	const FHotPointCircVoie& V = Voies[IndexVoie];
	if (V.Phase == INDEX_NONE || !Carrefours.IsValidIndex(V.Carrefour))
	{
		return EHotPointCircFeu::Vert;
	}
	const FHotPointCircCarrefour& K = Carrefours[V.Carrefour];
	if (!K.bFeux || K.NbPhases <= 1)
	{
		return EHotPointCircFeu::Vert;
	}
	const double ParPhase = VertS + JauneS + DegagementS;
	const double Cycle = ParPhase * K.NbPhases;
	double U = FMath::Fmod(Temps + K.Decalage, Cycle);
	if (U < 0.0)
	{
		U += Cycle;
	}
	const int32 Phase = FMath::Min(static_cast<int32>(U / ParPhase), K.NbPhases - 1);
	const double Local = U - Phase * ParPhase;
	if (Phase != V.Phase)
	{
		return EHotPointCircFeu::Rouge;
	}
	if (Local < VertS)
	{
		return EHotPointCircFeu::Vert;
	}
	return Local < VertS + JauneS ? EHotPointCircFeu::Jaune : EHotPointCircFeu::Rouge;
}
