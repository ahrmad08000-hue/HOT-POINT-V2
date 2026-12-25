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
		return FMath::Max(Longueur, 0.f) / VitesseDe(V) * Part;
	}

	/** La voie la plus proche : dans ce sens tout près, sinon dans n'importe quel sens, tout près puis au large */
	bool Accrocher(const FHotPointCirculationReseau& R, const FVector& Lieu, const FVector& Direction, int32& Voie, float& S)
	{
		float Decalage = 0.f;
		return R.Projeter(Lieu, PresCm, Voie, S, Decalage, Direction) || R.Projeter(Lieu, PresCm, Voie, S, Decalage) || R.Projeter(Lieu, LoinCm, Voie, S, Decalage);
	}

	/** La voie d'à côté qui va dans ce sens, tout près seulement (faire demi-tour ici) */
	bool AccrocherSens(const FHotPointCirculationReseau& R, const FVector& Lieu, const FVector& Direction, int32& Voie, float& S)
	{
		float Decalage = 0.f;
		return R.Projeter(Lieu, PresCm, Voie, S, Decalage, Direction);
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
			R.Position(V, S, Reste, P, D);
			if (Points.Num() == 0 || FVector::Dist2D(Points.Last(), P) > 50.0)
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

	// ---- le départ : la voie où l'on est, dans le sens du nez ; et celle qui va dans l'autre sens, au prix d'un demi-tour ----
	FVector Lieu, Sens;
	R.Position(D.Voie, D.S, 0.f, Lieu, Sens);
	const auto DansLeDos = [&Nez](const FVector& Direction) { return FVector::DotProduct(Nez.GetSafeNormal2D(), Direction.GetSafeNormal2D()) < -0.2; };
	D.bDemiTour = DansLeDos(Sens);
	D.DejaS = D.bDemiTour ? DemiTourS : 0.f;
	TArray<FBout> Departs;
	AjouterVoisines(R, D, Departs);
	FBout Dos;
	if (AccrocherSens(R, Depart, -Sens, Dos.Voie, Dos.S))
	{
		R.Position(Dos.Voie, Dos.S, 0.f, Lieu, Sens);
		Dos.bDemiTour = DansLeDos(Sens);
		Dos.DejaS = Dos.bDemiTour ? DemiTourS : 0.f;
		AjouterVoisines(R, Dos, Departs);
	}

	// ---- l'arrivée : la voie la plus proche, ses voisines, et le même endroit dans l'autre sens ----
	TArray<FBout> Arrivees;
	AjouterVoisines(R, A, Arrivees);
	FVector LieuA;
	R.Position(A.Voie, A.S, 0.f, LieuA, Sens);
	FBout Face;
	if (AccrocherSens(R, LieuA, -Sens, Face.Voie, Face.S))
	{
		AjouterVoisines(R, Face, Arrivees);
	}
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
		if (O.Noeud < N && V.Longueur > EtalementCm * 0.5f)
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
