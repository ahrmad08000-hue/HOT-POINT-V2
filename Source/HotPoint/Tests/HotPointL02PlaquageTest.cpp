// Essai 02.11 « plaquage » du joueur du pack (04/12, fiche TASKS/PRODUCTION-AAA/02_combat-arrestation.md, méthode 02.11) :
// HotPoint.L02.Plaquage. Monde fabriqué par le code (sans carte, sans réseau).
//   (1) la table (Data/Menottes.csv : 150 cm + 50 de marge, 10 s au sol, 5 s de protection) et la règle pure VerifierPlaquage ;
//   (2) le monde : refusé non recherché, de trop loin, par un voleur ; réussi à 140 cm : plaqué, immobile, neutralisé ; second plaquage
//       refusé ; menottes permises sur un plaqué ; relevé à 10 s, protégé : refusé à 3 s, permis à 6 s ; menotté depuis un plaquage.
// Le réseau (serveur dédié + 2 clients, 100 ms, 1 %, tricheur) est le déroulé `plaquage` de Tools/joueur.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Core/HotPointEtatJoueur.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Player/HotPointATerrePack.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointBlessure.h"
#include "Weapons/HotPointSante.h"

namespace HotPointL02Plaquage
{
	struct FPerso
	{
		ACharacter* Corps = nullptr;
		AHotPointEtatJoueur* Etat = nullptr;
		UHotPointSante* Sante = nullptr;
		UHotPointATerrePack* ATerre = nullptr;
		UHotPointArrestation* Arr = nullptr;
	};

	struct FBanc : public HotPointTR1::FMonde
	{
		FBanc() : HotPointTR1::FMonde(TEXT("L02_Plaquage"))
		{
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			AStaticMeshActor* Sol = Monde->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, -50.f), FRotator::ZeroRotator);
			if (Sol && Cube)
			{
				Sol->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Sol->GetStaticMeshComponent()->SetStaticMesh(Cube);
				Sol->SetActorScale3D(FVector(100.f, 100.f, 1.f));
				Sol->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			}
		}

		FPerso Perso(EHotPointEquipe Camp, const FVector& Ou)
		{
			FPerso P;
			P.Corps = Monde->SpawnActor<ACharacter>(ACharacter::StaticClass(), FTransform(Ou));
			P.Etat = Monde->SpawnActor<AHotPointEtatJoueur>();
			if (!P.Corps || !P.Etat)
			{
				return P;
			}
			P.Etat->ServeurDefinirEquipe(Camp);
			P.Corps->SetPlayerState(P.Etat);
			P.Corps->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			P.Sante = NewObject<UHotPointSante>(P.Corps, TEXT("HotPointSante"));
			P.Corps->AddInstanceComponent(P.Sante);
			P.Sante->RegisterComponent();
			P.Sante->ServeurDefinirAgonie(true);
			UHotPointBlessure* B = NewObject<UHotPointBlessure>(P.Corps, TEXT("HotPointBlessure"));
			P.Corps->AddInstanceComponent(B);
			B->RegisterComponent();
			P.ATerre = NewObject<UHotPointATerrePack>(P.Corps, TEXT("HotPointATerre"));
			P.Corps->AddInstanceComponent(P.ATerre);
			P.ATerre->RegisterComponent();
			P.Arr = NewObject<UHotPointArrestation>(P.Corps, TEXT("HotPointArrestation"));
			P.Corps->AddInstanceComponent(P.Arr);
			P.Arr->RegisterComponent();
			return P;
		}

		void Avancer(float Secondes, float Pas = 0.25f)
		{
			for (float T = 0.f; T < Secondes - 1e-4f; T += Pas)
			{
				const float D = FMath::Min(Pas, Secondes - T);
				Monde->TimeSeconds += D;
				++GFrameCounter;
				Monde->GetTimerManager().Tick(D);
			}
		}
	};

	FHotPointCasCorps PlaquagePermis()
	{
		FHotPointCasCorps C;
		C.CampAgent = EHotPointEquipe::Police;
		C.bCible = true;
		C.CampCible = EHotPointEquipe::Bandit;
		C.bCibleRecherchee = true;
		C.DistanceCm = 140.f;
		return C;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointL02PlaquageTest, FHotPointTR1Test, "HotPoint.L02.Plaquage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointL02PlaquageTest::RunTest(const FString& Parameters)
{
	using namespace HotPointL02Plaquage;
	const FHotPointLigneMenottes& L = UHotPointATerrePack::LigneMenottes();
	TestEqual(TEXT("Menottes.csv : portée 150 cm"), L.PlaquagePorteeCm, 150.f);
	TestEqual(TEXT("Menottes.csv : marge du réseau 50 cm"), L.PlaquageMargeCm, 50.f);
	TestEqual(TEXT("Menottes.csv : 10 s au sol"), L.PlaquageAuSolS, 10.f);
	TestEqual(TEXT("Menottes.csv : 5 s de protection"), L.PlaquageProtectionS, 5.f);

	// (1) la règle
	const float M = L.PlaquageMargeCm;
	TestTrue(TEXT("plaquage : cas permis"), UHotPointATerrePack::VerifierPlaquage(PlaquagePermis(), L, M).IsEmpty());
	{ FHotPointCasCorps C = PlaquagePermis(); C.CampAgent = EHotPointEquipe::Bandit; TestTrue(TEXT("par un voleur : refusé"), UHotPointATerrePack::VerifierPlaquage(C, L, M).Contains(TEXT("pas un policier"))); }
	{ FHotPointCasCorps C = PlaquagePermis(); C.CampCible = EHotPointEquipe::Police; TestTrue(TEXT("sur un policier : refusé"), UHotPointATerrePack::VerifierPlaquage(C, L, M).Contains(TEXT("pas un voleur"))); }
	{ FHotPointCasCorps C = PlaquagePermis(); C.bCibleRecherchee = false; TestTrue(TEXT("non recherché : refusé"), UHotPointATerrePack::VerifierPlaquage(C, L, M).Contains(TEXT("recherchee"))); }
	{ FHotPointCasCorps C = PlaquagePermis(); C.bCibleATerre = true; TestTrue(TEXT("à terre : refusé (les menottes, pas le plaquage)"), UHotPointATerrePack::VerifierPlaquage(C, L, M).Contains(TEXT("debout"))); }
	{ FHotPointCasCorps C = PlaquagePermis(); C.bCiblePlaquee = true; TestTrue(TEXT("déjà plaqué : refusé"), UHotPointATerrePack::VerifierPlaquage(C, L, M).Contains(TEXT("debout"))); }
	{ FHotPointCasCorps C = PlaquagePermis(); C.bCibleMenottee = true; TestTrue(TEXT("menotté : refusé"), UHotPointATerrePack::VerifierPlaquage(C, L, M).Contains(TEXT("debout"))); }
	{ FHotPointCasCorps C = PlaquagePermis(); C.bCibleEnVoiture = true; TestTrue(TEXT("en voiture : refusé"), UHotPointATerrePack::VerifierPlaquage(C, L, M).Contains(TEXT("voiture"))); }
	{ FHotPointCasCorps C = PlaquagePermis(); C.bCibleProtegee = true; TestTrue(TEXT("protégé : refusé"), UHotPointATerrePack::VerifierPlaquage(C, L, M).Contains(TEXT("protegee"))); }
	{ FHotPointCasCorps C = PlaquagePermis(); C.bAgentEnVoiture = true; TestTrue(TEXT("policier en voiture : refusé"), !UHotPointATerrePack::VerifierPlaquage(C, L, M).IsEmpty()); }
	{ FHotPointCasCorps C = PlaquagePermis(); C.DistanceCm = 200.f; TestTrue(TEXT("200 cm (150 + 50) : permis"), UHotPointATerrePack::VerifierPlaquage(C, L, M).IsEmpty()); }
	{ FHotPointCasCorps C = PlaquagePermis(); C.DistanceCm = 201.f; TestTrue(TEXT("201 cm : trop loin"), UHotPointATerrePack::VerifierPlaquage(C, L, M).Contains(TEXT("trop loin"))); }
	{ FHotPointCasCorps C = PlaquagePermis(); C.bCiblePlaquee = true; C.bCibleATerre = false; FHotPointCasCorps Me = C; TestTrue(TEXT("menottes sur un plaqué : permises"), UHotPointATerrePack::VerifierMenottes(Me, L, L.MargeReseauCm).IsEmpty()); }

	// (2) le monde
	FBanc B;
	if (!TestNotNull(TEXT("monde"), B.Monde))
	{
		return false;
	}
	FPerso P = B.Perso(EHotPointEquipe::Police, FVector(0.f, 0.f, 100.f));
	FPerso V = B.Perso(EHotPointEquipe::Bandit, FVector(300.f, 0.f, 100.f));
	FPerso A = B.Perso(EHotPointEquipe::Bandit, FVector(0.f, 300.f, 100.f));
	if (!TestTrue(TEXT("trois personnages"), P.Corps && V.Corps && A.Corps && P.ATerre && V.Arr))
	{
		return false;
	}
	B.Avancer(0.5f);  // le gestionnaire des minuteurs a tourné une fois (comme L02.Menottes)
	const double Heure = B.Monde->GetTimeSeconds();
	TestFalse(TEXT("pas recherché : refusé"), P.ATerre->ServeurPlaquerCible(V.Corps, Heure));
	V.Etat->ServeurDefinirRecherche(true);
	TestFalse(TEXT("300 cm : refusé (trop loin)"), P.ATerre->ServeurPlaquerCible(V.Corps, Heure));
	V.Corps->SetActorLocation(FVector(140.f, 0.f, 100.f));
	A.Corps->SetActorLocation(FVector(140.f, 100.f, 100.f));
	TestFalse(TEXT("un voleur ne plaque pas"), A.ATerre->ServeurPlaquerCible(V.Corps, Heure));
	TestTrue(TEXT("140 cm, recherché : plaqué"), P.ATerre->ServeurPlaquerCible(V.Corps, Heure));
	TestTrue(TEXT("état plaqué"), V.Arr->EstPlaque());
	TestTrue(TEXT("plaqué : neutralisé (ni tir, ni voiture)"), UHotPointATerrePack::EstNeutralise(V.Corps));
	TestEqual(TEXT("plaqué : plus de déplacement"), static_cast<int32>(V.Corps->GetCharacterMovement()->MovementMode.GetValue()), static_cast<int32>(MOVE_None));
	TestFalse(TEXT("second plaquage : refusé"), P.ATerre->ServeurPlaquerCible(V.Corps, Heure));
	TestTrue(TEXT("plaqué : menottes permises"), UHotPointATerrePack::VerifierMenottes(UHotPointATerrePack::LireCasCorps(P.Corps, V.Corps), L, L.MargeReseauCm).IsEmpty());
	B.Avancer(9.5f);
	TestTrue(TEXT("9,5 s : toujours plaqué"), V.Arr->EstPlaque());
	float AuSol = 9.5f;
	while (V.Arr->EstPlaque() && AuSol < 13.f)
	{
		B.Avancer(0.25f);
		AuSol += 0.25f;
	}
	AddInfo(FString::Printf(TEXT("relevé après %.2f s au sol"), AuSol));
	TestTrue(TEXT("relevé à 10 s (à un pas de 0,25 s près)"), !V.Arr->EstPlaque() && AuSol >= 9.75f && AuSol <= 10.25f);
	TestEqual(TEXT("relevé : il marche de nouveau"), static_cast<int32>(V.Corps->GetCharacterMovement()->MovementMode.GetValue()), static_cast<int32>(MOVE_Walking));
	TestTrue(TEXT("relevé : protégé"), V.Arr->EstProtege());
	B.Avancer(3.f);
	TestFalse(TEXT("3 s après : plaquage refusé (protégé)"), P.ATerre->ServeurPlaquerCible(V.Corps, B.Monde->GetTimeSeconds()));
	B.Avancer(2.5f);
	TestTrue(TEXT("5,5 s après : plaqué de nouveau"), P.ATerre->ServeurPlaquerCible(V.Corps, B.Monde->GetTimeSeconds()));
	// menotté depuis le plaquage : 8 s de menottes commencées tout de suite, dans les 10 s au sol
	TestTrue(TEXT("menottes commencées sur le plaqué"), P.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Menotter));
	for (int32 I = 0; I < 33; ++I)
	{
		P.ATerre->ServeurAvancer(0.25f);
		B.Avancer(0.25f);
	}
	TestTrue(TEXT("8,25 s : menotté (depuis le plaquage)"), V.Arr->EstMenotte());
	AddInfo(FString::Printf(TEXT("plaquages : %d réussis, %d refusés"), P.ATerre->NbPlaquagesReussis, P.ATerre->NbPlaquagesRefuses + A.ATerre->NbPlaquagesRefuses));
	TestEqual(TEXT("compte : 2 plaquages réussis"), P.ATerre->NbPlaquagesReussis, 2);
	return true;
}

#endif
