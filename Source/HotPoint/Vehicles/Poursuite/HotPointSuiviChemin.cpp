// Suivre un chemin : voir HotPointSuiviChemin.h
//
// Les seuls chiffres écrits ici sont ceux de la FORME du pilote : les 10 m de marge au-delà de la distance de freinage et les 5 km/h
// d'hystérésis des pédales (donnés par la fiche T02p, tâche 6), la longueur sur laquelle se mesure la courbure du chemin, la fenêtre
// où se cherche le point le plus proche, des bornes et des conversions d'unités ; tous les réglages sont dans Data/PiloteIA.csv et
// Data/ConduitePoursuite.csv (lignes passées par l'appelant). Aucune table lue ici.

#include "Vehicles/Poursuite/HotPointSuiviChemin.h"

#include "Algo/BinarySearch.h"
#include "Vehicles/Voiture/HotPointConduitePoursuite.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointSuiviCheminForme
{
	// ---- unités ----

	constexpr float G = 9.81f;
	constexpr float KmhParMS = 3.6f;
	constexpr double CmParM = 100.0;

	// ---- forme du pilote ----

	/** Vitesse visée : sur la distance de freinage (v² / 2·frein) plus 10 m de chemin devant la voiture [m] */
	constexpr float MargeFreinageM = 10.f;
	/** Pédales : frein au-delà de la vitesse visée + 5 km/h, gaz de nouveau sous la vitesse visée - 5 km/h [km/h] */
	constexpr float HystereseKmh = 5.f;
	/**
	 * La courbure en un point : celle du cercle qui passe par lui et par les points du chemin 10 m avant et 10 m après lui (l'écart des
	 * points du fil du tour ; un chemin de FHotPointRuesVille a un point tous les 5 m et garde ses coins : mesurée de point à point,
	 * la courbure d'un coin serait celle d'un cercle de 3,5 m) [m]
	 */
	constexpr float BaseCourbureM = 10.f;
	/** Deux points du chemin plus proches que 1 cm n'en font qu'un [m] */
	constexpr double PointsConfondusM = 0.01;
	/**
	 * Le point du chemin le plus proche de la voiture se cherche de 10 m en arrière à 30 m en avant du précédent (la voiture ne fait pas
	 * 30 m en une image, et le chemin peut repasser près de lui-même, comme l'épingle du tour de la ville) ; plus de 25 m entre la voiture
	 * et cette partie du chemin : partout [m]
	 */
	constexpr double RechercheArriereM = 10.0;
	constexpr double RechercheAvantM = 30.0;
	constexpr double PerduM = 25.0;
	/**
	 * Sous 1 m/s, le volant se calcule comme à 1 m/s : la rotation voulue et celle des roues braquées y sont toutes deux proportionnelles
	 * à la vitesse, le volant qui les égale (une courbure) n'en dépend pas [m/s]
	 */
	constexpr float VitesseCalculMinMS = 1.f;
	/** Le point visé à moins de 1 m de la voiture (bout d'un chemin ouvert) : volant droit [m] */
	constexpr double ViseMinM = 1.0;
	/** Le volant qui donne la rotation voulue : RotationViseeRadS inversée par dichotomie (20 tours : à un millionième près) */
	constexpr int32 ToursVolant = 20;
	/** La vitesse d'un virage : l'adhérence latérale dépend de la vitesse ; elle varie lentement, 3 tours de calcul suffisent */
	constexpr int32 ToursVitesseVirage = 3;
	/** Une courbure plus petite n'est pas un virage [1/m] */
	constexpr float CourbureMin = 1.0e-4f;
}

namespace HotPointSuiviCheminInterne
{
	using namespace HotPointSuiviCheminForme;

	/** La plus grande vitesse [m/s] qui tient le virage de courbure Courbure [1/m] avec la part Marge de l'adhérence latérale */
	float VitesseVirageMS(float Courbure, float Marge, const FHotPointLigneConduitePoursuite& Conduite)
	{
		if (Courbure <= CourbureMin)
		{
			return TNumericLimits<float>::Max();
		}
		const float Part = FMath::Max(Marge, 0.f) * G / Courbure;
		float Vitesse = FMath::Sqrt(Part * HotPointPoursuiteCalcul::AdherenceLateraleG(0.f, Conduite));
		for (int32 Tour = 0; Tour < ToursVitesseVirage; ++Tour)
		{
			Vitesse = FMath::Sqrt(Part * HotPointPoursuiteCalcul::AdherenceLateraleG(Vitesse * KmhParMS, Conduite));
		}
		return Vitesse;
	}

	/**
	 * Le volant (-1 à 1) qui fait viser la rotation Voulue [rad/s, positive à droite] à la vitesse Vitesse [m/s, positive] : la loi de la
	 * conduite (HotPointPoursuiteCalcul::RotationViseeRadS : roues braquées, plafond de l'adhérence) inversée ; à fond si même le volant à
	 * fond ne la donne pas
	 */
	float VolantPourRotation(float Voulue, float Vitesse, const FHotPointLigneConduitePoursuite& Conduite)
	{
		const float AFond = HotPointPoursuiteCalcul::RotationViseeRadS(1.f, Vitesse, false, Conduite);
		const float Cible = FMath::Abs(Voulue);
		if (AFond <= UE_KINDA_SMALL_NUMBER || Cible <= 0.f)
		{
			return 0.f;
		}
		if (Cible >= AFond)
		{
			return FMath::Sign(Voulue);
		}
		float Bas = 0.f;
		float Haut = 1.f;
		for (int32 Tour = 0; Tour < ToursVolant; ++Tour)
		{
			const float Milieu = 0.5f * (Bas + Haut);
			if (HotPointPoursuiteCalcul::RotationViseeRadS(Milieu, Vitesse, false, Conduite) < Cible)
			{
				Bas = Milieu;
			}
			else
			{
				Haut = Milieu;
			}
		}
		return FMath::Sign(Voulue) * 0.5f * (Bas + Haut);
	}

	/** Le volant à tenir pour cette direction : la conduite adoucit les petits angles à haute vitesse (PrecisionVolant), on l'inverse */
	float ToucheDuVolant(float Direction, float Kmh)
	{
		const float P = HotPointPoursuiteCalcul::PrecisionVolant(Kmh);
		const float D = FMath::Abs(Direction);
		return P < UE_KINDA_SMALL_NUMBER ? Direction : FMath::Sign(Direction) * FMath::Clamp((FMath::Sqrt(FMath::Square(1.f - P) + 4.f * P * D) - (1.f - P)) / (2.f * P), 0.f, 1.f);
	}
}

void FHotPointSuiviChemin::DefinirChemin(TArray<FVector2D> PointsM, bool bBoucleVoulue)
{
	using namespace HotPointSuiviCheminForme;
	Points.Reset();
	Cumul.Reset();
	Courbure.Reset();
	Longueur = 0.f;
	Segment = INDEX_NONE;
	PartSegment = 0.f;
	Avancement = 0.f;
	Ecart = 0.f;
	VitesseVisee = 0.f;
	Volant = 0.f;
	// (les pédales gardent leur état : Reinitialiser)

	// les points confondus ôtés (et, bouclé, le dernier s'il revient sur le premier)
	for (const FVector2D& Point : PointsM)
	{
		if (Points.Num() == 0 || FVector2D::Distance(Points.Last(), Point) > PointsConfondusM)
		{
			Points.Add(Point);
		}
	}
	bBoucle = bBoucleVoulue;
	if (bBoucle && Points.Num() > 2 && FVector2D::Distance(Points.Last(), Points[0]) <= PointsConfondusM)
	{
		Points.Pop();
	}
	if (Points.Num() < 2)
	{
		Points.Reset();
		return;
	}

	// la distance de chaque point au premier, le long du chemin (bouclé : un de plus, le retour au premier)
	const int32 N = Points.Num();
	const int32 Segments = bBoucle ? N : N - 1;
	Cumul.SetNumUninitialized(Segments + 1);
	Cumul[0] = 0.f;
	for (int32 K = 0; K < Segments; ++K)
	{
		Cumul[K + 1] = Cumul[K] + static_cast<float>(FVector2D::Distance(Points[K], Points[(K + 1) % N]));
	}
	Longueur = Cumul.Last();

	// la courbure de chaque point : le cercle qui passe par le point du chemin BaseCourbureM avant lui, lui, et celui BaseCourbureM après
	// (chemin ouvert : sans courbure à ses bouts) ; deux points d'appui confondus (demi-tour complet) : le cercle de diamètre point-appui
	Courbure.SetNumZeroed(N);
	for (int32 I = 0; I < N; ++I)
	{
		const FVector2D& P = Points[I];
		const FVector2D A = PointA(Cumul[I] - BaseCourbureM);
		const FVector2D C = PointA(Cumul[I] + BaseCourbureM);
		const double PA = FVector2D::Distance(P, A);
		const double PC = FVector2D::Distance(P, C);
		const double AC = FVector2D::Distance(A, C);
		if (PA <= PointsConfondusM || PC <= PointsConfondusM)
		{
			continue;
		}
		Courbure[I] = AC <= PointsConfondusM ? static_cast<float>(2.0 / PA)
			: static_cast<float>(2.0 * FMath::Abs(FVector2D::CrossProduct(P - A, C - P)) / (PA * PC * AC));
	}
}

void FHotPointSuiviChemin::Reinitialiser()
{
	Pedale = EPedale::Gaz;
}

FVector2D FHotPointSuiviChemin::PointA(float DistanceM) const
{
	const int32 N = Points.Num();
	if (N == 0)
	{
		return FVector2D::ZeroVector;
	}
	if (N == 1 || Longueur <= 0.f)
	{
		return Points[0];
	}
	// bouclé : la distance ramenée dans le tour ; ouvert : bornée aux deux bouts
	float S = bBoucle ? FMath::Fmod(DistanceM, Longueur) : FMath::Clamp(DistanceM, 0.f, Longueur);
	if (S < 0.f)
	{
		S += Longueur;
	}
	const int32 Segments = Cumul.Num() - 1;
	const int32 K = FMath::Clamp(static_cast<int32>(Algo::UpperBound(Cumul, S)) - 1, 0, Segments - 1);
	const float Long = Cumul[K + 1] - Cumul[K];
	const float T = Long > UE_KINDA_SMALL_NUMBER ? FMath::Clamp((S - Cumul[K]) / Long, 0.f, 1.f) : 0.f;
	return FMath::Lerp(Points[K], Points[(K + 1) % N], static_cast<double>(T));
}

void FHotPointSuiviChemin::Projeter(const FVector2D& IciM)
{
	using namespace HotPointSuiviCheminForme;
	const int32 N = Points.Num();
	const int32 Segments = Cumul.Num() - 1;
	int32 Meilleur = INDEX_NONE;
	double MeilleurT = 0.0;
	double MeilleureDistance2 = TNumericLimits<double>::Max();
	auto Chercher = [&](bool bFenetre)
	{
		for (int32 K = 0; K < Segments; ++K)
		{
			const double Debut = Cumul[K];
			const double Long = Cumul[K + 1] - Cumul[K];
			if (bFenetre)
			{
				// la place du segment par rapport au dernier point le plus proche, le long du chemin (bouclé : par le plus court)
				double Devant = Debut - Avancement;
				if (bBoucle && Devant > 0.5 * Longueur)
				{
					Devant -= Longueur;
				}
				else if (bBoucle && Devant < -0.5 * Longueur)
				{
					Devant += Longueur;
				}
				if (Devant + Long < -RechercheArriereM || Devant > RechercheAvantM)
				{
					continue;
				}
			}
			const FVector2D& A = Points[K];
			const FVector2D AB = Points[(K + 1) % N] - A;
			const double T = Long > UE_KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(IciM - A, AB) / (Long * Long), 0.0, 1.0) : 0.0;
			const double Distance2 = FVector2D::DistSquared(IciM, A + AB * T);
			if (Distance2 < MeilleureDistance2)
			{
				MeilleureDistance2 = Distance2;
				Meilleur = K;
				MeilleurT = T;
			}
		}
	};
	if (Segment != INDEX_NONE)
	{
		Chercher(true);
	}
	if (Meilleur == INDEX_NONE || MeilleureDistance2 > FMath::Square(PerduM))
	{
		MeilleureDistance2 = TNumericLimits<double>::Max();
		Chercher(false);
	}
	Segment = Meilleur;
	PartSegment = static_cast<float>(MeilleurT);
	Avancement = static_cast<float>(Cumul[Meilleur] + MeilleurT * (Cumul[Meilleur + 1] - Cumul[Meilleur]));
	if (bBoucle && Avancement >= Longueur)
	{
		Avancement -= Longueur;
	}
	Ecart = static_cast<float>(FMath::Sqrt(MeilleureDistance2));
}

FHotPointEntreesVoiture FHotPointSuiviChemin::Conduire(const AHotPointVoiture& Voiture, const FHotPointLignePiloteIA& Pilote, const FHotPointLigneConduitePoursuite& Conduite, float VitesseMaxKmh)
{
	using namespace HotPointSuiviCheminForme;
	// la voiture, dans le plan du monde [m] : où elle est, où va son nez, sa vitesse vers le nez
	const FVector2D Ici(Voiture.GetActorLocation().X / CmParM, Voiture.GetActorLocation().Y / CmParM);
	const FVector2D Nez(Voiture.GetActorForwardVector().X, Voiture.GetActorForwardVector().Y);
	return Conduire(Ici, Nez, Voiture.GetVitesseAvantCmS() / static_cast<float>(CmParM), Pilote, Conduite, VitesseMaxKmh);
}

FHotPointEntreesVoiture FHotPointSuiviChemin::Conduire(const FVector2D& Ici, const FVector2D& NezPlan, float VitesseMS, const FHotPointLignePiloteIA& Pilote, const FHotPointLigneConduitePoursuite& Conduite, float VitesseMaxKmh)
{
	using namespace HotPointSuiviCheminForme;
	using namespace HotPointSuiviCheminInterne;
	FHotPointEntreesVoiture Touches;
	if (Points.Num() < 2)
	{
		VitesseVisee = 0.f;
		Volant = 0.f;
		return Touches;
	}

	// ---- la voiture, dans le plan du monde [m] : où elle est (Ici), où va son nez, sa vitesse vers le nez (VitesseMS) ----
	const FVector2D Avant = NezPlan.SizeSquared() > UE_KINDA_SMALL_NUMBER ? NezPlan.GetSafeNormal() : FVector2D(1.0, 0.0);
	// à droite du nez (Unreal : X avant, Y droite ; le cap tourne de X vers Y)
	const FVector2D Droite(-Avant.Y, Avant.X);
	const float VitessePositive = FMath::Max(VitesseMS, 0.f);
	Projeter(Ici);

	// ---- volant : poursuite pure vers le point du chemin à clamp(v × anticipation_s, anticipation_min_m, anticipation_max_m) devant ----
	const float Anticipation = FMath::Clamp(VitessePositive * Pilote.anticipation_s, Pilote.anticipation_min_m, FMath::Max(Pilote.anticipation_min_m, Pilote.anticipation_max_m));
	FVector2D Vise = PointA(Avancement + Anticipation);
	if (Decalage != 0.f)
	{
		const FVector2D Long = (PointA(Avancement + Anticipation + 2.f) - PointA(Avancement + Anticipation - 2.f)).GetSafeNormal();
		Vise += FVector2D(-Long.Y, Long.X) * Decalage;
	}
	const FVector2D Vers = Vise - Ici;
	const double Distance = Vers.Size();
	Volant = 0.f;
	// la courbure de l'arc qui mène au point visé (2·sin(α)/distance : la rotation voulue est la vitesse × cette courbure) [1/m]
	float CourbureArc = 0.f;
	if (Distance > ViseMinM)
	{
		// sin(α), α : du nez vers le point visé, positif à droite ; le point visé derrière la voiture : ±1 (le plus serré de son côté)
		const double DevantM = FVector2D::DotProduct(Vers, Avant);
		const double CoteM = FVector2D::DotProduct(Vers, Droite);
		const double Sinus = DevantM >= 0.0 ? CoteM / Distance : (CoteM >= 0.0 ? 1.0 : -1.0);
		CourbureArc = static_cast<float>(2.0 * Sinus / Distance);
		const float VitesseCalcul = FMath::Max(VitessePositive, VitesseCalculMinMS);
		Volant = ToucheDuVolant(VolantPourRotation(VitesseCalcul * CourbureArc, VitesseCalcul, Conduite), VitesseCalcul * KmhParMS);
	}

	// ---- vitesse visée : le virage le plus serré sur la distance de freinage + 10 m de chemin devant la voiture ----
	const float Freinage = FMath::Max(Conduite.frein_g * G, UE_KINDA_SMALL_NUMBER);
	const float Regard = FMath::Square(VitessePositive) / (2.f * Freinage) + MargeFreinageM;
	const int32 N = Points.Num();
	const int32 Segments = Cumul.Num() - 1;
	const int32 Suivant = Segment + 1;
	float Visee = FMath::Max(VitesseMaxKmh, 0.f) / KmhParMS;
	// l'arc que la voiture doit tenir tout de suite pour rejoindre le point visé : tant qu'elle n'a pas fini de tourner (le virage déjà
	// derrière le point du chemin le plus proche d'elle, comme à la sortie d'une épingle), elle n'accélère pas au-delà de ce qu'il permet
	Visee = FMath::Min(Visee, VitesseVirageMS(FMath::Abs(CourbureArc), Pilote.marge_adherence, Conduite));
	// au point de la voiture : la courbure entre les deux bouts de son segment ; puis chaque point devant elle, tant qu'il est à moins de
	// Regard (la distance jusqu'à lui, le long du chemin, comptée segment après segment)
	Visee = FMath::Min(Visee, VitesseVirageMS(FMath::Lerp(Courbure[Segment], Courbure[Suivant % N], PartSegment), Pilote.marge_adherence, Conduite));
	float Devant = (Cumul[Suivant] - Cumul[Segment]) * (1.f - PartSegment);
	for (int32 Pas = 0; Pas < N && Devant <= Regard; ++Pas)
	{
		const int32 I = Suivant + Pas;
		if (!bBoucle && I >= N)
		{
			break;
		}
		Visee = FMath::Min(Visee, VitesseVirageMS(Courbure[I % N], Pilote.marge_adherence, Conduite));
		// le segment qui part de ce point (chemin ouvert : aucun après le dernier point)
		const int32 Apres = I % N;
		if (Apres >= Segments)
		{
			break;
		}
		Devant += Cumul[Apres + 1] - Cumul[Apres];
	}
	VitesseVisee = Visee * KmhParMS;

	// ---- pédales, tout ou rien : gaz jusqu'à la vitesse visée ; frein au-delà de la vitesse visée + l'hystérésis, jusqu'à la vitesse
	//      visée ; entre les deux, ni l'un ni l'autre (le gaz revient sous la vitesse visée - l'hystérésis) ----
	const float Kmh = VitesseMS * KmhParMS;
	switch (Pedale)
	{
	case EPedale::Gaz:
		Pedale = Kmh > VitesseVisee + HystereseKmh ? EPedale::Frein : (Kmh >= VitesseVisee ? EPedale::Libre : EPedale::Gaz);
		break;
	case EPedale::Libre:
		Pedale = Kmh > VitesseVisee + HystereseKmh ? EPedale::Frein : (Kmh < VitesseVisee - HystereseKmh ? EPedale::Gaz : EPedale::Libre);
		break;
	case EPedale::Frein:
		Pedale = Kmh <= VitesseVisee ? EPedale::Libre : EPedale::Frein;
		break;
	}
	Touches.Gaz = Pedale == EPedale::Gaz ? 1.f : 0.f;
	Touches.Frein = Pedale == EPedale::Frein ? 1.f : 0.f;
	Touches.Volant = Volant;
	return Touches;
}
