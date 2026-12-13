// Essai 02.17 « tirs à la tête » (30/11, fiche TASKS/PRODUCTION-AAA/02_combat-arrestation.md, section 02.17) : HotPoint.L02.Tete
// Règle pure (sans monde) : la sphère de tête dans le haut de la capsule (Data/TirTeteZone.csv) sur des trajets chiffrés, et les
// multiplicateurs par arme (Data/TirTete.csv). Le réseau (serveur dédié + 2 clients, 100 ms, 1 %) : déroulé `tete` de Tools/joueur.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Weapons/HotPointTete.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointL02TeteTest, "HotPoint.L02.Tete", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointL02TeteTest::RunTest(const FString& Parameters)
{
	// les tables
	TestEqual(TEXT("zone : rayon 12 cm"), FHotPointTete::RayonCm(), 12.f);
	TestEqual(TEXT("zone : centre 13 cm sous le sommet"), FHotPointTete::SousSommetCm(), 13.f);
	TestEqual(TEXT("pistolet ×1,25"), FHotPointTete::Multiplicateur(TEXT("PISTOLET")), 1.25f);
	TestEqual(TEXT("fusil d'assaut ×1,25"), FHotPointTete::Multiplicateur(TEXT("FUSIL_ASSAUT")), 1.25f);
	TestEqual(TEXT("fusil de précision ×1,5"), FHotPointTete::Multiplicateur(TEXT("FUSIL_PRECISION")), 1.5f);
	TestEqual(TEXT("fusil à pompe ×1"), FHotPointTete::Multiplicateur(TEXT("FUSIL_POMPE")), 1.f);
	TestEqual(TEXT("couteau ×1"), FHotPointTete::Multiplicateur(TEXT("COUTEAU")), 1.f);
	TestEqual(TEXT("arme inconnue ×1"), FHotPointTete::Multiplicateur(TEXT("INCONNUE")), 1.f);
	TestEqual(TEXT("dégâts : fusil 10 → 12,5 à la tête"), 10.f * FHotPointTete::Multiplicateur(TEXT("FUSIL_ASSAUT")), 12.5f);
	TestEqual(TEXT("dégâts : précision 55 → 82,5 à la tête"), 55.f * FHotPointTete::Multiplicateur(TEXT("FUSIL_PRECISION")), 82.5f);

	// la géométrie : capsule debout de 180 cm (demi-hauteur 90), centre à 90 cm du sol ; balle de 5 cm ; tir horizontal de 5 m devant
	const FVector Capsule(0.f, 0.f, 90.f);
	const float Demi = 90.f;
	const float Balle = 5.f;
	auto Tir = [&](float HauteurSol, float Cote, const FVector& CentreCaps = FVector(0.f, 0.f, 90.f), float D = 90.f)
	{
		return FHotPointTete::Touche(FVector(-500.f, Cote, HauteurSol), FVector(500.f, Cote, HauteurSol), CentreCaps, D, Balle);
	};
	TestEqual(TEXT("centre de la tête à 167 cm du sol"), FHotPointTete::Centre(Capsule, Demi).Z, 167.0);
	TestTrue(TEXT("au milieu de la tête (167 cm) : tête"), Tir(167.f, 0.f));
	TestTrue(TEXT("au front (175 cm) : tête"), Tir(175.f, 0.f));
	TestTrue(TEXT("au cou (152 cm) : tête"), Tir(152.f, 0.f));
	TestFalse(TEXT("aux épaules (145 cm) : corps"), Tir(145.f, 0.f));
	TestFalse(TEXT("au torse (130 cm) : corps"), Tir(130.f, 0.f));
	TestFalse(TEXT("aux jambes (60 cm) : corps"), Tir(60.f, 0.f));
	TestTrue(TEXT("tête, 15 cm sur le côté : tête (rayon 12 + balle 5)"), Tir(167.f, 15.f));
	TestFalse(TEXT("à hauteur de tête, 25 cm sur le côté (bord de la capsule) : pas la tête"), Tir(167.f, 25.f));
	// accroupi : capsule de 120 cm (demi-hauteur 60, centre à 60 cm) : la tête descend avec elle
	TestTrue(TEXT("accroupi : tête à 107 cm"), Tir(107.f, 0.f, FVector(0.f, 0.f, 60.f), 60.f));
	TestFalse(TEXT("accroupi : 167 cm, au-dessus de lui"), Tir(167.f, 0.f, FVector(0.f, 0.f, 60.f), 60.f));
	// tir plongeant (du haut d'un toit) qui traverse la tête
	TestTrue(TEXT("tir plongeant par la tête"), FHotPointTete::Touche(FVector(-300.f, 0.f, 467.f), FVector(300.f, 0.f, -133.f), Capsule, Demi, Balle));
	return true;
}

#endif
