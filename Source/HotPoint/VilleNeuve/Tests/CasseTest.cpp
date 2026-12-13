// Essais de la casse des objets (fiche TASKS/TM3e-casse.md), le calcul pur, sans monde :
//   HotPoint.TM3.Casse.Reglages : Data/VilleNeuve/Cassables.csv se lit sans erreur ; chaque type a un maillage ; pertes plausibles
//                                 (au plus 15 % et 30 km/h par choc) ; arbres, lampadaires, poteaux, poubelles, panneaux cassent ;
//                                 barrières et personnes de la plage non ; un CSV faux est refusé avec une phrase.
//   HotPoint.TM3.Casse.Perte    : min(%, plafond) ; le limiteur (une perte par 0,3 s, 30 % par seconde) ; 100 objets d'affilée à
//                                 200 km/h (un tous les 0,1 s) puis 20 s de forêt : la voiture garde au moins 70 % de sa vitesse
//                                 d'une seconde à l'autre.
//   HotPoint.TM3.Casse.Contact  : la boîte balayée contre un cercle : de face, de côté, frôlé, manqué, à 400 km/h, un pas de 7 m (balayage), objet
//                                 sur un pont au-dessus, objet bas sous la boîte (roues), voiture tournée ; cercles d'un banc.
//   HotPoint.TM3.Casse.Grille   : la grille rend tout ce qui est près (gros rayon compris), rien de loin.
//   HotPoint.TM3.Casse.Secousse : la secousse de caméra (07/11) : petite dans le CSV, échelle qui suit la perte avec un plafond, 0 qui
//                                 coupe tout ; jamais plus que ses hauteurs, éteinte à la fin, nulle après sa durée.
//   HotPoint.TM3.Casse.Vitres   : les vitres (07/11) : Data/VilleNeuve/Vitres.csv se lit, chaque vitre a un type cassable ; le point sur
//                                 la vitre (dedans, à côté, devant, derrière), la distance, les cercles du bas ; un fichier faux.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS

#include "VilleNeuve/CasseCalcul.h"

namespace HotPointCasseEssai
{
	/** Une voiture comme celle du jeu : 4,6 x 1,9 x 1,3 m */
	const FVector Demi(230.0, 95.0, 65.0);

	bool Choc(const FVector& Avant, const FVector& Place, double CapDeg, const FVector2D& Centre, double Rayon, double Bas = 0.0, double Haut = 400.0)
	{
		return HotPointCasseCalcul::Touche(Avant, Place, FRotator(0.0, CapDeg, 0.0).Quaternion(), Demi, 35.0, Centre, Rayon, Bas, Haut);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCasseReglagesTest, "HotPoint.TM3.Casse.Reglages", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointCasseReglagesTest::RunTest(const FString& Parameters)
{
	TArray<FHotPointCasseType> Types;
	FHotPointCasseReglages R;
	TArray<FString> Erreurs;
	const bool bLu = HotPointCasseCalcul::LireFichier(Types, R, Erreurs);
	for (const FString& E : Erreurs)
	{
		AddError(E);
	}
	if (!TestTrue(TEXT("Cassables.csv se lit"), bLu) || !TestTrue(TEXT("aucune erreur"), Erreurs.IsEmpty()))
	{
		return false;
	}
	TSet<FName> Noms;
	for (const FHotPointCasseType& T : Types)
	{
		Noms.Add(T.Nom);
		// une vitre vient de Vitres.csv (aucun maillage) et ne freine pas (le mur arrête la voiture) ; le reste a ses maillages et freine
		TestTrue(FString::Printf(TEXT("%s : au moins un maillage (sauf une vitre)"), *T.Nom.ToString()), T.bVitre || T.Maillages.Num() > 0);
		if (T.bCassable && T.bVitre)
		{
			TestTrue(FString::Printf(TEXT("%s : une vitre ne freine pas et a des éclats"), *T.Nom.ToString()), T.PertePct == 0.f && T.PerteMaxKmh == 0.f && T.Eclats > 0);
		}
		if (T.bCassable && !T.bVitre)
		{
			TestTrue(FString::Printf(TEXT("%s : perte entre 0,5 et 15 %%, plafond entre 1 et 30 km/h"), *T.Nom.ToString()),
				T.PertePct >= 0.5f && T.PertePct <= 15.f && T.PerteMaxKmh >= 1.f && T.PerteMaxKmh <= 30.f);
			TestTrue(FString::Printf(TEXT("%s : retour entre 10 s et 10 min"), *T.Nom.ToString()), T.RetourS >= 10.f && T.RetourS <= 600.f);
			TestTrue(FString::Printf(TEXT("%s : un poteau a un rayon de 2 à 60 cm"), *T.Nom.ToString()), !T.bPoteau || (T.RayonM >= 0.02f && T.RayonM <= 0.6f));
		}
	}
	auto Casse = [&Types](const TCHAR* Nom)
	{
		const FHotPointCasseType* T = Types.FindByPredicate([Nom](const FHotPointCasseType& X) { return X.Nom == FName(Nom); });
		return T && T->bCassable;
	};
	// les sons (08/11) : chaque type qui casse a sa famille du pack Crash_and_Smash-Designed ; 8 variantes réparties de 001 à 050
	const TSet<FName> Familles = { FName(TEXT("glass_crash_designed")), FName(TEXT("wood_crash_designed")), FName(TEXT("metal_crash_designed")),
		FName(TEXT("plastic_crash_designed")), FName(TEXT("stone_crash_designed")) };
	for (const FHotPointCasseType& T : Types)
	{
		if (T.bCassable)
		{
			TestTrue(FString::Printf(TEXT("%s : une famille de sons du pack (%s)"), *T.Nom.ToString(), *T.Son.ToString()), Familles.Contains(T.Son));
		}
	}
	TestTrue(TEXT("sons : 1 à 50 variantes, entendus de 20 à 150 m, 2 à 16 à la fois"),
		R.SonVariantes >= 1 && R.SonVariantes <= 50 && R.SonDistanceM >= 20.f && R.SonDistanceM <= 150.f && R.SonSimultanes >= 2 && R.SonSimultanes <= 16);
	TArray<int32> Numeros;
	HotPointCasseCalcul::VariantesSon(8, 50, Numeros);
	TestTrue(FString::Printf(TEXT("8 variantes sur 50 : 1, 8, 15… 50 (%s)"), *FString::JoinBy(Numeros, TEXT(", "), [](int32 N) { return FString::FromInt(N); })),
		Numeros == TArray<int32>({ 1, 8, 15, 22, 29, 36, 43, 50 }));
	TestEqual(TEXT("chemin d'un son"), HotPointCasseCalcul::CheminSon(FName(TEXT("glass_crash_designed")), 7),
		FString(TEXT("/Game/Crash_and_Smash-Designed/cues/glass_crash_designed_007_Cue.glass_crash_designed_007_Cue")));
	TestTrue(TEXT("volume : 0,4 à l'arrêt, 1 à 30 m/s et plus"), FMath::IsNearlyEqual(HotPointCasseCalcul::VolumeSon(0.0), 0.4f)
		&& FMath::IsNearlyEqual(HotPointCasseCalcul::VolumeSon(3000.0), 1.f) && FMath::IsNearlyEqual(HotPointCasseCalcul::VolumeSon(9000.0), 1.f));

	for (const TCHAR* Nom : { TEXT("ARBRE_PLATANE"), TEXT("ARBRE_CONIFERE"), TEXT("LAMPADAIRE"), TEXT("POTELET"), TEXT("CORBEILLE"), TEXT("PANNEAU"), TEXT("FEU"), TEXT("BORNE"), TEXT("BANC"),
		TEXT("VITRE_TOUR"), TEXT("VITRE_RDC"), TEXT("VITRE_VITRINE") })
	{
		TestTrue(FString::Printf(TEXT("%s casse (demande du créateur)"), Nom), Casse(Nom));
	}
	TestFalse(TEXT("personnes de la plage : jamais cassées"), Casse(TEXT("GENS_PLAGE")));
	const bool bBarriere = Types.ContainsByPredicate([](const FHotPointCasseType& T)
	{
		return T.bCassable && (T.Maillages.Contains(FName(TEXT("SM_VN_Mob_Barriere"))) || T.Maillages.Contains(FName(TEXT("SM_VN_Mob_Barriere_vauban"))));
	});
	TestFalse(TEXT("les barrières des quais restent solides (pas dans la casse)"), bBarriere);
	TestNearlyEqual(TEXT("une perte par 0,3 s"), R.IntervallePerteS, 0.3f);
	TestNearlyEqual(TEXT("30 % par seconde au plus"), R.PerteMaxPctParS, 30.f);
	TestTrue(TEXT("40 objets qui volent au plus, 120 éclats"), R.DebrisMax == 40 && R.EclatsMax == 120);

	// un CSV faux : refusé avec des phrases
	TArray<FHotPointCasseType> T2;
	FHotPointCasseReglages R2;
	TArray<FString> E2;
	TestFalse(TEXT("CSV sans colonne perte_pct : refusé"), HotPointCasseCalcul::Lire(TEXT("Name,cassable,maillages\nA,1,M\n"), T2, R2, E2));
	TestTrue(TEXT("… avec une phrase"), E2.Num() > 0);
	E2.Reset();
	const FString Mauvais = TEXT("Name,cassable,maillages,forme,rayon_m,perte_pct,perte_max_kmh,masse_kg,envol,eclats,couleur_eclats,retour_s,valeur,note\n")
		TEXT("A,1,M,poteau,0.1,abc,5,10,1,0,,180,,\n_inconnu,,,,,,,,,,,,3,\n");
	HotPointCasseCalcul::Lire(Mauvais, T2, R2, E2);
	TestTrue(TEXT("nombre illisible et réglage inconnu signalés"), E2.Num() >= 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCassePerteTest, "HotPoint.TM3.Casse.Perte", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointCassePerteTest::RunTest(const FString& Parameters)
{
	FHotPointCasseType Poteau;
	Poteau.PertePct = 6.f;
	Poteau.PerteMaxKmh = 12.f;
	const double Kmh = 1.0 / 0.036;
	TestNearlyEqual(TEXT("50 km/h : 6 % = 3 km/h"), HotPointCasseCalcul::PerteBrute(Poteau, 50.0 * Kmh) / Kmh, 3.0, 1.0e-6);
	TestNearlyEqual(TEXT("300 km/h : plafond 12 km/h"), HotPointCasseCalcul::PerteBrute(Poteau, 300.0 * Kmh) / Kmh, 12.0, 1.0e-6);
	TestEqual(TEXT("à l'arrêt : rien"), HotPointCasseCalcul::PerteBrute(Poteau, 0.0), 0.0);

	const FHotPointCasseReglages R;
	FHotPointCasseLimiteur L;
	TestNearlyEqual(TEXT("premier choc : passe"), L.Appliquer(10.0, 0.1, R), 0.1, 1.0e-9);
	TestEqual(TEXT("0,1 s après : refusé (une perte par 0,3 s)"), L.Appliquer(10.1, 0.1, R), 0.0);
	TestNearlyEqual(TEXT("0,3 s après : passe"), L.Appliquer(10.3, 0.1, R), 0.1, 1.0e-9);
	TestNearlyEqual(TEXT("0,6 s après : passe"), L.Appliquer(10.6, 0.1, R), 0.1, 1.0e-9);
	TestEqual(TEXT("0,9 s après : les 30 % de la seconde sont pris"), L.Appliquer(10.9, 0.1, R), 0.0);
	TestNearlyEqual(TEXT("1,2 s après : le premier est sorti de la seconde, 10 % rendus"), L.Appliquer(11.2, 0.15, R), 0.1, 1.0e-9);

	// 100 objets d'affilée à 200 km/h, un toutes les 0,1 s (poteaux de 12 %, plafond 25 km/h), puis 20 s de forêt (un arbre par 0,05 s) :
	// à chaque seconde, la voiture garde au moins 70 % de la vitesse qu'elle avait une seconde plus tôt (sans moteur ni frein)
	FHotPointCasseType Arbre;
	Arbre.PertePct = 12.f;
	Arbre.PerteMaxKmh = 25.f;
	FHotPointCasseLimiteur Voiture;
	double V = 200.0 * Kmh;
	TArray<double> Vitesses;
	double T = 0.0;
	for (int32 I = 0; I < 100; ++I, T += 0.1)
	{
		V *= 1.0 - Voiture.Appliquer(T, HotPointCasseCalcul::PerteBrute(Arbre, V) / V, R);
		Vitesses.Add(V);
	}
	for (int32 I = 0; I < 400; ++I, T += 0.05)
	{
		V *= 1.0 - Voiture.Appliquer(T, HotPointCasseCalcul::PerteBrute(Arbre, V) / V, R);
		Vitesses.Add(V);
	}
	double PireRapport = 1.0;
	for (int32 I = 10; I < 100; ++I)
	{
		PireRapport = FMath::Min(PireRapport, Vitesses[I] / Vitesses[I - 10]);
	}
	for (int32 I = 120; I < Vitesses.Num(); ++I)
	{
		PireRapport = FMath::Min(PireRapport, Vitesses[I] / Vitesses[I - 20]);
	}
	AddInfo(FString::Printf(TEXT("100 objets à 200 km/h : %.0f km/h après 10 s ; pire seconde : %.0f %% de la vitesse gardée"), Vitesses[99] / Kmh, PireRapport * 100.0));
	TestTrue(TEXT("jamais plus de 30 % perdus en une seconde"), PireRapport >= 0.70 - 1.0e-6);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCasseContactTest, "HotPoint.TM3.Casse.Contact", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointCasseContactTest::RunTest(const FString& Parameters)
{
	using namespace HotPointCasseEssai;
	const FVector Z(0.0, 0.0, 65.0);
	// la voiture va vers +X, l'objet (poteau de 15 cm) à 300 cm devant son centre : touché quand l'avant (230 cm) l'atteint
	TestTrue(TEXT("de face : touché"), Choc(FVector(60, 0, 0) + Z, FVector(90, 0, 0) + Z, 0.0, FVector2D(300, 0), 15));
	TestFalse(TEXT("de face, encore 50 cm avant : pas encore"), Choc(FVector(0, 0, 0) + Z, FVector(20, 0, 0) + Z, 0.0, FVector2D(300, 0), 15));
	TestTrue(TEXT("frôlé sur le côté (à 105 cm de l'axe, demi-largeur 95 + 15) : touché"), Choc(FVector(0, 0, 0) + Z, FVector(30, 0, 0) + Z, 0.0, FVector2D(200, 105), 15));
	TestFalse(TEXT("à 115 cm de l'axe : manqué"), Choc(FVector(0, 0, 0) + Z, FVector(30, 0, 0) + Z, 0.0, FVector2D(200, 115), 15));
	// 400 km/h = 111 m/s : 185 cm par pas de 1/60 s ; l'objet, hors de la boîte au début du pas, est atteint pendant le pas
	TestTrue(TEXT("400 km/h (185 cm par pas) : l'objet atteint dans le pas est touché"), Choc(FVector(-2000, 0, 0) + Z, FVector(-1815, 0, 0) + Z, 0.0, FVector2D(-1700, 0), 10));
	// un pas de 7 m : l'objet est devant la boîte au début du pas et derrière elle à la fin ; seul le balayage le trouve
	TestTrue(TEXT("pas de 7 m : l'objet entre les deux places est touché (balayage)"), Choc(FVector(0, 0, 0) + Z, FVector(700, 0, 0) + Z, 0.0, FVector2D(350, 0), 10));
	// hauteurs : un lampadaire posé sur un pont (pied à 800 cm) au-dessus de la voiture ; un potelet de 80 cm ; un objet sous les roues
	TestFalse(TEXT("objet sur un pont au-dessus : pas touché"), Choc(FVector(0, 0, 0) + Z, FVector(30, 0, 0) + Z, 0.0, FVector2D(300, 0), 15, 800.0, 1300.0));
	TestTrue(TEXT("potelet de 80 cm sur un trottoir de 12 cm : touché"), Choc(FVector(60, 0, 0) + Z, FVector(90, 0, 0) + Z, 0.0, FVector2D(300, 0), 10, 12.0, 92.0));
	TestFalse(TEXT("objet plat 50 cm sous les roues (tunnel en dessous) : pas touché"), Choc(FVector(60, 0, 0) + Z, FVector(90, 0, 0) + Z, 0.0, FVector2D(300, 0), 10, -400.0, -50.0));
	// voiture tournée de 90° (vers +Y) : l'objet devant elle est en +Y
	TestTrue(TEXT("cap 90° : touché devant"), Choc(FVector(0, 60, 0) + Z, FVector(0, 90, 0) + Z, 90.0, FVector2D(0, 300), 15));
	TestFalse(TEXT("cap 90° : le même objet en +X (sur son côté, à 300 cm) : manqué"), Choc(FVector(0, 60, 0) + Z, FVector(0, 90, 0) + Z, 90.0, FVector2D(300, 0), 15));

	// un banc de 180 x 50 cm (boîte du maillage), à l'échelle 1, tourné de 90° : 4 cercles de 25 cm le long de Y
	TArray<FVector2D> Centres;
	double Rayon = 0.0;
	HotPointCasseCalcul::CerclesBoite(FBox(FVector(-90, -25, 0), FVector(90, 25, 45)), FTransform(FRotator(0, 90, 0), FVector(1000, 0, 0)), Centres, Rayon);
	TestEqual(TEXT("banc : 4 cercles (180 / 50)"), Centres.Num(), 4);
	TestNearlyEqual(TEXT("banc : rayon 25 cm"), Rayon, 25.0, 1.0e-6);
	bool bLongY = true;
	for (const FVector2D& C : Centres)
	{
		bLongY &= FMath::IsNearlyEqual(C.X, 1000.0, 0.01) && FMath::Abs(C.Y) <= 65.0 + 0.01;
	}
	TestTrue(TEXT("banc tourné de 90° : les cercles le long de Y, aux bouts à 65 cm du milieu"), bLongY);
	HotPointCasseCalcul::CerclesBoite(FBox(FVector(-30, -30, 0), FVector(30, 30, 100)), FTransform(FVector(0, 0, 0)), Centres, Rayon);
	TestTrue(TEXT("corbeille : un cercle de 30 cm au milieu"), Centres.Num() == 1 && FMath::IsNearlyEqual(Rayon, 30.0) && Centres[0].IsNearlyZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCasseGrilleTest, "HotPoint.TM3.Casse.Grille", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointCasseGrilleTest::RunTest(const FString& Parameters)
{
	FHotPointCasseGrille G;
	G.Vider(800.0);
	FRandomStream Hasard(7);
	TArray<FVector2D> Places;
	for (int32 I = 0; I < 5000; ++I)
	{
		const FVector2D P(Hasard.FRandRange(-100000.f, 100000.f), Hasard.FRandRange(-100000.f, 100000.f));
		Places.Add(P);
		G.Ajouter(I, P, I == 0 ? 400.0 : 20.0);
	}
	// toutes les zones au hasard : chaque cercle qui touche la zone est rendu
	TArray<int32> Sortie;
	int32 Manques = 0;
	int32 Rendus = 0;
	for (int32 Essai = 0; Essai < 200; ++Essai)
	{
		const FVector2D A(Hasard.FRandRange(-100000.f, 100000.f), Hasard.FRandRange(-100000.f, 100000.f));
		const FBox2D Zone(A, A + FVector2D(Hasard.FRandRange(100.f, 3000.f), Hasard.FRandRange(100.f, 3000.f)));
		G.Chercher(Zone, Sortie);
		Rendus += Sortie.Num();
		for (int32 I = 0; I < Places.Num(); ++I)
		{
			const double R = I == 0 ? 400.0 : 20.0;
			if (Zone.ExpandBy(R).IsInside(Places[I]) && !Sortie.ContainsByPredicate([&G, I](int32 C) { return G.Cercle(C).Objet == I; }))
			{
				++Manques;
			}
		}
	}
	TestEqual(TEXT("aucun cercle proche oublié"), Manques, 0);
	TestTrue(TEXT("peu de cercles rendus (la grille trie vraiment)"), Rendus < 200 * 100);
	// le gros cercle (400 cm) est rendu pour une zone à 350 cm de son centre, dans la case voisine
	G.Chercher(FBox2D(Places[0] + FVector2D(350, 0), Places[0] + FVector2D(360, 10)), Sortie);
	TestTrue(TEXT("gros cercle rendu depuis la case voisine"), Sortie.ContainsByPredicate([&G](int32 C) { return G.Cercle(C).Objet == 0; }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCasseSecousseTest, "HotPoint.TM3.Casse.Secousse", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointCasseSecousseTest::RunTest(const FString& Parameters)
{
	// les réglages du CSV (la secousse y est en service et petite)
	TArray<FHotPointCasseType> Types;
	FHotPointCasseReglages R;
	TArray<FString> Erreurs;
	TestTrue(TEXT("Cassables.csv se lit"), HotPointCasseCalcul::LireFichier(Types, R, Erreurs) && Erreurs.IsEmpty());
	TestTrue(TEXT("secousse en service, petite (au plus 1° de tangage et de roulis, 3 cm, 0,5 s)"),
		R.SecousseEchelle > 0.f && FMath::Abs(R.SecousseTangageDeg) <= 1.f && FMath::Abs(R.SecousseRoulisDeg) <= 1.f
		&& FMath::Abs(R.SecousseHauteurCm) <= 3.f && R.SecousseDureeS > 0.f && R.SecousseDureeS <= 0.5f);
	AddInfo(FString::Printf(TEXT("secousse : échelle %.2f, entière à %.0f km/h perdus, %.2f s, %.0f Hz, tangage %.2f°, roulis %.2f°, hauteur %.1f cm"),
		R.SecousseEchelle, R.SecoussePleineKmh, R.SecousseDureeS, R.SecousseFrequenceHz, R.SecousseTangageDeg, R.SecousseRoulisDeg, R.SecousseHauteurCm));

	// l'échelle suit la perte, avec un plafond ; 0 coupe tout
	TestEqual(TEXT("pas de perte : pas de secousse"), HotPointCasseCalcul::EchelleSecousse(0.0, R), 0.f);
	TestTrue(TEXT("demi-perte : demi-secousse"),
		FMath::IsNearlyEqual(HotPointCasseCalcul::EchelleSecousse(0.5 * R.SecoussePleineKmh, R), 0.5f * R.SecousseEchelle, 1.0e-4f));
	TestTrue(TEXT("au-delà de la perte pleine : plafond"),
		FMath::IsNearlyEqual(HotPointCasseCalcul::EchelleSecousse(10.0 * R.SecoussePleineKmh, R), R.SecousseEchelle, 1.0e-4f));
	FHotPointCasseReglages Coupee = R;
	Coupee.SecousseEchelle = 0.f;
	TestEqual(TEXT("échelle 0 dans le CSV : aucune secousse"), HotPointCasseCalcul::EchelleSecousse(R.SecoussePleineKmh, Coupee), 0.f);

	// la forme : jamais plus que ses hauteurs, plus faible à la fin qu'au début, nulle après la durée
	double MaxDebut = 0.0, MaxFin = 0.0, Depasse = 0.0;
	const int32 Pas = 1000;
	for (int32 I = 0; I < Pas; ++I)
	{
		const double T = R.SecousseDureeS * I / Pas;
		FRotator Rot;
		double Z = 0.0;
		if (!TestTrue(TEXT("en cours pendant sa durée"), HotPointCasseCalcul::Secousse(T, R, Rot, Z)))
		{
			break;
		}
		const double Ampleur = FMath::Max3(FMath::Abs(Rot.Pitch) / FMath::Max(0.01, (double)FMath::Abs(R.SecousseTangageDeg)),
			FMath::Abs(Rot.Roll) / FMath::Max(0.01, (double)FMath::Abs(R.SecousseRoulisDeg)), FMath::Abs(Z) / FMath::Max(0.01, (double)FMath::Abs(R.SecousseHauteurCm)));
		Depasse = FMath::Max(Depasse, Ampleur);
		if (I < Pas / 4)
		{
			MaxDebut = FMath::Max(MaxDebut, Ampleur);
		}
		else if (I >= 3 * Pas / 4)
		{
			MaxFin = FMath::Max(MaxFin, Ampleur);
		}
	}
	TestTrue(TEXT("jamais plus que ses hauteurs (échelle 1)"), Depasse <= 1.0 + 1.0e-6);
	TestTrue(TEXT("forte au début, faible à la fin (au plus 1/8 du début)"), MaxDebut > 0.5 && MaxFin <= MaxDebut / 8.0);
	FRotator Rot;
	double Z = 1.0;
	TestFalse(TEXT("finie après sa durée"), HotPointCasseCalcul::Secousse(R.SecousseDureeS + 0.001, R, Rot, Z));
	TestTrue(TEXT("rien après sa durée"), Rot.IsNearlyZero() && Z == 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCasseVitresTest, "HotPoint.TM3.Casse.Vitres", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointCasseVitresTest::RunTest(const FString& Parameters)
{
	// le vrai fichier de la session carte : il se lit, chaque vitre a un type cassable de Cassables.csv, tailles plausibles
	TArray<FHotPointVitre> Vitres;
	TArray<FString> Erreurs;
	const bool bLu = HotPointCasseCalcul::LireFichierVitres(Vitres, Erreurs);
	TestTrue(TEXT("Vitres.csv se lit sans erreur"), bLu && Erreurs.IsEmpty());
	TestTrue(FString::Printf(TEXT("des milliers de vitres (%d)"), Vitres.Num()), Vitres.Num() > 1000);
	TArray<FHotPointCasseType> Types;
	FHotPointCasseReglages R;
	TArray<FString> ErreursTypes;
	HotPointCasseCalcul::LireFichier(Types, R, ErreursTypes);
	TMap<FName, int32> ParType;
	int32 SansType = 0, Tailles = 0, Normales = 0;
	for (const FHotPointVitre& V : Vitres)
	{
		const FHotPointCasseType* T = Types.FindByPredicate([&V](const FHotPointCasseType& X) { return X.Nom == V.Type; });
		SansType += T && T->bVitre && T->bCassable ? 0 : 1;
		++ParType.FindOrAdd(V.Type);
		Tailles += V.LargeurCm >= 20.f && V.LargeurCm <= 2000.f && V.HauteurCm >= 20.f && V.HauteurCm <= 2000.f ? 0 : 1;
		Normales += FMath::IsNearlyEqual(V.Normale.Size(), 1.0, 1.0e-3) && FMath::Abs(V.Normale.Z) < 1.0e-6 ? 0 : 1;
	}
	FString Liste;
	for (const TPair<FName, int32>& P : ParType)
	{
		Liste += FString::Printf(TEXT(" %s %d ;"), *P.Key.ToString(), P.Value);
	}
	AddInfo(FString::Printf(TEXT("vitres :%s"), *Liste));
	TestEqual(TEXT("chaque vitre a un type cassable (vitre) de Cassables.csv"), SansType, 0);
	TestEqual(TEXT("tailles entre 20 cm et 20 m"), Tailles, 0);
	TestEqual(TEXT("normales horizontales de longueur 1"), Normales, 0);
	TestTrue(TEXT("réglages des vitres : E maintenu 0,5 à 3 s, à moins de 1 à 3 m ; crime à moins de 10 à 50 m"),
		R.VitreMaintienS >= 0.5f && R.VitreMaintienS <= 3.f && R.VitreProcheM >= 1.f && R.VitreProcheM <= 3.f && R.VitreCrimeDistanceM >= 10.f && R.VitreCrimeDistanceM <= 50.f);

	// une vitre de 2 m sur 3 m, face vers +Y : dedans, à côté, au-dessus, devant, derrière ; distance ; cercles du bas
	FHotPointVitre V;
	V.Centre = FVector(1000.0, 2000.0, 250.0);
	V.Normale = FVector(0.0, 1.0, 0.0);
	V.LargeurCm = 200.f;
	V.HauteurCm = 300.f;
	TestTrue(TEXT("le centre est sur la vitre"), HotPointCasseCalcul::DansVitre(V, V.Centre, 30.0));
	TestTrue(TEXT("un coin (dedans, 5 cm du bord)"), HotPointCasseCalcul::DansVitre(V, V.Centre + FVector(95.0, 0.0, 145.0), 30.0));
	TestFalse(TEXT("à côté (1,1 m du centre)"), HotPointCasseCalcul::DansVitre(V, V.Centre + FVector(110.0, 0.0, 0.0), 30.0));
	TestFalse(TEXT("au-dessus (1,6 m)"), HotPointCasseCalcul::DansVitre(V, V.Centre + FVector(0.0, 0.0, 160.0), 30.0));
	TestTrue(TEXT("20 cm devant : touchée (marge 30 cm)"), HotPointCasseCalcul::DansVitre(V, V.Centre + FVector(0.0, 20.0, 0.0), 30.0));
	TestFalse(TEXT("50 cm derrière : pas touchée"), HotPointCasseCalcul::DansVitre(V, V.Centre - FVector(0.0, 50.0, 0.0), 30.0));
	TestTrue(TEXT("distance : 0 dessus, 50 cm à 50 cm devant"), HotPointCasseCalcul::DistanceVitre(V, V.Centre) < 1.0e-6
		&& FMath::IsNearlyEqual(HotPointCasseCalcul::DistanceVitre(V, V.Centre + FVector(0.0, 50.0, 0.0)), 50.0, 1.0e-6));
	TestTrue(TEXT("distance : 30 cm à 1,3 m de côté"), FMath::IsNearlyEqual(HotPointCasseCalcul::DistanceVitre(V, V.Centre + FVector(130.0, 0.0, 0.0)), 30.0, 1.0e-6));
	TArray<FVector2D> Centres;
	HotPointCasseCalcul::CerclesVitre(V, 15.0, Centres);
	bool bSurLaLigne = Centres.Num() >= 6;
	for (const FVector2D& C : Centres)
	{
		bSurLaLigne &= FMath::IsNearlyEqual(C.Y, 2000.0, 1.0e-6) && C.X >= 900.0 && C.X <= 1100.0;
	}
	TestTrue(FString::Printf(TEXT("cercles le long du bas de la vitre (%d)"), Centres.Num()), bSurLaLigne);

	// un fichier faux : colonne absente refusée, ligne illisible sautée avec une phrase
	TArray<FHotPointVitre> V2;
	TArray<FString> E2;
	TestFalse(TEXT("sans colonne largeur_cm : refusé"), HotPointCasseCalcul::LireVitres(TEXT("Name,type,x_cm,y_cm,z_cm,nx,ny,hauteur_cm\nA,VITRE_RDC,0,0,0,1,0,100\n"), V2, E2));
	E2.Reset();
	TestTrue(TEXT("ligne illisible sautée"), HotPointCasseCalcul::LireVitres(TEXT("Name,type,x_cm,y_cm,z_cm,nx,ny,largeur_cm,hauteur_cm\nA,VITRE_RDC,0,0,0,1,0,100,200\nB,VITRE_RDC,x,0,0,1,0,100,200\n"), V2, E2)
		&& V2.Num() == 1 && E2.Num() == 1);
	return true;
}

#endif // WITH_AUTOMATION_TESTS
