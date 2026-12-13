// La grille des rues de L_Ville : voir HotPointRuesVille.h
//
// Les cases viennent de HotPointRuesVille.inl, écrit par Tools/poursuite/grille_rues.py (ne pas le modifier à la main : relancer
// l'outil). Les seuls chiffres écrits ici sont ceux de la FORME du calcul de chemin, donnés par la fiche T02p (tâche 5) : accroche à
// 12 m au plus (score dégagement − 0,4 × distance), coût d'un mètre 1 (chaussée) ou 4 (sol plat) × (1 + 6 / dégagement), un point
// tous les 5 m, cases au hasard dégagées de 3 m ; aucun réglage de conduite ni d'IA (ceux-là sont dans Data/). Aucun UObject.

#include "Vehicles/Poursuite/HotPointRuesVille.h"

#include "Algo/Reverse.h"
#include "Math/RandomStream.h"
#include "Vehicles/Poursuite/HotPointRuesVille.inl"

namespace HotPointRuesVilleInterne
{
	using namespace HotPointRuesVilleDonnees;

	/** Chaque mètre du relevé est centré sur son nombre entier : la case (0, 0) commence un demi-mètre avant (XMinM, YMinM) */
	constexpr double DemiMetreReleve = 0.5;
	/** Le coin bas de la grille [m] */
	static const FVector2D Origine(XMinM - DemiMetreReleve, YMinM - DemiMetreReleve);

	/** Accrocher : la meilleure case roulable à 12 m au plus ; score = dégagement − 0,4 × distance */
	constexpr double AccrocheMaxM = 12.0;
	constexpr double AccrochePoidsDistance = 0.4;

	/** Coût d'un mètre de chemin : chaussée 1, sol plat 4, multipliés par (1 + 6 / dégagement) */
	constexpr float CoutChaussee = 1.f;
	constexpr float CoutSolPlat = 4.f;
	constexpr float CoutDegagement = 6.f;
	/** Le plus grand dégagement de la grille (plafonné par l'outil) : un mètre ne coûte jamais moins de 1 × (1 + 6 / 9) */
	constexpr float DegagementMaxM = 9.f;

	/** Un point du chemin tous les 5 m au plus */
	constexpr double EcartPointsM = 5.0;
	/** Les cases au hasard : chaussée dégagée de 3 m au moins */
	constexpr uint8 DegagementHasardM = 3;
	/** Une zone interdite (T02p, tâche 7) bouche aussi les cases à moins de 2 m d'elle : le dégagement minimal du relevé
	 *  (DEGAGEMENT_MIN_M de Tools/paris/choisir_tour.py) [m] */
	constexpr double DegagementMinM = 2.0;
	/** Le lissage ne passe que par des cases dégagées de 3 m (T02p, tâche 7 : à 2 m, le chemin lissé frôlait le bord aux coins intérieurs,
	 *  et la voiture qui le suit coupe un peu plus) ; deux points voisins de l'A* restent toujours reliés [m] */
	constexpr uint8 DegagementLissageM = 3;

	/** Les 8 voisins d'une case (écart en I, en J) : les 4 côtés d'abord, puis les 4 diagonales */
	constexpr int32 VoisinsI[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
	constexpr int32 VoisinsJ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
	constexpr int32 NombreVoisins = 8;
	constexpr int32 NombreCotes = 4;

	/** Une case ouverte de l'A* : son coût depuis le départ plus l'estimation jusqu'à l'arrivée */
	struct FOuverte
	{
		int32 Case;
		float Estime;
	};
	struct FMoinsChere
	{
		bool operator()(const FOuverte& A, const FOuverte& B) const { return A.Estime < B.Estime; }
	};
}

const FHotPointRuesVille& FHotPointRuesVille::Ville()
{
	static const FHotPointRuesVille Instance;
	return Instance;
}

FHotPointRuesVille::FHotPointRuesVille()
{
	using namespace HotPointRuesVilleInterne;
	const int32 N = NX * NY;
	Degagement.SetNumZeroed(N);
	Chaussee.Init(false, N);
	Zone.Init(INDEX_NONE, N);

	// ---- les cases : '0' interdit, '1'-'9' chaussée, 'a'-'i' sol plat (le chiffre ou la lettre : le dégagement en mètres) ----
	for (int32 I = 0; I < NX; ++I)
	{
		const char* Rangee = Cases[I];
		for (int32 J = 0; J < NY && Rangee[J] != '\0'; ++J)
		{
			const char C = Rangee[J];
			if (C >= '1' && C <= '9')
			{
				Degagement[I * NY + J] = static_cast<uint8>(C - '0');
				Chaussee[I * NY + J] = true;
			}
			else if (C >= 'a' && C <= 'i')
			{
				Degagement[I * NY + J] = static_cast<uint8>(C - 'a' + 1);
			}
		}
	}

	// ---- les zones roulables d'un seul tenant (les mêmes passages que l'A*) ----
	TArray<int32> File;
	File.Reserve(N);
	TArray<int32> Tailles;
	for (int32 Depart = 0; Depart < N; ++Depart)
	{
		if (Degagement[Depart] == 0 || Zone[Depart] != INDEX_NONE)
		{
			continue;
		}
		const int32 Numero = Tailles.Num();
		Zone[Depart] = Numero;
		File.Reset();
		File.Add(Depart);
		for (int32 Tete = 0; Tete < File.Num(); ++Tete)
		{
			const int32 I = File[Tete] / NY;
			const int32 J = File[Tete] % NY;
			for (int32 K = 0; K < NombreVoisins; ++K)
			{
				const int32 Voisin = (I + VoisinsI[K]) * NY + (J + VoisinsJ[K]);
				if (Passage(I, J, K) && Zone[Voisin] == INDEX_NONE)
				{
					Zone[Voisin] = Numero;
					File.Add(Voisin);
				}
			}
		}
		Tailles.Add(File.Num());
	}

	// ---- les cases au hasard : chaussée dégagée, dans la plus grande zone ----
	int32 PlusGrande = INDEX_NONE;
	for (int32 Numero = 0; Numero < Tailles.Num(); ++Numero)
	{
		if (PlusGrande == INDEX_NONE || Tailles[Numero] > Tailles[PlusGrande])
		{
			PlusGrande = Numero;
		}
	}
	for (int32 C = 0; C < N; ++C)
	{
		if (Chaussee[C] && Degagement[C] >= DegagementHasardM && Zone[C] == PlusGrande)
		{
			CasesLarges.Add(C);
		}
	}
}

bool FHotPointRuesVille::Indices(const FVector2D& PointM, int32& OutI, int32& OutJ) const
{
	using namespace HotPointRuesVilleInterne;
	const double GX = (PointM.X - Origine.X) / PasM;
	const double GY = (PointM.Y - Origine.Y) / PasM;
	if (!(GX >= 0.0 && GX < NX && GY >= 0.0 && GY < NY))
	{
		return false;
	}
	OutI = FMath::FloorToInt32(GX);
	OutJ = FMath::FloorToInt32(GY);
	return true;
}

FVector2D FHotPointRuesVille::Centre(int32 I, int32 J) const
{
	using namespace HotPointRuesVilleInterne;
	return Origine + PasM * FVector2D(I + 0.5, J + 0.5);
}

bool FHotPointRuesVille::RoulableCase(int32 I, int32 J, const TArray<bool>* Bouchees) const
{
	using namespace HotPointRuesVilleInterne;
	return I >= 0 && I < NX && J >= 0 && J < NY && Degagement[I * NY + J] > 0 && (!Bouchees || !(*Bouchees)[I * NY + J]);
}

bool FHotPointRuesVille::Passage(int32 I, int32 J, int32 Voisin, const TArray<bool>* Bouchees) const
{
	using namespace HotPointRuesVilleInterne;
	const int32 VI = I + VoisinsI[Voisin];
	const int32 VJ = J + VoisinsJ[Voisin];
	// en diagonale, jamais en coupant le coin d'une case interdite
	return RoulableCase(VI, VJ, Bouchees) && (Voisin < NombreCotes || (RoulableCase(VI, J, Bouchees) && RoulableCase(I, VJ, Bouchees)));
}

bool FHotPointRuesVille::EstRoulable(const FVector2D& PointM) const
{
	return DegagementM(PointM) > 0.f;
}

bool FHotPointRuesVille::EstChaussee(const FVector2D& PointM) const
{
	using namespace HotPointRuesVilleInterne;
	int32 I, J;
	return Indices(PointM, I, J) && Degagement[I * NY + J] > 0 && Chaussee[I * NY + J];
}

float FHotPointRuesVille::DegagementM(const FVector2D& PointM) const
{
	using namespace HotPointRuesVilleInterne;
	int32 I, J;
	return Indices(PointM, I, J) ? static_cast<float>(Degagement[I * NY + J]) : 0.f;
}

bool FHotPointRuesVille::Accrocher(const FVector2D& PointM, FVector2D& OutM) const
{
	using namespace HotPointRuesVilleInterne;
	if (EstRoulable(PointM))
	{
		OutM = PointM;
		return true;
	}
	// les cases à 12 m au plus autour du point (même s'il est un peu hors de la grille)
	const int32 Rayon = FMath::CeilToInt32(AccrocheMaxM / PasM) + 1;
	const int32 I0 = FMath::FloorToInt32(FMath::Clamp((PointM.X - Origine.X) / PasM, -2.0 * Rayon, NX + 2.0 * Rayon));
	const int32 J0 = FMath::FloorToInt32(FMath::Clamp((PointM.Y - Origine.Y) / PasM, -2.0 * Rayon, NY + 2.0 * Rayon));
	bool bTrouve = false;
	double MeilleurScore = 0.0;
	for (int32 I = I0 - Rayon; I <= I0 + Rayon; ++I)
	{
		for (int32 J = J0 - Rayon; J <= J0 + Rayon; ++J)
		{
			if (!RoulableCase(I, J))
			{
				continue;
			}
			const FVector2D C = Centre(I, J);
			const double DistanceM = FVector2D::Distance(PointM, C);
			const double Score = Degagement[I * NY + J] - AccrochePoidsDistance * DistanceM;
			if (DistanceM <= AccrocheMaxM && (!bTrouve || Score > MeilleurScore))
			{
				bTrouve = true;
				MeilleurScore = Score;
				OutM = C;
			}
		}
	}
	return bTrouve;
}

bool FHotPointRuesVille::Visible(const FVector2D& AM, const FVector2D& BM, const TArray<bool>* Bouchees, uint8 DegagementMinM) const
{
	using namespace HotPointRuesVilleInterne;
	auto Libre = [this, Bouchees, DegagementMinM](int32 CI, int32 CJ) { return RoulableCase(CI, CJ, Bouchees) && Degagement[CI * NY + CJ] >= DegagementMinM; };
	// toutes les cases que touche le segment, dans l'ordre (parcours de grille d'Amanatides et Woo), en coordonnées de cases
	const FVector2D A = (AM - Origine) / PasM;
	const FVector2D B = (BM - Origine) / PasM;
	const FVector2D D = B - A;
	int32 I = FMath::FloorToInt32(A.X);
	int32 J = FMath::FloorToInt32(A.Y);
	const int32 IFin = FMath::FloorToInt32(B.X);
	const int32 JFin = FMath::FloorToInt32(B.Y);
	const int32 PasI = D.X > 0.0 ? 1 : -1;
	const int32 PasJ = D.Y > 0.0 ? 1 : -1;
	// la fraction du segment où il passe la prochaine ligne de la grille en X (en Y), et la fraction entre deux lignes
	const double Jamais = TNumericLimits<double>::Max();
	const double EntreX = D.X != 0.0 ? 1.0 / FMath::Abs(D.X) : Jamais;
	const double EntreY = D.Y != 0.0 ? 1.0 / FMath::Abs(D.Y) : Jamais;
	double ProchaineX = D.X != 0.0 ? (PasI > 0 ? I + 1 - A.X : A.X - I) * EntreX : Jamais;
	double ProchaineY = D.Y != 0.0 ? (PasJ > 0 ? J + 1 - A.Y : A.Y - J) * EntreY : Jamais;
	const int32 Etapes = FMath::Abs(IFin - I) + FMath::Abs(JFin - J);
	for (int32 Etape = 0; Etape < Etapes; ++Etape)
	{
		if (!Libre(I, J))
		{
			return false;
		}
		if (ProchaineX < ProchaineY)
		{
			I += PasI;
			ProchaineX += EntreX;
		}
		else
		{
			J += PasJ;
			ProchaineY += EntreY;
		}
	}
	return Libre(I, J) && Libre(IFin, JFin);
}

bool FHotPointRuesVille::Chemin(const FVector2D& DepartM, const FVector2D& ArriveeM, TArray<FVector2D>& OutM, TConstArrayView<FHotPointZoneInterdite> Interdites) const
{
	using namespace HotPointRuesVilleInterne;
	OutM.Reset();
	FVector2D A, B;
	int32 IA, JA, IB, JB;
	if (!Accrocher(DepartM, A) || !Accrocher(ArriveeM, B) || !Indices(A, IA, JA) || !Indices(B, IB, JB))
	{
		return false;
	}
	const int32 CaseA = IA * NY + JA;
	const int32 CaseB = IB * NY + JB;
	if (Zone[CaseA] != Zone[CaseB])
	{
		return false;  // deux zones sans passage entre elles : inutile de fouiller toute la ville
	}
	const int32 N = NX * NY;

	// ---- les zones interdites (T02p, tâche 7) : leurs cases et celles à moins du dégagement minimal d'elles sont bouchées pour ce chemin
	// (une zone qui contient le départ ou l'arrivée ne compte pas : la voiture en sort, ou y va) ----
	TArray<bool> Bouchees;
	for (const FHotPointZoneInterdite& Interdite : Interdites)
	{
		if (Interdite.Contient(A, DegagementMinM) || Interdite.Contient(B, DegagementMinM))
		{
			continue;
		}
		if (Bouchees.Num() == 0)
		{
			Bouchees.Init(false, N);
		}
		// les cases du carré qui l'entoure (borné à la grille)
		const double Rayon = Interdite.DemiTailleM.Size() + DegagementMinM;
		const int32 I0 = FMath::Clamp(FMath::FloorToInt32((Interdite.CentreM.X - Rayon - Origine.X) / PasM), 0, NX - 1);
		const int32 I1 = FMath::Clamp(FMath::FloorToInt32((Interdite.CentreM.X + Rayon - Origine.X) / PasM), 0, NX - 1);
		const int32 J0 = FMath::Clamp(FMath::FloorToInt32((Interdite.CentreM.Y - Rayon - Origine.Y) / PasM), 0, NY - 1);
		const int32 J1 = FMath::Clamp(FMath::FloorToInt32((Interdite.CentreM.Y + Rayon - Origine.Y) / PasM), 0, NY - 1);
		for (int32 I = I0; I <= I1; ++I)
		{
			for (int32 J = J0; J <= J1; ++J)
			{
				if (Interdite.Contient(Centre(I, J), DegagementMinM))
				{
					Bouchees[I * NY + J] = true;
				}
			}
		}
	}
	const TArray<bool>* Bouche = Bouchees.Num() > 0 ? &Bouchees : nullptr;

	// ---- A* de case en case : coût d'un mètre = sol × (1 + 6 / dégagement) ; estimation = distance (8 voisins) × le coût le plus bas ----
	TArray<float> Cout;
	Cout.Init(TNumericLimits<float>::Max(), N);
	TArray<int32> Venue;
	Venue.SetNumUninitialized(N);
	TArray<bool> Fermee;
	Fermee.Init(false, N);
	TArray<FOuverte> Ouvertes;
	Ouvertes.Reserve(4096);
	const float CoutMinParM = CoutChaussee * (1.f + CoutDegagement / DegagementMaxM);
	auto Estimation = [&](int32 I, int32 J)
	{
		const int32 DI = FMath::Abs(I - IB);
		const int32 DJ = FMath::Abs(J - JB);
		return CoutMinParM * PasM * (FMath::Max(DI, DJ) + (UE_SQRT_2 - 1.f) * FMath::Min(DI, DJ));
	};
	Cout[CaseA] = 0.f;
	Venue[CaseA] = CaseA;
	Ouvertes.HeapPush(FOuverte{ CaseA, Estimation(IA, JA) }, FMoinsChere());
	while (Ouvertes.Num() > 0)
	{
		FOuverte Ici;
		Ouvertes.HeapPop(Ici, FMoinsChere(), EAllowShrinking::No);
		if (Fermee[Ici.Case])
		{
			continue;
		}
		Fermee[Ici.Case] = true;
		if (Ici.Case == CaseB)
		{
			break;
		}
		const int32 I = Ici.Case / NY;
		const int32 J = Ici.Case % NY;
		for (int32 K = 0; K < NombreVoisins; ++K)
		{
			if (!Passage(I, J, K, Bouche))
			{
				continue;
			}
			const int32 VI = I + VoisinsI[K];
			const int32 VJ = J + VoisinsJ[K];
			const int32 Voisin = VI * NY + VJ;
			if (Fermee[Voisin])
			{
				continue;
			}
			const float LongueurM = PasM * (K < NombreCotes ? 1.f : UE_SQRT_2);
			const float Sol = Chaussee[Voisin] ? CoutChaussee : CoutSolPlat;
			const float Nouveau = Cout[Ici.Case] + LongueurM * Sol * (1.f + CoutDegagement / Degagement[Voisin]);
			if (Nouveau < Cout[Voisin])
			{
				Cout[Voisin] = Nouveau;
				Venue[Voisin] = Ici.Case;
				Ouvertes.HeapPush(FOuverte{ Voisin, Nouveau + Estimation(VI, VJ) }, FMoinsChere());
			}
		}
	}
	if (!Fermee[CaseB])
	{
		return false;
	}

	// ---- les points : le départ accroché, le centre de chaque case entre les deux, l'arrivée accrochée ----
	TArray<int32> CasesChemin;
	for (int32 C = CaseB; C != CaseA; C = Venue[C])
	{
		CasesChemin.Add(C);
	}
	CasesChemin.Add(CaseA);
	Algo::Reverse(CasesChemin);
	TArray<FVector2D> Points;
	Points.Reserve(CasesChemin.Num() + 1);
	Points.Add(A);
	for (int32 K = 1; K + 1 < CasesChemin.Num(); ++K)
	{
		Points.Add(Centre(CasesChemin[K] / NY, CasesChemin[K] % NY));
	}
	Points.Add(B);

	// ---- lissage par visibilité : de chaque point gardé, droit vers le plus lointain qu'on voit sans quitter les cases roulables
	// (deux cases voisines du chemin se voient toujours : l'A* ne coupe jamais le coin d'une case interdite) ----
	TArray<FVector2D> Lisse;
	Lisse.Add(Points[0]);
	for (int32 Ici = 0; Ici + 1 < Points.Num();)
	{
		int32 Suivant = Ici + 1;
		while (Suivant + 1 < Points.Num() && Visible(Points[Ici], Points[Suivant + 1], Bouche, DegagementLissageM))
		{
			++Suivant;
		}
		Lisse.Add(Points[Suivant]);
		Ici = Suivant;
	}

	// ---- un point tous les 5 m au plus, les coins du chemin lissé gardés (une corde entre deux coins sortirait des cases vues) ----
	OutM.Add(Lisse[0]);
	for (int32 K = 1; K < Lisse.Num(); ++K)
	{
		const int32 Morceaux = FMath::Max(1, FMath::CeilToInt32(FVector2D::Distance(Lisse[K - 1], Lisse[K]) / EcartPointsM));
		for (int32 M = 1; M <= Morceaux; ++M)
		{
			OutM.Add(FMath::Lerp(Lisse[K - 1], Lisse[K], static_cast<double>(M) / Morceaux));
		}
	}
	return true;
}

FVector2D FHotPointRuesVille::CaseAuHasard(int32 Graine) const
{
	using namespace HotPointRuesVilleInterne;
	if (CasesLarges.Num() == 0)
	{
		return FVector2D::ZeroVector;
	}
	const FRandomStream Flux(Graine);
	const int32 C = CasesLarges[Flux.RandRange(0, CasesLarges.Num() - 1)];
	return Centre(C / NY, C % NY);
}
