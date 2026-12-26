// TG5 : l'herbe locale. Le calcul pur ; la pose dans la vraie ville est prouvée en image (fiche TASKS/TG5-herbe.md).
#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "VilleNeuve/HotPointHerbe.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointHerbeCalculTest, "HotPoint.TG5.Calcul", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointHerbeCalculTest::RunTest(const FString&)
{
	const FIntPoint Case(-12, 47);
	bool bDedans = true, bPareil = true;
	TSet<FIntPoint> Places;
	for (int32 I = 0; I < 150; ++I)
	{
		const FTransform T = HotPointHerbe::Touffe(Case, I, 600.f);
		const FVector P = T.GetLocation();
		bDedans &= P.X >= 0.0 && P.X <= 600.0 && P.Y >= 0.0 && P.Y <= 600.0;
		bPareil &= T.Equals(HotPointHerbe::Touffe(Case, I, 600.f));
		Places.Add(FIntPoint(FMath::FloorToInt32(P.X / 5.0), FMath::FloorToInt32(P.Y / 5.0)));
	}
	TestTrue(TEXT("les touffes restent dans leur case"), bDedans);
	TestTrue(TEXT("même case, même herbe"), bPareil);
	TestTrue(FString::Printf(TEXT("bien réparties (%d places sur 150)"), Places.Num()), Places.Num() > 140);
	TestFalse(TEXT("deux cases voisines ne se copient pas"), HotPointHerbe::Touffe(Case, 0, 600.f).Equals(HotPointHerbe::Touffe(Case + FIntPoint(1, 0), 0, 600.f)));

	// tout le rayon finit par être semé, du plus près au plus loin, puis plus rien n'est demandé
	TSet<FIntPoint> Faites;
	const FVector2D Camera(1250.0, -300.0);
	double Avant = 0.0;
	bool bOrdre = true;
	FIntPoint C;
	while (Faites.Num() < 1000 && HotPointHerbe::CaseSuivante(Camera, 3800.f, 600.f, Faites, C))
	{
		const double D = FVector2D::Distance(Camera, (FVector2D(C) + FVector2D(0.5, 0.5)) * 600.0);
		bOrdre &= D + 0.01 >= Avant && D <= 3800.0;
		Avant = D;
		Faites.Add(C);
	}
	TestTrue(TEXT("du plus près au plus loin"), bOrdre);
	TestTrue(FString::Printf(TEXT("%d cases pour 38 m"), Faites.Num()), Faites.Num() > 110 && Faites.Num() < 140);
	return true;
}

#endif
