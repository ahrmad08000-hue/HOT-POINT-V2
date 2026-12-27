// Où passe une voiture hors des rues : voir HotPointTerrainVoiture.h

#include "Vehicles/Poursuite/HotPointTerrainVoiture.h"

#include "Algo/Reverse.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"

namespace HotPointTerrainVoitureForme
{
	/** La place demandée autour du milieu d'une case [cm] : la demi-largeur d'une voiture et un peu d'air ; de 30 à 130 cm du sol */
	constexpr float DemiPlaceCm = 118.f;
	constexpr float BasCm = 30.f;
	constexpr float HautCm = 130.f;
	/** Une surface plus raide que 32° ne se monte pas ; d'une case à l'autre, au plus 24° */
	constexpr float NormaleZ = 0.85f;
	constexpr float PenteMax = 0.45f;
	/** Une marche : au milieu de deux cases, le sol s'écarte de plus que cela de la pente [cm] (les trottoirs passent) */
	constexpr float MarcheCm = 32.f;
	/** Sous ce niveau, le fond est dans l'eau (la mer de L_VilleNeuve est à -6 m) */
	constexpr float EauZ = -560.f;
	/** Le sol se cherche jusqu'à cette hauteur au-dessus et au-dessous [cm] ; deux étages sont à plus de cela l'un de l'autre */
	constexpr float EtageCm = 260.f;
	/** Une case se juge à nouveau après [s] (une palissade tombe, une grille se ferme) */
	constexpr double GardeS = 30.0;
	/** Cases parcourues au plus par recherche ; plus loin que cela du départ [cm], on renonce */
	constexpr int32 ParcouruesMax = 3000;
	constexpr double LoinCm = 16000.0;
	/** L'arrivée est atteinte à cette distance [cm] */
	constexpr double AtteintCm = 400.0;
	/** Il va un peu plus vite vers le but qu'un plus court chemin parfait (moins de cases à juger) */
	constexpr double Hate = 1.25;

	/** Le décor compte ; les voitures, les gens et les débris, non */
	const FCollisionResponseParams& Decor()
	{
		static const FCollisionResponseParams R = []
		{
			FCollisionResponseParams P(ECR_Block);
			P.CollisionResponse.SetResponse(ECC_Vehicle, ECR_Ignore);
			P.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);
			P.CollisionResponse.SetResponse(ECC_PhysicsBody, ECR_Ignore);
			P.CollisionResponse.SetResponse(ECC_Destructible, ECR_Ignore);
			return P;
		}();
		return R;
	}

	FIntPoint CaseDe(const FVector& P)
	{
		return FIntPoint(FMath::FloorToInt32(P.X / FHotPointTerrainVoiture::CaseCm), FMath::FloorToInt32(P.Y / FHotPointTerrainVoiture::CaseCm));
	}

	FVector2D Milieu(const FIntPoint& P)
	{
		return FVector2D((P.X + 0.5) * FHotPointTerrainVoiture::CaseCm, (P.Y + 0.5) * FHotPointTerrainVoiture::CaseCm);
	}

	bool Sol(const UWorld& Monde, const FVector2D& P, float ZRef, FHitResult& H)
	{
		const FCollisionQueryParams Q(SCENE_QUERY_STAT(TerrainVoitureSol), false);
		return Monde.LineTraceSingleByChannel(H, FVector(P, ZRef + EtageCm), FVector(P, ZRef - EtageCm), ECC_Vehicle, Q, Decor()) && !H.bStartPenetrating;
	}
}

FHotPointTerrainVoiture::FCase FHotPointTerrainVoiture::Juger(const UWorld& Monde, const FIntPoint& P, float ZRef) const
{
	using namespace HotPointTerrainVoitureForme;
	FCase C;
	C.Z = ZRef;
	C.Le = Monde.GetTimeSeconds();
	const FVector2D M = Milieu(P);
	FHitResult H;
	if (!Sol(Monde, M, ZRef, H))
	{
		return C;
	}
	C.Z = static_cast<float>(H.ImpactPoint.Z);
	if (H.ImpactNormal.Z < NormaleZ || C.Z < EauZ)
	{
		return C;
	}
	const FCollisionQueryParams Q(SCENE_QUERY_STAT(TerrainVoiturePlace), false);
	const FQuat Pente = FQuat::FindBetweenNormals(FVector::UpVector, H.ImpactNormal);
	const FVector Centre = H.ImpactPoint + H.ImpactNormal * (0.5 * (BasCm + HautCm));
	C.bLibre = !Monde.OverlapBlockingTestByChannel(Centre, Pente, ECC_Vehicle, FCollisionShape::MakeBox(FVector(DemiPlaceCm, DemiPlaceCm, 0.5f * (HautCm - BasCm))), Q, Decor());
	return C;
}

const FHotPointTerrainVoiture::FCase* FHotPointTerrainVoiture::Case(const UWorld& Monde, const FIntPoint& P, float ZRef, bool bToujours)
{
	using namespace HotPointTerrainVoitureForme;
	auto& Etages = Cases.FindOrAdd(P);
	FCase* Connue = Etages.FindByPredicate([ZRef](const FCase& C) { return FMath::Abs(C.Z - ZRef) < EtageCm; });
	if (Connue && Monde.GetTimeSeconds() - Connue->Le < GardeS)
	{
		return Connue;
	}
	if (!bToujours && Nouvelles >= NouvellesMax)
	{
		return Connue; // périmée ou nulle : mieux que rien
	}
	++Nouvelles;
	const FCase Neuve = Juger(Monde, P, ZRef);
	if (Connue)
	{
		*Connue = Neuve;
		return Connue;
	}
	return &Etages.Add_GetRef(Neuve);
}

const FHotPointTerrainVoiture::FCase* FHotPointTerrainVoiture::Pas(const UWorld& Monde, const FIntPoint& P, float Z, const FIntPoint& Vers, bool bToujours)
{
	using namespace HotPointTerrainVoitureForme;
	const FCase* C = Case(Monde, Vers, Z, bToujours);
	if (!C || !C->bLibre)
	{
		return nullptr;
	}
	const FVector2D A = Milieu(P), B = Milieu(Vers);
	const float Dz = C->Z - Z;
	if (FMath::Abs(Dz) > PenteMax * FVector2D::Distance(A, B))
	{
		return nullptr;
	}
	if (FMath::Abs(Dz) > MarcheCm)
	{
		// une pente ou une marche : le sol entre les deux le dit
		FHitResult H;
		if (!Sol(Monde, 0.5 * (A + B), Z + 0.5f * Dz, H) || FMath::Abs(H.ImpactPoint.Z - (Z + 0.5f * Dz)) > MarcheCm)
		{
			return nullptr;
		}
	}
	return C;
}

bool FHotPointTerrainVoiture::Libre(const UWorld& Monde, const FVector& Lieu, float* SolZ)
{
	const FCase* C = Case(Monde, HotPointTerrainVoitureForme::CaseDe(Lieu), static_cast<float>(Lieu.Z), true);
	if (SolZ && C)
	{
		*SolZ = C->Z;
	}
	return C && C->bLibre;
}

bool FHotPointTerrainVoiture::LigneLibre(const UWorld& Monde, const FVector& A, const FVector& B)
{
	using namespace HotPointTerrainVoitureForme;
	const double Long = FVector::Dist2D(A, B);
	FIntPoint Ici = CaseDe(A);
	float Z = static_cast<float>(A.Z);
	Libre(Monde, A, &Z); // (la voiture elle-même peut frôler un mur : sa case n'a pas à être libre)
	for (double S = 0.4 * CaseCm; S < Long; S += 0.4 * CaseCm)
	{
		const FIntPoint P = CaseDe(FMath::Lerp(A, B, S / Long));
		if (P == Ici)
		{
			continue;
		}
		if (P == CaseDe(B))
		{
			break; // la cible est là où elle est
		}
		const FCase* C = Pas(Monde, Ici, Z, P, true);
		if (!C)
		{
			return false;
		}
		Z = C->Z;
		Ici = P;
	}
	return true;
}

bool FHotPointTerrainVoiture::Chemin(const UWorld& Monde, const FVector& Depart, const FVector& Arrivee, TArray<FVector>& Out, float& ResteCm)
{
	using namespace HotPointTerrainVoitureForme;
	Out.Reset();
	Nouvelles = 0;
	ResteCm = static_cast<float>(FVector::Dist2D(Depart, Arrivee));

	struct FNoeud { FIntPoint P; float Z = 0.f; double G = 0.0; int32 Avant = INDEX_NONE; bool bFerme = false; };
	struct FOuvert { double Estime = 0.0; int32 N = INDEX_NONE; };
	const auto Moins = [](const FOuvert& A, const FOuvert& B) { return A.Estime < B.Estime; };
	TArray<FNoeud> Noeuds;
	TMap<FIntVector, int32> Connus;
	TArray<FOuvert> File;
	const FVector2D But(Arrivee);
	const auto Reste = [&But](const FIntPoint& P) { return FVector2D::Distance(Milieu(P), But); };
	const auto Cle = [](const FIntPoint& P, float Z) { return FIntVector(P.X, P.Y, FMath::RoundToInt32(Z / EtageCm)); };

	FNoeud D;
	D.P = CaseDe(Depart);
	D.Z = static_cast<float>(Depart.Z);
	if (const FCase* C = Case(Monde, D.P, D.Z, true))
	{
		D.Z = C->Z;
	}
	Noeuds.Add(D);
	Connus.Add(Cle(D.P, D.Z), 0);
	File.HeapPush({ Hate * Reste(D.P), 0 }, Moins);
	int32 Mieux = 0;
	double MieuxReste = TNumericLimits<double>::Max();
	for (int32 Parcourues = 0; File.Num() > 0 && Parcourues < ParcouruesMax;)
	{
		FOuvert O;
		File.HeapPop(O, Moins);
		if (Noeuds[O.N].bFerme)
		{
			continue;
		}
		Noeuds[O.N].bFerme = true;
		++Parcourues;
		const FNoeud Ici = Noeuds[O.N];
		// (le but est sur un autre étage : la même case, dessous, n'est pas arrivée)
		const double R = Reste(Ici.P) + FMath::Max(0.0, FMath::Abs(Ici.Z - Arrivee.Z) - 300.0);
		if (R < MieuxReste)
		{
			MieuxReste = R;
			Mieux = O.N;
			if (R < AtteintCm)
			{
				break;
			}
		}
		bool bCote[4] = {};
		static const FIntPoint Voisins[8] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 }, { 1, 1 }, { -1, 1 }, { -1, -1 }, { 1, -1 } };
		for (int32 V = 0; V < 8; ++V)
		{
			// en biais : les deux côtés doivent être libres (la caisse passe entre deux poteaux, pas à travers un coin)
			if (V >= 4 && !(bCote[V - 4] && bCote[(V - 3) % 4]))
			{
				continue;
			}
			const FIntPoint P = Ici.P + Voisins[V];
			if (FVector2D::Distance(Milieu(P), FVector2D(Depart)) > LoinCm)
			{
				continue;
			}
			const FCase* C = Pas(Monde, Ici.P, Ici.Z, P, false);
			if (!C)
			{
				continue;
			}
			if (V < 4)
			{
				bCote[V] = true;
			}
			const float Z = C->Z;
			const double G = Ici.G + CaseCm * (V < 4 ? 1.0 : UE_SQRT_2) + 2.0 * FMath::Abs(Z - Ici.Z);
			int32& N = Connus.FindOrAdd(Cle(P, Z), INDEX_NONE);
			if (N == INDEX_NONE)
			{
				N = Noeuds.Add(FNoeud{ P, Z, TNumericLimits<double>::Max() });
			}
			if (!Noeuds[N].bFerme && G < Noeuds[N].G)
			{
				Noeuds[N].G = G;
				Noeuds[N].Avant = O.N;
				File.HeapPush({ G + Hate * Reste(P), N }, Moins);
			}
		}
	}
	if (Mieux == 0 || MieuxReste > ResteCm - CaseCm)
	{
		return MieuxReste < AtteintCm; // déjà là, ou rien qui rapproche
	}
	TArray<FVector> Coins;
	for (int32 N = Mieux; N != INDEX_NONE; N = Noeuds[N].Avant)
	{
		Coins.Add(FVector(Milieu(Noeuds[N].P), Noeuds[N].Z));
	}
	Algo::Reverse(Coins);
	Coins[0] = FVector(Depart.X, Depart.Y, Coins[0].Z);

	// tout droit d'un coin à l'autre quand rien ne gêne (sinon elle zigzague de case en case)
	TArray<FVector> Droits = { Coins[0] };
	for (int32 I = 0; I + 1 < Coins.Num();)
	{
		int32 J = I + 1;
		while (J + 1 < Coins.Num() && J - I < 16 && LigneLibre(Monde, Coins[I], Coins[J + 1]))
		{
			++J;
		}
		Droits.Add(Coins[J]);
		I = J;
	}
	// un point tous les 2,5 m, puis les coins arrondis deux fois
	for (int32 I = 0; I + 1 < Droits.Num(); ++I)
	{
		const int32 Nb = FMath::Max(1, FMath::RoundToInt32(FVector::Dist2D(Droits[I], Droits[I + 1]) / CaseCm));
		for (int32 K = 0; K < Nb; ++K)
		{
			Out.Add(FMath::Lerp(Droits[I], Droits[I + 1], static_cast<double>(K) / Nb));
		}
	}
	Out.Add(Droits.Last());
	for (int32 Tour = 0; Tour < 2; ++Tour)
	{
		TArray<FVector> Avant = Out;
		for (int32 I = 1; I + 1 < Avant.Num(); ++I)
		{
			Out[I] = 0.25 * Avant[I - 1] + 0.5 * Avant[I] + 0.25 * Avant[I + 1];
		}
	}
	ResteCm = static_cast<float>(MieuxReste);
	return MieuxReste < AtteintCm;
}
