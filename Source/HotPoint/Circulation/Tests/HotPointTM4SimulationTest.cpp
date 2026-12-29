// Essais de la circulation sans monde (fiche TASKS/TM4-circulation.md, étape 9) :
//   HotPoint.TM4.Voies.Ville           : le réseau des voies de la vraie carte (Graphe_VilleNeuve.json) : voies, raccords, feux, sens
//                                        des giratoires, aucune voie sans suite, tout relié ; image vue du dessus
//   HotPoint.TM4.Simulation.Ville      : 150 voitures pendant 10 minutes sur la vraie carte : aucun chevauchement, aucun feu grillé,
//                                        aucun conflit dans un carrefour, personne bloqué ; vitesse moyenne
//   HotPoint.TM4.Simulation.Reactions  : suivi et arrêt derrière un obstacle, feu rouge, virage, voiture d'urgence (se ranger), coup
//                                        de feu (panique), contournement par une autre voie et par la voie d'en face, joueur bloqué
// Bilans : Saved/Claude/TM4/*.txt et *.svg.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS

#include "Circulation/HotPointCirculationDonnees.h"
#include "Circulation/HotPointCirculationReseau.h"
#include "Circulation/HotPointCirculationSimulation.h"
#include "Circulation/Tests/HotPointTM4Outils.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"

namespace HotPointTM4Sim
{
	bool Charger(FAutomationTestBase* Test, FHotPointCircDonnees& D, FHotPointCirculationReseau& R, const FString& Json = FString())
	{
		FString Erreur;
		if (!Test->TestTrue(FString::Printf(TEXT("CSV de la circulation lus (%s)"), *Erreur), D.Charger(HotPointTM4Outils::DossierData(), Erreur)))
		{
			return false;
		}
		const bool bOk = Json.IsEmpty() ? R.ConstruireDepuisDossier(HotPointTM4Outils::DossierData(), D, Erreur)
			: R.Construire(Json, D, TArray<FVector>(), Erreur);
		return Test->TestTrue(FString::Printf(TEXT("Réseau construit (%s)"), *Erreur), bOk);
	}

	float LacetTotal(const FHotPointCircVoie& V)
	{
		float T = 0.f;
		for (int32 I = 1; I + 1 < V.Points.Num(); ++I)
		{
			const FVector A = (V.Points[I] - V.Points[I - 1]).GetSafeNormal2D();
			const FVector B = (V.Points[I + 1] - V.Points[I]).GetSafeNormal2D();
			T += FMath::RadiansToDegrees(FMath::Atan2(A.X * B.Y - A.Y * B.X, A.X * B.X + A.Y * B.Y));
		}
		return T;
	}

	bool RectanglesSeTouchent(const FVector& CA, const FVector& DA, float LA, float WA, const FVector& CB, const FVector& DB, float LB, float WB)
	{
		const FVector2D Axes[4] = { FVector2D(DA.X, DA.Y).GetSafeNormal(), FVector2D(-DA.Y, DA.X).GetSafeNormal(),
			FVector2D(DB.X, DB.Y).GetSafeNormal(), FVector2D(-DB.Y, DB.X).GetSafeNormal() };
		const FVector2D T(CB.X - CA.X, CB.Y - CA.Y);
		for (const FVector2D& Ax : Axes)
		{
			const float RA = LA * FMath::Abs(FVector2D::DotProduct(Axes[0], Ax)) + WA * FMath::Abs(FVector2D::DotProduct(Axes[1], Ax));
			const float RB = LB * FMath::Abs(FVector2D::DotProduct(Axes[2], Ax)) + WB * FMath::Abs(FVector2D::DotProduct(Axes[3], Ax));
			if (FMath::Abs(FVector2D::DotProduct(T, Ax)) > RA + RB)
			{
				return false;
			}
		}
		return FMath::Abs(CA.Z - CB.Z) < 300.f;
	}
}

// ---------------------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM4ReseauVilleTest, "HotPoint.TM4.Voies.Ville", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM4ReseauVilleTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTM4Sim;
	FHotPointCircDonnees D;
	FHotPointCirculationReseau R;
	const double Debut = FPlatformTime::Seconds();
	if (!Charger(this, D, R))
	{
		return false;
	}
	const double DureeS = FPlatformTime::Seconds() - Debut;
	TArray<FString> Bilan;
	int32 Raccords = 0, Feux = 0, Conflits = 0, Giratoires = 0, GiratoiresAGauche = 0, Courtes = 0;
	double Km = 0.0;
	for (const FHotPointCircVoie& V : R.Voies)
	{
		if (V.Longueur <= 0.f)
		{
			continue;
		}
		Raccords += V.bRaccord ? 1 : 0;
		Conflits += V.Conflits.Num();
		Km += V.bRaccord ? 0.0 : V.Longueur / 100000.0;
		Courtes += (!V.bRaccord && V.Longueur < 500.f) ? 1 : 0;
		if (!V.bRaccord && R.NomsTypes.IsValidIndex(V.TypeRoute) && R.NomsTypes[V.TypeRoute] == TEXT("GIRATOIRE"))
		{
			++Giratoires;
			GiratoiresAGauche += LacetTotal(V) < 0.f ? 1 : 0;
		}
	}
	for (const FHotPointCircCarrefour& K : R.Carrefours)
	{
		Feux += K.bFeux ? 1 : 0;
	}
	// tout relié : depuis une voie d'apparition, combien de voies atteint-on ?
	TArray<bool> Vu;
	Vu.SetNumZeroed(R.NbVoies());
	TArray<int32> Pile = { R.VoiesApparition[0] };
	int32 Atteintes = 0;
	while (Pile.Num() > 0)
	{
		const int32 V = Pile.Pop();
		if (Vu[V])
		{
			continue;
		}
		Vu[V] = true;
		++Atteintes;
		for (int32 S : R.Voie(V).Suivantes)
		{
			Pile.Add(S);
		}
	}
	int32 Utiles = 0;
	for (const FHotPointCircVoie& V : R.Voies)
	{
		Utiles += V.Longueur > 0.f ? 1 : 0;
	}
	// et en arrière (précédentes) : les voies atteintes dans les deux sens forment le grand réseau où l'on peut aller et revenir
	TArray<bool> VuArriere;
	VuArriere.SetNumZeroed(R.NbVoies());
	Pile = { R.VoiesApparition[0] };
	while (Pile.Num() > 0)
	{
		const int32 V = Pile.Pop();
		if (VuArriere[V])
		{
			continue;
		}
		VuArriere[V] = true;
		for (int32 P : R.Voie(V).Precedentes)
		{
			Pile.Add(P);
		}
	}
	int32 AllerRetour = 0;
	for (int32 V = 0; V < R.NbVoies(); ++V)
	{
		AllerRetour += (Vu[V] && VuArriere[V]) ? 1 : 0;
	}
	// la projection retrouve la voie (milieu de chaque voie d'apparition)
	int32 ProjOk = 0;
	for (int32 V : R.VoiesApparition)
	{
		FVector L, Dir;
		R.Position(V, R.Voie(V).Longueur * 0.5f, 0.f, L, Dir);
		int32 VP;
		float SP, DP;
		if (R.Projeter(L, 100.f, VP, SP, DP, Dir) && (VP == V || FMath::Abs(DP) < 5.f))
		{
			++ProjOk;
		}
	}
	Bilan.Add(FString::Printf(TEXT("Réseau de la carte construit en %.2f s : %d noeuds du plan, %d arêtes roulables"), DureeS, R.NbNoeuds, R.NbAretesRoulables));
	Bilan.Add(FString::Printf(TEXT("%d voies (%d raccords dans les carrefours), %.1f km de voies, %d voies d'apparition"), Utiles, Raccords, Km, R.VoiesApparition.Num()));
	Bilan.Add(FString::Printf(TEXT("%d carrefours dont %d à feux (feux de Mobilier_VilleNeuve.csv) ; %d paires de raccords en conflit"), R.Carrefours.Num(), Feux, Conflits / 2));
	Bilan.Add(FString::Printf(TEXT("Giratoires : %d voies, %d tournent à gauche (conduite à droite)"), Giratoires, GiratoiresAGauche));
	Bilan.Add(FString::Printf(TEXT("Voies sans suite : %d ; atteintes depuis une voie : %d / %d, aller et retour : %d ; projection retrouvée : %d / %d ; voies < 5 m : %d"),
		R.NbVoiesSansSuite, Atteintes, Utiles, AllerRetour, ProjOk, R.VoiesApparition.Num(), Courtes));
	IFileManager::Get().MakeDirectory(*HotPointTM4Outils::DossierSortie(), true);
	FFileHelper::SaveStringArrayToFile(Bilan, *(HotPointTM4Outils::DossierSortie() / TEXT("reseau.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	{
		// export des voies (diagnostic hors d'Unreal) : une ligne par voie
		TArray<FString> Export = { TEXT("voie;raccord;arete;type;noeud_debut;noeud_fin;carrefour;phase;rang;n;longueur;suivantes;conflits;points") };
		for (int32 V = 0; V < R.NbVoies(); ++V)
		{
			const FHotPointCircVoie& Voie = R.Voie(V);
			FString Pts, Su, Co;
			for (const FVector& P : Voie.Points)
			{
				Pts += FString::Printf(TEXT("%.0f:%.0f:%.0f|"), P.X, P.Y, P.Z);
			}
			for (int32 X : Voie.Suivantes) { Su += FString::Printf(TEXT("%d|"), X); }
			for (int32 X : Voie.Conflits) { Co += FString::Printf(TEXT("%d|"), X); }
			Export.Add(FString::Printf(TEXT("%d;%d;%d;%s;%d;%d;%d;%d;%d;%d;%.0f;%s;%s;%s"), V, Voie.bRaccord ? 1 : 0, Voie.Arete,
				R.NomsTypes.IsValidIndex(Voie.TypeRoute) ? *R.NomsTypes[Voie.TypeRoute].ToString() : TEXT("?"), Voie.NoeudDebut, Voie.NoeudFin,
				Voie.Carrefour, Voie.Phase, Voie.Rang, Voie.NbVoiesSens, Voie.Longueur, *Su, *Co, *Pts));
		}
		FFileHelper::SaveStringArrayToFile(Export, *(HotPointTM4Outils::DossierSortie() / TEXT("voies.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
	HotPointTM4Outils::EcrireSvg(HotPointTM4Outils::DossierSortie() / TEXT("reseau.svg"), R, nullptr, TEXT("TM4 : voies de L_VilleNeuve (gris), raccords (bleu), feux (rouge)"));
	for (const FString& L : Bilan)
	{
		AddInfo(L);
	}
	TestTrue(TEXT("Au moins 300 voies et 30 km"), Utiles >= 300 && Km >= 30.0);
	TestTrue(TEXT("Des carrefours à feux (la carte en a)"), Feux > 0);
	TestEqual(TEXT("Aucune voie sans suite"), R.NbVoiesSansSuite, 0);
	TestTrue(TEXT("Tout relié (95 % des voies : on y va et on en revient)"), AllerRetour >= Utiles * 95 / 100);
	TestEqual(TEXT("Aucune voie de moins de 5 m (hors raccords)"), Courtes, 0);
	TestEqual(TEXT("Giratoires : tous tournent à gauche"), GiratoiresAGauche, Giratoires);
	TestTrue(TEXT("Projection : 99 % des voies retrouvées"), ProjOk >= R.VoiesApparition.Num() * 99 / 100);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM4SimulationVilleTest, "HotPoint.TM4.Simulation.Ville", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM4SimulationVilleTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTM4Sim;
	FHotPointCircDonnees D;
	FHotPointCirculationReseau R;
	if (!Charger(this, D, R))
	{
		return false;
	}
	FHotPointCircParams P;
	P.Lire(D);
	FHotPointCirculationSimulation Sim;
	Sim.Initialiser(&R, P);
	FRandomStream H(4242);
	constexpr int32 Nombre = 150;
	int32 Essais = 0;
	while (Sim.NbActifs() < Nombre && Essais++ < 5000)
	{
		const int32 V = R.VoiesApparition[H.RandRange(0, R.VoiesApparition.Num() - 1)];
		const float S = H.FRandRange(500.f, FMath::Max(600.f, R.Voie(V).Longueur - 500.f));
		if (Sim.PlaceLibre(V, S, 2000.f))
		{
			Sim.Ajouter(V, S, R.Voie(V).VitesseMax * 0.7f, D.Modeles[H.RandRange(0, D.Modeles.Num() - 1)], 0, H.RandRange(1, 1 << 20));
		}
	}
	TestEqual(TEXT("150 voitures posées"), Sim.NbActifs(), Nombre);

	constexpr float Dt = 1.f / 30.f;
	constexpr int32 Pas = 30 * 600; // 10 minutes
	int32 Chevauchements = 0, FeuxGrilles = 0, ConflitsVus = 0, ArretsFeu = 0;
	double SommeV = 0.0;
	int64 NbV = 0;
	float ArretMax = 0.f;
	FString ArretMaxInfo;
	TArray<int32> VoieAvant;
	VoieAvant.SetNum(Sim.Agents.Num());
	for (int32 I = 0; I < Sim.Agents.Num(); ++I)
	{
		VoieAvant[I] = Sim.Agents[I].Voie;
	}
	TArray<FString> Paires = { TEXT("t;voie_a;s_a;voie_b;s_b;xa;ya;xb;yb") };
	// 100 piétons qui marchent sur les trottoirs (1,4 m/s) : la simulation les reçoit comme obstacles à chaque pas, comme en jeu
	constexpr int32 NbPietons = 100;
	TArray<FHotPointCircObstacle> Pietons;
	struct FPieton { int32 Voie; float S; float Sens; };
	TArray<FPieton> Marche;
	TArray<int32> Bords;
	for (int32 V : R.VoiesApparition)
	{
		if (R.Voie(V).VoisineDroite == INDEX_NONE && !R.Voie(V).bRaccord)
		{
			Bords.Add(V);
		}
	}
	for (int32 I = 0; I < NbPietons && Bords.Num() > 0; ++I)
	{
		const int32 V = Bords[H.RandRange(0, Bords.Num() - 1)];
		Marche.Add({ V, static_cast<float>(H.FRandRange(0.f, R.Voie(V).Longueur)), H.FRand() < 0.5f ? 1.f : -1.f });
		FHotPointCircObstacle O;
		O.DemiLongueur = O.DemiLargeur = 30.f;
		Pietons.Add(O);
	}
	// chaque piéton marche sur le trottoir de la voie de droite (2,5 m au-delà du bord) et fait demi-tour au bout
	auto PlacerPietons = [&](float PasPieton)
	{
		for (int32 I = 0; I < Pietons.Num(); ++I)
		{
			FPieton& M = Marche[I];
			const FHotPointCircVoie& VP = R.Voie(M.Voie);
			M.S += M.Sens * 140.f * PasPieton;
			if (M.S < 0.f || M.S > VP.Longueur)
			{
				M.Sens = -M.Sens;
				M.S = FMath::Clamp(M.S, 0.f, VP.Longueur);
			}
			FVector L, Dir;
			R.Position(M.Voie, M.S, VP.Largeur * 0.5f + 250.f, L, Dir);
			Pietons[I].Lieu = L;
			Pietons[I].Vitesse = Dir * (140.f * M.Sens);
			Pietons[I].Avant = Dir * M.Sens;
		}
	};
	PlacerPietons(0.f);
	TestEqual(TEXT("100 piétons sur les trottoirs"), Pietons.Num(), NbPietons);
	auto De = [&](int32 V) { return R.Voie(V).Precedentes.Num() > 0 ? R.Voie(V).Precedentes[0] : -1; };
	auto Vers = [&](int32 V) { return R.Voie(V).Suivantes.Num() > 0 ? R.Voie(V).Suivantes[0] : -1; };
	double TempsAvancer = 0.0;
	TArray<FString> Avant;
	Avant.SetNum(Sim.Agents.Num());
	const double Debut = FPlatformTime::Seconds();
	for (int32 K = 0; K < Pas; ++K)
	{
		const double Temps = K * Dt;
		PlacerPietons(Dt);
		for (int32 I = 0; I < Sim.Agents.Num(); ++I)
		{
			const FHotPointCircAgent& G = Sim.Agents[I];
			Avant[I] = FString::Printf(TEXT("voie %d s %.0f/%.0f v %.0f raison %d écart %.0f route %d réservation %d"), G.Voie, G.S, R.Voie(G.Voie).Longueur, G.V,
				static_cast<int32>(G.Raison), G.Ecart, G.Route.Num() > 0 ? G.Route[0] : -1, G.Reservation);
		}
		const double AvantPas = FPlatformTime::Seconds();
		Sim.Avancer(Dt, Temps, Pietons, TArray<FVector>());
		TempsAvancer += FPlatformTime::Seconds() - AvantPas;
		for (int32 I = 0; I < Sim.Agents.Num(); ++I)
		{
			const FHotPointCircAgent& G = Sim.Agents[I];
			if (!G.bActif)
			{
				continue;
			}
			SommeV += G.V;
			++NbV;
			if (G.TempsArret > ArretMax)
			{
				ArretMax = G.TempsArret;
				ArretMaxInfo = FString::Printf(TEXT("agent %d, voie %d (%s, longueur %.0f, vitesse %.0f), carrefour %d, raison %d, à %.0f s ; s %.0f, visée %.0f, écart %.0f, route %d (suite %d, vitesse %.0f), décalage %.0f vers %.0f, rangement %.1f, contournement %.1f, obstacle %.1f, réservation %d, forcer %d"),
					I, G.Voie, R.Voie(G.Voie).bRaccord ? TEXT("raccord") : TEXT("voie"), R.Voie(G.Voie).Longueur, R.Voie(G.Voie).VitesseMax,
					R.Voie(G.Voie).Carrefour, static_cast<int32>(G.Raison), Temps, G.S, G.VVisee, G.Ecart, G.Route.Num(),
					G.Route.Num() > 0 ? G.Route[0] : -1, G.Route.Num() > 0 ? R.Voie(G.Route[0]).VitesseMax : -1.f, G.Decalage, G.DecalageCible,
					G.Rangement, G.Contournement, G.TempsObstacle, G.Reservation, G.bForcerPassage ? 1 : 0);
			}
			ArretsFeu += (G.Raison == EHotPointCircRaison::Feu && G.V < 30.f) ? 1 : 0;
			if (G.Voie != VoieAvant[I])
			{
				// entrée dans un raccord : le feu de la voie d'avant n'était pas rouge depuis plus de 2 s (rouge de dégagement)
				const FHotPointCircVoie& Nouvelle = R.Voie(G.Voie);
				if (Nouvelle.bRaccord && Nouvelle.Precedentes.Num() > 0
					&& R.Feu(Nouvelle.Precedentes[0], Temps - P.FeuDegagement, P.FeuVert, P.FeuJaune, P.FeuDegagement) == EHotPointCircFeu::Rouge
					&& R.Feu(Nouvelle.Precedentes[0], Temps, P.FeuVert, P.FeuJaune, P.FeuDegagement) == EHotPointCircFeu::Rouge)
				{
					++FeuxGrilles;
					if (FeuxGrilles <= 5)
					{
						float Depuis = 0.f;
						while (Depuis < 60.f && R.Feu(Nouvelle.Precedentes[0], Temps - Depuis, P.FeuVert, P.FeuJaune, P.FeuDegagement) == EHotPointCircFeu::Rouge)
						{
							Depuis += 0.1f;
						}
						AddInfo(FString::Printf(TEXT("Feu grillé à %.1f s : agent %d, raccord %d (carrefour %d, depuis %d ; voie d'avant de l'agent %d), rouge depuis %.1f s, vitesse %.0f, raison %d, forcer %d, panique %.1f, rangement %.1f, contournement %.1f, décalage %.0f"),
							Temps, I, G.Voie, Nouvelle.Carrefour, Nouvelle.Precedentes[0], VoieAvant[I], Depuis, G.V, static_cast<int32>(G.Raison),
							G.bForcerPassage ? 1 : 0, G.Panique, G.Rangement, G.Contournement, G.Decalage));
						AddInfo(FString::Printf(TEXT("   au pas d'avant : %s ; feu de la voie d'avant au pas d'avant %d (0 vert, 1 jaune, 2 rouge)"), *Avant[I],
							static_cast<int32>(R.Feu(VoieAvant[I], Temps - Dt, P.FeuVert, P.FeuJaune, P.FeuDegagement))));
					}
				}
				VoieAvant[I] = G.Voie;
			}
		}
		if (K % 15 == 0)
		{
			// chevauchements (rectangles des caisses) et conflits dans les carrefours
			TArray<FVector> Lieux, Sens;
			TArray<int32> Index;
			for (int32 I = 0; I < Sim.Agents.Num(); ++I)
			{
				if (Sim.Agents[I].bActif)
				{
					FVector L, Dir;
					Sim.Pose(Sim.Agents[I], L, Dir);
					Lieux.Add(L);
					Sens.Add(Dir);
					Index.Add(I);
				}
			}
			for (int32 A = 0; A < Index.Num(); ++A)
			{
				for (int32 B = A + 1; B < Index.Num(); ++B)
				{
					if (FVector::DistSquared2D(Lieux[A], Lieux[B]) > FMath::Square(800.f))
					{
						continue;
					}
					const FHotPointCircAgent& GA = Sim.Agents[Index[A]];
					const FHotPointCircAgent& GB = Sim.Agents[Index[B]];
					if (RectanglesSeTouchent(Lieux[A], Sens[A], GA.DemiLongueur - 10.f, GA.DemiLargeur - 10.f, Lieux[B], Sens[B], GB.DemiLongueur - 10.f, GB.DemiLargeur - 10.f))
					{
						++Chevauchements;
						if (Chevauchements <= 300)
						{
							Paires.Add(FString::Printf(TEXT("%.1f;%d;%.0f;%d;%.0f;%.0f;%.0f;%.0f;%.0f"), Temps, GA.Voie, GA.S, GB.Voie, GB.S, Lieux[A].X, Lieux[A].Y, Lieux[B].X, Lieux[B].Y));
						}
						if (Chevauchements <= 8)
						{
							AddInfo(FString::Printf(TEXT("Chevauchement à %.1f s : agents %d et %d, voies %d (%s, carrefour %d, de %d vers %d) et %d (%s, carrefour %d, de %d vers %d), abscisses %.0f et %.0f, vitesses %.0f et %.0f, raisons %d et %d, décalages %.0f et %.0f, en conflit %d"), Temps,
								Index[A], Index[B], GA.Voie, R.Voie(GA.Voie).bRaccord ? TEXT("raccord") : TEXT("voie"), R.Voie(GA.Voie).Carrefour, De(GA.Voie), Vers(GA.Voie),
								GB.Voie, R.Voie(GB.Voie).bRaccord ? TEXT("raccord") : TEXT("voie"), R.Voie(GB.Voie).Carrefour, De(GB.Voie), Vers(GB.Voie),
								GA.S, GB.S, GA.V, GB.V, static_cast<int32>(GA.Raison), static_cast<int32>(GB.Raison), GA.Decalage, GB.Decalage,
								R.Voie(GA.Voie).Conflits.Contains(GB.Voie) ? 1 : 0));
							AddInfo(FString::Printf(TEXT("   au pas d'avant : agent %d %s ; agent %d %s"), Index[A], *Avant[Index[A]], Index[B], *Avant[Index[B]]));
							for (const FHotPointCircAgent* GX : { &GA, &GB })
							{
								const FHotPointCircVoie& VX = R.Voie(GX->Voie);
								if (VX.bRaccord && VX.Points.Num() >= 2)
								{
									const FVector D0 = (VX.Points[1] - VX.Points[0]).GetSafeNormal2D();
									const FVector D1 = (VX.Points.Last() - VX.Points[VX.Points.Num() - 2]).GetSafeNormal2D();
									AddInfo(FString::Printf(TEXT("   raccord %d : virage de %.0f°, longueur %.0f, %d points, de %d (et %d autres arrivées sur sa sortie)"), GX->Voie,
										FMath::RadiansToDegrees(FMath::Atan2(D0.X * D1.Y - D0.Y * D1.X, FVector::DotProduct(D0, D1))), VX.Longueur, VX.Points.Num(), De(GX->Voie),
										VX.Suivantes.Num() > 0 ? R.Voie(VX.Suivantes[0]).Precedentes.Num() - 1 : -1));
								}
							}
						}
					}
					if (GA.Voie != GB.Voie && R.Voie(GA.Voie).bRaccord && R.Voie(GA.Voie).Conflits.Contains(GB.Voie))
					{
						++ConflitsVus;
					}
				}
			}
		}
	}
	const double DureeCalcul = FPlatformTime::Seconds() - Debut;
	FFileHelper::SaveStringArrayToFile(Paires, *(HotPointTM4Outils::DossierSortie() / TEXT("chevauchements.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	const double VMoyKmh = NbV > 0 ? SommeV / NbV * 0.036 : 0.0;
	int32 Bloquees = 0;
	for (int32 I = 0; I < Sim.Agents.Num(); ++I)
	{
		const FHotPointCircAgent& G = Sim.Agents[I];
		if (!G.bActif || G.TempsArret <= 60.f)
		{
			continue;
		}
		++Bloquees;
		if (Bloquees > 4)
		{
			continue;
		}
		FString Txt = FString::Printf(TEXT("Bloquée : agent %d, voie %d (%s, carrefour %d), s %.0f/%.0f, raison %d, écart %.0f, arrêt %.0f s, réservation %d"), I, G.Voie,
			R.Voie(G.Voie).bRaccord ? TEXT("raccord") : TEXT("voie"), R.Voie(G.Voie).Carrefour, G.S, R.Voie(G.Voie).Longueur, static_cast<int32>(G.Raison), G.Ecart,
			G.TempsArret, G.Reservation);
		const int32 Voulu = R.Voie(G.Voie).bRaccord ? G.Voie : (G.Route.Num() > 0 ? G.Route[0] : -1);
		if (Voulu != INDEX_NONE && R.Voie(Voulu).bRaccord)
		{
			const FHotPointCircVoie& Rc = R.Voie(Voulu);
			FString Qui;
			int32 Dedans = 0;
			for (int32 J = 0; J < Sim.Agents.Num(); ++J)
			{
				const FHotPointCircAgent& A = Sim.Agents[J];
				if (J != I && A.bActif && (A.Voie == Voulu || Rc.Conflits.Contains(A.Voie) || A.Reservation == Voulu || Rc.Conflits.Contains(A.Reservation)))
				{
					++Dedans;
					if (Qui.Len() < 400)
					{
						Qui += FString::Printf(TEXT(" [%d voie %d réserve %d v %.0f raison %d arrêt %.0f s]"), J, A.Voie, A.Reservation, A.V, static_cast<int32>(A.Raison), A.TempsArret);
					}
				}
			}
			const int32 Sortie = Rc.Suivantes.Num() > 0 ? Rc.Suivantes[0] : -1;
			int32 SurSortie = 0;
			float PremierS = 1.e9f;
			FString Premier;
			for (int32 J = 0; J < Sim.Agents.Num(); ++J)
			{
				const FHotPointCircAgent& A = Sim.Agents[J];
				if (A.bActif && A.Voie == Sortie)
				{
					++SurSortie;
					if (A.S < PremierS)
					{
						PremierS = A.S;
						Premier = FString::Printf(TEXT(" ; la première : agent %d s %.0f v %.0f raison %d arrêt %.0f s"), J, A.S, A.V, static_cast<int32>(A.Raison), A.TempsArret);
					}
				}
			}
			// l'occupation tenue par la simulation (ce que lit EssayerReserver) : une entrée périmée bloque le carrefour pour toujours
			FString Tenus;
			for (const TPair<int32, TArray<int32>>& O : Sim.Occupations())
			{
				if (O.Key != Voulu && !Rc.Conflits.Contains(O.Key))
				{
					continue;
				}
				for (int32 J : O.Value)
				{
					if (J == I || Tenus.Len() > 500)
					{
						continue;
					}
					const FHotPointCircAgent& A = Sim.Agents[J];
					Tenus += FString::Printf(TEXT(" [raccord %d tenu par %d : actif %d, état %d, voie %d, réserve %d]"), O.Key, J, A.bActif ? 1 : 0,
						static_cast<int32>(A.Etat), A.Voie, A.Reservation);
				}
			}
			int32 PietonsSortie = 0;
			if (Rc.Suivantes.Num() > 0)
			{
				const FHotPointCircVoie& VSo = R.Voie(Rc.Suivantes[0]);
				for (const FHotPointCircObstacle& Pi : Pietons)
				{
					for (int32 K = 0; K < VSo.Points.Num() && VSo.S[K] < 2000.f; ++K)
					{
						if (FVector::Dist2D(Pi.Lieu, VSo.Points[K]) < VSo.Largeur * 0.5f + 100.f)
						{
							++PietonsSortie;
							break;
						}
					}
				}
			}
			Txt += FString::Printf(TEXT(" ; occupation tenue :%s ; piétons sur les 20 premiers m de la sortie : %d"), Tenus.IsEmpty() ? TEXT(" aucune") : *Tenus, PietonsSortie);
			Txt += FString::Printf(TEXT(" ; raccord voulu %d (de %d, %d conflits) : %d voitures dedans, en conflit ou qui les réservent%s ; sortie %d (longueur %.0f) : %d voitures%s"),
				Voulu, De(Voulu), Rc.Conflits.Num(), Dedans, *Qui, Sortie, Sortie != INDEX_NONE ? R.Voie(Sortie).Longueur : -1.f, SurSortie, *Premier);
		}
		// le feu de sa voie sur un cycle entier (une lettre par seconde : V vert, J jaune, R rouge)
		{
			const FHotPointCircVoie& VB = R.Voie(G.Voie);
			FString Cycle;
			for (int32 Sec = 0; Sec < 60; ++Sec)
			{
				const EHotPointCircFeu F = R.Feu(G.Voie, 600.0 + Sec, P.FeuVert, P.FeuJaune, P.FeuDegagement);
				Cycle += F == EHotPointCircFeu::Vert ? TEXT("V") : (F == EHotPointCircFeu::Jaune ? TEXT("J") : TEXT("R"));
			}
			const int32 NbPh = R.Carrefours.IsValidIndex(VB.Carrefour) ? R.Carrefours[VB.Carrefour].NbPhases : -1;
			Txt += FString::Printf(TEXT(" ; feu : phase %d sur %d, sur 60 s : %s"), VB.Phase, NbPh, *Cycle);
			FString Bloqueur = TEXT("aucun");
			if (Sim.Agents.IsValidIndex(G.DernierBloqueur))
			{
				const FHotPointCircAgent& Bq = Sim.Agents[G.DernierBloqueur];
				const int32 VBq = Bq.Reservation != INDEX_NONE ? Bq.Reservation : Bq.Voie;
				Bloqueur = FString::Printf(TEXT("agent %d (voie %d, raccord %d : phase %d, carrefour %d, depuis %d dont la phase est %d)"), G.DernierBloqueur, Bq.Voie, VBq,
					R.Voies.IsValidIndex(VBq) ? R.Voie(VBq).Phase : -9, R.Voies.IsValidIndex(VBq) ? R.Voie(VBq).Carrefour : -9,
					R.Voies.IsValidIndex(VBq) ? De(VBq) : -9, R.Voies.IsValidIndex(VBq) && De(VBq) >= 0 ? R.Voie(De(VBq)).Phase : -9);
			}
			Txt += FString::Printf(TEXT(" ; refus : priorité %d, conflit %d, sortie %d ; dernier bloqueur %s"), G.NbRefusPriorite, G.NbRefusConflit, G.NbRefusSortie, *Bloqueur);
			for (int32 Q = FMath::Max(0, G.NbRefus - 8); Q < G.NbRefus; ++Q)
			{
				const FHotPointCircAgent::FRefus& F = G.Refus[Q % 8];
				Txt += FString::Printf(TEXT(" | %.1f s cause %d par %d (sur voie %d, réserve %d ; phase %d, feu %d) pour le raccord %d"), F.Heure, F.Cause, F.Bloqueur, F.VoieBloqueur,
					F.ResBloqueur, R.Voies.IsValidIndex(F.ResBloqueur) ? R.Voie(F.ResBloqueur).Phase : -9,
					R.Voies.IsValidIndex(F.VoieBloqueur) ? static_cast<int32>(R.Feu(F.VoieBloqueur, F.Heure, P.FeuVert, P.FeuJaune, P.FeuDegagement)) : -9, F.Raccord);
			}
		}
		AddInfo(Txt);
	}
	{
		TArray<FString> Export = { TEXT("agent;voie;s;v;raison;reservation;ecart;arret;route") };
		for (int32 I = 0; I < Sim.Agents.Num(); ++I)
		{
			const FHotPointCircAgent& G = Sim.Agents[I];
			FString Route;
			for (int32 X : G.Route) { Route += FString::Printf(TEXT("%d|"), X); }
			Export.Add(FString::Printf(TEXT("%d;%d;%.0f;%.0f;%d;%d;%.0f;%.1f;%s"), I, G.Voie, G.S, G.V, static_cast<int32>(G.Raison), G.Reservation, G.Ecart, G.TempsArret, *Route));
		}
		FFileHelper::SaveStringArrayToFile(Export, *(HotPointTM4Outils::DossierSortie() / TEXT("agents_fin.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
	TArray<FString> Bilan;
	Bilan.Add(FString::Printf(TEXT("150 voitures et %d piétons, 10 minutes simulées (pas de 1/30 s) en %.1f s (dont la conduite seule %.3f ms par pas, %.1f µs par voiture)"),
		NbPietons, DureeCalcul, TempsAvancer * 1000.0 / Pas, TempsAvancer * 1.e6 / Pas / Nombre));
	Bilan.Add(FString::Printf(TEXT("Vitesse moyenne %.1f km/h ; plus long arrêt %.1f s (%s) ; bloquées (> 60 s à l'arrêt) à la fin : %d"), VMoyKmh, ArretMax, *ArretMaxInfo, Bloquees));
	Bilan.Add(FString::Printf(TEXT("Chevauchements de caisses : %d ; feux grillés : %d ; raccords en conflit occupés ensemble : %d ; arrêts aux feux (pas x voitures) : %d"),
		Chevauchements, FeuxGrilles, ConflitsVus, ArretsFeu));
	FFileHelper::SaveStringArrayToFile(Bilan, *(HotPointTM4Outils::DossierSortie() / TEXT("simulation.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	HotPointTM4Outils::EcrireSvg(HotPointTM4Outils::DossierSortie() / TEXT("simulation.svg"), R, &Sim,
		TEXT("TM4 : 150 voitures après 10 minutes (vert : roule, orange : arrêtée)"));
	for (const FString& L : Bilan)
	{
		AddInfo(L);
	}
	TestEqual(TEXT("Aucun chevauchement de caisses"), Chevauchements, 0);
	TestEqual(TEXT("Aucun feu grillé"), FeuxGrilles, 0);
	TestEqual(TEXT("Aucun conflit dans un carrefour"), ConflitsVus, 0);
	TestEqual(TEXT("Personne bloqué plus de 60 s"), Bloquees, 0);
	TestTrue(TEXT("Les feux arrêtent les voitures"), ArretsFeu > 0);
	TestTrue(TEXT("Vitesse moyenne de ville (15 à 60 km/h)"), VMoyKmh > 15.0 && VMoyKmh < 60.0);
	// budget : 2 ms de serveur pour toute la circulation (96 voitures) ; la conduite pure de 150 voitures avec 100 piétons sous 1 ms
	TestTrue(TEXT("Coût : conduite de 150 voitures avec 100 piétons sous 1 ms par pas"), TempsAvancer * 1000.0 / Pas < 1.0);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM4SimulationReactionsTest, "HotPoint.TM4.Simulation.Reactions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM4SimulationReactionsTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTM4Sim;
	TArray<FString> Bilan;
	constexpr float Dt = 1.f / 30.f;
	FHotPointCircDonnees D;
	FHotPointCirculationReseau Rue;   // RUE : 2 voies par sens, 1 km
	FHotPointCirculationReseau Route; // ROUTE : 1 voie par sens, 1 km
	if (!Charger(this, D, Rue, HotPointTM4Outils::RouteDroite(1000.0, TEXT("RUE"), 2, 16.0))
		|| !Charger(this, D, Route, HotPointTM4Outils::RouteDroite(1000.0, TEXT("ROUTE"), 1, 12.0)))
	{
		return false;
	}
	FHotPointCircParams P;
	P.Lire(D);
	const FHotPointCircModele& M = D.Modeles[0];
	// la voie de droite vers le nord, et sa voisine de gauche
	auto VoieNord = [](const FHotPointCirculationReseau& R, int32 Rang) -> int32
	{
		for (int32 V : R.VoiesApparition)
		{
			FVector L, Dir;
			R.Position(V, 0.f, 0.f, L, Dir);
			if (Dir.X > 0.9f && L.X < 0.f && R.Voie(V).Rang == Rang)
			{
				return V;
			}
		}
		return INDEX_NONE;
	};
	auto Avancer = [&](FHotPointCirculationSimulation& S, float Secondes, double& T, const TArray<FHotPointCircObstacle>& O, const TArray<FVector>& Tirs = {})
	{
		bool bPremier = true;
		for (float E = 0.f; E < Secondes; E += Dt)
		{
			S.Avancer(Dt, T, O, bPremier ? Tirs : TArray<FVector>());
			bPremier = false;
			T += Dt;
		}
	};
	const int32 Droite = VoieNord(Rue, 0);
	const int32 Gauche = VoieNord(Rue, 1);
	const int32 Unique = VoieNord(Route, 0);
	if (!TestTrue(TEXT("Voies d'essai trouvées"), Droite != INDEX_NONE && Gauche != INDEX_NONE && Unique != INDEX_NONE))
	{
		return false;
	}

	// Même véhicule à 36 km/h. Un piéton latéral à 3 m peut atteindre la chaussée avant lui.
	auto Anticipe = [&](double Y, double VY, double Z)
	{
		FHotPointCirculationSimulation Sim;
		Sim.Initialiser(&Route, P);
		const int32 Id = Sim.Ajouter(Unique, 10000.f, 1000.f, M, 0, 1001);
		FHotPointCircObstacle Pieton;
		FVector Dir;
		Route.Position(Unique, 11400.f, 0.f, Pieton.Lieu, Dir);
		Pieton.Lieu += FVector(0., Y, Z);
		Pieton.bPieton = true;
		Pieton.Vitesse = FVector(0., VY, 0.);
		Sim.Avancer(Dt, 0., TArray<FHotPointCircObstacle>{ Pieton }, TArray<FVector>());
		return Sim.Agents[Id].Raison == EHotPointCircRaison::Obstacle;
	};
	TestTrue(TEXT("Anticipe la traversée depuis la droite"), Anticipe(300., -160., 90.));
	TestTrue(TEXT("Anticipe la traversée depuis la gauche"), Anticipe(-300., 160., 90.));
	TestFalse(TEXT("Le passant s'éloigne"), Anticipe(300., 160., 90.));
	TestFalse(TEXT("Le passant reste sur le trottoir"), Anticipe(300., 0., 90.));
	TestFalse(TEXT("Le passant est sur une passerelle"), Anticipe(0., 0., 390.));
	TestFalse(TEXT("Le passant traverse sous le pont"), Anticipe(-300., 160., -350.));
	TestFalse(TEXT("Le passant traverse sur le pont"), Anticipe(300., -160., 520.));

	// 1) suivi : 8 voitures derrière un obstacle arrêté (voiture garée en travers) : toutes s'arrêtent, sans se toucher
	{
		FHotPointCirculationSimulation S;
		S.Initialiser(&Rue, P);
		for (int32 K = 0; K < 8; ++K)
		{
			S.Ajouter(Droite, 3000.f + K * 3000.f, 1200.f, M, 0, 10 + K);
		}
		FHotPointCircObstacle O;
		FVector L, Dir;
		Rue.Position(Droite, 45000.f, 0.f, L, Dir);
		// une barrière en travers des deux voies (12 m) : personne ne peut la contourner
		O.Lieu = L + FVector(0.f, -200.f, 0.f);
		O.Avant = FVector(0.f, 1.f, 0.f);
		O.DemiLongueur = 600.f;
		O.DemiLargeur = 95.f;
		double T = 0.0;
		Avancer(S, 40.f, T, { O });
		float EcartMin = 1.e9f, VMax = 0.f, DevantObstacle = 1.e9f;
		TArray<const FHotPointCircAgent*> File;
		for (const FHotPointCircAgent& G : S.Agents)
		{
			File.Add(&G);
			VMax = FMath::Max(VMax, G.V);
		}
		File.Sort([](const FHotPointCircAgent& A, const FHotPointCircAgent& B) { return A.S < B.S; });
		for (int32 K = 0; K < File.Num(); ++K)
		{
			for (int32 J = K + 1; J < File.Num(); ++J)
			{
				if (File[J]->Voie == File[K]->Voie)
				{
					EcartMin = FMath::Min(EcartMin, File[J]->S - File[J]->DemiLongueur - File[K]->S - File[K]->DemiLongueur);
					break;
				}
			}
		}
		DevantObstacle = 45000.f - 95.f - File.Last()->S - File.Last()->DemiLongueur;
		for (const FHotPointCircAgent* F : File)
		{
			Bilan.Add(FString::Printf(TEXT("   suivi : voie %s, s %.0f, vitesse %.0f, décalage %.0f vers %.0f, raison %d, écart %.0f, obstacle %.1f s, contournement %.1f s"),
				F->Voie == Droite ? TEXT("droite") : (F->Voie == Gauche ? TEXT("gauche") : TEXT("autre")), F->S, F->V, F->Decalage, F->DecalageCible,
				static_cast<int32>(F->Raison), F->Ecart, F->TempsObstacle, F->Contournement));
		}
		Bilan.Add(FString::Printf(TEXT("Suivi : 8 voitures arrêtées derrière un obstacle ; écart le plus petit %.0f cm (s0 = %.0f), premier à %.0f cm de l'obstacle, vitesse max %.0f cm/s"),
			EcartMin, P.EcartMin, DevantObstacle, VMax));
		TestTrue(TEXT("Suivi : écarts d'au moins s0 - 30 cm"), EcartMin >= P.EcartMin - 30.f);
		TestTrue(TEXT("Suivi : arrêt juste avant l'obstacle (entre 1 et 8 m), file immobile"), DevantObstacle > 100.f && DevantObstacle < 800.f && VMax < 30.f);
	}

	// 2) voiture d'urgence qui arrive derrière : se ranger à droite et ralentir à 10 km/h en moins de 4 s
	{
		FHotPointCirculationSimulation S;
		S.Initialiser(&Rue, P);
		const int32 A = S.Ajouter(Droite, 20000.f, 1389.f, M, 0, 77);
		FHotPointCircObstacle O;
		FVector L, Dir;
		Rue.Position(Droite, 16000.f, 0.f, L, Dir);
		O.Lieu = L;
		O.Vitesse = Dir * 1900.f;
		O.Avant = Dir;
		O.DemiLongueur = 240.f;
		O.DemiLargeur = 95.f;
		O.bUrgence = true;
		O.bVoitureJoueur = true;
		for (double Ecart : { -650., 650. })
		{
			FHotPointCirculationSimulation Pont;
			Pont.Initialiser(&Rue, P);
			const int32 Id = Pont.Ajouter(Droite, 20000.f, 1389.f, M, 0, 77);
			FHotPointCircObstacle AutreNiveau = O;
			AutreNiveau.Lieu.Z += Ecart;
			double Temps = 0.;
			Avancer(Pont, 1.f, Temps, { AutreNiveau });
			TestTrue(TEXT("Pas d'écart pour une sirène à un autre étage"), FMath::Abs(Pont.Agents[Id].Decalage) < 1.f);
		}
		double T = 0.0;
		Avancer(S, 4.f, T, { O });
		const FHotPointCircAgent& G = S.Agents[A];
		Bilan.Add(FString::Printf(TEXT("Urgence : après 4 s, écart à droite %.0f cm, vitesse %.1f km/h"), G.Decalage, G.V * 0.036f));
		TestTrue(TEXT("Urgence : rangée à droite (plus de 80 cm)"), G.Decalage > 80.f);
		TestTrue(TEXT("Urgence : 10 km/h au plus"), G.V * 0.036f <= 11.f);
	}

	// Au moment où l'attente de contournement expire, la sirène garde la priorité.
	{
		FHotPointCirculationSimulation S;
		S.Initialiser(&Rue, P);
		const int32 A = S.Ajouter(Droite, 20000.f, 0.f, M, 0, 77);
		FHotPointCircObstacle Arret, Secours;
		Rue.Position(Droite, 20900.f, 0.f, Arret.Lieu, Arret.Avant);
		Rue.Position(Droite, 18000.f, 0.f, Secours.Lieu, Secours.Avant);
		Secours.bUrgence = true;
		Secours.Vitesse = Secours.Avant * 1900.f;
		S.Agents[A].TempsObstacle = P.ContournementAttente;
		S.Avancer(Dt, 0., TArray<FHotPointCircObstacle>{ Arret, Secours }, TArray<FVector>());
		const FHotPointCircAgent& G = S.Agents[A];
		TestTrue(TEXT("Priorité au rangement à droite"), G.Voie == Droite && G.DecalageCible > 0.f && G.TempsObstacle == 0.f);
	}

	// En cours de dépassement, ne pas rentrer sur la voiture immobilisée. Revenir dès que la voie est libre.
	{
		FHotPointCirculationSimulation S;
		S.Initialiser(&Route, P);
		const int32 A = S.Ajouter(Unique, 20000.f, 250.f, M, 0, 77);
		FHotPointCircAgent& G = S.Agents[A];
		G.Contournement = P.ContournementDuree;
		G.Decalage = -Route.Voie(Unique).Largeur;
		FHotPointCircObstacle Arret, Secours;
		Route.Position(Unique, 20000.f, 0.f, Arret.Lieu, Arret.Avant);
		Route.Position(Unique, 15000.f, 0.f, Secours.Lieu, Secours.Avant);
		Secours.bUrgence = true;
		Secours.Vitesse = Secours.Avant * 1000.f;
		S.Avancer(Dt, 0., TArray<FHotPointCircObstacle>{ Arret, Secours }, TArray<FVector>());
		TestTrue(TEXT("Pas de rabattement sur l'obstacle"), G.Rangement > 0.f && G.DecalageCible < 0.f);
		S.Avancer(Dt, Dt, TArray<FHotPointCircObstacle>{ Secours }, TArray<FVector>());
		TestTrue(TEXT("Retour dès que le couloir est libre"), G.Contournement == 0.f && G.DecalageCible > 0.f);
	}

	// Seul l'obstacle qui commande le freinage déclenche le délai, quel que soit l'ordre d'arrivée.
	for (bool bInverse : {false, true})
	{
		FHotPointCirculationSimulation S;
		S.Initialiser(&Rue, P);
		const int32 A = S.Ajouter(Droite, 20000.f, 0.f, M, 0, 77);
		FHotPointCircObstacle Mobile, Arret;
		Rue.Position(Droite, 20800.f, 0.f, Mobile.Lieu, Mobile.Avant);
		Rue.Position(Droite, 21500.f, 0.f, Arret.Lieu, Arret.Avant);
		Mobile.Vitesse = Mobile.Avant * 300.f;
		if (bInverse)
		{
			Swap(Mobile, Arret);
		}
		S.Agents[A].TempsObstacle = P.ContournementAttente;
		S.Avancer(Dt, 0., TArray<FHotPointCircObstacle>{ Mobile, Arret }, TArray<FVector>());
		const FHotPointCircAgent& G = S.Agents[A];
		TestTrue(TEXT("Le véhicule de tête avance, aucun dépassement"), G.Voie == Droite && G.TempsObstacle == 0.f);
	}

	// 3) coup de feu à 30 m : panique (plus vite que la route)
	{
		FHotPointCirculationSimulation S;
		S.Initialiser(&Rue, P);
		const int32 A = S.Ajouter(Droite, 10000.f, 1300.f, M, 0, 5);
		FVector L, Dir;
		S.Pose(S.Agents[A], L, Dir);
		double T = 0.0;
		Avancer(S, 8.f, T, {}, { L + FVector(0.f, 3000.f, 0.f) });
		const FHotPointCircAgent& G = S.Agents[A];
		const float VRoute = Rue.Voie(Droite).VitesseMax * G.FacteurVitesse;
		Bilan.Add(FString::Printf(TEXT("Panique : %.1f km/h après 8 s (route : %.1f km/h pour ce conducteur), klaxons %d"), G.V * 0.036f, VRoute * 0.036f, G.Klaxons));
		TestTrue(TEXT("Panique : plus vite que la route"), G.V > VRoute * 1.15f && G.Panique > 0.f && G.Klaxons > 0);
	}

	// 4) contournement : obstacle arrêté sur la voie de droite (rue à 2 voies) : passer par la voie de gauche
	{
		FHotPointCirculationSimulation S;
		S.Initialiser(&Rue, P);
		const int32 A = S.Ajouter(Droite, 20000.f, 1000.f, M, 0, 9);
		FHotPointCircObstacle O;
		FVector L, Dir;
		Rue.Position(Droite, 30000.f, 0.f, L, Dir);
		O.Lieu = L;
		O.Avant = Dir;
		O.DemiLongueur = 230.f;
		O.DemiLargeur = 95.f;
		O.bVoitureJoueur = true;
		double T = 0.0;
		Avancer(S, 30.f, T, { O });
		const FHotPointCircAgent& G = S.Agents[A];
		FVector Ici, D2;
		S.Pose(G, Ici, D2);
		Bilan.Add(FString::Printf(TEXT("Contournement (2 voies) : voie %s, à %.0f m au-delà de l'obstacle, klaxons %d"),
			G.Voie == Gauche ? TEXT("de gauche") : TEXT("autre"), (Ici.X - L.X) / 100.f, G.Klaxons));
		TestTrue(TEXT("Contournement : dépasse l'obstacle par la voie de gauche"), Ici.X > L.X + 1000.f);
	}

	// 5) contournement sur une route à une voie : par la voie d'en face, libre
	{
		FHotPointCirculationSimulation S;
		S.Initialiser(&Route, P);
		const int32 A = S.Ajouter(Unique, 20000.f, 1000.f, M, 0, 19);
		FHotPointCircObstacle O;
		FVector L, Dir;
		Route.Position(Unique, 30000.f, 0.f, L, Dir);
		O.Lieu = L;
		O.Avant = Dir;
		O.DemiLongueur = 230.f;
		O.DemiLargeur = 95.f;
		// on suit la voiture pas à pas : a-t-elle dépassé l'obstacle (au bout de la route, elle fait demi-tour et revient)
		double T = 0.0;
		float PlusLoin = -1.e9f;
		int32 Compte = 0;
		for (float E = 0.f; E < 30.f; E += Dt)
		{
			S.Avancer(Dt, T, TArray<FHotPointCircObstacle>{ O }, TArray<FVector>());
			T += Dt;
			FVector Q, DQ;
			S.Pose(S.Agents[A], Q, DQ);
			if ((++Compte % 30) == 0 && E > 6.f)
			{
				const FHotPointCircAgent& Gt = S.Agents[A];
				Bilan.Add(FString::Printf(TEXT("   contournement %.0f s : x %.0f, vitesse %.0f, décalage %.0f vers %.0f, raison %d, écart %.0f, obstacle %.1f s, contournement %.1f s, visée %.0f"),
					E, (Q.X - L.X) / 100.f, Gt.V, Gt.Decalage, Gt.DecalageCible, static_cast<int32>(Gt.Raison), Gt.Ecart, Gt.TempsObstacle, Gt.Contournement, Gt.VVisee));
			}
			if (DQ.X > 0.f)
			{
				PlusLoin = FMath::Max(PlusLoin, static_cast<float>(Q.X - L.X));
			}
		}
		const FVector Ici(L.X + PlusLoin, 0.f, 0.f);
		const FHotPointCircAgent& G5 = S.Agents[A];
		Bilan.Add(FString::Printf(TEXT("Contournement (1 voie) : à %.0f m au-delà de l'obstacle (raison %d, écart %.0f, décalage %.0f, attente %.1f s, contournement %.1f s, voie d'en face %d, vitesse %.0f, visée %.0f, voie %d)"),
			(Ici.X - L.X) / 100.f, static_cast<int32>(G5.Raison), G5.Ecart, G5.Decalage, G5.TempsObstacle, G5.Contournement, Route.Voie(Unique).EnFace,
			G5.V, G5.VVisee, G5.Voie));
		TestTrue(TEXT("Contournement : dépasse par la voie d'en face"), Ici.X > L.X + 1000.f);
	}

	// 6) feux et joueur bloqué : un carrefour à feux (grille 3 x 3, feu au milieu)
	{
		FHotPointCirculationReseau Croix;
		FString Erreur;
		const FString Json = HotPointTM4Outils::Grille(3, 300.0, TEXT("RUE"), 2, 16.0);
		TestTrue(TEXT("Grille construite"), Croix.Construire(Json, D, { FVector(0.f, 1500.f, 0.f) }, Erreur));
		int32 Entree = INDEX_NONE;
		for (int32 V : Croix.VoiesApparition)
		{
			const FHotPointCircVoie& Voie = Croix.Voie(V);
			FVector L, Dir;
			Croix.Position(V, Voie.Longueur, 0.f, L, Dir);
			if (Voie.Phase != INDEX_NONE && Voie.Rang == 0 && L.Size2D() < 3000.f)
			{
				Entree = V;
				break;
			}
		}
		if (TestTrue(TEXT("Une voie qui entre au carrefour à feux"), Entree != INDEX_NONE))
		{
			// au rouge : on cherche un instant où cette approche est rouge pour 15 s
			double T = 0.0;
			while (Croix.Feu(Entree, T, P.FeuVert, P.FeuJaune, P.FeuDegagement) != EHotPointCircFeu::Rouge
				|| Croix.Feu(Entree, T + 15.0, P.FeuVert, P.FeuJaune, P.FeuDegagement) != EHotPointCircFeu::Rouge)
			{
				T += 0.5;
			}
			FHotPointCirculationSimulation S;
			S.Initialiser(&Croix, P);
			const int32 A = S.Ajouter(Entree, FMath::Max(0.f, Croix.Voie(Entree).Longueur - 6000.f), 1200.f, M, 0, 31);
			Avancer(S, 12.f, T, {});
			const FHotPointCircAgent& G = S.Agents[A];
			const float AvantLigne = Croix.Voie(Entree).Longueur - G.S - G.DemiLongueur;
			Bilan.Add(FString::Printf(TEXT("Feu rouge : arrêtée à %.0f cm de la ligne (vitesse %.0f cm/s, voie %s)"), AvantLigne, G.V,
				G.Voie == Entree ? TEXT("d'approche") : TEXT("autre")));
			TestTrue(TEXT("Feu rouge : arrêt avant la ligne"), G.Voie == Entree && G.V < 30.f && AvantLigne > 0.f && AvantLigne < 300.f);
			// un joueur bloqué derrière depuis plus de 2 s : elle se pousse et passe au rouge (carrefour libre)
			FHotPointCircObstacle O;
			FVector L, Dir;
			Croix.Position(Entree, G.S - 800.f, 0.f, L, Dir);
			O.Lieu = L;
			O.Avant = Dir;
			O.DemiLongueur = 230.f;
			O.DemiLargeur = 95.f;
			O.bVoitureJoueur = true;
			Avancer(S, 8.f, T, { O });
			const bool bPassee = S.Agents[A].Voie != Entree;
			Bilan.Add(FString::Printf(TEXT("Joueur bloqué derrière : %s"), bPassee ? TEXT("la voiture a laissé passer (carrefour franchi)") : TEXT("toujours arrêtée")));
			TestTrue(TEXT("Joueur bloqué : elle libère le passage"), bPassee);
		}
	}

	// 7) virage : un coude de rayon ~30 m (grille 2 x 2 : coins de degré 2) : vitesse sous sqrt(0,4 x 1 x g x R) + 10 %
	{
		FHotPointCirculationReseau Coin;
		FString Erreur;
		TestTrue(TEXT("Coude construit"), Coin.Construire(HotPointTM4Outils::Grille(2, 400.0, TEXT("RUE"), 2, 16.0), D, {}, Erreur));
		FHotPointCirculationSimulation S;
		S.Initialiser(&Coin, P);
		const int32 A = S.Ajouter(Coin.VoiesApparition[0], 1000.f, 1300.f, M, 0, 3);
		double T = 0.0;
		float Pire = 0.f;
		for (float E = 0.f; E < 90.f; E += Dt)
		{
			S.Avancer(Dt, T, {}, {});
			T += Dt;
			const FHotPointCircAgent& G = S.Agents[A];
			const float R = Coin.RayonMin(G.Voie, G.S, 1.f);
			if (R < 1.e6f)
			{
				const float Permis = FMath::Sqrt(P.PartVirage * G.Adherence * 981.f * R);
				Pire = FMath::Max(Pire, G.V / Permis);
			}
		}
		Bilan.Add(FString::Printf(TEXT("Virages : vitesse au plus %.0f %% de la vitesse permise par le rayon"), Pire * 100.f));
		TestTrue(TEXT("Virages : jamais plus de 110 % de la vitesse permise"), Pire > 0.f && Pire <= 1.1f);
	}

	FFileHelper::SaveStringArrayToFile(Bilan, *(HotPointTM4Outils::DossierSortie() / TEXT("reactions.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	for (const FString& L : Bilan)
	{
		AddInfo(L);
	}
	return true;
}

#endif
