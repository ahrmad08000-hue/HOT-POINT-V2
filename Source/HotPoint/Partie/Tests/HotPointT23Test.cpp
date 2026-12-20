// T23 (20/12) : le Plan du coup et la Commande jugés par le serveur (fiche TASKS/T23-plan-du-coup.md).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"
#include "GameFramework/DefaultPawn.h"
#include "Kismet/GameplayStatics.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPlanPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Piste/HotPointPiste.h"
#include "Prison/HotPointPrison.h"
#include "Sac/HotPointSac.h"
#include "Salon/HotPointSalon.h"

namespace
{
	struct FBancPlan
	{
		HotPointTR1::FMonde W;
		APlayerState* J = nullptr;
		APlayerState* Ami = nullptr;
		UHotPointSalon* S = nullptr;
		UHotPointCarriere* C = nullptr;
		UHotPointPlanPartie* P = nullptr;

		FBancPlan(FName Plan, FName Cible = NAME_None, int32 Niveau = 1) : W(TEXT("T23_Essai"))
		{
			UGameplayStatics::DeleteGameInSlot(TEXT("HotPointSalon_T23Voleur"), 0);
			J = W.Joueur(EHotPointEquipe::Bandit, TEXT("T23Voleur"));
			Ami = W.Joueur(EHotPointEquipe::Bandit, TEXT("T23Ami"));
			S = UHotPointSalons::Get(W.Monde)->Assurer(J);
			C = UHotPointCarriere::De(J);
			P = UHotPointPlanPartie::Get(W.Monde);
			S->ServeurProfilNeuf();
			S->ServeurDefinirNiveau(false, Niveau);
			C->ServeurChoisirPlan(Plan, Cible);
			W.Partie()->ServeurAllerA(300.f);
			W.Passer(2.f);
		}
		~FBancPlan() { UGameplayStatics::DeleteGameInSlot(TEXT("HotPointSalon_T23Voleur"), 0); }

		UHotPointSac* Sac()
		{
			APawn* Pion = J->GetPawn();
			if (!Pion)
			{
				Pion = W.Monde->SpawnActor<ADefaultPawn>();
				CastChecked<APlayerController>(J->GetOwner())->Possess(Pion);
				Pion->SetPlayerState(J);
			}
			UHotPointSac* X = UHotPointSac::De(Pion);
			if (!X)
			{
				X = NewObject<UHotPointSac>(Pion);
				Pion->AddInstanceComponent(X);
				X->RegisterComponent();
			}
			return X;
		}
		void Extraire(int32 Dollars, int32 Ensemble = 1)
		{
			const int32 Plus = P->ServeurAvantExtraction(J, Ensemble);
			UHotPointCompteurPartie::Get(W.Monde)->ServeurAjouterExtraction(J, Dollars + Plus);
		}
		int32 V() const { return P->Verdict(J); }
	};
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT23Plans, FHotPointTR1Test, "HotPoint.T23.Plans", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointT23Plans::RunTest(const FString&)
{
	HotPointCarriereTables::Recharger();
	HotPointPartieDonnees::Recharger();
	TArray<FString> Erreurs;
	TestTrue(TEXT("tables justes"), HotPointCarriereTables::Verifier(Erreurs));
	for (const FString& E : Erreurs) { AddError(E); }

	{
		FBancPlan B(NAME_None);
		B.Extraire(5000);
		TestEqual(TEXT("sans plan : aucun verdict"), B.V(), -1);
		TestEqual(TEXT("sans plan : aucun bonus"), B.P->BonusXpPct(B.J), 0.f);
	}
	{
		FBancPlan B(TEXT("GROS_COUP"), NAME_None, 3); // 500 + 2 × 100
		B.Extraire(699);
		TestEqual(TEXT("gros coup : 699 $ ne suffisent pas au niveau 3"), B.V(), 0);
		B.Extraire(1);
		TestEqual(TEXT("… 700 $ en deux fois : réussi"), B.V(), 1);
		TestEqual(TEXT("+10 % d'XP"), B.P->BonusXpPct(B.J), 10.f);
	}
	{
		FBancPlan B(TEXT("COUP_PROPRE"));
		B.Extraire(99);
		TestEqual(TEXT("coup propre : moins de 100 $ n'est pas un coup"), B.V(), 0);
		B.Extraire(100);
		TestEqual(TEXT("coup propre : réussi sans alerte"), B.V(), 1);
		TestTrue(TEXT("notoriété en jeu"), FMath::IsNearlyEqual(B.C->GetNotorieteEnJeu(), 2.f, 0.01f));
		B.Extraire(500);
		TestTrue(TEXT("réussi une seule fois"), FMath::IsNearlyEqual(B.C->GetNotorieteEnJeu(), 2.f, 0.01f));
	}
	{
		FBancPlan B(TEXT("COUP_PROPRE"));
		FHotPointSignalement X;
		X.Source = TEXT("ALARME_LIEU");
		X.Suspect = B.J;
		TestTrue(TEXT("alarme prise"), UHotPointPiste::Get(B.W.Monde)->ServeurSignaler(X));
		B.W.Passer(30.f);
		B.Extraire(1000);
		TestEqual(TEXT("coup propre : raté, l'alarme a sonné"), B.V(), 0);
	}
	{
		FBancPlan B(TEXT("COUP_EN_BANDE"));
		B.Extraire(500, 2);
		TestEqual(TEXT("en bande : à deux, non"), B.V(), 0);
		B.Extraire(500, 3);
		TestEqual(TEXT("en bande : à trois, oui"), B.V(), 1);
	}
	{
		FBancPlan B(TEXT("CAVALE"));
		UHotPointPiste* Pi = UHotPointPiste::Get(B.W.Monde);
		Pi->ServeurDefinirPalier(B.J, 4);
		B.W.Passer(250.f);
		TestEqual(TEXT("cavale : 250 s, pas encore"), B.V(), 0);
		Pi->ServeurDefinirPalier(B.J, 3);
		B.W.Passer(100.f);
		TestEqual(TEXT("cavale : le palier 3 ne compte pas"), B.V(), 0);
		Pi->ServeurDefinirPalier(B.J, 4);
		B.W.Passer(55.f);
		TestEqual(TEXT("cavale : 5 min au palier 4"), B.V(), 1);
	}
	{
		FBancPlan B(TEXT("SAUVETAGE"));
		UHotPointPrison* Pr = UHotPointPrison::Get(B.W.Monde);
		if (TestNotNull(TEXT("prison"), Pr))
		{
			Pr->OnLiberationArrete.Broadcast(B.J, B.Ami);
			TestEqual(TEXT("sauvetage : être libéré ne compte pas"), B.V(), 0);
			Pr->OnLiberationArrete.Broadcast(B.Ami, B.J);
			TestEqual(TEXT("sauvetage : il délivre un allié"), B.V(), 1);
		}
	}
	{
		FBancPlan B(TEXT("DEFI"));
		B.Extraire(500);
		TestEqual(TEXT("défi : trop tôt"), B.V(), 0);
		B.W.Partie()->ServeurAllerA(2100.f);
		B.Extraire(500);
		TestEqual(TEXT("défi : à 35:00"), B.V(), 1);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT23Commande, FHotPointTR1Test, "HotPoint.T23.Commande", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointT23Commande::RunTest(const FString&)
{
	HotPointCarriereTables::Recharger();
	HotPointPartieDonnees::Recharger();
	IConsoleVariable* Tous = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Plan.Tous"));
	if (!TestNotNull(TEXT("réglage d'essai"), Tous)) { return false; }
	FString R;
	{
		FBancPlan B(NAME_None, NAME_None, 12);
		B.W.Partie()->ServeurAllerA(0.f);
		TestFalse(TEXT("Le client : fermé tant qu'on ne peut pas voler l'objet"), B.C->ServeurChoisirPlan(TEXT("CLIENT"), TEXT("PARURE"), &R));
		Tous->Set(1);
		TestFalse(TEXT("plan inventé"), B.C->ServeurChoisirPlan(TEXT("FAUX"), NAME_None));
		TestFalse(TEXT("client sans objet"), B.C->ServeurChoisirPlan(TEXT("CLIENT"), NAME_None));
		TestFalse(TEXT("lingot : niveau 15"), B.C->ServeurChoisirPlan(TEXT("CLIENT"), TEXT("LINGOT"), &R));
		TestFalse(TEXT("un soin ne va pas en vitrine"), B.C->ServeurChoisirPlan(TEXT("TROPHEE"), TEXT("INJECTEURS"), &R));
		TestTrue(TEXT("aucun refus ne change le plan"), B.C->GetPlan().IsNone() && B.C->GetCible().IsNone());
		TestTrue(TEXT("parure : oui"), B.C->ServeurChoisirPlan(TEXT("CLIENT"), TEXT("PARURE"), &R));
		TestTrue(TEXT("gardé dans la sauvegarde"), B.S->ServeurCharger() && B.C->GetPlan() == TEXT("CLIENT") && B.C->GetCible() == TEXT("PARURE"));
	}
	auto Extrait = [](FBancPlan& B) { return UHotPointCompteurPartie::Get(B.W.Monde)->GetCompteur().DollarsVoleurs; };
	{
		FBancPlan B(TEXT("CLIENT"), TEXT("PARURE"), 12);
		TestEqual(TEXT("la parure tient dans le sac"), B.Sac()->RecevoirObjet(TEXT("BIJOUX_PRESTIGE"), 1), 0);
		B.Extraire(0);
		TestEqual(TEXT("pas volée dans cette partie : refusée"), B.V(), 0);
		B.P->ServeurNoterVol(TEXT("BIJOUX_PRESTIGE"), 1, TEXT("BANQUE"));
		B.Extraire(0);
		TestEqual(TEXT("volée ailleurs que dans une bijouterie : refusée"), B.V(), 0);
		B.P->ServeurNoterVol(TEXT("BIJOUX_PRESTIGE"), 1, TEXT("BIJOUTERIE"));
		B.Extraire(0);
		TestEqual(TEXT("volée au bon endroit : livrée"), B.V(), 1);
		TestEqual(TEXT("600 $ + la moitié : 300 $ du client"), Extrait(B), 300);
		B.Extraire(0);
		TestEqual(TEXT("payée une seule fois"), Extrait(B), 300);
	}
	{
		FBancPlan B(TEXT("CLIENT"), TEXT("INJECTEURS"), 12);
		B.Sac()->RecevoirObjet(TEXT("AUTOINJECTEUR"), 3);
		const int32 Avant = B.Sac()->GetContenu().Combien(TEXT("AUTOINJECTEUR"));
		B.P->ServeurNoterVol(TEXT("AUTOINJECTEUR"), 1, TEXT("PHARMACIE"));
		B.Extraire(0);
		TestEqual(TEXT("un volé, les autres achetés : un seul payé (20 $ × 1,5)"), Extrait(B), 30);
		TestEqual(TEXT("un seul quitte le sac"), B.Sac()->GetContenu().Combien(TEXT("AUTOINJECTEUR")), Avant - 1);
	}
	{
		FBancPlan B(TEXT("TROPHEE"), TEXT("MONTRE"), 12);
		B.Sac()->RecevoirObjet(TEXT("MONTRE_OR"), 1);
		B.P->ServeurNoterVol(TEXT("MONTRE_OR"), 1, TEXT("BANQUE"));
		B.Extraire(0);
		TestEqual(TEXT("trophée gardé"), B.V(), 1);
		TestTrue(TEXT("dans la vitrine, plus dans le sac, rien de payé"), B.C->GetVitrine().Contains(TEXT("MONTRE_OR")) && B.Sac()->GetContenu().Combien(TEXT("MONTRE_OR")) == 0 && Extrait(B) == 0);
	}
	Tous->Set(0);
	// le bilan : écrit au journal, une fois
	{
		FBancPlan B(TEXT("DEFI"));
		B.W.Partie()->ServeurAllerA(2100.f);
		B.Extraire(500);
		B.W.Partie()->ServeurAllerA(2699.f);
		B.W.Passer(5.f);
		TestEqual(TEXT("bilan : plan réussi compté"), B.C->GetPlansReussis(), 1);
		TestTrue(TEXT("bilan : journal et verdict"), B.C->GetJournal().Num() == 1 && B.C->GetJournal()[0].Plan == TEXT("DEFI") && B.C->GetDernierVerdict() == 1);
	}
	return true;
}

#endif
