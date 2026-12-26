// TG1F : la cathédrale, monument et grand coup (TASKS/TG1F-cathedrale.md).
//   HotPoint.TG1F.Donnees   : le lieu, ses repères, ses zones, son butin et sa sécurité tiennent ensemble.
//   HotPoint.TG1F.Faisceau  : on passe dessous accroupi, dessus en sautant, jamais debout ; un tour revient au départ.

#include "Misc/AutomationTest.h"

#include "Crime/Lieux/HotPointLieu.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointTablesJeu.h"
#include "Data/HotPointTablesLieux.h"
#include "Pieges/HotPointPiege.h"
#include "Ville/Banque/HotPointFaisceau.h"
#include "Ville/Commerces/HotPointEmploye.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Commerces/HotPointVilleTables.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTG1FDonnees, "HotPoint.TG1F.Donnees", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTG1FDonnees::RunTest(const FString&)
{
	using namespace HotPointLieuxGeometrie;
	const FName Nom(TEXT("CATHEDRALE_1"));
	FHotPointLigneLieu Lieu;
	FHotPointLieuPose Pose;
	FString Raison;
	if (!TestTrue(TEXT("CATHEDRALE_1 est dans Lieux.csv"), HotPointTablesLieux::TrouverLieu(Nom, Lieu))
		|| !TestTrue(FString::Printf(TEXT("elle se pose (%s)"), *Raison), PoserLigne(Nom, Lieu, Pose, Raison)))
	{
		return false;
	}
	const TArray<FHotPointRepere> R = Reperes(Nom);
	const TArray<FHotPointBoiteVolume> Dedans = Boites(Nom, TEXT("DEDANS_")), Privees = Boites(Nom, TEXT("PRIVEE_")), Coffres = Boites(Nom, TEXT("COFFRES_"));
	TestTrue(TEXT("les boîtes des pièces, des zones privées et du trésor sont lues"), Dedans.Num() >= 8 && Privees.Num() == 3 && Coffres.Num() == 1);
	auto Monde = [&Pose](const FVector& Cm) { return Pose.Repere.TransformPosition(Cm); };
	auto Zone = [&](const FVector& M) { const FVector P = Monde(M * 100.0); return !EstDansVolumes(Pose, Dedans, P) ? 0 : (EstDansVolumes(Pose, Coffres, P) ? 3 : (EstDansVolumes(Pose, Privees, P) ? 2 : 1)); };
	TestEqual(TEXT("la nef est publique"), Zone(FVector(5, 0, 6.4)), 1);
	TestEqual(TEXT("la tribune est publique"), Zone(FVector(26, 0, 16)), 1);
	TestEqual(TEXT("la sacristie est privée"), Zone(FVector(-25, 18, 6.4)), 2);
	TestEqual(TEXT("la salle des gisants est privée"), Zone(FVector(-8, 0, 1)), 2);
	TestEqual(TEXT("au-dessus d'elle, le transept reste public"), Zone(FVector(-8, 0, 6.4)), 1);
	TestEqual(TEXT("le couloir est privé"), Zone(FVector(-23, 0, 1)), 2);
	TestEqual(TEXT("le trésor"), Zone(FVector(-36, 3, 1)), 3);
	TestEqual(TEXT("le parvis est dehors"), Zone(FVector(60, 0, 4)), 0);

	// chaque objectif a sa place, dedans ; les six reliquaires sont dans le trésor
	TArray<FName> Objectifs = HotPointTablesLieux::Objectifs(Lieu);
	TestEqual(TEXT("neuf points à fouiller"), Objectifs.Num(), 9);
	int32 Minimum = 0, Maximum = 0;
	for (const FName& O : Objectifs)
	{
		TestTrue(FString::Printf(TEXT("un repère pour %s"), *O.ToString()), R.ContainsByPredicate([&O](const FHotPointRepere& P) { return TypeDuRepere(P.Nom) == O; }));
		for (const FHotPointLigneButin& B : HotPointTablesLieux::ButinDeLObjectif(TEXT("CATHEDRALE"), O))
		{
			if (B.categorie == TEXT("PIECES")) { Minimum += B.quantite_min; Maximum += B.quantite_max; }
		}
	}
	TestTrue(FString::Printf(TEXT("butin %d à %d $ : entre le musée et la banque centrale"), Minimum, Maximum), Minimum >= 4500 && Maximum <= 9000);
	int32 Reliquaires = 0;
	for (const FHotPointRepere& P : R)
	{
		const FVector M = P.PositionCm / 100.0 + FVector(0, 0, 1);
		if (P.Nom != TEXT("ZONE_PRIVEE") && P.Nom != TEXT("PORTE_COFFRES"))
		{
			TestTrue(FString::Printf(TEXT("%s est dans une pièce"), *P.Nom.ToString()), Zone(M) > 0);
		}
		if (TypeDuRepere(P.Nom) == TEXT("RELIQUAIRE")) { Reliquaires += Zone(M) == 3 ? 1 : 0; }
	}
	TestEqual(TEXT("six reliquaires dans la salle du trésor"), Reliquaires, 6);

	// la sécurité : l'une des plus fortes de la ville
	FHotPointLigneBanque B, Banque;
	TestTrue(TEXT("sa ligne de sécurité (Banque.csv)"), HotPointVilleTables::TrouverBanque(Nom, B) && HotPointVilleTables::TrouverBanque(TEXT("BANQUE_1"), Banque));
	auto Place = [&R](const FString& N) { return R.ContainsByPredicate([&N](const FHotPointRepere& P) { return P.Nom == FName(*N); }); };
	for (int32 I = 0; I < B.vigiles; ++I) { TestTrue(FString::Printf(TEXT("vigile %d : sa place"), I + 1), Place(FString::Printf(TEXT("GARDE_%d"), I + 3))); }
	for (int32 I = 1; I <= B.faisceaux; ++I) { TestTrue(FString::Printf(TEXT("faisceau %d : sa place"), I), Place(FString::Printf(TEXT("FAISCEAU_%d"), I))); }
	TestTrue(TEXT("plus de vigiles que la banque, et deux la nuit"), B.vigiles > Banque.vigiles && B.vigiles_nuit == 2);
	// la nuit ils se retournent : dos au couloir au moins 8 s de suite, le temps de le traverser (10 m) et d'entrer le code (3 s)
	float Dos = 0.f, PlusLong = 0.f;
	for (float T = 0.f; T < B.vigile_ronde_s * 2.f; T += 0.05f)
	{
		Dos = FMath::Abs(FRotator::NormalizeAxis(AHotPointEmploye::LacetRonde(T, B.vigile_ronde_s))) > 70.f + 1.f ? Dos + 0.05f : 0.f;
		PlusLong = FMath::Max(PlusLong, Dos);
	}
	TestTrue(FString::Printf(TEXT("vigile de nuit : le dos tourné %.1f s de suite"), PlusLong), PlusLong >= 8.f && PlusLong < B.vigile_ronde_s * 0.75f);
	TestEqual(TEXT("la banque : vigiles immobiles, comme avant"), AHotPointEmploye::LacetRonde(7.0, Banque.vigile_ronde_s), 0.f);
	TestTrue(TEXT("trois faisceaux, cinq caméras"), B.faisceaux == 3 && R.FilterByPredicate([](const FHotPointRepere& P) { return P.Nom.ToString().StartsWith(TEXT("CAMERA_")); }).Num() == 5);
	TestTrue(TEXT("la banque n'a pas changé"), Banque.vigiles_nuit == 0 && Banque.postes_police == 2 && Banque.faisceaux == 0);
	TestTrue(TEXT("une seule fois par partie (45 min)"), HotPointTablesLieux::Recharge(Lieu) >= 2700.f && B.recharge_s >= 2700.f);
	const HotPointPiegesDonnees::FDispositif* D = HotPointPiegesDonnees::Dispositif(TEXT("FAISCEAUX"));
	TestTrue(TEXT("un faisceau prévient en silence et se coupe"), D && D->Alerte == TEXT("MUETTE") && D->CoupureS > 0.f);
	for (const FHotPointLigneMobilier& L : HotPointVilleTables::MobilierDe(TEXT("CATHEDRALE"), Nom, true))
	{
		for (const FString& Chemin : HotPointVilleTables::Liste(L.maillages)) { TestNotNull(FString::Printf(TEXT("maillage %s"), *Chemin), HotPointVille::Maillage(Chemin)); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTG1FFaisceau, "HotPoint.TG1F.Faisceau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTG1FFaisceau::RunTest(const FString&)
{
	constexpr float Tour = 5.f, Rayon = 34.f, Long = 520.f;
	float Bas = 1e9f, Haut = 0.f;
	int32 Debout = 0, Accroupi = 0, EnSaut = 0;
	constexpr int32 N = 500;
	for (int32 I = 0; I < N; ++I)
	{
		const float H = AHotPointFaisceau::HauteurCm(Tour * I / N, Tour, 0.f);
		Bas = FMath::Min(Bas, H);
		Haut = FMath::Max(Haut, H);
		Debout += AHotPointFaisceau::Touche(FVector(0, 0, 90), Rayon, 90.f, Long, H) ? 1 : 0;       // 1,80 m, les pieds au sol
		Accroupi += AHotPointFaisceau::Touche(FVector(0, 0, 60), Rayon, 60.f, Long, H) ? 1 : 0;     // 1,20 m
		EnSaut += AHotPointFaisceau::Touche(FVector(0, 0, 90 + 80), Rayon, 90.f, Long, H) ? 1 : 0;  // les pieds à 80 cm
	}
	TestTrue(FString::Printf(TEXT("il va de %.0f à %.0f cm"), Bas, Haut), Bas < 35.f && Haut > 165.f);
	TestEqual(TEXT("debout, on le touche toujours"), Debout, N);
	const float PartAccroupi = 1.f - float(Accroupi) / N, PartSaut = 1.f - float(EnSaut) / N;
	TestTrue(FString::Printf(TEXT("accroupi, on passe %.0f %% du temps (30 à 60 attendus)"), PartAccroupi * 100), PartAccroupi > 0.30f && PartAccroupi < 0.60f);
	TestTrue(FString::Printf(TEXT("en sautant, on passe %.0f %% du temps (25 à 55 attendus)"), PartSaut * 100), PartSaut > 0.25f && PartSaut < 0.55f);
	TestTrue(TEXT("un tour ramène au départ"), FMath::IsNearlyEqual(AHotPointFaisceau::HauteurCm(12.3, Tour, 0.f), AHotPointFaisceau::HauteurCm(12.3 + Tour, Tour, 0.f), 0.1f));
	TestFalse(TEXT("à un mètre devant, rien"), AHotPointFaisceau::Touche(FVector(100, 0, 90), Rayon, 90.f, Long, 90.f));
	TestFalse(TEXT("derrière le mur, rien"), AHotPointFaisceau::Touche(FVector(0, 320, 90), Rayon, 90.f, Long, 90.f));
	return true;
}

#endif
