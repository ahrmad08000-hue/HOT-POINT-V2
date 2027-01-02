// Essais de la déconnexion et du retour (atelier B, lot 01 n° 14 ; L10, B11) : HotPoint.TR1.Deconnexion.*  — sans carte ni image.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/Controller.h"
#include "GameFramework/PlayerState.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPresencePartie.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Piste/HotPointPiste.h"

namespace HotPointTR1DeconnexionEssai
{

/** Le joueur quitte la partie, comme AController::Destroyed : départ annoncé, puis son état et son contrôleur détruits */
void Deconnecter(HotPointTR1::FMonde& W, APlayerState* Joueur)
{
	AController* Controleur = Cast<AController>(Joueur->GetOwner());
	W.Partie()->ServeurDepart(Controleur);
	Joueur->Destroy();
	if (Controleur)
	{
		Controleur->Destroy();
	}
}

/** Le même joueur revient : un nouveau contrôleur et un nouvel état, même nom (l'identité sans identifiant en ligne) */
APlayerState* Revenir(HotPointTR1::FMonde& W, const TCHAR* Nom)
{
	return W.Joueur(EHotPointEquipe::Aucune, Nom);
}

void PerdreUneVie(UHotPointViesPartie* V, APlayerState* J)
{
	V->ServeurSignalerMort(J, EHotPointCauseVie::Agonie);
	V->ServeurRetourEnJeu(J);
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1DeconnexionRetour, FHotPointTR1Test, "HotPoint.TR1.Deconnexion.Retour", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1DeconnexionRetour::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(W.Monde);
	UHotPointReapparitionPartie* R = UHotPointReapparitionPartie::Get(W.Monde);
	UHotPointPiste* Pi = UHotPointPiste::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && V && D && R && Pi))
	{
		return false;
	}
	APlayerState* Voleur = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));
	W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	TArray<FString> Disparus;
	D->OnDisparu.AddLambda([&Disparus](const FHotPointAbsence& A) { Disparus.Add(A.Nom); });
	int32 Reapparus = 0;
	R->OnReapparition.AddLambda([&Reapparus](APlayerState*, const FTransform&, float) { ++Reapparus; });
	P->ServeurAllerA(600.f);
	PerdreUneVie(V, Voleur);
	Pi->ServeurDefinirPalier(Voleur, 2);
	TestEqual(TEXT("avant : 3 vies"), V->GetVies(Voleur), 3);

	Deconnecter(W, Voleur);
	TestEqual(TEXT("parti libre pendant la partie : absent, sa place gardée"), D->NbAbsents(EHotPointEquipe::Bandit), 1);
	TestEqual(TEXT("… il n'est plus en jeu"), V->NbEnJeu(EHotPointEquipe::Bandit), 1);
	W.Passer(29.f);
	TestEqual(TEXT("à 29 s, son personnage est encore sur place"), Disparus.Num(), 0);
	W.Passer(2.f);
	TestEqual(TEXT("à 30 s, son personnage disparaît (son sac tombe : lot 05)"), Disparus.Num(), 1);
	W.Passer(29.f);

	const int32 ReapparusAvant = Reapparus;
	APlayerState* Revenu = Revenir(W, TEXT("Voleur1"));
	TestEqual(TEXT("revenu à 60 s : son camp"), P->GetCamp(Revenu), EHotPointEquipe::Bandit);
	TestEqual(TEXT("… ses 3 vies, sans vie perdue"), V->GetVies(Revenu), 3);
	TestEqual(TEXT("… sa vie perdue d'avant reste comptée"), V->GetViesPerdues(Revenu), 1);
	TestTrue(TEXT("… en jeu"), V->EstEnJeu(Revenu));
	TestEqual(TEXT("… réapparu par la règle normale"), Reapparus, ReapparusAvant + 1);
	const FHotPointRetour* Retour = R->GetRetour(Revenu);
	TestTrue(TEXT("… sans écran de retour"), !Retour || !Retour->bEcran);
	TestEqual(TEXT("… sa chaleur (se déconnecter ne la lave pas)"), Pi->GetPalier(Revenu), 2);
	TestEqual(TEXT("plus d'absent"), D->NbAbsents(EHotPointEquipe::Bandit), 0);
	TestEqual(TEXT("deux voleurs en jeu"), V->NbEnJeu(EHotPointEquipe::Bandit), 2);
	TestTrue(TEXT("son canal privé est refait"), P->GetCanal(Revenu) != nullptr);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1DeconnexionPlace, FHotPointTR1Test, "HotPoint.TR1.Deconnexion.Place", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1DeconnexionPlace::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(W.Monde);
	UHotPointPresencePartie* Pr = UHotPointPresencePartie::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && V && D && Pr))
	{
		return false;
	}
	const int32 Places = FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("places_voleurs"), 4.f));
	TArray<APlayerState*> Voleurs;
	for (int32 I = 0; I < Places; ++I)
	{
		Voleurs.Add(W.Joueur(EHotPointEquipe::Bandit, *FString::Printf(TEXT("Voleur%d"), I + 1)));
	}
	W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	TArray<FString> Refuses;
	Pr->OnArriveeRefusee.AddLambda([&Refuses](APlayerState* J, const FString&) { Refuses.Add(J ? J->GetPlayerName() : FString()); });
	TArray<bool> Finies;
	D->OnAbsenceFinie.AddLambda([&Finies](const FHotPointAbsence&, bool bElimine) { Finies.Add(bElimine); });
	P->ServeurAllerA(600.f);

	Deconnecter(W, Voleurs[0]);
	W.Joueur(EHotPointEquipe::Bandit, TEXT("Nouveau1"));
	TestTrue(TEXT("camp plein avec l'absent : une arrivée nouvelle est refusée (sa place est gardée)"), Refuses.Contains(TEXT("Nouveau1")));
	W.Passer(119.f);
	TestEqual(TEXT("à 119 s, l'absence dure encore"), D->NbAbsents(EHotPointEquipe::Bandit), 1);
	W.Passer(2.f);
	TestEqual(TEXT("à 120 s sans retour : partie quittée"), D->NbAbsents(EHotPointEquipe::Bandit), 0);
	TestTrue(TEXT("… annoncée une fois, pas comme une élimination"), Finies.Num() == 1 && !Finies[0]);
	W.Joueur(EHotPointEquipe::Bandit, TEXT("Nouveau2"));
	TestFalse(TEXT("… sa place est libérée : une arrivée nouvelle est acceptée"), Refuses.Contains(TEXT("Nouveau2")));

	// après 15:00 : le retour d'un absent est accepté, une arrivée nouvelle est refusée
	P->ServeurAllerA(1000.f);
	Deconnecter(W, Voleurs[1]);
	W.Passer(20.f);
	APlayerState* Revenu = Revenir(W, TEXT("Voleur2"));
	TestFalse(TEXT("après 15:00 : le retour à temps est accepté"), Refuses.Contains(TEXT("Voleur2")));
	TestTrue(TEXT("… et il est en jeu"), V->EstEnJeu(Revenu));
	W.Joueur(EHotPointEquipe::Bandit, TEXT("Nouveau3"));
	TestTrue(TEXT("après 15:00 : une arrivée nouvelle est refusée"), Refuses.Contains(TEXT("Nouveau3")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1DeconnexionTenu, FHotPointTR1Test, "HotPoint.TR1.Deconnexion.Tenu", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1DeconnexionTenu::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && V && D))
	{
		return false;
	}
	APlayerState* Menotte = W.Joueur(EHotPointEquipe::Bandit, TEXT("Menotte"));
	APlayerState* Libre = W.Joueur(EHotPointEquipe::Bandit, TEXT("Libre"));
	APlayerState* Dernier = W.Joueur(EHotPointEquipe::Bandit, TEXT("Dernier"));
	W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	TArray<bool> Finies;
	D->OnAbsenceFinie.AddLambda([&Finies](const FHotPointAbsence&, bool bElimine) { Finies.Add(bElimine); });
	TFunction<bool(const APlayerState*)>& Tenu = UHotPointDeconnexionPartie::FournisseurTenu();
	const TFunction<bool(const APlayerState*)> Avant = Tenu;
	Tenu = [Menotte](const APlayerState* J) { return J == Menotte; };
	P->ServeurAllerA(600.f);

	// tenu au départ (plaqué, à terre, menotté) : arrestation confirmée, puis absent
	Deconnecter(W, Menotte);
	Tenu = Avant;
	TestEqual(TEXT("parti tenu : absent quand même (il lui reste des vies)"), D->NbAbsents(EHotPointEquipe::Bandit), 1);
	W.Passer(10.f);
	APlayerState* MenotteRevenu = Revenir(W, TEXT("Menotte"));
	TestEqual(TEXT("… revenu : une vie de moins (arrestation confirmée)"), V->GetVies(MenotteRevenu), 3);

	// libre au départ, plaqué pendant ses 30 s sur place
	Deconnecter(W, Libre);
	const FString IdLibre = TEXT("Libre");
	W.Passer(10.f);
	TestTrue(TEXT("absent plaqué pendant ses 30 s sur place : arrestation confirmée"), D->ServeurAbsentTenu(IdLibre));
	W.Passer(25.f);
	TestFalse(TEXT("après 30 s, son corps n'est plus là : plus rien à plaquer"), D->ServeurAbsentTenu(IdLibre));
	APlayerState* LibreRevenu = Revenir(W, TEXT("Libre"));
	TestEqual(TEXT("… revenu : une vie de moins"), V->GetVies(LibreRevenu), 3);

	// sur sa dernière vie : plaqué pendant l'absence, il est éliminé
	PerdreUneVie(V, Dernier);
	PerdreUneVie(V, Dernier);
	PerdreUneVie(V, Dernier);
	Deconnecter(W, Dernier);
	TestTrue(TEXT("dernière vie, plaqué pendant l'absence"), D->ServeurAbsentTenu(TEXT("Dernier")));
	TestEqual(TEXT("… son absence finit"), D->NbAbsents(EHotPointEquipe::Bandit), 0);
	TestTrue(TEXT("… comme une élimination"), Finies.Num() == 1 && Finies[0]);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1DeconnexionPolicier, FHotPointTR1Test, "HotPoint.TR1.Deconnexion.Policier", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1DeconnexionPolicier::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	UHotPointPresencePartie* Pr = UHotPointPresencePartie::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && V && Pr))
	{
		return false;
	}
	APlayerState* Rapide = W.Joueur(EHotPointEquipe::Police, TEXT("Rapide"));
	APlayerState* Lent = W.Joueur(EHotPointEquipe::Police, TEXT("Lent"));
	W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	int32 PlacesIA = 0;
	V->OnPlaceRendueIA.AddLambda([&PlacesIA](APlayerState*, EHotPointRemplacant) { ++PlacesIA; });
	int32 Reprises = 0;
	Pr->OnPlaceReprise.AddLambda([&Reprises](APlayerState*) { ++Reprises; });
	P->ServeurAllerA(600.f);

	Deconnecter(W, Rapide);
	W.Passer(60.f);
	APlayerState* RapideRevenu = Revenir(W, TEXT("Rapide"));
	W.Passer(60.f);
	TestEqual(TEXT("policier revenu à 60 s : l'IA ne prend pas sa place (remplacement annulé)"), PlacesIA, 0);
	TestEqual(TEXT("… aucune IA à faire partir"), Reprises, 0);
	TestTrue(TEXT("… il est en jeu"), V->EstEnJeu(RapideRevenu));

	Deconnecter(W, Lent);
	W.Passer(91.f);
	TestEqual(TEXT("policier absent depuis 90 s : l'IA tient sa place"), PlacesIA, 1);
	Revenir(W, TEXT("Lent"));
	TestEqual(TEXT("… revenu à 91 s : l'IA lui rend sa place"), Reprises, 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1DeconnexionFinTot, FHotPointTR1Test, "HotPoint.TR1.Deconnexion.FinTot", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1DeconnexionFinTot::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && V))
	{
		return false;
	}
	APlayerState* Seul = W.Joueur(EHotPointEquipe::Bandit, TEXT("Seul"));
	W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	P->ServeurAllerA(1000.f);
	Deconnecter(W, Seul);
	W.Passer(100.f);
	TestTrue(TEXT("le dernier voleur absent garde sa place : la partie ne finit pas plus tôt"), P->EstJouee());
	W.Passer(21.f);
	TestEqual(TEXT("à 121 s la place est rendue"), UHotPointDeconnexionPartie::Get(W.Monde)->NbAbsents(EHotPointEquipe::Bandit), 0);
	P->ServeurAllerA(3539.f);
	TestTrue(TEXT("la police reste en ville sans voleur jusqu'à 58:59"), P->EstJouee());
	P->ServeurAllerA(3540.f);
	TestEqual(TEXT("bilan à 59:00"), P->GetMoment(), EHotPointMomentPartie::Bilan);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1RetourVille, FHotPointTR1Test, "HotPoint.TR1.Deconnexion.Ville59", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1RetourVille::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W(TEXT("RetourVille"), 0);
	auto* P = W.Partie();
	auto* D = UHotPointDeconnexionPartie::Get(W.Monde);
	auto* Pr = UHotPointPresencePartie::Get(W.Monde);
	auto* V = UHotPointViesPartie::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && D && Pr && V)) { return false; }
	W.Joueur(EHotPointEquipe::Police, TEXT("Police"));
	P->ServeurAllerA(2870.f);
	auto* J = W.Joueur(EHotPointEquipe::Bandit, TEXT("Retour"));
	P->ServeurAllerA(2939.f);
	Deconnecter(W, J);
	W.Passer(119.f);
	TestFalse(TEXT("nouvelle arrivée fermée"), Pr->PeutArriver(EHotPointEquipe::Bandit));
	J = Revenir(W, TEXT("Retour"));
	TestEqual(TEXT("retour réservé après 49:00"), P->GetCamp(J), EHotPointEquipe::Bandit);
	TestEqual(TEXT("une seule vie"), V->GetVies(J), 1);
	TestEqual(TEXT("place utilisée une fois"), D->NbAbsents(EHotPointEquipe::Bandit), 0);
	TestTrue(TEXT("119 s hors ligne exclues du butin"), FMath::IsNearlyEqual(Pr->TempsEnVilleS(J), 69.f, .1f));
	W.Passer(10.f);
	Deconnecter(W, J);
	W.Passer(20.f);
	J = Revenir(W, TEXT("Retour"));
	TestTrue(TEXT("temps cumulé après deux coupures"), FMath::IsNearlyEqual(Pr->TempsEnVilleS(J), 79.f, .1f));
	V->ServeurSignalerMort(J, EHotPointCauseVie::Agonie);
	Deconnecter(W, J);
	TestEqual(TEXT("mort définitive, aucune réservation"), D->NbAbsents(EHotPointEquipe::Bandit), 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1DeconnexionSimple, FHotPointTR1Test, "HotPoint.TR1.Deconnexion.Simple", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1DeconnexionSimple::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && V && D))
	{
		return false;
	}
	APlayerState* Avant = W.Joueur(EHotPointEquipe::Bandit, TEXT("Avant"));
	APlayerState* Elimine = W.Joueur(EHotPointEquipe::Bandit, TEXT("Elimine"));
	W.Joueur(EHotPointEquipe::Bandit, TEXT("Reste"));
	W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	int32 Partis = 0;
	P->OnJoueurParti.AddLambda([&Partis](APlayerState*) { ++Partis; });
	Deconnecter(W, Avant);
	TestEqual(TEXT("parti avant le départ de la partie : rien à garder"), D->NbAbsents(EHotPointEquipe::Bandit), 0);
	TestEqual(TEXT("… départ simple"), Partis, 1);
	P->ServeurAllerA(600.f);
	for (int32 I = 0; I < 4; ++I)
	{
		PerdreUneVie(V, Elimine);
	}
	Deconnecter(W, Elimine);
	TestEqual(TEXT("un éliminé qui part : rien à garder"), D->NbAbsents(EHotPointEquipe::Bandit), 0);
	TestEqual(TEXT("… départ simple"), Partis, 2);
	return true;
}

} // namespace HotPointTR1DeconnexionEssai

#endif
