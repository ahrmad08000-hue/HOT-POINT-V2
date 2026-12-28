#include "Misc/AutomationTest.h"
#include "Vehicles/Voiture/HotPointStyleTC4.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC4StyleTest, "HotPoint.TC4.Style",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTC4StyleTest::RunTest(const FString& Parameters)
{
	FHotPointStyleTC4 S;
	FHotPointMesuresPoursuite M;
	M.RouesAuSol = 4;
	M.VitesseSolKmh = 60.f;
	auto Virage = [&](bool bBouge)
	{
		M.bDrift = true;
		M.GlisseDeg = 22.f;
		for (int32 I = 0; I < 30; ++I)
			S.Avancer(M, FVector(bBouge ? I * 25.f : 0.f, 0., 0.), 1.f / 60.f);
		M.bDrift = false;
		M.GlisseDeg = 0.f;
		S.Avancer(M, FVector(bBouge ? 750. : 0., 0., 0.), 1.f / 60.f);
	};
	Virage(false);
	TestEqual(TEXT("Sur place"), S.Points, 0);
	Virage(true);
	const int32 Premier = S.Points;
	TestTrue(TEXT("Reprise récompensée"), Premier > 0);
	S.Avancer(M, FVector::ZeroVector, 0.6f);
	Virage(true);
	TestEqual(TEXT("Deuxième gain doublé"), S.Points, Premier * 3);
	S.Choc();
	TestTrue(TEXT("Perte de la série"), S.Points == 0 && S.Total == 0);
	S.Avancer(M, FVector::ZeroVector, 1.4f);
	Virage(true);
	for (int32 I = 0; I < 300; ++I) S.Avancer(M, FVector::ZeroVector, 1.f/60.f);
	S.Choc();
	TestTrue(TEXT("Gain protégé après expiration"), S.Points == 0 && S.Total == Premier);
	FHotPointStyleTC4 Pivot;
	M.bPivot = true;
	M.RotationPivotDeg = -175.f;
	Pivot.Avancer(M, FVector::ZeroVector, 0.016f);
	M.bPivot = false;
	Pivot.Avancer(M, FVector(-700., 0., 0.), 0.016f);
	TestEqual(TEXT("Demi-tour mesuré depuis le début de l’amorce"), Pivot.Points, 150);
	FHotPointLectureGlisse Lecture;
	M.GlisseDeg = 25.f;
	Lecture.Actualiser(M, 1., false);
	TestFalse(TEXT("Angle seul"), Lecture.bGlisse);
	M.bDrift = true;
	M.RouesAuSol = 0;
	Lecture.Actualiser(M, 2., false);
	TestFalse(TEXT("En vol"), Lecture.bGlisse);
	M.RouesAuSol = 4;
	Lecture.Actualiser(M, 3., false);
	TestTrue(TEXT("Dérive commandée"), Lecture.bGlisse);
	Lecture.Actualiser(M, 3.2, true);
	M.GlisseDeg = 0.f;
	Lecture.Actualiser(M, 3.3, false);
	TestTrue(TEXT("Pas de relance après un choc"), Lecture.Reprise < 0.);
	M.GlisseDeg = 20.f;
	Lecture.Actualiser(M, 4., false);
	M.GlisseDeg = 2.f;
	Lecture.Actualiser(M, 4.5, false);
	TestEqual(TEXT("Retour en ligne"), Lecture.Reprise, 4.5);
	return true;
}
#endif
