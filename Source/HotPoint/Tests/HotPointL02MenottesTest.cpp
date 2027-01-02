// Essai 02.12 à 02.14 « menottes, menotté, délivrance, se rendre, arrestation confirmée » (03/12, fiche
// TASKS/PRODUCTION-AAA/02_combat-arrestation.md) : HotPoint.L02.Menottes. Monde fabriqué par le code (sans carte, sans réseau).
//   (1) les règles pures : VerifierMenottes, VerifierDelivrance, VerifierSeRendre, la table Data/Menottes.csv ;
//   (2) le monde : un voleur, un allié voleur, un policier : menottes refusées (pas recherché, par un voleur), coupées (le policier bouge,
//       il est touché), relève refusée pendant les menottes, réussies à 8 s (menotté 30 s, neutralisé) ; se rendre refusé trop tôt ;
//       délivrance refusée au policier et de trop loin, coupée par un coup, réussie à 5 s (50) ; se rendre après 10 s → confirmée ;
//       30 s menotté → confirmée (sans cellule sur ce monde : il succombe ; T133 : HotPoint.T133.Cellule).
// Le réseau (serveur dédié + 2 clients, 100 ms, 1 %, tricheur) est le déroulé `menottes` de Tools/joueur.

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
#include "Sac/HotPointSac.h"

namespace HotPointL02Menottes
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
		FBanc() : HotPointTR1::FMonde(TEXT("L02_Menottes"))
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

	FHotPointCasCorps MenottesPermises()
	{
		FHotPointCasCorps C;
		C.CampAgent = EHotPointEquipe::Police;
		C.bCible = true;
		C.CampCible = EHotPointEquipe::Bandit;
		C.bCibleRecherchee = true;
		C.bCibleATerre = true;
		C.DistanceCm = 150.f;
		return C;
	}

	FHotPointCasCorps DelivrancePermise()
	{
		FHotPointCasCorps C;
		C.CampAgent = EHotPointEquipe::Bandit;
		C.bCible = true;
		C.CampCible = EHotPointEquipe::Bandit;
		C.bCibleMenottee = true;
		C.bCibleLiberable = true;
		C.DistanceCm = 150.f;
		return C;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointL02MenottesTest, FHotPointTR1Test, "HotPoint.L02.Menottes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointL02MenottesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointL02Menottes;
	const FHotPointLigneMenottes& L = UHotPointATerrePack::LigneMenottes();
	TestEqual(TEXT("Menottes.csv : 8 s"), L.MenottesS, 8.f);
	TestEqual(TEXT("Menottes.csv : 30 s menotté (GDD maître §5)"), L.MenotteDelaiS, 30.f);
	TestEqual(TEXT("Menottes.csv : délivrance 5 s"), L.DelivranceS, 5.f);
	TestEqual(TEXT("Menottes.csv : se rendre après 10 s"), L.SeRendreApresS, 10.f);

	// (1) les règles
	const float M = L.MargeReseauCm;
	TestTrue(TEXT("menottes : cas permis"), UHotPointATerrePack::VerifierMenottes(MenottesPermises(), L, M).IsEmpty());
	{ FHotPointCasCorps C = MenottesPermises(); C.CampAgent = EHotPointEquipe::Bandit; TestTrue(TEXT("menottes par un voleur : refusées"), UHotPointATerrePack::VerifierMenottes(C, L, M).Contains(TEXT("pas un policier"))); }
	{ FHotPointCasCorps C = MenottesPermises(); C.bCibleRecherchee = false; TestTrue(TEXT("non recherché : refusées"), UHotPointATerrePack::VerifierMenottes(C, L, M).Contains(TEXT("recherchee"))); }
	{ FHotPointCasCorps C = MenottesPermises(); C.bCibleATerre = false; TestTrue(TEXT("cible debout : refusées"), UHotPointATerrePack::VerifierMenottes(C, L, M).Contains(TEXT("pas a terre"))); }
	{ FHotPointCasCorps C = MenottesPermises(); C.bCibleMorte = true; TestTrue(TEXT("cible morte : refusées"), !UHotPointATerrePack::VerifierMenottes(C, L, M).IsEmpty()); }
	{ FHotPointCasCorps C = MenottesPermises(); C.bAgentNeutralise = true; TestTrue(TEXT("policier à terre : refusées"), !UHotPointATerrePack::VerifierMenottes(C, L, M).IsEmpty()); }
	{ FHotPointCasCorps C = MenottesPermises(); C.bCibleTenueParUnAutre = true; TestTrue(TEXT("tenue par un autre : refusées"), UHotPointATerrePack::VerifierMenottes(C, L, M).Contains(TEXT("deja"))); }
	{ FHotPointCasCorps C = MenottesPermises(); C.DistanceCm = 301.f; TestTrue(TEXT("301 cm : trop loin"), UHotPointATerrePack::VerifierMenottes(C, L, M).Contains(TEXT("trop loin"))); }
	const float MD = L.DelivranceMargeCm;
	TestTrue(TEXT("délivrance : cas permis"), UHotPointATerrePack::VerifierDelivrance(DelivrancePermise(), L, MD).IsEmpty());
	{ FHotPointCasCorps C = DelivrancePermise(); C.CampAgent = EHotPointEquipe::Police; TestTrue(TEXT("délivrance par un policier : refusée"), UHotPointATerrePack::VerifierDelivrance(C, L, MD).Contains(TEXT("pas un voleur"))); }
	{ FHotPointCasCorps C = DelivrancePermise(); C.bCibleMenottee = false; TestTrue(TEXT("pas menotté : refusée"), !UHotPointATerrePack::VerifierDelivrance(C, L, MD).IsEmpty()); }
	{ FHotPointCasCorps C = DelivrancePermise(); C.bCibleLiberable = false; TestTrue(TEXT("militaires : refusée"), UHotPointATerrePack::VerifierDelivrance(C, L, MD).Contains(TEXT("militaires"))); }
	{ FHotPointCasCorps C = DelivrancePermise(); C.DistanceCm = 231.f; TestTrue(TEXT("231 cm : trop loin"), UHotPointATerrePack::VerifierDelivrance(C, L, MD).Contains(TEXT("trop loin"))); }
	{ FHotPointCasSeRendre C; C.bMenotte = true; C.bLiberable = true; C.DepuisS = 9.f; TestTrue(TEXT("se rendre à 9 s : trop tôt"), UHotPointATerrePack::VerifierSeRendre(C, L).Contains(TEXT("trop tot"))); }
	{ FHotPointCasSeRendre C; C.bMenotte = true; C.bLiberable = true; C.DepuisS = 11.f; TestTrue(TEXT("se rendre à 11 s : permis"), UHotPointATerrePack::VerifierSeRendre(C, L).IsEmpty()); }
	{ FHotPointCasSeRendre C; C.bMenotte = true; C.bLiberable = true; C.DepuisS = 11.f; C.bTenu = true; TestTrue(TEXT("se rendre pendant une délivrance : refusé"), !UHotPointATerrePack::VerifierSeRendre(C, L).IsEmpty()); }
	{ FHotPointCasSeRendre C; TestTrue(TEXT("se rendre sans être menotté : refusé"), !UHotPointATerrePack::VerifierSeRendre(C, L).IsEmpty()); }

	// (2) le monde
	FBanc Banc;
	if (!TestNotNull(TEXT("monde"), Banc.Monde))
	{
		return false;
	}
	FPerso V = Banc.Perso(EHotPointEquipe::Bandit, FVector(0.f, 0.f, 100.f));
	FPerso A = Banc.Perso(EHotPointEquipe::Bandit, FVector(150.f, 150.f, 100.f));
	FPerso P = Banc.Perso(EHotPointEquipe::Police, FVector(150.f, 0.f, 100.f));
	if (!TestTrue(TEXT("trois personnages"), V.Arr && A.Arr && P.Arr))
	{
		return false;
	}
	Banc.Avancer(0.5f);
	V.Sante->RecevoirDegats(500.f, nullptr);
	TestTrue(TEXT("voleur à terre"), V.Sante->EstATerre());
	TestTrue(TEXT("pas recherché : menottes refusées"), !P.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Menotter));
	V.Etat->ServeurDefinirRecherche(true);
	TestTrue(TEXT("un voleur ne menotte pas"), !A.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Menotter));
	TestTrue(TEXT("recherché : menottes commencées"), P.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Menotter));
	TestTrue(TEXT("pendant les menottes, l'allié ne peut pas relever"), !A.ATerre->ServeurDemarrerReleve(V.Corps));
	P.ATerre->ServeurAvancer(1.f);
	P.Corps->SetActorLocation(FVector(150.f, 150.f, 100.f) + FVector(0.f, -10.f, 0.f));
	P.ATerre->ServeurAvancer(0.1f);
	TestEqual(TEXT("le policier bouge de 140 cm : coupées"), P.ATerre->NbMenottesCoupees, 1);
	P.Corps->SetActorLocation(FVector(150.f, 0.f, 100.f));
	TestTrue(TEXT("de nouveau"), P.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Menotter));
	P.ATerre->ServeurAvancer(1.f);
	P.Sante->RecevoirDegats(10.f, A.Corps);
	P.ATerre->ServeurAvancer(0.1f);
	TestEqual(TEXT("le policier touché : coupées"), P.ATerre->NbMenottesCoupees, 2);
	TestTrue(TEXT("troisième fois"), P.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Menotter));
	for (int32 I = 0; I < 31; ++I)
	{
		P.ATerre->ServeurAvancer(0.25f);
	}
	TestTrue(TEXT("7,75 s : pas encore menotté"), !V.Arr->EstMenotte());
	P.ATerre->ServeurAvancer(0.3f);
	TestTrue(TEXT("8 s : menotté"), V.Arr->EstMenotte());
	TestTrue(TEXT("menotté : plus à terre (à genoux)"), !V.Sante->EstATerre());
	TestTrue(TEXT("menotté : neutralisé (ni tir, ni soin, ni voiture)"), UHotPointATerrePack::EstNeutralise(V.Corps));
	TestEqual(TEXT("menotté pour 30 s"), static_cast<float>(V.Arr->GetFinSurPlace() - V.Arr->GetDebutSurPlace()), 30.f, 0.5f);
	TestTrue(TEXT("se rendre tout de suite : refusé"), !V.ATerre->ServeurDemarrerSeRendre());

	// la délivrance
	TestTrue(TEXT("le policier ne délivre pas"), !P.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Delivrer));
	A.Corps->SetActorLocation(FVector(0.f, 400.f, 100.f));
	TestTrue(TEXT("délivrance de 4 m : refusée"), !A.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Delivrer));
	A.Corps->SetActorLocation(FVector(0.f, 150.f, 100.f));
	TestTrue(TEXT("délivrance commencée"), A.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Delivrer));
	A.ATerre->ServeurAvancer(2.f);
	A.Sante->RecevoirDegats(10.f, P.Corps);
	A.ATerre->ServeurAvancer(0.1f);
	TestEqual(TEXT("délivreur touché : coupée"), A.ATerre->NbDelivrancesCoupees, 1);
	TestTrue(TEXT("toujours menotté"), V.Arr->EstMenotte());
	TestTrue(TEXT("délivrance de nouveau"), A.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Delivrer));
	for (int32 I = 0; I < 21; ++I)
	{
		A.ATerre->ServeurAvancer(0.25f);
	}
	TestTrue(TEXT("5 s : délivré"), !V.Arr->EstMenotte() && V.Arr->GetEtat() == EHotPointEtatArrestation::Libre);
	TestEqual(TEXT("délivré à 50"), V.Sante->GetSante(), 50.f, 0.5f);
	TestTrue(TEXT("délivré : plus neutralisé"), !UHotPointATerrePack::EstNeutralise(V.Corps));

	// T49 : avec la clé prise sur un policier, 2 s, et elle ne s'use pas
	V.Sante->RecevoirDegats(500.f, nullptr);
	TestTrue(TEXT("menottes (clé)"), P.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Menotter));
	for (int32 I = 0; I < 33; ++I) { P.ATerre->ServeurAvancer(0.25f); }
	TestTrue(TEXT("menotté de nouveau"), V.Arr->EstMenotte());
	auto* SacA = NewObject<UHotPointSac>(A.Corps, TEXT("HotPointSac"));
	A.Corps->AddInstanceComponent(SacA);
	SacA->RegisterComponent();
	TestTrue(TEXT("clé de menottes reçue"), SacA->ServeurRecevoirCle(TEXT("CLE_MENOTTES"), NAME_None));
	TestTrue(TEXT("délivrance avec la clé"), A.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Delivrer));
	A.ATerre->ServeurAvancer(1.8f);
	TestTrue(TEXT("1,8 s : pas encore"), V.Arr->EstMenotte());
	A.ATerre->ServeurAvancer(0.3f);
	TestTrue(TEXT("2 s : délivré, la clé reste"), !V.Arr->EstMenotte() && SacA->ACle(TEXT("CLE_MENOTTES")));

	// se rendre après 10 s
	V.Sante->RecevoirDegats(500.f, nullptr);
	TestTrue(TEXT("de nouveau à terre"), V.Sante->EstATerre());
	TestTrue(TEXT("menottes (2)"), P.ATerre->ServeurDemarrerGeste(V.Corps, EHotPointGesteSurCorps::Menotter));
	for (int32 I = 0; I < 33; ++I)
	{
		P.ATerre->ServeurAvancer(0.25f);
	}
	TestTrue(TEXT("menotté (2)"), V.Arr->EstMenotte());
	Banc.Avancer(5.f);
	TestTrue(TEXT("se rendre à 5 s : refusé"), !V.ATerre->ServeurDemarrerSeRendre());
	Banc.Avancer(6.f);
	TestTrue(TEXT("se rendre à 11 s : commencé"), V.ATerre->ServeurDemarrerSeRendre());
	V.ATerre->ServeurAvancer(2.f);
	TestTrue(TEXT("2 s : pas encore"), V.Arr->EstMenotte());
	V.ATerre->ServeurAvancer(1.1f);
	TestTrue(TEXT("3 s : arrestation confirmée"), V.Arr->EstSuccombe());
	TestTrue(TEXT("cause : se rendre"), V.ATerre->bDernierRendu);
	TestEqual(TEXT("un rendu"), V.ATerre->NbRendusReussis, 1);

	// 30 s menotté : confirmée
	FPerso W = Banc.Perso(EHotPointEquipe::Bandit, FVector(0.f, -150.f, 100.f));
	W.Etat->ServeurDefinirRecherche(true);
	W.Sante->RecevoirDegats(500.f, nullptr);
	P.Sante->ServeurRemettreDebout(100.f, nullptr, false);
	TestTrue(TEXT("menottes (3)"), P.ATerre->ServeurDemarrerGeste(W.Corps, EHotPointGesteSurCorps::Menotter));
	for (int32 I = 0; I < 33; ++I)
	{
		P.ATerre->ServeurAvancer(0.25f);
	}
	TestTrue(TEXT("menotté (3)"), W.Arr->EstMenotte());
	Banc.Avancer(29.f);
	TestTrue(TEXT("29 s : toujours menotté"), W.Arr->EstMenotte());
	Banc.Avancer(1.5f);
	TestTrue(TEXT("30 s : arrestation confirmée"), W.Arr->EstSuccombe());
	TestTrue(TEXT("cause : 30 s, pas « se rendre »"), !W.ATerre->bDernierRendu);
	TestEqual(TEXT("menottes réussies"), P.ATerre->NbMenottesReussies, 4);
	return true;
}

#endif
