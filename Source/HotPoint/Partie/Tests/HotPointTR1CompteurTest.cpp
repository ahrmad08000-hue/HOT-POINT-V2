// Essais du compteur des camps et de la victoire (atelier B, chose 3) : HotPoint.TR1.Compteur.*  — sans carte ni image.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/Pawn.h"
#include "Core/HotPointEvenements.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Prison/HotPointPrison.h"

namespace HotPointTR1CompteurEssai
{
	using EC = EHotPointCauseVie;

	struct FBanc : public HotPointTR1::FMonde
	{
		UHotPointPartie* P = nullptr;
		UHotPointViesPartie* V = nullptr;
		UHotPointCompteurPartie* K = nullptr;
		FBanc()
		{
			HotPointPartieDonnees::Recharger();
			P = Partie();
			V = UHotPointViesPartie::Get(Monde);
			K = UHotPointCompteurPartie::Get(Monde);
		}
		/** Un pion pour ce joueur (les événements Core parlent de personnages) */
		APawn* Pion(APlayerState* PS)
		{
			APawn* A = Monde->SpawnActor<APawn>();
			A->SetPlayerState(PS);
			return A;
		}
		void Eliminer(APlayerState* J)
		{
			for (int32 I = 0; I < 4; ++I)
			{
				V->ServeurSignalerMort(J, EC::Agonie);
				V->ServeurRetourEnJeu(J);
			}
		}
		FString Texte() const
		{
			const FHotPointCompteurCamps C = P->GetCompteur(); // celui de l'état envoyé à tous
			return FString::Printf(TEXT("Voleurs %d/%d · Police %d/%d"), C.VoleursEnJeu, C.VoleursPlaces, C.PoliceDebout, C.PolicePlaces);
		}
	};

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1CompteurCamps, FHotPointTR1Test, "HotPoint.TR1.Compteur.Camps", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1CompteurCamps::RunTest(const FString&)
{
	FBanc B;
	if (!TestTrue(TEXT("services"), B.P && B.V && B.K))
	{
		return false;
	}
	APlayerState* V1 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* V2 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));
	APlayerState* V3 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur3"));
	APlayerState* F1 = B.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	APlayerState* F2 = B.Joueur(EHotPointEquipe::Police, TEXT("Policier2"));
	B.P->ServeurAllerA(60.f);
	TestEqual(TEXT("sans agents présents, aucune place vide ne compte comme debout"), B.Texte(), FString(TEXT("Voleurs 3/4 · Police 2/4")));
	B.K->ServeurDefinirForcesIA(4, 4);
	TestEqual(TEXT("départ : 4 places tenues dès 0:00 (2 IA + 2 joueurs)"), B.Texte(), FString(TEXT("Voleurs 3/4 · Police 4/4")));

	// voleurs : une vie perdue ne retire personne ; éliminé ou parti, si
	B.V->ServeurSignalerMort(V1, EC::Agonie);
	TestEqual(TEXT("voleur en attente de réapparition : toujours compté"), B.Texte(), FString(TEXT("Voleurs 3/4 · Police 4/4")));
	B.V->ServeurRetourEnJeu(V1);
	B.Eliminer(V1);
	TestEqual(TEXT("voleur éliminé"), B.Texte(), FString(TEXT("Voleurs 2/4 · Police 4/4")));
	B.V->ServeurSignalerParti(V2);
	TestEqual(TEXT("voleur parti avec le convoi"), B.Texte(), FString(TEXT("Voleurs 1/4 · Police 4/4")));

	// police : à terre (événement Core), relevé, en attente de réapparition
	UHotPointEvenements* E = UHotPointEvenements::Get(B.Monde);
	APawn* PionF1 = B.Pion(F1);
	E->DiffuserMisATerre(PionF1, nullptr);
	TestEqual(TEXT("policier à terre : pas debout"), B.Texte(), FString(TEXT("Voleurs 1/4 · Police 3/4")));
	E->DiffuserReleve(PionF1, nullptr);
	TestEqual(TEXT("policier relevé"), B.Texte(), FString(TEXT("Voleurs 1/4 · Police 4/4")));
	B.V->ServeurSignalerMort(F1, EC::Agonie);
	TestEqual(TEXT("policier en attente de réapparition : pas debout"), B.Texte(), FString(TEXT("Voleurs 1/4 · Police 3/4")));
	B.V->ServeurRetourEnJeu(F1);

	// policier éliminé : sa place est vide 90 s, puis l'IA la reprend
	B.Eliminer(F2);
	TestEqual(TEXT("policier éliminé : place vide"), B.Texte(), FString(TEXT("Voleurs 1/4 · Police 3/4")));
	B.Passer(91.f);
	TestEqual(TEXT("90 s après : l'IA a repris la place"), B.Texte(), FString(TEXT("Voleurs 1/4 · Police 4/4")));

	// le lot 03 dit combien d'IA sont debout (une à terre, une évacuée)
	B.K->ServeurDefinirForcesIA(3, 1);
	TestEqual(TEXT("IA fournie par le lot 03 : 1 joueur + 1 IA debout"), B.Texte(), FString(TEXT("Voleurs 1/4 · Police 2/4")));

	// arrêté au bouclage : hors jeu
	B.V->ServeurSignalerHorsPartie(V3);
	TestEqual(TEXT("dernier voleur arrêté au bouclage"), B.Texte(), FString(TEXT("Voleurs 0/4 · Police 2/4")));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1CompteurVictoire, FHotPointTR1Test, "HotPoint.TR1.Compteur.Victoire", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1CompteurVictoire::RunTest(const FString&)
{
	FBanc B;
	APlayerState* V1 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* V2 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));
	APlayerState* F1 = B.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	APlayerState* F2 = B.Joueur(EHotPointEquipe::Police, TEXT("Policier2"));
	TestFalse(TEXT("pas d'extraction avant la partie"), B.K->ServeurAjouterExtraction(V1, 1000));
	B.P->ServeurAllerA(600.f);

	TestTrue(TEXT("extraction de 1 200 $"), B.K->ServeurAjouterExtraction(V1, 1200));
	TestTrue(TEXT("extraction de 2 000 $ (convoi compris par l'extraction)"), B.K->ServeurAjouterExtraction(V2, 2000));
	TestFalse(TEXT("un policier n'extrait pas"), B.K->ServeurAjouterExtraction(F1, 500));
	TestFalse(TEXT("montant négatif refusé"), B.K->ServeurAjouterExtraction(V1, -5));
	TestEqual(TEXT("voleurs 3 200 $"), B.P->GetCompteur().DollarsVoleurs, 3200);

	// arrestation confirmée par le policier 1 et une IA : +500 $, 100 % du butin porté
	APawn* IA = B.Monde->SpawnActor<APawn>();
	TestTrue(TEXT("arrestation confirmée"), B.V->ServeurSignalerArrestationConfirmee(V2, { B.Pion(F1), IA }));
	TestEqual(TEXT("+500 $ par arrestation"), B.P->GetCompteur().DollarsPolice, 500);
	TestEqual(TEXT("butin de l'arrêté : 100 %"), B.K->ServeurSignalerSaisie(EHotPointSaisie::Arrestation, 400, F1), 400);
	// arrestation par une IA seule : comptée aussi
	B.V->ServeurRetourEnJeu(V2);
	TestTrue(TEXT("arrestation par une IA seule"), B.V->ServeurSignalerArrestationConfirmee(V2, { IA }));
	TestEqual(TEXT("police 1 400 $"), B.P->GetCompteur().DollarsPolice, 1400);
	// sac d'un voleur mort ramassé : 50 %
	TestEqual(TEXT("sac d'un mort : 50 %"), B.K->ServeurSignalerSaisie(EHotPointSaisie::SacMort, 600, F2), 300);
	// mort sans arrestation : rien pour la police
	B.V->ServeurSignalerMort(V1, EC::Agonie);
	TestEqual(TEXT("une mort ne rapporte rien à la police"), B.P->GetCompteur().DollarsPolice, 1700);
	// l'ancienne prison (montant déjà calculé)
	APawn* PionV1 = B.Pion(V1);
	B.V->ServeurRetourEnJeu(V1);
	B.Monde->GetSubsystem<UHotPointPrison>()->SignalerArrestationConfirmee(PionV1, { B.Pion(F2) }, 250);
	TestEqual(TEXT("prison : 250 $ saisis + 500 $"), B.P->GetCompteur().DollarsPolice, 2450);

	// restes de 30:00 : juste avant le bilan, sans les 500 $
	B.K->OnAvantBilan.AddLambda([&B]() { B.K->ServeurSignalerSaisie(EHotPointSaisie::FinDePartie, 1000); });
	B.P->ServeurAllerA(1800.f);
	TestTrue(TEXT("bilan fait"), B.K->ABilan());
	const FHotPointBilanPartie& Bi = B.K->GetBilan();
	TestEqual(TEXT("bilan : voleurs 3 200 $"), Bi.DollarsVoleurs, 3200);
	TestEqual(TEXT("bilan : police 3 450 $ (restes de 30:00 compris)"), Bi.DollarsPolice, 3450);
	TestEqual(TEXT("3 arrestations"), Bi.ArrestationsConfirmees, 3);
	TestEqual(TEXT("la police gagne"), Bi.Gagnant, EHotPointEquipe::Police);
	TestEqual(TEXT("4 lignes"), Bi.Lignes.Num(), 4);
	for (const FHotPointLigneBilan& L : Bi.Lignes)
	{
		if (L.Joueur == F1)
		{
			TestEqual(TEXT("policier 1 : 1 arrestation"), L.Arrestations, 1);
			TestEqual(TEXT("policier 1 : 400 $ saisis"), L.Dollars, 400);
			TestTrue(TEXT("policier 1 gagnant"), L.bGagnant);
		}
		if (L.Joueur == F2)
		{
			TestEqual(TEXT("policier 2 : 1 arrestation (prison)"), L.Arrestations, 1);
		}
		if (L.Joueur == V2)
		{
			TestEqual(TEXT("voleur 2 : 2 000 $ extraits"), L.Dollars, 2000);
			TestEqual(TEXT("voleur 2 : arrêté 2 fois"), L.Arrestations, 2);
			TestEqual(TEXT("voleur 2 : 2 vies perdues"), L.ViesPerdues, 2);
			TestFalse(TEXT("voleur 2 perdant"), L.bGagnant);
		}
	}
	// chaque joueur reçoit les totaux et sa seule ligne
	const AHotPointPartieJoueur* C = B.P->GetCanal(V1);
	TestTrue(TEXT("le voleur 1 a reçu son bilan"), C && C->ABilan());
	if (C && C->ABilan())
	{
		TestEqual(TEXT("une seule ligne : la sienne"), C->GetBilan().Lignes.Num(), 1);
		TestTrue(TEXT("… la sienne"), C->GetBilan().Lignes.Num() == 1 && C->GetBilan().Lignes[0].Joueur == V1);
		TestEqual(TEXT("il voit le gagnant"), C->GetBilan().Gagnant, EHotPointEquipe::Police);
	}
	TestEqual(TEXT("saisie refusée après le bilan"), B.K->ServeurSignalerSaisie(EHotPointSaisie::FinDePartie, 100), -1);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1CompteurEgalite, FHotPointTR1Test, "HotPoint.TR1.Compteur.Egalite", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1CompteurEgalite::RunTest(const FString&)
{
	{
		FBanc B;
		APlayerState* V1 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
		B.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
		B.P->ServeurAllerA(1800.f);
		TestEqual(TEXT("0 contre 0 : la police gagne"), B.K->GetBilan().Gagnant, EHotPointEquipe::Police);
		for (const FHotPointLigneBilan& L : B.K->GetBilan().Lignes)
		{
			TestEqual(TEXT("seuls les policiers ont le bonus"), L.bGagnant, L.Camp == EHotPointEquipe::Police);
		}
		(void)V1;
	}
	{
		FBanc B;
		APlayerState* V1 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
		B.P->ServeurAllerA(1000.f);
		B.K->ServeurAjouterExtraction(V1, 900);
		B.P->ServeurAllerA(1800.f);
		TestEqual(TEXT("900 contre 0 : les voleurs gagnent"), B.K->GetBilan().Gagnant, EHotPointEquipe::Bandit);
		TestTrue(TEXT("le voleur a le bonus"), B.K->GetBilan().Lignes.Num() == 1 && B.K->GetBilan().Lignes[0].bGagnant);
	}
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1CompteurFinTot, FHotPointTR1Test, "HotPoint.TR1.Compteur.FinTot", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1CompteurFinTot::RunTest(const FString&)
{
	{
		// le seul voleur éliminé à 10:00 : la partie continue jusqu'à 15:00 (d'autres peuvent arriver), puis fin 30 s plus tard
		FBanc B;
		APlayerState* V1 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
		B.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
		B.P->ServeurAllerA(600.f);
		B.Eliminer(V1);
		B.Passer(10.f);
		TestEqual(TEXT("avant 15:00 : la partie continue"), B.P->GetMoment(), EHotPointMomentPartie::GrosCoups);
		B.P->ServeurAllerA(899.f);
		B.Passer(2.f);
		TestEqual(TEXT("15:01 : toujours jouée (fin dans 30 s)"), B.P->GetMoment(), EHotPointMomentPartie::GrosCoups);
		B.Passer(30.f);
		TestEqual(TEXT("bilan 30 s après 15:00"), B.P->GetMoment(), EHotPointMomentPartie::Bilan);
		TestTrue(TEXT("bilan fait"), B.K->ABilan());
		TestTrue(TEXT("heure de fin 15:30"), FMath::IsNearlyEqual(B.K->GetBilan().HeureFinS, 930.f, 0.5f));
	}
	{
		// à 21:00, le dernier voleur part avec le convoi : fin 30 s plus tard
		FBanc B;
		APlayerState* V1 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
		APlayerState* V2 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));
		B.P->ServeurAllerA(1260.f);
		B.V->ServeurSignalerParti(V1);
		B.Passer(40.f);
		TestEqual(TEXT("un voleur encore en jeu : on continue"), B.P->GetMoment(), EHotPointMomentPartie::Swat);
		B.V->ServeurSignalerParti(V2);
		B.Passer(29.f);
		TestEqual(TEXT("29 s après le dernier départ : encore jouée"), B.P->GetMoment(), EHotPointMomentPartie::Swat);
		B.Passer(2.f);
		TestEqual(TEXT("30 s après : bilan"), B.P->GetMoment(), EHotPointMomentPartie::Bilan);
	}
	{
		// police seule (essai du créateur en policier) : pas de fin plus tôt
		FBanc B;
		B.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
		B.P->ServeurAllerA(890.f);
		B.Passer(60.f);
		TestEqual(TEXT("sans aucun voleur : la partie continue"), B.P->GetMoment(), EHotPointMomentPartie::GrosCoups);
	}
	return true;
}

} // namespace HotPointTR1CompteurEssai

#endif
