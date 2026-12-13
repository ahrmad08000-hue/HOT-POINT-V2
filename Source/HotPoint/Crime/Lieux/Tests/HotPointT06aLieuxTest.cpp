// Essais sans partie de T06a, lot 2 (fiche TASKS/T06a-lieux-fouille-butin.md, « Plan détaillé du lot 2 », tâches 1 et 2) :
//   HotPoint.T06a.Reperes : repères des 3 lieux gris (Data/Reperes_Gris.csv), lus comme ceux des intérieurs
//   HotPoint.T06a.Dedans  : boîte d'un lieu posé, tournée ; lignes invalides ; volumes « dedans »
//   HotPoint.T06a.Contenu : tirage du butin par type de point (10 000 tirages, graine fixe)
// Les CIBLES sont les chiffres de la fiche (R4, R11, R12, R19, R21 de TASKS/JEU-fouille.md), écrits ici exprès.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointTablesLieux.h"
#include "Crime/Lieux/HotPointTirageButin.h"
#include "Math/RandomStream.h"

namespace HotPointT06aLieux
{
	static const FString CarteGrise = TEXT("L_Quartier_Proto");

	static int32 CompterReperesFouille(const TArray<HotPointLieuxGeometrie::FHotPointRepere>& Reperes, FName Type)
	{
		int32 N = 0;
		for (const HotPointLieuxGeometrie::FHotPointRepere& R : Reperes)
		{
			N += HotPointLieuxGeometrie::TypeDuRepere(R.Nom) == Type ? 1 : 0;
		}
		return N;
	}
}

// ============================================================================================================
// Tâche 1 — repères
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aReperesTest, "HotPoint.T06a.Reperes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT06aReperesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointLieuxGeometrie;
	using namespace HotPointT06aLieux;

	for (const FHotPointLieuPose& Pose : LieuxDeLaCarte(CarteGrise))
	{
		const TArray<FName> Objectifs = HotPointTablesLieux::Objectifs(Pose.Ligne);
		if (Objectifs.Num() == 0)
		{
			continue;
		}
		const TArray<FHotPointRepere> Reperes = HotPointLieuxGeometrie::Reperes(Pose.Nom);
		const FString N = Pose.Nom.ToString();

		// un repère par objectif de son type (MAISON : RESERVE_1 et RESERVE_2)
		TMap<FName, int32> Attendus;
		for (const FName O : Objectifs)
		{
			Attendus.FindOrAdd(O)++;
		}
		for (const TPair<FName, int32>& A : Attendus)
		{
			TestEqual(FString::Printf(TEXT("%s : %d repère(s) %s"), *N, A.Value, *A.Key.ToString()), CompterReperesFouille(Reperes, A.Key), A.Value);
		}

		// noms uniques ; dans la boîte sauf les dispositifs du dehors ; objectifs à 1,5 m l'un de l'autre
		TSet<FName> Noms;
		TArray<FVector> PositionsObjectifs;
		for (const FHotPointRepere& R : Reperes)
		{
			TestFalse(FString::Printf(TEXT("%s : nom %s unique"), *N, *R.Nom.ToString()), Noms.Contains(R.Nom));
			Noms.Add(R.Nom);
			const FString Nom = R.Nom.ToString();
			const bool bDehors = Nom == TEXT("COFFRET_ELECTRIQUE") || Nom == TEXT("BOITIER_LIGNE") || Nom == TEXT("VOISIN");
			const FVector Monde = Pose.Repere.TransformPosition(R.PositionCm + FVector(0.0, 0.0, 10.0));
			TestEqual(FString::Printf(TEXT("%s : %s %s la boîte"), *N, *Nom, bDehors ? TEXT("hors de") : TEXT("dans")), EstDansPose(Pose, Monde), !bDehors);
			if (Attendus.Contains(TypeDuRepere(R.Nom)))
			{
				PositionsObjectifs.Add(R.PositionCm);
			}
		}
		for (int32 I = 0; I < PositionsObjectifs.Num(); ++I)
		{
			for (int32 J = I + 1; J < PositionsObjectifs.Num(); ++J)
			{
				TestTrue(FString::Printf(TEXT("%s : objectifs %d et %d à 1,5 m au moins (R11)"), *N, I, J), FVector::Dist2D(PositionsObjectifs[I], PositionsObjectifs[J]) >= 150.0 - 0.5);
			}
		}
	}

	TestTrue(TEXT("TypeDuRepere : RESERVE_2 → RESERVE, CAISSE_1 → CAISSE, COFFRE_BUREAU reste COFFRE_BUREAU"),
		TypeDuRepere(TEXT("RESERVE_2")) == TEXT("RESERVE") && TypeDuRepere(TEXT("CAISSE_1")) == TEXT("CAISSE") && TypeDuRepere(TEXT("COFFRE_BUREAU")) == TEXT("COFFRE_BUREAU"));

	// une note avec une virgule entre guillemets se lit (format des intérieurs)
	const TArray<FHotPointRepere> Lus = LireReperes(TEXT("lieu,type_lieu,nom,x_m,y_m,z_m,lacet_deg,notes\nESSAI,TABAC,COMPTOIR,-1.750,1.800,0.000,90.0,\"place du gérant, face à l'entrée\"\nAUTRE,TABAC,CAISSE,1,2,3,0,x\n"), TEXT("ESSAI"));
	if (TestEqual(TEXT("Lecture d'un repère dont la note a une virgule"), Lus.Num(), 1))
	{
		TestTrue(TEXT("Repère lu : COMPTOIR, (-175, 180, 0) cm, lacet 90"), Lus[0].Nom == TEXT("COMPTOIR") && Lus[0].PositionCm.Equals(FVector(-175.0, 180.0, 0.0), 0.01) && FMath::IsNearlyEqual(Lus[0].LacetDeg, 90.f));
	}
	return true;
}

// ============================================================================================================
// Tâche 1 — « dedans »
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aDedansTest, "HotPoint.T06a.Dedans", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT06aDedansTest::RunTest(const FString& Parameters)
{
	using namespace HotPointLieuxGeometrie;
	using namespace HotPointT06aLieux;

	// la supérette grise : (120, 22, 0) m, lacet −90°, 12 × 8 m, murs du type (4,6 m)
	FHotPointLieuPose Superette;
	TestTrue(TEXT("La supérette du quartier est un lieu de la carte"), LieuA(CarteGrise, FVector(12000.0, 2200.0, 100.0), Superette) && Superette.Nom == TEXT("SUPERETTE_QUARTIER"));
	TestTrue(TEXT("Centre de la supérette : dedans"), EstDedans(CarteGrise, FVector(12000.0, 2200.0, 100.0)));
	TestFalse(TEXT("1 m devant sa façade (x local = 7 m) : dehors"), EstDedans(CarteGrise, FVector(12000.0, 1500.0, 100.0)));
	TestTrue(TEXT("3 m à sa droite (y local = 3 m) : dedans"), EstDedans(CarteGrise, FVector(12300.0, 2200.0, 100.0)));
	TestEqual(TEXT("Hauteur effective de la supérette : 4,6 m (type)"), Superette.TailleCm.Z, 460.0, 0.5);

	// la maison grise : un seul niveau, 3,0 m (R12)
	TestTrue(TEXT("Maison à 2 m de haut : dedans"), EstDedans(CarteGrise, FVector(22000.0, -2200.0, 200.0)));
	TestFalse(TEXT("Maison à 5 m de haut (au-dessus du toit) : dehors"), EstDedans(CarteGrise, FVector(22000.0, -2200.0, 500.0)));
	TestFalse(TEXT("La rue : dehors"), EstDedans(CarteGrise, FVector(15000.0, 0.0, 100.0)));

	// un lieu tourné de 37°
	FHotPointLigneLieu Ligne;
	Ligne.type = TEXT("ARMURERIE");
	Ligne.carte = TEXT("L_Essai");
	Ligne.nom_affiche = TEXT("Essai");
	Ligne.lacet_deg = 37.f;
	Ligne.longueur_m = 10.f;
	Ligne.largeur_m = 6.f;
	FHotPointLieuPose Tourne;
	FString Raison;
	if (TestTrue(TEXT("Ligne tournée de 37° : posée"), PoserLigne(TEXT("ESSAI_37"), Ligne, Tourne, Raison)))
	{
		const FVector Coin = Tourne.Repere.TransformPosition(FVector(450.0, 250.0, 100.0));
		const FVector Hors = Tourne.Repere.TransformPosition(FVector(550.0, 0.0, 100.0));
		TestTrue(TEXT("Lieu tourné : coin intérieur dedans"), EstDansPose(Tourne, Coin));
		TestFalse(TEXT("Lieu tourné : 50 cm hors de la façade, dehors"), EstDansPose(Tourne, Hors));
	}

	// lignes invalides : non posées, avec une raison
	FHotPointLigneLieu Inconnu = Ligne;
	Inconnu.type = TEXT("INCONNU");
	FHotPointLieuPose Rien;
	TestFalse(TEXT("Type inconnu : pas posé"), PoserLigne(TEXT("ESSAI_INCONNU"), Inconnu, Rien, Raison));
	TestFalse(TEXT("Type inconnu : une raison"), Raison.IsEmpty());
	FHotPointLigneLieu Plat = Ligne;
	Plat.longueur_m = 0.f;
	TestFalse(TEXT("Taille nulle : pas posé"), PoserLigne(TEXT("ESSAI_PLAT"), Plat, Rien, Raison));
	TestEqual(TEXT("Les 6 lieux du quartier gris sont posés"), LieuxDeLaCarte(CarteGrise).Num(), 6);

	// volumes « dedans » : seules les boîtes à dedans = 1 comptent
	const TArray<FHotPointBoiteVolume> Volumes = LireVolumes(TEXT("carte,lieu,type_lieu,boite,x_m,y_m,z_m,longueur_m,largeur_m,hauteur_m,lacet_deg,dedans\nL_Essai,ESSAI_37,ARMURERIE,COULOIR,-3,0,0,2,2,3,0,1\nL_Essai,ESSAI_37,ARMURERIE,HALL,3,0,0,4,6,3,0,0\n"), TEXT("ESSAI_37"));
	TestEqual(TEXT("Volumes : la boîte à dedans = 0 n'est pas gardée"), Volumes.Num(), 1);
	if (Volumes.Num() == 1)
	{
		TestTrue(TEXT("Volume COULOIR : son centre est dedans"), EstDansVolumes(Tourne, Volumes, Tourne.Repere.TransformPosition(FVector(-300.0, 0.0, 100.0))));
		TestFalse(TEXT("Hall (dedans = 0) : dehors pour cette fonction"), EstDansVolumes(Tourne, Volumes, Tourne.Repere.TransformPosition(FVector(300.0, 0.0, 100.0))));
	}
	return true;
}

// ============================================================================================================
// Tâche 2 — tirage
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aContenuTest, "HotPoint.T06a.Contenu", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT06aContenuTest::RunTest(const FString& Parameters)
{
	constexpr int32 Tirages = 10000;
	constexpr double Ecart = 0.02;   // ± 2 points

	struct FCompte { int32 Sorties = 0; int32 Min = MAX_int32; int32 Max = 0; };
	auto Compter = [&](FName TypeLieu, FName Objectif, TMap<FName, FCompte>& Comptes, int32& Vides, int32& LourdEtLeger)
	{
		FRandomStream Hasard(1234);
		Vides = 0;
		LourdEtLeger = 0;
		for (int32 I = 0; I < Tirages; ++I)
		{
			const TArray<FHotPointObjetTire> Objets = TirerButin(TypeLieu, Objectif, true, Hasard);
			Vides += Objets.Num() == 0 ? 1 : 0;
			bool bLourd = false, bLeger = false;
			for (const FHotPointObjetTire& O : Objets)
			{
				FCompte& C = Comptes.FindOrAdd(O.Objet);
				C.Sorties++;
				C.Min = FMath::Min(C.Min, O.Quantite);
				C.Max = FMath::Max(C.Max, O.Quantite);
				bLourd |= O.Objet == TEXT("LOURD");
				bLeger |= O.Objet == TEXT("LEGER");
			}
			LourdEtLeger += bLourd && bLeger ? 1 : 0;
		}
	};
	auto Part = [&](const TMap<FName, FCompte>& Comptes, const TCHAR* Objet) { const FCompte* C = Comptes.Find(Objet); return C ? double(C->Sorties) / Tirages : 0.0; };

	// supérette, réserve : pièces 20-60 toujours, +12 léger à 60 %, couteau à 40 % (R19)
	{
		TMap<FName, FCompte> C; int32 Vides, LL;
		Compter(TEXT("SUPERETTE"), TEXT("RESERVE"), C, Vides, LL);
		TestTrue(TEXT("Supérette, réserve : pièces à chaque tirage, entre 20 et 60"), Part(C, TEXT("PIECES")) == 1.0 && C[TEXT("PIECES")].Min >= 20 && C[TEXT("PIECES")].Max <= 60);
		TestTrue(FString::Printf(TEXT("Supérette, réserve : léger à 60 %% ± 2 (trouvé %.1f)"), 100.0 * Part(C, TEXT("LEGER"))), FMath::Abs(Part(C, TEXT("LEGER")) - 0.60) <= Ecart);
		TestTrue(FString::Printf(TEXT("Supérette, réserve : couteau à 40 %% ± 2 (trouvé %.1f)"), 100.0 * Part(C, TEXT("COUTEAU"))), FMath::Abs(Part(C, TEXT("COUTEAU")) - 0.40) <= Ecart);
		TestFalse(TEXT("Supérette, réserve : jamais d'objet hors de la table (pas de mitraillette ici)"), C.Contains(TEXT("MITRAILLETTE")));
	}
	// armurerie, réserve : groupe MUNITIONS (lourd 40 %, sinon léger)
	{
		TMap<FName, FCompte> C; int32 Vides, LL;
		Compter(TEXT("ARMURERIE"), TEXT("RESERVE"), C, Vides, LL);
		TestEqual(TEXT("Armurerie, réserve : jamais lourd et léger ensemble"), LL, 0);
		TestTrue(FString::Printf(TEXT("Armurerie, réserve : lourd à 40 %% ± 2 (trouvé %.1f)"), 100.0 * Part(C, TEXT("LOURD"))), FMath::Abs(Part(C, TEXT("LOURD")) - 0.40) <= Ecart);
		TestTrue(FString::Printf(TEXT("Armurerie, réserve : léger à 60 %% ± 2 (trouvé %.1f)"), 100.0 * Part(C, TEXT("LEGER"))), FMath::Abs(Part(C, TEXT("LEGER")) - 0.60) <= Ecart);
	}
	// armurerie, râtelier : vide 42 % (R21)
	{
		TMap<FName, FCompte> C; int32 Vides, LL;
		Compter(TEXT("ARMURERIE"), TEXT("RATELIER"), C, Vides, LL);
		TestTrue(FString::Printf(TEXT("Armurerie, râtelier : vide 42 %% ± 2 (trouvé %.1f)"), 100.0 * Vides / Tirages), FMath::Abs(double(Vides) / Tirages - 0.42) <= Ecart);
	}
	// la colonne quand : FERME jamais tiré lieu ouvert, OUVERT jamais tiré lieu fermé (lignes données)
	{
		TArray<FHotPointLigneButin> Lignes;
		FHotPointLigneButin Jour; Jour.lieu = TEXT("ESSAI"); Jour.objectif = TEXT("COFFRE"); Jour.categorie = TEXT("PIECES"); Jour.objet = TEXT("PIECES"); Jour.quantite_min = 280; Jour.quantite_max = 490; Jour.quand = TEXT("OUVERT");
		FHotPointLigneButin Nuit = Jour; Nuit.quantite_min = 400; Nuit.quantite_max = 700; Nuit.quand = TEXT("FERME");
		Lignes = { Jour, Nuit };
		FRandomStream Hasard(1234);
		bool bJourOk = true, bNuitOk = true;
		for (int32 I = 0; I < 1000; ++I)
		{
			const TArray<FHotPointObjetTire> Ouvert = TirerLignes(Lignes, true, Hasard);
			const TArray<FHotPointObjetTire> Ferme = TirerLignes(Lignes, false, Hasard);
			bJourOk &= Ouvert.Num() == 1 && Ouvert[0].Quantite >= 280 && Ouvert[0].Quantite <= 490;
			bNuitOk &= Ferme.Num() == 1 && Ferme[0].Quantite >= 400 && Ferme[0].Quantite <= 700;
		}
		TestTrue(TEXT("Visite commencée ouverte : seule la ligne OUVERT (280-490)"), bJourOk);
		TestTrue(TEXT("Visite commencée fermée : seule la ligne FERME (400-700)"), bNuitOk);
	}
	// valeur en pièces
	{
		const TArray<FHotPointObjetTire> Objets = { { TEXT("PIECES"), TEXT("PIECES"), 120 }, { TEXT("MUNITIONS"), TEXT("LEGER"), 12 }, { TEXT("PIECES"), TEXT("PIECES"), 30 } };
		TestEqual(TEXT("Valeur en pièces : seules les pièces comptent (150)"), ValeurPiecesFouille(Objets), 150);
	}
	return true;
}

#endif
