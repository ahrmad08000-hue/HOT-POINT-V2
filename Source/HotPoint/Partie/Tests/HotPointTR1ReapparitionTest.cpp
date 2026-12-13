// Essais de la réapparition côté règles (atelier B, chose 4) : HotPoint.TR1.Reapparition.*  — sans carte ni image.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/TargetPoint.h"
#include "GameFramework/Pawn.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"

namespace HotPointTR1ReapEssai
{
	using EC = EHotPointCauseVie;
	using EV = EHotPointEtatVie;

	struct FBanc : public HotPointTR1::FMonde
	{
		UHotPointPartie* P = nullptr;
		UHotPointViesPartie* V = nullptr;
		UHotPointReapparitionPartie* R = nullptr;
		FBanc()
		{
			HotPointPartieDonnees::Recharger();
			P = Partie();
			V = UHotPointViesPartie::Get(Monde);
			R = UHotPointReapparitionPartie::Get(Monde);
		}
		/** Un joueur avec son personnage (possédé), posé là [m] */
		APlayerState* JoueurAvecPion(EHotPointEquipe Camp, const TCHAR* Nom, const FVector& PositionM)
		{
			APlayerState* PS = Joueur(Camp, Nom);
			APawn* Pion = Monde->SpawnActor<ADefaultPawn>(PositionM * 100.f, FRotator::ZeroRotator); // un pion avec une racine : sa position compte
			if (APlayerController* PC = Cast<APlayerController>(PS->GetOwner()))
			{
				PC->Possess(Pion);
			}
			Pion->SetPlayerState(PS);
			return PS;
		}
		AActor* Point(const TCHAR* Etiquette, const FVector& PositionM)
		{
			ATargetPoint* T = Monde->SpawnActor<ATargetPoint>(PositionM * 100.f, FRotator::ZeroRotator);
			T->Tags.Add(FName(Etiquette));
			return T;
		}
	};

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ReapDelais, FHotPointTR1Test, "HotPoint.TR1.Reapparition.Delais", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ReapDelais::RunTest(const FString&)
{
	FBanc B;
	if (!TestTrue(TEXT("services"), B.P && B.V && B.R))
	{
		return false;
	}
	APlayerState* V1 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* V2 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));
	APlayerState* V3 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur3"));
	APlayerState* F1 = B.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	B.P->ServeurAllerA(300.f);
	int32 Ouverts = 0;
	B.R->OnRetourOuvert.AddLambda([&](APlayerState*, const FHotPointRetour&) { ++Ouverts; });

	B.V->ServeurSignalerMort(V1, EC::Agonie);
	B.V->ServeurSignalerArrestationConfirmee(V2, {});
	B.V->ServeurSignalerMort(V3, EC::Decor);
	B.V->ServeurSignalerMort(F1, EC::Agonie);
	TestEqual(TEXT("3 écrans de retour ouverts (voleurs), aucun pour le policier"), Ouverts, 3);
	const AHotPointPartieJoueur* C1 = B.P->GetCanal(V1);
	if (TestNotNull(TEXT("canal du voleur 1"), C1))
	{
		const FHotPointRetour& R = C1->GetRetour();
		TestTrue(TEXT("écran ouvert chez le voleur"), R.bEnAttente && R.bEcran);
		TestTrue(TEXT("Valider permis à 10 s"), FMath::IsNearlyEqual(R.ValiderDesA - R.OuvertA, 10.f));
		TestTrue(TEXT("d'office à 20 s"), FMath::IsNearlyEqual(R.OfficeA - R.OuvertA, 20.f));
	}
	const AHotPointPartieJoueur* CF = B.P->GetCanal(F1);
	TestTrue(TEXT("policier : pas d'écran de retour (M7)"), CF && CF->GetRetour().bEnAttente && !CF->GetRetour().bEcran);
	TestFalse(TEXT("policier : « Valider » refusé"), B.R->ServeurValider(F1));

	// voleur 1 valide à 3 s : réapparition à 10 s
	B.Passer(3.f);
	TestTrue(TEXT("voleur 1 valide à 3 s"), B.R->ServeurValider(V1));
	TestFalse(TEXT("pas deux validations"), B.R->ServeurValider(V1));
	B.Passer(6.5f);
	TestEqual(TEXT("voleur 1 : toujours sur l'écran à 9,5 s"), B.V->GetEtat(V1), EV::AttenteRetour);
	B.Passer(0.75f);
	TestEqual(TEXT("voleur 1 : en jeu à 10 s"), B.V->GetEtat(V1), EV::EnJeu);
	TestEqual(TEXT("policier : en jeu à 10 s"), B.V->GetEtat(F1), EV::EnJeu);
	TestTrue(TEXT("voleur 1 protégé"), B.R->EstProtege(V1));
	TestTrue(TEXT("policier protégé"), B.R->EstProtege(F1));

	// voleur 2 valide à 15 s : tout de suite
	B.Passer(5.25f);
	TestFalse(TEXT("voleur 1 : protection finie après 5 s"), B.R->EstProtege(V1));
	TestTrue(TEXT("policier : encore protégé à 5 s (10 s)"), B.R->EstProtege(F1));
	B.R->ServeurSignalerTir(F1);
	TestFalse(TEXT("policier : protection annulée par son tir"), B.R->EstProtege(F1));
	TestEqual(TEXT("voleur 2 : encore sur l'écran à 15 s"), B.V->GetEtat(V2), EV::AttenteRetour);
	TestTrue(TEXT("voleur 2 valide à 15 s"), B.R->ServeurValider(V2));
	TestEqual(TEXT("voleur 2 : en jeu tout de suite"), B.V->GetEtat(V2), EV::EnJeu);

	// voleur 3 ne fait rien : d'office à 20 s
	B.Passer(4.f);
	TestEqual(TEXT("voleur 3 : sur l'écran à 19 s"), B.V->GetEtat(V3), EV::AttenteRetour);
	B.Passer(1.25f);
	TestEqual(TEXT("voleur 3 : réapparu d'office à 20 s"), B.V->GetEtat(V3), EV::EnJeu);
	TestFalse(TEXT("« Valider » hors de l'écran refusé"), B.R->ServeurValider(V3));

	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ReapPoints, FHotPointTR1Test, "HotPoint.TR1.Reapparition.Points", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ReapPoints::RunTest(const FString&)
{
	FBanc B;
	// le voleur meurt à (0, 0) ; un policier se tient à 1 000 m
	APlayerState* Voleur = B.JoueurAvecPion(EHotPointEquipe::Bandit, TEXT("Voleur1"), FVector(0, 0, 0));
	APlayerState* Flic = B.JoueurAvecPion(EHotPointEquipe::Police, TEXT("Policier1"), FVector(1000, 0, 0));
	const TCHAR* EV_ = TEXT("HotPoint.Reapparition.Voleur");
	B.Point(EV_, FVector(0, 0, 0));      // sur le lieu de sa mort : non
	B.Point(EV_, FVector(100, 0, 0));    // à 100 m de sa mort : non
	AActor* Bon = B.Point(EV_, FVector(500, 0, 0)); // 500 m de sa mort, 500 m du policier : oui
	B.Point(EV_, FVector(1050, 0, 0));   // à 50 m du policier : non
	AActor* Commissariat = B.Point(TEXT("HotPoint.Reapparition.Police"), FVector(2000, 2000, 0));
	B.P->ServeurAllerA(300.f);

	B.V->ServeurSignalerMort(Voleur, EC::Agonie);
	for (int32 Graine = 1; Graine <= 20; ++Graine)
	{
		B.R->DefinirGraine(Graine);
		FTransform T;
		FString Raison;
		TestTrue(TEXT("un point est trouvé"), B.R->ChoisirPoint(Voleur, T, &Raison));
		TestTrue(FString::Printf(TEXT("graine %d : seul le point sûr (%s)"), Graine, *Raison), T.GetLocation().Equals(Bon->GetActorLocation(), 1.f));
	}
	// la réapparition pose son personnage au point choisi (exécutant par défaut : téléportation)
	B.Passer(20.5f);
	TestEqual(TEXT("voleur réapparu"), B.V->GetEtat(Voleur), EV::EnJeu);
	TestTrue(TEXT("son personnage est au point sûr"), Voleur->GetPawn() && FVector::Dist(Voleur->GetPawn()->GetActorLocation(), Bon->GetActorLocation()) < 200.f);

	// policier : au commissariat
	B.V->ServeurSignalerMort(Flic, EC::Agonie);
	B.Passer(10.5f);
	TestEqual(TEXT("policier réapparu"), B.V->GetEtat(Flic), EV::EnJeu);
	TestTrue(TEXT("son personnage est au commissariat"), Flic->GetPawn() && FVector::Dist(Flic->GetPawn()->GetActorLocation(), Commissariat->GetActorLocation()) < 200.f);

	// aucun point sûr : le moins exposé (le policier est maintenant au commissariat ; le voleur meurt à 500 m)
	Voleur->GetPawn()->TeleportTo(FVector(500, 0, 0) * 100.f, FRotator::ZeroRotator, false, true);
	B.V->ServeurSignalerMort(Voleur, EC::Agonie);
	FTransform T;
	FString Raison;
	B.R->ChoisirPoint(Voleur, T, &Raison);
	TestTrue(FString::Printf(TEXT("sans point sûr : le moins exposé (%s)"), *Raison), Raison.Contains(TEXT("moins exposé")) || Raison.Contains(TEXT("sûrs")));
	return true;
}

} // namespace HotPointTR1ReapEssai

#endif
