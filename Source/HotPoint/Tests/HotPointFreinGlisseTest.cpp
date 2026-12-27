#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS
#include "Vehicles/Voiture/HotPointConduitePoursuite.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointFreinGlisseTest, "HotPoint.T02p.Logique.FreinGlisse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointFreinGlisseTest::RunTest(const FString& Parameters)
{
	FHotPointLigneConduitePoursuite Ligne;
	if (!TestTrue(TEXT("Réglages de poursuite"), HotPointTableConduitePoursuite::Trouver(Ligne)))
	{
		return false;
	}
	FHotPointEntreesVoiture Entrees;
	Entrees.Frein = 1.f;
	for (int32 Hz : {30, 60, 120})
	{
		const float Dt = 1.f / Hz;
		const int32 Duree = FMath::CeilToInt(Ligne.marche_arriere_delai_s * Hz) + 1;
		for (float Cote : {-1.f, 1.f})
		{
			FHotPointConduitePoursuite Auto;
			Auto.Configurer(Ligne);
			Auto.Reinitialiser();
			FHotPointCorpsPoursuite Corps;
			Corps.Transform = FTransform::Identity;
			FHotPointSolRoue Sols[4];
			for (int32 I = 0; I < 4; ++I)
			{
				Sols[I].bTouche = true;
				Sols[I].DistanceCm = Ligne.longueur_ressort_cm - 10.f;
				Sols[I].PointMonde = Auto.AttacheLocale(I) - FVector::UpVector * (Sols[I].DistanceCm + Auto.RayonSondeCm());
			}
			// Le corps est imposé à chaque pas pour isoler la décision de changement de sens.
			Corps.VitesseCmS = FVector(0., Cote * 2000., 0.);
			for (int32 I = 0; I < Duree; ++I)
			{
				Auto.Pas(Corps, Entrees, Sols, Dt, false);
			}
			TestFalse(TEXT("Le frein ne fait pas reculer en glisse latérale"), Auto.Mesures().bMarcheArriere);
			Corps.VitesseCmS = FVector::ZeroVector;
			Auto.Pas(Corps, Entrees, Sols, Dt, false);
			if (Dt < Ligne.marche_arriere_delai_s)
			{
				TestFalse(TEXT("La glisse ne compte pas dans le délai"), Auto.Mesures().bMarcheArriere);
			}
			for (int32 I = 1; I < Duree; ++I)
			{
				Auto.Pas(Corps, Entrees, Sols, Dt, false);
			}
			TestTrue(TEXT("La marche arrière reste disponible à l'arrêt"), Auto.Mesures().bMarcheArriere);
		}
	}
	return true;
}
#endif
