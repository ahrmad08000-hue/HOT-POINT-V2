// Essais des vies (atelier B, chose 2) : HotPoint.TR1.Vies.*  — sans carte ni image (HotPointTR1Outils.h).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/Pawn.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointReanimation.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Prison/HotPointPrison.h"

namespace HotPointTR1ViesEssai
{
	using EV = EHotPointEtatVie;
	using EC = EHotPointCauseVie;

	int32 Recu(UHotPointPartie* P, APlayerState* PS, FName Cle)
	{
		int32 N = 0;
		if (const AHotPointPartieJoueur* C = P->GetCanal(PS))
		{
			for (const FHotPointAnnonce& A : C->GetRecues()) { N += A.Cle == Cle ? 1 : 0; }
		}
		return N;
	}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ViesRegles, FHotPointTR1Test, "HotPoint.TR1.Vies.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ViesRegles::RunTest(const FString&)
{
	// GD §9 bis (10/12) : le voleur n'a pas de vies (une seule, puis attente de réanimation), le policier en a 2
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W(TEXT("TR1_Vies"), 0); // GD §9 bis : les vies de la table
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	UHotPointReanimation* R = UHotPointReanimation::Get(W.Monde);
	if (!TestNotNull(TEXT("service des vies"), V) || !TestNotNull(TEXT("service de la réanimation"), R))
	{
		return false;
	}
	APlayerState* Voleur = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* Complice = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));
	APlayerState* Flic = W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	TestEqual(TEXT("1 vie au voleur"), V->GetVies(Voleur), 1);
	TestEqual(TEXT("2 vies au policier"), V->GetVies(Flic), 2);

	TestFalse(TEXT("pas de vie perdue avant le départ"), V->ServeurSignalerMort(Voleur, EC::Agonie));
	P->ServeurDemarrer();
	TestFalse(TEXT("pas de vie perdue pendant la mise en place"), V->ServeurSignalerMort(Voleur, EC::Agonie));
	TestEqual(TEXT("3 médecins tirés à la mise en place"), R->NbMedecins(), 3);
	P->ServeurAllerA(60.f);

	int32 Perdues = 0;
	EC DerniereCause = EC::Decor;
	TArray<AActor*> DerniersAuteurs;
	V->OnViePerdue.AddLambda([&](APlayerState*, EC C, int32, const TArray<AActor*>& A) { ++Perdues; DerniereCause = C; DerniersAuteurs = A; });

	// policier : 1re mort, une vie, attente de réapparition (commissariat), « dernière vie » ; un second signal ne coûte rien
	TestTrue(TEXT("policier mort à l'agonie"), V->ServeurSignalerMort(Flic, EC::Agonie));
	TestEqual(TEXT("policier : 1 vie"), V->GetVies(Flic), 1);
	TestEqual(TEXT("policier en attente de réapparition"), V->GetEtat(Flic), EV::AttenteRetour);
	TestTrue(TEXT("toujours en jeu (compteur des camps)"), V->EstEnJeu(Flic));
	TestFalse(TEXT("un second signal du même incident ne coûte rien"), V->ServeurSignalerMort(Flic, EC::Decor));
	TestEqual(TEXT("« Dernière vie » dite au policier"), Recu(P, Flic, TEXT("DERNIERE_VIE")), 1);
	TestTrue(TEXT("retour en jeu"), V->ServeurRetourEnJeu(Flic));
	TestFalse(TEXT("pas deux retours"), V->ServeurRetourEnJeu(Flic));

	// causes : une mort ne se signale pas comme arrestation et inversement
	TestFalse(TEXT("« mort » avec une cause d'arrestation refusée"), V->ServeurSignalerMort(Voleur, EC::ArrestationConfirmee));
	TestFalse(TEXT("« arrestation » avec une cause de mort refusée"), V->ServeurSignalerArrestationConfirmee(Voleur, {}, EC::Agonie));
	TestFalse(TEXT("on n'arrête pas un policier"), V->ServeurSignalerArrestationConfirmee(Flic, {}));
	TestEqual(TEXT("policier intact"), V->GetVies(Flic), 1);

	// voleur arrêté (confirmé) : sa seule vie ; il attend une réanimation, sans annonce ELIMINE ; les forces sont transmises
	APawn* Agent = W.Monde->SpawnActor<APawn>();
	TestTrue(TEXT("arrestation confirmée"), V->ServeurSignalerArrestationConfirmee(Voleur, { Agent }));
	TestEqual(TEXT("0 vie"), V->GetVies(Voleur), 0);
	TestEqual(TEXT("en attente de réanimation"), V->GetEtat(Voleur), EV::AttenteReanimation);
	TestTrue(TEXT("cause et auteur transmis"), DerniereCause == EC::ArrestationConfirmee && DerniersAuteurs.Num() == 1 && DerniersAuteurs[0] == Agent);
	TestFalse(TEXT("plus en jeu (compteur des camps)"), V->EstEnJeu(Voleur));
	TestEqual(TEXT("pas d'annonce ELIMINE"), Recu(P, Voleur, TEXT("ELIMINE")), 0);
	TestFalse(TEXT("un second signal ne coûte rien"), V->ServeurSignalerMort(Voleur, EC::Agonie));
	TestFalse(TEXT("pas de retour seul"), V->ServeurRetourEnJeu(Voleur));

	// la réanimation : le prix, les refus du serveur (règles pures : sans personnage, le payeur n'est pas « à pied »)
	TestEqual(TEXT("1er prix : 750 $"), R->GetPrix(Voleur), 750);
	TestFalse(TEXT("un policier ne réanime pas"), R->ServeurCommencer(Flic, Voleur));
	TestFalse(TEXT("on ne réanime pas un vivant"), R->ServeurCommencer(Voleur, Complice));
	TestFalse(TEXT("sans personnage à pied : refusé"), R->ServeurCommencer(Complice, Voleur));
	TestFalse(TEXT("rien en cours"), R->EstEnCours(Complice));
	const AHotPointPartieJoueur* CV = P->GetCanal(Voleur);
	const AHotPointPartieJoueur* CC = P->GetCanal(Complice);
	const AHotPointPartieJoueur* CF = P->GetCanal(Flic);
	if (TestTrue(TEXT("canaux"), CV && CC && CF))
	{
		TestEqual(TEXT("le mort voit son prix"), CV->GetReanimation().MonPrix, 750);
		TestEqual(TEXT("le complice voit les 3 médecins"), CC->GetReanimation().Medecins.Num(), 3);
		TestTrue(TEXT("… et le mort à réanimer"), CC->GetReanimation().Morts.Num() == 1 && CC->GetReanimation().Morts[0].Joueur == Voleur
			&& CC->GetReanimation().Morts[0].Prix == 750);
		TestEqual(TEXT("jamais les médecins chez un policier"), CF->GetReanimation().Medecins.Num(), 0);
		TestEqual(TEXT("son état sur son canal"), CV->GetEtatVie(), EV::AttenteReanimation);
	}
	// réanimé (ce que fait le service à la fin des 15 s) : une vie, puis le retour en jeu
	TestTrue(TEXT("réanimé"), V->ServeurReanimer(Voleur));
	TestFalse(TEXT("pas deux fois"), V->ServeurReanimer(Voleur));
	TestEqual(TEXT("réanimé : 1 vie"), V->GetVies(Voleur), 1);
	TestTrue(TEXT("réanimé : retour en jeu"), V->ServeurRetourEnJeu(Voleur));

	// le policier meurt une 2e fois : éliminé
	bool bElimine = false;
	V->OnElimine.AddLambda([&](APlayerState* J) { bElimine |= J == Flic; });
	TestTrue(TEXT("policier mort par le décor"), V->ServeurSignalerMort(Flic, EC::Decor));
	TestEqual(TEXT("policier éliminé"), V->GetEtat(Flic), EV::Elimine);
	TestTrue(TEXT("événement éliminé"), bElimine);
	TestEqual(TEXT("annonce ELIMINE au policier"), Recu(P, Flic, TEXT("ELIMINE")), 1);
	TestFalse(TEXT("pas de retour pour un éliminé"), V->ServeurRetourEnJeu(Flic));
	TestEqual(TEXT("policier : 2 vies perdues comptées"), V->GetViesPerdues(Flic), 2);

	// le voleur meurt de nouveau, puis son complice part avec le convoi : plus aucun voleur pour payer, il est éliminé
	TestTrue(TEXT("voleur mort de nouveau"), V->ServeurSignalerMort(Voleur, EC::Agonie));
	TestEqual(TEXT("de nouveau en attente"), V->GetEtat(Voleur), EV::AttenteReanimation);
	TestFalse(TEXT("le policier ne part pas avec le convoi"), V->ServeurSignalerParti(Flic));
	TestTrue(TEXT("complice parti avec le convoi"), V->ServeurSignalerParti(Complice));
	TestEqual(TEXT("vie gardée au convoi"), V->GetVies(Complice), 1);
	TestEqual(TEXT("plus aucun voleur en jeu : éliminé"), V->GetEtat(Voleur), EV::Elimine);
	TestEqual(TEXT("annonce ELIMINE au voleur"), Recu(P, Voleur, TEXT("ELIMINE")), 1);
	TestEqual(TEXT("voleur : 2 vies perdues comptées"), V->GetViesPerdues(Voleur), 2);
	TestEqual(TEXT("4 signaux comptés"), Perdues, 4);

	// bouclage : hors jeu sans vie perdue ; un voleur seul en jeu qui meurt est éliminé tout de suite (personne pour payer)
	APlayerState* V3 = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur3"));
	APlayerState* V4 = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur4"));
	TestEqual(TEXT("arrivé en cours : 1 vie"), V->GetVies(V3), 1);
	TestTrue(TEXT("arrêté au bouclage"), V->ServeurSignalerHorsPartie(V3));
	TestEqual(TEXT("vie gardée au bouclage"), V->GetVies(V3), 1);
	TestTrue(TEXT("dernier voleur mort"), V->ServeurSignalerMort(V4, EC::Agonie));
	TestEqual(TEXT("dernier voleur : éliminé sans attente"), V->GetEtat(V4), EV::Elimine);
	TestEqual(TEXT("plus aucun voleur en jeu"), V->NbEnJeu(EHotPointEquipe::Bandit), 0);

	// après la fin : plus rien ne compte ; une partie neuve rend les vies de chaque camp
	P->ServeurAllerA(2701.f);
	TestFalse(TEXT("pas de vie perdue pendant le bilan"), V->ServeurSignalerMort(Voleur, EC::Agonie));
	P->ServeurAllerA(2761.f);
	P->ServeurDemarrer();
	TestEqual(TEXT("partie neuve : 1 vie au voleur éliminé"), V->GetVies(Voleur), 1);
	TestEqual(TEXT("partie neuve : 2 vies au policier"), V->GetVies(Flic), 2);
	TestEqual(TEXT("partie neuve : en jeu"), V->GetEtat(Voleur), EV::EnJeu);
	TestEqual(TEXT("partie neuve : le prix revient à 750 $"), R->GetPrix(Voleur), 750);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ViesReanimationFin, FHotPointTR1Test, "HotPoint.TR1.Vies.ReanimationFin", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ViesReanimationFin::RunTest(const FString&)
{
	// GD §9 bis : aucune réanimation après 40:00 (arrivée des militaires) : ceux qui attendent sont éliminés, les morts suivants aussi
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W(TEXT("TR1_Vies"), 0); // GD §9 bis : les vies de la table
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	UHotPointReanimation* R = UHotPointReanimation::Get(W.Monde);
	if (!TestTrue(TEXT("services"), V && R))
	{
		return false;
	}
	APlayerState* V1 = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* V2 = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));
	APlayerState* V3 = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur3"));
	P->ServeurDemarrer();
	P->ServeurAllerA(2300.f);
	TestTrue(TEXT("V1 mort à 38:20"), V->ServeurSignalerMort(V1, EC::Agonie));
	TestEqual(TEXT("V1 attend"), V->GetEtat(V1), EV::AttenteReanimation);
	W.Passer(101.f);
	TestEqual(TEXT("40:00 passée : V1 éliminé"), V->GetEtat(V1), EV::Elimine);
	TestTrue(TEXT("canal : plus de réanimation"), P->GetCanal(V2) && P->GetCanal(V2)->GetReanimation().bFinie);
	TestTrue(TEXT("V2 mort après 40:00"), V->ServeurSignalerMort(V2, EC::Agonie));
	TestEqual(TEXT("V2 éliminé sans attente"), V->GetEtat(V2), EV::Elimine);
	TestTrue(TEXT("V3 toujours en jeu"), V->EstEnJeu(V3));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ViesPolice, FHotPointTR1Test, "HotPoint.TR1.Vies.Police", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ViesPolice::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W(TEXT("TR1_Vies"), 0); // GD §9 bis : les vies de la table
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	APlayerState* F1 = W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	APlayerState* F2 = W.Joueur(EHotPointEquipe::Police, TEXT("Policier2"));
	APlayerState* F3 = W.Joueur(EHotPointEquipe::Police, TEXT("Policier3"));
	APlayerState* Voleur = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* F4 = W.Joueur(EHotPointEquipe::Police, TEXT("Policier4")); // tous arrivés au départ (plus d'arrivée après 15:00)

	TArray<TPair<APlayerState*, EHotPointRemplacant>> Places;
	V->OnPlaceRendueIA.AddLambda([&](APlayerState* J, EHotPointRemplacant R) { Places.Add({ J, R }); });
	auto Eliminer = [V](APlayerState* J)
	{
		for (int32 I = 0; I < 4; ++I)
		{
			V->ServeurSignalerMort(J, EC::Agonie);
			V->ServeurRetourEnJeu(J);
		}
	};

	P->ServeurAllerA(600.f); // 10:00
	Eliminer(F1);
	TestEqual(TEXT("policier 1 éliminé"), V->GetEtat(F1), EV::Elimine);
	W.Passer(20.f);
	Eliminer(F2); // 20 s plus tard
	W.Passer(69.f);
	TestEqual(TEXT("place pas encore rendue à 89 s"), Places.Num(), 0);
	W.Passer(1.5f);
	TestEqual(TEXT("place rendue à 90 s"), Places.Num(), 1);
	if (Places.Num() == 1)
	{
		TestTrue(TEXT("à un novice avant 20:00"), Places[0].Key == F1 && Places[0].Value == EHotPointRemplacant::Novice);
	}
	TestEqual(TEXT("annonce NOVICES à tous (voleur)"), Recu(P, Voleur, TEXT("NOVICES")), 1);
	TestEqual(TEXT("annonce NOVICES à tous (policier)"), Recu(P, F3, TEXT("NOVICES")), 1);
	W.Passer(20.f);
	TestEqual(TEXT("2e place rendue 20 s après"), Places.Num(), 2);
	TestEqual(TEXT("NOVICES pas redite dans la minute"), Recu(P, Voleur, TEXT("NOVICES")), 1);

	// après 20:00 : SWAT ; après 30:00 : militaire
	P->ServeurAllerA(1500.f);
	Eliminer(F3);
	W.Passer(91.f);
	TestTrue(TEXT("au SWAT après 20:00"), Places.Num() == 3 && Places[2].Value == EHotPointRemplacant::Swat);
	P->ServeurAllerA(1900.f);
	Eliminer(F4);
	W.Passer(91.f);
	TestTrue(TEXT("au militaire après 30:00"), Places.Num() == 4 && Places[3].Value == EHotPointRemplacant::Militaire);
	TestEqual(TEXT("NOVICES jamais dite pour le SWAT ni l'armée"), Recu(P, Voleur, TEXT("NOVICES")), 1);

	// un voleur éliminé : aucune place rendue (aucun voleur IA)
	Eliminer(Voleur);
	W.Passer(91.f);
	TestEqual(TEXT("voleur éliminé : pas de remplaçant"), Places.Num(), 4);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ViesCamp, FHotPointTR1Test, "HotPoint.TR1.Vies.Camp", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ViesCamp::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W(TEXT("TR1_Vies"), 0); // GD §9 bis : les vies de la table
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	APlayerState* V1 = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* V2 = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));
	APlayerState* F1 = W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	P->ServeurDemarrer();
	P->ServeurAllerA(60.f);
	V->ServeurSignalerMort(V2, EC::Agonie);

	const AHotPointPartieJoueur* C1 = P->GetCanal(V1);
	const AHotPointPartieJoueur* C2 = P->GetCanal(V2);
	const AHotPointPartieJoueur* CF = P->GetCanal(F1);
	if (!TestTrue(TEXT("canaux"), C1 && C2 && CF))
	{
		return false;
	}
	TestEqual(TEXT("ses vies sur son canal"), (int32)C2->GetVies(), 0);
	TestEqual(TEXT("son état sur son canal"), C2->GetEtatVie(), EV::AttenteReanimation);
	TestEqual(TEXT("liste du voleur : 2 voleurs"), C1->GetEquipe().Num(), 2);
	bool bAutreCamp = false;
	for (const FHotPointVieJoueur& L : C1->GetEquipe())
	{
		bAutreCamp |= L.Joueur == F1;
		if (L.Joueur == V2)
		{
			TestTrue(TEXT("le voleur 1 voit le voleur 2 mort, en attente"), L.Vies == 0 && L.Etat == EV::AttenteReanimation);
		}
	}
	TestFalse(TEXT("jamais le policier dans la liste du voleur"), bAutreCamp);
	TestEqual(TEXT("liste du policier : lui seul"), CF->GetEquipe().Num(), 1);

	// le pont de l'ancienne prison : une arrestation confirmée coûte une vie
	APawn* Pion = W.Monde->SpawnActor<APawn>();
	Pion->SetPlayerState(V1);
	UHotPointPrison* Prison = W.Monde->GetSubsystem<UHotPointPrison>();
	if (TestNotNull(TEXT("ancienne prison"), Prison))
	{
		Prison->SignalerArrestationConfirmee(Pion, {}, 250);
		TestEqual(TEXT("arrestation de la prison : sa vie perdue"), V->GetVies(V1), 0);
		// V1 était le dernier voleur en jeu : personne ne peut plus payer, les deux sont éliminés
		TestEqual(TEXT("dernier voleur arrêté : éliminé"), V->GetEtat(V1), EV::Elimine);
		TestEqual(TEXT("… et le mort qui attendait aussi"), V->GetEtat(V2), EV::Elimine);
	}
	return true;
}

} // namespace HotPointTR1ViesEssai

#endif
