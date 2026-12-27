#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Vehicles/Voiture/HotPointProfilPoursuite.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Vehicles/Voiture/HotPointConduitePoursuite.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC3Profils, "HotPoint.TC3.Profils", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTC3Profils::RunTest(const FString& Parameters)
{
	FHotPointLigneConduitePoursuite Base;
	if (!TestTrue(TEXT("Réglages de base"), HotPointTableConduitePoursuite::Trouver(Base))) return false;
	const auto& Fiches = FHotPointProfilPoursuite::Catalogue();
	TSet<FName> Noms;
	for (const auto& Paire : HotPointCarrosserie::Toutes()) Noms.Add(FName(*Paire.Value.Nom));
	for (const auto& Paire : HotPointCarrosserie::Legeres()) Noms.Add(FName(*Paire.Value.Nom));
	TestEqual(TEXT("Chaque modèle a sa fiche"), Fiches.Num(), Noms.Num());
	for (const FName Nom : Noms)
	{
		const auto* P = Fiches.Find(Nom);
		if (!TestNotNull(*Nom.ToString(), P)) continue;
		auto R = Base;
		P->Appliquer(R);
		FHotPointConduitePoursuite C;
		C.Configurer(R);
		C.Reinitialiser();
		FHotPointSolRoue Sols[4];
		FHotPointCorpsPoursuite Corps;
		Corps.MasseKg = R.masse_kg;
		Corps.Transform = FTransform(FVector(0, 0, 55));
		Corps.CentreMasseMonde = FVector(0, 0, 55 - R.centre_masse_bas_cm);
		for (int32 I = 0; I < 4; ++I)
		{
			Sols[I].bTouche = true;
			Sols[I].DistanceCm = 21.f;
			Sols[I].NormaleMonde = FVector::UpVector;
			Sols[I].PointMonde = Corps.Transform.TransformPosition(C.AttacheLocale(I)) - FVector(0, 0, 21.f + C.RayonSondeCm());
		}
		FHotPointEntreesVoiture T;
		T.Gaz = 1.f;
		float Cent = 0.f;
		constexpr float Dt = 1.f / 60.f;
		for (int32 Pas = 1; Pas <= 60 * 90; ++Pas)
		{
			const auto Action = C.Pas(Corps, T, Sols, Dt, false);
			Corps.VitesseCmS.X += Action.Force.X * Dt / R.masse_kg;
			if (!Cent && Corps.VitesseCmS.X * 0.036 >= 100.) Cent = Pas * Dt;
		}
		const float Pointe = Corps.VitesseCmS.X * 0.036f;
		const FString Bilan = FString::Printf(TEXT("TC3 %s : 100 en %.2f s / %.2f, pointe %.2f / %.0f km/h"), *Nom.ToString(), Cent, P->Secondes, Pointe, P->Kmh);
		AddInfo(Bilan);
		TestTrue(Bilan, FMath::Abs(Pointe - P->Kmh) <= 2.f && FMath::Abs(Cent - P->Secondes) < 0.45f);
	}
	return true;
}
#endif
