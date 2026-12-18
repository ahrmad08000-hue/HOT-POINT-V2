#include "Misc/AutomationTest.h"
#if WITH_AUTOMATION_TESTS && WITH_EDITOR
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Data/HotPointTablesLieux.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Partie/HotPointPartieEtat.h"
#include "Pieges/HotPointSuperette.h"
#include "Piste/HotPointPiste.h"
#include "TimerManager.h"

namespace HotPointSuperetteTests
{
	using namespace HotPointLieuxGeometrie;

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMagasins, "HotPoint.L04.Tables.Superettes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
	bool FMagasins::RunTest(const FString&)
	{
		int32 N = 0;
		FRandomStream Tirage(45);
		for (const auto& Pose : LieuxDeLaCarte(TEXT("L_VilleNeuve")))
		{
			if (Pose.Nom != TEXT("SUPERETTE_1") && Pose.Nom != TEXT("SUPERETTE_2") && Pose.Nom != TEXT("SUPERETTE_3")) { continue; }
			++N;
			TestEqual(TEXT("Profondeur"), Pose.TailleCm.X, 800.);
			TestEqual(TEXT("Façade"), Pose.TailleCm.Y, 1200.);
			TestEqual(TEXT("Recharge"), HotPointTablesLieux::Recharge(Pose.Ligne), 600.f);
			const TArray<FName> Types = HotPointTablesLieux::Objectifs(Pose.Ligne);
			TestEqual(TEXT("Trois points"), Types.Num(), 3);
			const auto Plan = Reperes(Pose.Nom);
			for (FName Nom : {TEXT("COMPTOIR"),TEXT("CAMERA"),TEXT("PORTE_SERVICE"),TEXT("COFFRE"),TEXT("RESERVE"),TEXT("CAISSE")})
			{
				TestTrue(*Nom.ToString(), Plan.ContainsByPredicate([Nom](const auto& R) { return R.Nom == Nom; }));
			}
			for (int32 I=0; I<100; ++I)
			{
				int32 Total = 0;
				for (FName Type : Types) { Total += ValeurPiecesFouille(TirerButin(Pose.Ligne.type,Type,true,Tirage)); }
				TestTrue(TEXT("Recette ouverte entre 100 et 300"), Total >= 100 && Total <= 300);
				const int32 Nuit = ValeurPiecesFouille(TirerButin(Pose.Ligne.type,TEXT("COFFRE"),false,Tirage))
					+ ValeurPiecesFouille(TirerButin(Pose.Ligne.type,TEXT("RESERVE"),false,Tirage));
				TestTrue(TEXT("Recette au coffre la nuit"), Nuit >= 100 && Nuit <= 300);
				TestTrue(TEXT("Caisse fermée vide"), TirerButin(Pose.Ligne.type,TEXT("CAISSE"),false,Tirage).IsEmpty());
			}
		}
		TestEqual(TEXT("Trois adresses"),N,3);
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCamera, "HotPoint.L04.Piege.Camera", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
	bool FCamera::RunTest(const FString&)
	{
		HotPointTR1::FMonde B;
		auto* V = B.Joueur(EHotPointEquipe::Bandit,TEXT("V"));
		auto* P = B.Joueur(EHotPointEquipe::Police,TEXT("P"));
		B.Partie()->ServeurAllerA(60);
		auto* S = UHotPointPieges::Get(B.Monde);
		auto* Cam = B.Monde->SpawnActorDeferred<AHotPointCapteurMagasin>(AHotPointCapteurMagasin::StaticClass(),FTransform::Identity);
		Cam->Lieu = TEXT("SUPERETTE_1");
		Cam->Dispositif = TEXT("CAMERA_FIXE");
		Cam->FinishSpawning(FTransform::Identity);
		FHotPointAlerteLieu Recu;
		const auto H = S->OnAlerteLieu.AddLambda([&](const FHotPointAlerteLieu& A) { Recu = A; });
		TestFalse(TEXT("Pas de délit policier"),Cam->ServeurDeclencher(P));
		TestTrue(TEXT("Délit vu"),Cam->ServeurDeclencher(V));
		B.Passer(1.5f);
		TestFalse(TEXT("Pas d'alerte avant deux secondes"),S->AlerteDonnee(Cam->Lieu));
		TestTrue(TEXT("Peinture avant le départ"),Cam->ServeurCouper(V));
		B.Passer(899.f, 1.f);
		TestFalse(TEXT("Alerte annulée"),S->AlerteDonnee(Cam->Lieu));
		TestFalse(TEXT("Encore aveugle"),Cam->ServeurDeclencher(V));
		B.Passer(1);
		TestTrue(TEXT("Retour après quinze minutes"),Cam->ServeurDeclencher(V,false,TEXT("bleu")));
		B.Passer(2);
		TestEqual(TEXT("Tenue conservée"),Recu.Description,FString(TEXT("bleu")));
		TestEqual(TEXT("Lieu exact"),Recu.Lieu,Cam->Lieu);
		S->OnAlerteLieu.Remove(H);
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBouton, "HotPoint.L04.AlerteLieuExact.Bouton", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
	bool FBouton::RunTest(const FString&)
	{
		HotPointTR1::FMonde B;
		auto* V = B.Joueur(EHotPointEquipe::Bandit,TEXT("V"));
		auto* P = B.Joueur(EHotPointEquipe::Police,TEXT("P"));
		B.Partie()->ServeurAllerA(300);
		FHotPointAlerteLieu A;
		A.bMuette = true;
		A.Lieu = TEXT("SUPERETTE_1");
		A.NomLieu = TEXT("Supérette de nuit");
		A.Voleur = V;
		auto* S = UHotPointPieges::Get(B.Monde);
		TestTrue(TEXT("Bouton"),S->ServeurAlerterLieu(A));
		A.bMuette = false;
		TestFalse(TEXT("Pas de deuxième alerte"),S->ServeurAlerterLieu(A));
		auto Recu = [&](APlayerState* J)
		{
			const auto* Canal = B.Partie()->GetCanal(J);
			return Canal && Canal->GetRecues().ContainsByPredicate([](const auto& Ligne) { return Ligne.Cle == TEXT("ALERTE_LIEU"); });
		};
		TestTrue(TEXT("Police prévenue"),Recu(P));
		TestFalse(TEXT("Voleur sans bandeau"),Recu(V));
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTriche, "HotPoint.L04.Tricheur.Superette", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
	bool FTriche::RunTest(const FString&)
	{
		HotPointTR1::FMonde B;
		auto* P = B.Joueur(EHotPointEquipe::Police,TEXT("Agent"));
		auto* V = B.Joueur(EHotPointEquipe::Bandit,TEXT("Bandit"));
		B.Partie()->ServeurAllerA(300);
		auto* Contact = B.Monde->SpawnActorDeferred<AHotPointCapteurMagasin>(AHotPointCapteurMagasin::StaticClass(),FTransform::Identity);
		Contact->Lieu = TEXT("SUPERETTE_2");
		Contact->Dispositif = TEXT("CONTACT_PORTE");
		Contact->FinishSpawning(FTransform::Identity);
		TestFalse(TEXT("Refus sans identité"),Contact->ServeurDeclencher(nullptr,true));
		TestFalse(TEXT("Refus policier"),Contact->ServeurDeclencher(P,true));
		TestTrue(TEXT("Forçage immédiat"),Contact->ServeurDeclencher(V,true));
		TestTrue(TEXT("Police prévenue"), UHotPointPieges::Get(B.Monde)->AlerteDonnee(Contact->Lieu));
		TestFalse(TEXT("Pas de répétition"),Contact->ServeurDeclencher(V,true));
		TestFalse(TEXT("Pas d'annulation tardive"),Contact->ServeurAnnulerAlerte());
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecharge, "HotPoint.L04.Recharge.Superette", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
	bool FRecharge::RunTest(const FString&)
	{
		HotPointTR1::FMonde B;
		const auto Poses = LieuxDeLaCarte(TEXT("L_VilleNeuve"));
		const auto* Pose = Poses.FindByPredicate([](const auto& P){return P.Nom == TEXT("SUPERETTE_1");});
		if (!TestNotNull(TEXT("Lieu"),Pose)) { return false; }
		auto* L = UHotPointLieux::Get(B.Monde)->PoserPourTest(*Pose);
		if (!L || !TestEqual(TEXT("Objectifs"),L->GetObjectifs().Num(),3)) { return false; }
		auto* P = L->GetObjectifs()[0].Get();
		auto* J = B.Monde->SpawnActor<ADefaultPawn>();
		B.Monde->GetTimerManager().Tick(0.01f);
		L->SurFinFouille(P,J,false);
		TestTrue(TEXT("Visite lancée pour 600 s"),FMath::IsNearlyEqual(L->GetRechargeFinS()-B.Monde->GetTimeSeconds(),600.,.01));
		TestTrue(TEXT("Butin retiré"),P->GetEtat() != EHotPointEtatObjectif::Plein);
		// Une image du monde de test pour atteindre l'échéance réelle de la minuterie.
		B.Monde->TimeSeconds += 599.f;
		++GFrameCounter;
		B.Monde->GetTimerManager().Tick(599.f);
		TestTrue(TEXT("Encore vide à 599 s"), P->GetEtat() != EHotPointEtatObjectif::Plein);
		B.Monde->TimeSeconds += 1.1f;
		++GFrameCounter;
		B.Monde->GetTimerManager().Tick(1.1f);
		TestTrue(TEXT("Le stock revient"), P->GetEtat() == EHotPointEtatObjectif::Plein && !L->EstEnVisite());
		return true;
	}
}
#endif
