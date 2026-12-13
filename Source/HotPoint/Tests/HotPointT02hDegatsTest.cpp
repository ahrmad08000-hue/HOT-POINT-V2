// Essai 08.5 à 08.8 « points de vie des voitures, états, moteur cassé, balles » (03/12, fiche
// TASKS/PRODUCTION-AAA/08_monde-vehicules-reseau.md, B7) : HotPoint.T02h.Degats. Monde fabriqué par le code, sans réseau.
//   (1) les règles pures : la courbe des chocs (40/70/110/150 km/h → 3/12/45/170 %), police × 0,6, circulation × 0,5, percuter un
//       recherché × 1,5 (6 chocs à 70, 2 à 110), un non-recherché 0 ; balles ; côté touché ;
//   (2) le monde : une voiture reçoit des chocs → vie, contrat des dégâts visibles (côté, vie, état), turbo coupé sous 10 %, moteur
//       cassé à 0 (montée refusée), balles ; épave garée revenue à sa place réparée après 180 s sans personne autour.
// Le réseau (serveur dédié + 2 clients, 100 ms, 1 %) est le déroulé `degats` de Tools/joueur.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Partie/Tests/HotPointTR1Outils.h"
#include "Vehicles/Degats/HotPointDegatsVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT02hDegatsTest, FHotPointTR1Test, "HotPoint.T02h.Degats", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02hDegatsTest::RunTest(const FString& Parameters)
{
	const FHotPointLigneDegatsVoiture& L = UHotPointDegatsVoiture::Ligne();
	TestEqual(TEXT("DegatsVoitures.csv : 1 000 points"), L.Vie, 1000.f);

	// (1) les règles
	TestEqual(TEXT("10 km/h : 0"), UHotPointDegatsVoiture::PctSelonVitesse(10.f, L), 0.f);
	TestEqual(TEXT("40 km/h : 3 %"), UHotPointDegatsVoiture::PctSelonVitesse(40.f, L), 3.f, 0.01f);
	TestEqual(TEXT("70 km/h : 12 %"), UHotPointDegatsVoiture::PctSelonVitesse(70.f, L), 12.f, 0.01f);
	TestEqual(TEXT("110 km/h : 45 %"), UHotPointDegatsVoiture::PctSelonVitesse(110.f, L), 45.f, 0.01f);
	TestEqual(TEXT("150 km/h : 170 %"), UHotPointDegatsVoiture::PctSelonVitesse(150.f, L), 170.f, 0.01f);
	TestEqual(TEXT("55 km/h : entre les deux (7,5 %)"), UHotPointDegatsVoiture::PctSelonVitesse(55.f, L), 7.5f, 0.01f);
	FHotPointCasChocVoiture Mur;
	Mur.VitesseKmh = 150.f;
	TestTrue(TEXT("150 km/h contre un mur : panne"), UHotPointDegatsVoiture::PointsDuChoc(Mur, L) >= 1000.f);
	Mur.bPolice = true;
	TestTrue(TEXT("150 km/h, police : panne aussi (102 %)"), UHotPointDegatsVoiture::PointsDuChoc(Mur, L) >= 1000.f);
	Mur.VitesseKmh = 70.f;
	TestEqual(TEXT("70 km/h, police : 12 % × 0,6 = 72"), UHotPointDegatsVoiture::PointsDuChoc(Mur, L), 72.f, 0.5f);
	{
		FHotPointCasChocVoiture C;
		C.VitesseKmh = 70.f;
		C.bAutreCirculation = true;
		TestEqual(TEXT("70 km/h contre la circulation : la moitié (60)"), UHotPointDegatsVoiture::PointsDuChoc(C, L), 60.f, 0.5f);
	}
	{
		FHotPointCasChocVoiture C;
		C.VitesseKmh = 70.f;
		C.bAutrePoliceConduite = true;
		C.Conducteur = 1;
		const float P70 = UHotPointDegatsVoiture::PointsDuChoc(C, L);
		TestEqual(TEXT("percuté par la police à 70, recherché : 18 %"), P70, 180.f, 0.5f);
		TestEqual(TEXT("6 chocs à 70 pour casser un recherché"), FMath::CeilToInt(1000.f / P70), 6);
		C.VitesseKmh = 110.f;
		TestEqual(TEXT("2 chocs à 110"), FMath::CeilToInt(1000.f / UHotPointDegatsVoiture::PointsDuChoc(C, L)), 2);
		C.Conducteur = 2;
		TestEqual(TEXT("percuté par la police, pas recherché : rien"), UHotPointDegatsVoiture::PointsDuChoc(C, L), 0.f);
	}
	TestEqual(TEXT("balle de fusil (0,5 %) : 5 points"), UHotPointDegatsVoiture::PointsDeLaBalle(0.5f, false, 1, L), 5.f, 0.01f);
	TestEqual(TEXT("policier sur un non-recherché : 0"), UHotPointDegatsVoiture::PointsDeLaBalle(0.5f, true, 2, L), 0.f);
	TestEqual(TEXT("policier sur un recherché : 5"), UHotPointDegatsVoiture::PointsDeLaBalle(0.5f, true, 1, L), 5.f, 0.01f);
	TestEqual(TEXT("côté : choc à l'avant (normale vers l'arrière)"), UHotPointDegatsVoiture::Cote(FVector(-1.f, 0.f, 0.f)), 0);
	TestEqual(TEXT("côté : arrière"), UHotPointDegatsVoiture::Cote(FVector(1.f, 0.f, 0.f)), 1);

	// (2) le monde
	HotPointTR1::FMonde Banc(TEXT("T02h_Degats"));
	if (!TestNotNull(TEXT("monde"), Banc.Monde))
	{
		return false;
	}
	FActorSpawnParameters Param;
	Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AHotPointVoiture* V = Banc.Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FVector(0.f, 0.f, 100.f)), Param);
	UHotPointDegatsVoiture* D = UHotPointDegatsVoiture::De(V);
	if (!TestNotNull(TEXT("la voiture a sa vie (posée par le serveur)"), D))
	{
		return false;
	}
	TestEqual(TEXT("neuve : vie 255"), static_cast<int32>(V->GetDegatsVisibles().Vie), 255);
	const FVector DeFace = V->GetActorForwardVector() * -1.f;
	D->ServeurChoc(nullptr, 10.f, DeFace);
	TestEqual(TEXT("10 km/h : rien"), D->GetVie(), 1000.f);
	D->ServeurChoc(nullptr, 70.f, DeFace);
	TestEqual(TEXT("un choc à 70 : 880"), D->GetVie(), 880.f, 0.5f);
	TestTrue(TEXT("l'avant est abîmé, pas l'arrière"), V->GetDegatsVisibles().Avant > 0 && V->GetDegatsVisibles().Arriere == 0);
	D->ServeurChoc(nullptr, 110.f, DeFace);
	TestEqual(TEXT("puis 110 : 430"), D->GetVie(), 430.f, 0.5f);
	TestEqual(TEXT("l'avant détruit (plus de 40 % reçus)"), static_cast<int32>(V->GetDegatsVisibles().Avant), 255);
	TestTrue(TEXT("43 % : turbo encore là"), !V->EstTurboCoupe());
	D->ServeurDegats(340.f, V->GetActorForwardVector(), TEXT("essai"));
	TestTrue(TEXT("9 % : turbo coupé"), V->EstTurboCoupe());
	TestTrue(TEXT("9 % : moteur encore là"), !V->EstMoteurCasse() && V->GetDegatsVisibles().Etat == 0);
	D->ServeurBalle(0.5f, nullptr, FVector(0.f, 1.f, 0.f));
	TestEqual(TEXT("une balle : 5 points"), D->GetVie(), 85.f, 0.5f);
	TestTrue(TEXT("la balle a touché un côté"), V->GetDegatsVisibles().Gauche > 0 || V->GetDegatsVisibles().Droite > 0);
	D->ServeurChoc(nullptr, 70.f, DeFace);
	TestEqual(TEXT("à 0 : vie 0"), D->GetVie(), 0.f);
	TestTrue(TEXT("à 0 : moteur cassé"), V->EstMoteurCasse());
	TestEqual(TEXT("à 0 : état 1 (moteur cassé)"), static_cast<int32>(V->GetDegatsVisibles().Etat), 1);
	TestEqual(TEXT("à 0 : vie visible 0"), static_cast<int32>(V->GetDegatsVisibles().Vie), 0);
	TestTrue(TEXT("personne n'y monte (invite « Moteur cassé »)"), !V->DonnerInfoInteraction(nullptr).bDisponible);

	// l'épave garée revient à sa place, réparée (aucun joueur dans ce monde)
	V->SetActorLocation(FVector(3000.f, 0.f, 100.f));
	D->ServeurAvancer(179.f);
	TestTrue(TEXT("179 s : toujours une épave"), D->EstEpave());
	D->ServeurAvancer(2.f);
	TestTrue(TEXT("181 s : réparée"), !D->EstEpave() && !V->EstMoteurCasse() && D->GetVie() == 1000.f);
	TestTrue(TEXT("revenue à sa place"), FVector::Dist2D(V->GetActorLocation(), FVector(0.f, 0.f, 100.f)) < 50.f);
	TestEqual(TEXT("contrat remis à neuf"), static_cast<int32>(V->GetDegatsVisibles().Avant), 0);

	// une voiture de police s'abîme moins
	AHotPointVoiture* P = Banc.Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FVector(0.f, 800.f, 100.f)), Param);
	if (P)
	{
		P->TypeVoiture = TEXT("POLICE");
		UHotPointDegatsVoiture* DP = UHotPointDegatsVoiture::De(P);
		if (TestNotNull(TEXT("police : sa vie"), DP))
		{
			DP->ServeurChoc(nullptr, 70.f, DeFace);
			TestEqual(TEXT("police à 70 : 928"), DP->GetVie(), 928.f, 0.5f);
		}
	}
	return true;
}

#endif
