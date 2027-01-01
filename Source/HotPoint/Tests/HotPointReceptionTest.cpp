#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Vehicles/Voiture/HotPointConduitePoursuite.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointReceptionTest, "HotPoint.PC30.Reception",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointReceptionTest::RunTest(const FString&)
{
	FHotPointLigneConduitePoursuite R;
	if (!TestTrue(TEXT("Réglages de conduite"), HotPointTableConduitePoursuite::Trouver(R))) return false;
	for (const int32 Hz : {30, 60, 144})
	for (const bool bTC4 : {false, true})
	{
		R.bTC4 = bTC4;
		FHotPointConduitePoursuite C;
		C.Configurer(R);
		FHotPointCorpsPoursuite Corps;
		Corps.Transform = FTransform(FVector(0, 0, 55));
		Corps.CentreMasseMonde = FVector(0, 0, 55 - R.centre_masse_bas_cm);
		Corps.MasseKg = R.masse_kg;
		Corps.VitesseCmS.X = 2000;
		const float Dt = 1.f / Hz;
		auto Etape = [&](int32 N, int32 Roues, float Verticale, bool Nitro)
		{
			FHotPointSolRoue Sols[4];
			for (int32 I = 0; I < Roues; ++I)
			{
				Sols[I].bTouche = true;
				Sols[I].DistanceCm = R.longueur_ressort_cm - 100.f * (R.masse_kg * 9.81f / 4.f) / R.raideur_n_m;
				Sols[I].PointMonde = Corps.Transform.TransformPosition(C.AttacheLocale(I))
					- FVector::UpVector * (Sols[I].DistanceCm + C.RayonSondeCm());
			}
			FHotPointEntreesVoiture E;
			E.Gaz = 1.f;
			E.bNitro = Nitro;
			Corps.VitesseCmS.Z = Verticale;
			for (int32 I = 0; I < N; ++I) C.Pas(Corps, E, Sols, Dt, false);
		};
		for (int32 Cas = 0; Cas < 8; ++Cas)
		{
			C.Reinitialiser();
			Etape(Hz * 2, 4, 0, true);
			TestTrue(TEXT("Réserve consommée avant la rampe"), C.Mesures().Turbo01 < .8f);
			if (Cas == 5) C.AnnulerCommandesTC4();
			if (Cas == 6) Etape(Hz / 4, 1, 0, false);
			Etape(Cas == 1 ? Hz / 10 : Hz / 2, 0, Cas == 2 ? -200.f : 250.f, Cas == 3);
			TestEqual(TEXT("Aucun gain en vol"), int32(C.Mesures().GainSautPct), 0);
			Etape(Cas == 7 ? Hz / 4 : 1, 1, -250.f, false);
			TestEqual(TEXT("Une seule roue ne suffit pas"), int32(C.Mesures().GainSautPct), 0);
			const float Avant = C.Mesures().Turbo01;
			Etape(1, 4, Cas == 4 ? -1500.f : -250.f, false);
			const float Normal = HotPointPoursuiteCalcul::TurboSuivant(Avant, false, Dt, R);
			TestTrue(FString::Printf(TEXT("Réception à %d Hz, TC4 %d, cas %d"), Hz, bTC4, Cas),
				FMath::IsNearlyEqual(C.Mesures().Turbo01, Normal + (Cas == 0 ? .10f : 0.f), .001f));
			TestEqual(TEXT("Gain affiché à la réception"), int32(C.Mesures().GainSautPct), Cas == 0 ? 10 : 0);
			const float Apres = C.Mesures().Turbo01;
			Etape(1, 4, 0, false);
			TestTrue(TEXT("Prime unique"), FMath::IsNearlyEqual(C.Mesures().Turbo01,
				HotPointPoursuiteCalcul::TurboSuivant(Apres, false, Dt, R), .0001f));
			Etape(Hz * 2, 4, 0, false);
			TestEqual(TEXT("Le message disparaît"), int32(C.Mesures().GainSautPct), 0);
		}
	}
	return true;
}
#endif
