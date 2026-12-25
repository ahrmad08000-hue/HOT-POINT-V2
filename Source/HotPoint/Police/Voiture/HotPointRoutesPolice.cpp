// Par où passe une voiture de police IA : voir HotPointRoutesPolice.h
//
// A* sur les voies : un noeud est une voie (ou un raccord) prise à son début, son coût est le temps pour y arriver ; la place de la voiture
// au départ est un noeud à part (elle peut donc revenir plus tard sur sa propre voie, derrière elle). On passe d'une voie à ses
// suites (le raccord d'un carrefour, puis la voie d'après) ou à sa voisine du même sens. L'estimation jusqu'à l'arrivée est la ligne
// droite à la plus grande vitesse comptée : jamais plus que le vrai temps, donc le chemin rendu est le plus court.

#include "Police/Voiture/HotPointRoutesPolice.h"

#include "Algo/Reverse.h"
#include "Circulation/HotPointCirculationReseau.h"

namespace HotPointRoutesPoliceForme
{
	/** Vitesses comptées pour choisir un chemin [cm/s] : une voie (90 km/h), un raccord tout droit (60), un raccord qui tourne (35) */
	constexpr float VitesseVoie = 2500.f;
	constexpr float VitesseDroit = 1667.f;
	constexpr float VitesseVirage = 972.f;
	/** Un demi-tour au départ, un changement de voie [s] ; une voie qui n'est pas la plus à gauche coûte un peu plus (voitures garées) */
	constexpr float DemiTourS = 5.f;
	constexpr float ChangementS = 0.4f;
	constexpr float VoieDeDroitePart = 1.15f;
	/** Un raccord dont le milieu sort de plus d'un mètre de la chaussée [cm] n'est pris que faute de mieux [s] (la ville reste reliée) */
	constexpr float HorsChausseeCm = 100.f;
	constexpr float HorsChausseeS = 15.f;
	/** Sur une voie de droite qui a une voisine : rouler à cette part de sa largeur vers la gauche (1,60 m pour 4 m), rejoint en 12 m */
	constexpr float DecalagePart = 0.4f;
	constexpr float DecalageEntreeCm = 1200.f;
	/** Pas de changement de voie sur une voie plus courte [cm] */
	constexpr float ChangementMinCm = 3000.f;
	/** Entre les deux sens : plus d'écart que cela en plus d'une largeur de voie est un terre-plein [cm] */
	constexpr float TerrePleinCm = 300.f;
	/** Dans un carrefour, les raccords à moins de cela de la voiture sont autant de départs possibles [cm] */
	constexpr float RaccordPresCm = 650.f;
	/** Un but dans un carrefour : y arriver par n'importe quel raccord qui passe à moins de cela [cm] (un seul obligeait à un détour) */
	constexpr float ButCarrefourCm = 1000.f;
	/** Jusqu'où chercher la voie du départ et celle de l'arrivée [cm] : d'abord tout près, puis large (une place, un parc) */
	constexpr float PresCm = 1500.f;
	constexpr float LoinCm = 12000.f;
	/** Un changement de voie s'étale sur cette longueur par voie traversée [cm], et sur 70 % de la voie au plus */
	constexpr float EtalementCm = 3000.f;
	constexpr float EtalementPart = 0.7f;
	/** L'écart entre deux points du chemin [cm] */
	constexpr float PasCm = 250.f;

	float VitesseDe(const FHotPointCircVoie& V)
	{
		return !V.bRaccord ? VitesseVoie : (V.Virage == 0 ? VitesseDroit : VitesseVirage);
	}

	float DureeDe(const FHotPointCircVoie& V, float Longueur)
	{
		const float Part = !V.bRaccord && V.Rang < V.NbVoiesSens - 1 ? VoieDeDroitePart : 1.f;
		return FMath::Max(Longueur, 0.f) / VitesseDe(V) * Part + (V.HorsChaussee > HorsChausseeCm ? HorsChausseeS : 0.f);
	}

	/** Le point de cette voie le plus proche de Lieu : son abscisse ; Ecart : la distance [cm] */
	float ProjeterSur(const FHotPointCircVoie& V, const FVector& Lieu, float& Ecart)
	{
		float S = 0.f;
		Ecart = TNumericLimits<float>::Max();
		for (int32 K = 0; K + 1 < V.Points.Num(); ++K)
		{
			const FVector2D A(V.Points[K]), AB = FVector2D(V.Points[K + 1]) - A, Q(Lieu);
			const double T = AB.SizeSquared() > 1.0 ? FMath::Clamp(FVector2D::DotProduct(Q - A, AB) / AB.SizeSquared(), 0.0, 1.0) : 0.0;
			const float D = static_cast<float>(FVector2D::Distance(A + AB * T, Q));
			if (D < Ecart)
			{
				Ecart = D;
				S = FMath::Lerp(V.S[K], V.S[K + 1], static_cast<float>(T));
			}
		}
		return S;
	}

	/** La voie la plus proche, tout près puis au large ; de deux voies aussi proches (raccords qui se croisent), celle qui va vers le nez */
	bool Accrocher(const FHotPointCirculationReseau& R, const FVector& Lieu, const FVector& Nez, int32& Voie, float& S)
	{
		float Decalage = 0.f;
		if (!R.Projeter(Lieu, PresCm, Voie, S, Decalage) && !R.Projeter(Lieu, LoinCm, Voie, S, Decalage))
		{
			// le réseau ne regarde qu'à 4 m de hauteur : quelqu'un sur un toit ou en contrebas a sa rue aussi
			bool bTrouve = false;
			for (const float Dz : { -700.f, 700.f, -1400.f, 1400.f, -2100.f, -2800.f })
			{
				if (R.Projeter(Lieu + FVector(0.0, 0.0, Dz), LoinCm, Voie, S, Decalage))
				{
					bTrouve = true;
					break;
				}
			}
			return bTrouve;
		}
		int32 VoieNez = INDEX_NONE;
		float SNez = 0.f, DecalageNez = 0.f;
		if (!Nez.IsNearlyZero() && R.Projeter(Lieu, FMath::Abs(Decalage) + 200.f, VoieNez, SNez, DecalageNez, Nez))
		{
			Voie = VoieNez;
			S = SNez;
		}
		return true;
	}

	/** Un bout du chemin : une voie et l'abscisse où l'on y entre ou s'y arrête */
	struct FBout
	{
		int32 Voie = INDEX_NONE;
		float S = 0.f;
		float DejaS = 0.f;
		bool bDemiTour = false;
	};

	/** La même place, sur chaque voie du même sens */
	void AjouterVoisines(const FHotPointCirculationReseau& R, const FBout& B, TArray<FBout>& Out)
	{
		Out.Add(B);
		const FHotPointCircVoie& V = R.Voie(B.Voie);
		const float Part = V.Longueur > 1.f ? B.S / V.Longueur : 0.f;
		for (int32 Sens = 0; Sens < 2; ++Sens)
		{
			for (int32 I = Sens ? V.VoisineDroite : V.VoisineGauche, Garde = 0; I != INDEX_NONE && Garde < 8; ++Garde)
			{
				FBout N = B;
				N.Voie = I;
				N.S = Part * R.Voie(I).Longueur;
				N.DejaS += ChangementS;
				Out.Add(N);
				I = Sens ? R.Voie(I).VoisineDroite : R.Voie(I).VoisineGauche;
			}
		}
	}

	/** La même place dans l'autre sens, sur chaque voie ; rien par-dessus un terre-plein */
	void AjouterEnFace(const FHotPointCirculationReseau& R, const FBout& B, const FVector& Lieu, TArray<FBout>& Out)
	{
		const FHotPointCircVoie& V = R.Voie(B.Voie);
		if (V.EnFace == INDEX_NONE)
		{
			return;
		}
		const int32 Gauche = HotPointRoutesPolice::VoieLibre(R, B.Voie);
		FVector Milieu, Sens;
		float Ecart = 0.f, Terre = 0.f;
		R.Position(Gauche, ProjeterSur(R.Voie(Gauche), Lieu, Ecart), 0.f, Milieu, Sens);
		FBout F;
		F.Voie = V.EnFace;
		F.S = ProjeterSur(R.Voie(F.Voie), Milieu, Terre);
		if (Terre <= V.Largeur + TerrePleinCm)
		{
			AjouterVoisines(R, F, Out);
		}
	}

	/** Dans un carrefour : tous les raccords sous ce lieu (Nez non nul : ceux qui ne lui tournent pas le dos). Rien si B n'est pas un raccord. */
	void AjouterCarrefour(const FHotPointCirculationReseau& R, const FBout& B, const FVector& Lieu, float PresCarrefourCm, const FVector& Nez, TArray<FBout>& Out)
	{
		const FHotPointCircVoie& V = R.Voie(B.Voie);
		if (!V.bRaccord || !R.Carrefours.IsValidIndex(V.Carrefour))
		{
			return;
		}
		for (const int32 I : R.Carrefours[V.Carrefour].Raccords)
		{
			FBout N;
			float Ecart = 0.f;
			N.Voie = I;
			N.S = ProjeterSur(R.Voie(I), Lieu, Ecart);
			if (Ecart > PresCarrefourCm)
			{
				continue;
			}
			FVector P, Sens;
			R.Position(I, N.S, 0.f, P, Sens);
			if (Nez.IsNearlyZero() || FVector::DotProduct(Nez.GetSafeNormal2D(), Sens.GetSafeNormal2D()) > 0.0)
			{
				N.DejaS = Ecart / VitesseVirage;
				Out.Add(N);
			}
		}
	}

	struct FOuverte
	{
		float Estime = 0.f;
		int32 Noeud = INDEX_NONE;
	};
	struct FMoins
	{
		bool operator()(const FOuverte& A, const FOuverte& B) const { return A.Estime < B.Estime; }
	};

	/** Ajoute à Points la voie V de S0 à S1 [cm] ; Depuis : la voie quittée au début, d'où l'on glisse vers V */
	void Tracer(const FHotPointCirculationReseau& R, int32 V, float S0, float S1, int32 Depuis, TArray<FVector>& Points)
	{
		const FHotPointCircVoie& Voie = R.Voie(V);
		float Glisse = 0.f;
		float EcartDepart = 0.f;
		if (Depuis != INDEX_NONE)
		{
			// l'écart entre les deux voies à leur début, vers la droite de V
			FVector A, DA, B, DB;
			R.Position(V, S0, 0.f, A, DA);
			R.Position(Depuis, S0, 0.f, B, DB);
			EcartDepart = static_cast<float>(FVector::DotProduct(B - A, FVector(-DA.Y, DA.X, 0.0)));
			const float Voies = FMath::Max(1.f, FMath::Abs(EcartDepart) / FMath::Max(Voie.Largeur, 100.f));
			Glisse = FMath::Min(EtalementCm * Voies, (S1 - S0) * EtalementPart);
		}
		for (float S = S0;; S = FMath::Min(S + PasCm, S1))
		{
			const float Reste = Glisse > 1.f ? EcartDepart * (1.f - FMath::SmoothStep(0.f, Glisse, S - S0)) : 0.f;
			FVector P, D;
			R.Position(V, S, Reste + HotPointRoutesPolice::DecalageLibre(R, V, S), P, D);
			// (une voie et son raccord se chevauchent parfois d'un mètre : le chemin ne revient jamais en arrière)
			const bool bRecule = Points.Num() > 1 && FVector::Dist2D(Points.Last(), P) < 400.0
				&& FVector::DotProduct((P - Points.Last()).GetSafeNormal2D(), (Points.Last() - Points[Points.Num() - 2]).GetSafeNormal2D()) < 0.0;
			if (Points.Num() == 0 || (FVector::Dist2D(Points.Last(), P) > 50.0 && !bRecule))
			{
				Points.Add(P);
			}
			if (S >= S1)
			{
				break;
			}
		}
	}
}

int32 HotPointRoutesPolice::VoieLibre(const FHotPointCirculationReseau& R, int32 Voie)
{
	for (int32 Garde = 0; Garde < 8 && R.Voie(Voie).VoisineGauche != INDEX_NONE; ++Garde)
	{
		Voie = R.Voie(Voie).VoisineGauche;
	}
	return Voie;
}

float HotPointRoutesPolice::DecalageLibre(const FHotPointCirculationReseau& R, int32 Voie, float S)
{
	using namespace HotPointRoutesPoliceForme;
	const FHotPointCircVoie& V = R.Voie(Voie);
	if (V.bRaccord || V.VoisineGauche == INDEX_NONE || V.VoisineDroite != INDEX_NONE)
	{
		return 0.f;
	}
	const float Entree = FMath::Max(FMath::Min(DecalageEntreeCm, V.Longueur / 3.f), 1.f);
	return -DecalagePart * V.Largeur * FMath::SmoothStep(0.f, 1.f, FMath::Clamp(FMath::Min(S, V.Longueur - S) / Entree, 0.f, 1.f));
}

bool HotPointRoutesPolice::PlusProche(const FHotPointCirculationReseau& R, const FVector& Lieu, FVector& Out, float& DistanceCm)
{
	int32 Voie = INDEX_NONE;
	float S = 0.f, Decalage = 0.f;
	if (!HotPointRoutesPoliceForme::Accrocher(R, Lieu, FVector::ZeroVector, Voie, S))
	{
		return false;
	}
	FVector Sens;
	R.Position(Voie, S, 0.f, Out, Sens);
	DistanceCm = static_cast<float>(FVector::Dist2D(Out, Lieu));
	return true;
}

bool HotPointRoutesPolice::PointAuHasard(const FHotPointCirculationReseau& R, const FVector& Centre, float MinCm, float MaxCm, FRandomStream& Hasard, FVector& Lieu, FVector& Direction)
{
	for (int32 Essai = 0; Essai < 24; ++Essai)
	{
		const float Angle = Hasard.FRand() * UE_TWO_PI;
		const float D = Hasard.FRandRange(MinCm, FMath::Max(MinCm, MaxCm));
		int32 Voie = INDEX_NONE;
		float S = 0.f, Decalage = 0.f;
		// un sens au hasard aussi : sinon la voie la plus proche rend toujours le même
		const FVector Sens(FMath::Cos(Angle * 3.f), FMath::Sin(Angle * 3.f), 0.f);
		const FVector Tirage = Centre + FVector(FMath::Cos(Angle) * D, FMath::Sin(Angle) * D, 0.f);
		if (!R.Projeter(Tirage, 4000.f, Voie, S, Decalage, Sens) || R.Voie(Voie).bRaccord)
		{
			continue;
		}
		const int32 Libre = VoieLibre(R, Voie);
		S = S / FMath::Max(R.Voie(Voie).Longueur, 1.f) * R.Voie(Libre).Longueur;
		R.Position(Libre, S, 0.f, Lieu, Direction);
		const float Loin = static_cast<float>(FVector::Dist2D(Lieu, Centre));
		if (Loin >= MinCm * 0.8f && Loin <= MaxCm * 1.2f)
		{
			return true;
		}
	}
	return false;
}

bool HotPointRoutesPolice::Chemin(const FHotPointCirculationReseau& R, const FVector& Depart, const FVector& Nez, const FVector& Arrivee, FHotPointCheminRoute& Out)
{
	using namespace HotPointRoutesPoliceForme;
	Out.Vider();
	const int32 N = R.NbVoies();
	FBout D, A;
	if (N == 0 || !Accrocher(R, Depart, Nez, D.Voie, D.S) || !Accrocher(R, Arrivee, FVector::ZeroVector, A.Voie, A.S))
	{
		return false;
	}

	// ---- le départ : la voie où l'on est et ses voisines ; la même place dans l'autre sens. Celles qui vont dans le dos de la voiture
	//      coûtent un demi-tour ; dans un carrefour, tous les raccords sous la voiture (elle peut encore choisir) ----
	TArray<FBout> Departs;
	AjouterCarrefour(R, D, Depart, RaccordPresCm, Nez, Departs);
	if (Departs.Num() == 0)
	{
		AjouterVoisines(R, D, Departs);
		AjouterEnFace(R, D, Depart, Departs);
	}
	FVector Lieu, Sens;
	for (FBout& B : Departs)
	{
		R.Position(B.Voie, B.S, 0.f, Lieu, Sens);
		B.bDemiTour = FVector::DotProduct(Nez.GetSafeNormal2D(), Sens.GetSafeNormal2D()) < -0.2;
		B.DejaS += B.bDemiTour ? DemiTourS : 0.f;
	}

	// ---- l'arrivée : la voie la plus proche, ses voisines, et le même endroit dans l'autre sens ----
	TArray<FBout> Arrivees;
	AjouterVoisines(R, A, Arrivees);
	FVector LieuA;
	R.Position(A.Voie, A.S, 0.f, LieuA, Sens);
	AjouterEnFace(R, A, LieuA, Arrivees);
	AjouterCarrefour(R, A, LieuA, ButCarrefourCm, FVector::ZeroVector, Arrivees);
	TMap<int32, float> ButS;
	for (const FBout& B : Arrivees)
	{
		ButS.FindOrAdd(B.Voie, B.S);
	}

	// ---- A* : les noeuds 0 à N-1 sont les voies prises à leur début ; les suivants, les départs, pris en route ----
	const int32 Total = N + Departs.Num();
	const auto VoieDe = [&Departs, N](int32 Noeud) { return Noeud < N ? Noeud : Departs[Noeud - N].Voie; };
	const auto EntreeDe = [&Departs, N](int32 Noeud) { return Noeud < N ? 0.f : Departs[Noeud - N].S; };
	TArray<float> G;
	G.Init(TNumericLimits<float>::Max(), Total);
	TArray<int32> Avant;
	Avant.Init(INDEX_NONE, Total);
	TBitArray<> Fermee(false, Total);
	TArray<FOuverte> File;
	const auto Pousser = [&](int32 Noeud, float Temps, int32 Venu)
	{
		if (!Fermee[Noeud] && Temps < G[Noeud])
		{
			G[Noeud] = Temps;
			Avant[Noeud] = Venu;
			FVector P, Dir;
			R.Position(VoieDe(Noeud), EntreeDe(Noeud), 0.f, P, Dir);
			File.HeapPush({ Temps + static_cast<float>(FVector::Dist2D(P, LieuA)) / VitesseVoie, Noeud }, FMoins());
		}
	};
	for (int32 I = 0; I < Departs.Num(); ++I)
	{
		Pousser(N + I, Departs[I].DejaS, INDEX_NONE);
	}
	int32 Fin = INDEX_NONE;
	float MeilleurTemps = TNumericLimits<float>::Max();
	while (File.Num() > 0)
	{
		FOuverte O;
		File.HeapPop(O, FMoins());
		if (O.Estime >= MeilleurTemps)
		{
			break;
		}
		if (Fermee[O.Noeud])
		{
			continue;
		}
		Fermee[O.Noeud] = true;
		const int32 Ici = VoieDe(O.Noeud);
		const FHotPointCircVoie& V = R.Voie(Ici);
		const float S = EntreeDe(O.Noeud);
		if (const float* But = ButS.Find(Ici); But && *But >= S - 1.f)
		{
			const float Temps = G[O.Noeud] + DureeDe(V, *But - S);
			if (Temps < MeilleurTemps)
			{
				MeilleurTemps = Temps;
				Fin = O.Noeud;
			}
		}
		const float AuBout = G[O.Noeud] + DureeDe(V, V.Longueur - S);
		for (const int32 Suite : V.Suivantes)
		{
			Pousser(Suite, AuBout, O.Noeud);
		}
		// changer de voie, au début d'une voie assez longue (les départs ont déjà leurs voisines)
		if (O.Noeud < N && V.Longueur > ChangementMinCm)
		{
			for (const int32 Voisine : { V.VoisineGauche, V.VoisineDroite })
			{
				if (Voisine != INDEX_NONE)
				{
					Pousser(Voisine, G[O.Noeud] + ChangementS, O.Noeud);
				}
			}
		}
	}
	if (Fin == INDEX_NONE)
	{
		return false;
	}

	// ---- les points : voie après voie ; les voisines prises à la suite n'en font qu'une, avec un glissement de l'une à l'autre ----
	TArray<int32> Noeuds;
	for (int32 Noeud = Fin; Noeud != INDEX_NONE; Noeud = Avant[Noeud])
	{
		Noeuds.Add(Noeud);
	}
	Algo::Reverse(Noeuds);
	Out.bDemiTour = Departs[Noeuds[0] - N].bDemiTour;
	const float SFin = ButS.FindChecked(VoieDe(Fin));
	for (int32 I = 0; I < Noeuds.Num(); ++I)
	{
		const int32 Premiere = VoieDe(Noeuds[I]);
		while (I + 1 < Noeuds.Num() && (R.Voie(VoieDe(Noeuds[I])).VoisineGauche == Noeuds[I + 1] || R.Voie(VoieDe(Noeuds[I])).VoisineDroite == Noeuds[I + 1]))
		{
			++I;
		}
		const int32 V = VoieDe(Noeuds[I]);
		const float S0 = EntreeDe(Noeuds[I]);
		Out.Voies.Add(V);
		Tracer(R, V, S0, FMath::Max(Noeuds[I] == Fin ? SFin : R.Voie(V).Longueur, S0), V != Premiere ? Premiere : INDEX_NONE, Out.Points);
	}
	Out.DureeS = MeilleurTemps;
	for (int32 I = 1; I < Out.Points.Num(); ++I)
	{
		Out.LongueurCm += static_cast<float>(FVector::Dist2D(Out.Points[I - 1], Out.Points[I]));
	}
	if (Out.Points.Num() == 1)
	{
		// déjà arrivé : un deuxième point devant, pour que le pilote ait une direction
		FVector P, Dir;
		R.Position(VoieDe(Fin), SFin, 0.f, P, Dir);
		Out.Points.Add(P + Dir.GetSafeNormal2D() * 300.0);
	}
	return true;
}
