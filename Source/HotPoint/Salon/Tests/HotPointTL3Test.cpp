// Essais du lobby (fiche TASKS/TL3-lobby.md), sans carte ni image. Le chemin complet (lobby → départ équipé → retour) se contrôle dans le
// vrai jeu : Tools/joueur/essai_lobby.ps1 (serveur dédié, 2 joueurs, 100 ms, 1 % de pertes).
//   HotPoint.TL3.Equipes    : camp, tailles, invitations, chef, prêt, départ, équipes complétées, 4 puis 7 places par camp, retour ;
//   HotPoint.TL3.Equipement : prendre, poser, sac plein, plafond, poche sûre, un équipement par camp, reprise du dernier départ.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Core/HotPointEtatJoueur.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointLobbyRegles.h"
#include "Salon/HotPointSalon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTL3Equipes, "HotPoint.TL3.Equipes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTL3Equipes::RunTest(const FString&)
{
	constexpr EHotPointEquipe Voleur = EHotPointEquipe::Bandit, Police = EHotPointEquipe::Police;
	{
		FHotPointLobbyRegles R;
		R.Arriver(1, TEXT("A"), 1);
		R.Arriver(2, TEXT("B"), 12);
		R.Arriver(3, TEXT("C"), 12);
		TestTrue(TEXT("chacun arrive voleur, en solo, chef de lui-même"), R.GroupeDe(1)->Camp == Voleur && R.GroupeDe(1)->Taille == 1 && R.EstChef(1) && R.GroupeDe(1) != R.GroupeDe(2));
		TestFalse(TEXT("police refusée au niveau 1 de voleur"), R.DefinirCamp(1, Police).IsEmpty());
		TestTrue(TEXT("police ouverte au niveau 12"), R.DefinirCamp(2, Police).IsEmpty() && R.GroupeDe(2)->Camp == Police);
		TestFalse(TEXT("un camp qui n'existe pas est refusé"), R.DefinirCamp(2, EHotPointEquipe::Aucune).IsEmpty());
		TestFalse(TEXT("équipe de 5 refusée"), R.DefinirTaille(1, 5).IsEmpty());
		TestFalse(TEXT("équipe de 0 refusée"), R.DefinirTaille(1, 0).IsEmpty());
		TestFalse(TEXT("solo : pas de complément"), R.DefinirCompleter(1, true).IsEmpty());
		TestTrue(TEXT("duo : compléter coché d'office"), R.DefinirTaille(1, 2).IsEmpty() && R.GroupeDe(1)->bCompleter);

		TestFalse(TEXT("on ne s'invite pas soi-même"), R.Inviter(2, 2).IsEmpty());
		TestTrue(TEXT("2 invite 1"), R.Inviter(2, 1).IsEmpty());
		TestFalse(TEXT("1 (niveau 1) ne peut pas rejoindre une équipe de police"), R.Repondre(1, true).IsEmpty());
		TestFalse(TEXT("l'invitation a servi"), R.Repondre(1, true).IsEmpty());
		TestTrue(TEXT("2 invite 3, qui accepte"), R.Inviter(2, 3).IsEmpty() && R.Repondre(3, true).IsEmpty() && R.GroupeDe(3) == R.GroupeDe(2));
		TestTrue(TEXT("l'équipe passe à 2 ; le plus ancien reste chef"), R.GroupeDe(2)->Taille == 2 && R.EstChef(2) && !R.EstChef(3));
		TestFalse(TEXT("seul le chef choisit le camp"), R.DefinirCamp(3, Voleur).IsEmpty());
		TestFalse(TEXT("pas de solo à deux"), R.DefinirTaille(2, 1).IsEmpty());
		R.DefinirPret(2, true);
		TestFalse(TEXT("un prêt sur deux : l'équipe n'est pas lancée"), R.EstLance(R.GroupeDe(2)->Id));
		R.DefinirPret(3, true);
		TestTrue(TEXT("deux prêts : lancée"), R.EstLance(R.GroupeDe(2)->Id));
		TestEqual(TEXT("2 prêts sur 3 au lobby"), R.NbPrets() * 10 + R.NbAuLobby(), 23);
		R.DefinirCamp(2, Voleur);
		TestEqual(TEXT("changer de camp retire « prêt » à toute l'équipe"), R.NbPrets(), 0);
		TestTrue(TEXT("3 quitte l'équipe : seul, même camp"), R.QuitterGroupe(3).IsEmpty() && R.DuGroupe(R.GroupeDe(3)->Id).Num() == 1);
		R.Repondre(3, false);
		R.Inviter(2, 3);
		R.Repondre(3, true);
		R.Partir(2);
		TestTrue(TEXT("le chef s'en va : l'autre devient chef"), R.EstChef(3));
	}
	{
		// le départ : 3 solos « compléter » et un duo
		FHotPointLobbyRegles R;
		for (int32 I = 1; I <= 4; ++I) { R.Arriver(I, FString::FromInt(I), 1); }
		R.DefinirTaille(1, 2);
		R.DefinirTaille(2, 2);
		R.DefinirTaille(3, 4); // veut un quatuor : seul pour l'instant
		for (int32 I = 1; I <= 4; ++I) { R.DefinirPret(I, true); }
		const TArray<int32> Partis = R.FairePartir(7);
		TestEqual(TEXT("les 4 partent"), Partis.Num(), 4);
		TestTrue(TEXT("les deux duos à compléter font une équipe"), R.Membre(1)->Equipe == R.Membre(2)->Equipe);
		TestTrue(TEXT("le solo reste seul"), R.Membre(4)->Equipe != R.Membre(1)->Equipe && R.Membre(4)->Equipe != R.Membre(3)->Equipe);
		TestTrue(TEXT("personne ne dépasse la taille voulue"), R.Membre(3)->Equipe != R.Membre(1)->Equipe);
		TestTrue(TEXT("tous en ville, plus prêts"), R.NbEnVille(Voleur) == 4 && R.NbPrets() == 0);
		TestFalse(TEXT("en ville, on ne change plus de camp"), R.DefinirCamp(1, Police).IsEmpty());
		R.Revenir(1, true);
		R.DefinirPret(1, true);
		TestEqual(TEXT("revenu pendant la partie : il attend la suivante"), R.NbPrets(), 0);
	}
	{
		// 7 places par camp, l'équipe entière ou personne
		FHotPointLobbyRegles R;
		for (int32 I = 1; I <= 9; ++I) { R.Arriver(I, FString::FromInt(I), 1); }
		auto Equipe = [&R](int32 Chef, std::initializer_list<int32> Autres)
		{
			for (const int32 A : Autres) { R.Inviter(Chef, A); R.Repondre(A, true); }
		};
		Equipe(1, { 2, 3, 4 });
		Equipe(5, { 6, 7, 8 });
		TestFalse(TEXT("pas de 5e dans l'équipe"), R.Inviter(1, 9).IsEmpty());
		for (int32 I = 1; I <= 9; ++I) { R.DefinirPret(I, true); }
		const int32 Places = FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("lobby_places_par_camp"), 4.f));
		TestEqual(TEXT("Ville-Neuve commence à quatre contre quatre"), Places, 4);
		auto Ville = R;
		TestEqual(TEXT("un seul quatuor part"), Ville.FairePartir(Places).Num(), 4);
		TestTrue(TEXT("ni équipe coupée ni cinquième joueur"), !Ville.Membre(9)->bEnVille
			&& Ville.Membre(1)->bEnVille == Ville.Membre(4)->bEnVille && Ville.Membre(5)->bEnVille == Ville.Membre(8)->bEnVille);
		const TArray<int32> Partis = R.FairePartir(7);
		TestEqual(TEXT("7 places : un quatuor et le solo partent, l'autre quatuor attend entier"), Partis.Num(), 5);
		TestTrue(TEXT("jamais une moitié d'équipe"), R.Membre(5)->bEnVille == R.Membre(8)->bEnVille && R.Membre(1)->bEnVille == R.Membre(4)->bEnVille);
	}
	{
		// le groupe d'avant est repris après un rechargement de la carte
		FHotPointLobbyRegles::FGroupe Avant;
		Avant.Cle = TEXT("cle");
		Avant.Camp = Voleur;
		Avant.Taille = 2;
		Avant.bCompleter = false;
		FHotPointLobbyRegles R;
		R.Arriver(1, TEXT("A"), 1, &Avant);
		R.Arriver(2, TEXT("B"), 1, &Avant);
		R.Arriver(3, TEXT("C"), 1, &Avant);
		TestTrue(TEXT("les deux équipiers se retrouvent"), R.GroupeDe(1) == R.GroupeDe(2) && R.GroupeDe(1)->Taille == 2);
		TestTrue(TEXT("une place prise n'est pas doublée"), R.GroupeDe(3) != R.GroupeDe(1));
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTL3Equipement, FHotPointTR1Test, "HotPoint.TL3.Equipement", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTL3Equipement::RunTest(const FString&)
{
	HotPointBoutique::Recharger();
	HotPointTR1::FMonde W(TEXT("TL3_Essai"));
	APlayerController* PC = W.Monde->SpawnActor<APlayerController>();
	AHotPointEtatJoueur* PS = W.Monde->SpawnActor<AHotPointEtatJoueur>();
	PS->SetOwner(PC);
	PS->SetPlayerName(TEXT("LobbyEssai"));
	PC->PlayerState = PS;
	PS->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
	UHotPointSalon* S = UHotPointSalon::De(PS);
	if (!S)
	{
		S = NewObject<UHotPointSalon>(PS, TEXT("SalonEssai"));
		S->RegisterComponent();
	}
	UGameplayStatics::DeleteGameInSlot(S->CaseSauvegarde(), 0);
	S->ServeurProfilNeuf();
	FString Raison;
	const FName Pret(TEXT("ARME_MITRAILLETTE_V")), Pansement(TEXT("SOIN_PANSEMENT")), Pince(TEXT("OUTIL_PIED_DE_BICHE"));
	TestTrue(TEXT("un nouveau joueur part avec le pistolet du kit, rien d'autre n'est offert (T102)"), S->GetChoix().Arme.IsNone() && !HotPointBoutique::Trouver(TEXT("ARME_FUSIL_PRET")));
	TestFalse(TEXT("prendre un soin qu'on n'a pas : refusé"), S->ServeurEquiper(Pansement, 1, &Raison));

	S->ServeurDefinirNiveau(false, 12);
	S->ServeurDonnerArgent(20000, 20000);
	TestTrue(TEXT("acheter une arme, la prendre"), S->ServeurAcheter(Pret, &Raison) && S->ServeurEquiper(Pret, 1, &Raison) && S->GetChoix().Arme == Pret);
	TestTrue(TEXT("la poser"), S->ServeurEquiper(Pret, -1, &Raison) && S->GetChoix().Arme.IsNone());
	for (int32 I = 0; I < 12; ++I) { S->ServeurAcheter(Pince, &Raison); }
	for (int32 I = 0; I < 2; ++I) { S->ServeurAcheter(Pansement, &Raison); }
	int32 Places = 0;
	const int32 DeBase = S->CasesSac(S->GetChoix(), &Places);
	TestTrue(FString::Printf(TEXT("le kit prend %d cases sur %d"), DeBase, Places), Places == 6 && DeBase > 0 && DeBase < Places);
	TestTrue(TEXT("le kit compte aussi l'auto-injecteur offert (sinon lancer puis sortir en fabriquerait)"), DeBase >= 3);
	int32 Pris = 0;
	while (Pris < 12 && S->ServeurEquiper(Pince, 1, &Raison)) { ++Pris; }
	TestEqual(TEXT("le sac se remplit, pas plus"), Pris, Places - DeBase);
	TestTrue(TEXT("la raison du refus est dite"), Raison.Contains(TEXT("sac plein")));
	TestTrue(TEXT("en poser un libère une place"), S->ServeurEquiper(Pince, -1, &Raison) && S->CasesSac(S->GetChoix()) == Places - 1);
	TestFalse(TEXT("en poser qu'on n'a pas pris ne donne rien"), S->GetChoix().Objets.ContainsByPredicate([&](const FHotPointStock& O) { return O.Article == Pansement; }));

	TestTrue(TEXT("poche sûre : un pansement"), S->ServeurDefinirPocheSure(Pansement, &Raison) && S->GetChoix().PocheSure == Pansement);
	TestFalse(TEXT("poche sûre : pas une arme"), S->ServeurDefinirPocheSure(Pret, &Raison));
	TestFalse(TEXT("poche sûre : pas un objet qu'on n'a pas"), S->ServeurDefinirPocheSure(TEXT("SOIN_TROUSSE"), &Raison));
	TestTrue(TEXT("la poche n'a pas changé après un refus"), S->GetChoix().PocheSure == Pansement);
	TestTrue(TEXT("un pansement de plus dans le sac : il en reste un"), S->GetChoix().Objets.Num() == 1);

	// chaque voiture de voleur a la peinture de sa photo
	for (const FHotPointArticle& A : HotPointBoutique::Articles())
	{
		if (A.Categorie == EHotPointCategorieArticle::Voiture && A.PourCamp(false))
		{
			TestTrue(FString::Printf(TEXT("peinture et photo de %s"), *A.Nom.ToString()), HotPointBoutique::PeintureVoiture(A.Objet) >= 0
				&& FPaths::FileExists(FPaths::ProjectDir() / TEXT("Data/Lobby/Voitures") / A.Objet.ToString() + TEXT(".jpg")));
		}
	}

	// un équipement préparé par camp
	const int32 ValeurVoleur = S->ValeurChoix(S->GetChoix());
	PS->ServeurDefinirEquipe(EHotPointEquipe::Police);
	S->ServeurAlignerCamp();
	TestTrue(TEXT("policier : son propre équipement, sans outil de voleur"), S->GetChoix().Objets.Num() == 0 && S->GetChoix().PocheSure.IsNone());
	TestFalse(TEXT("policier : pas de pied-de-biche"), S->ServeurEquiper(Pince, 1, &Raison));
	PS->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
	S->ServeurAlignerCamp();
	TestEqual(TEXT("de nouveau voleur : l'équipement préparé est là"), S->ValeurChoix(S->GetChoix()), ValeurVoleur);

	// relu de la sauvegarde
	TestTrue(TEXT("profil relu"), S->ServeurSauver() && S->ServeurCharger());
	TestTrue(TEXT("la poche sûre est gardée d'une partie à l'autre"), S->GetChoix().PocheSure == Pansement);
	UGameplayStatics::DeleteGameInSlot(S->CaseSauvegarde(), 0);
	return true;
}

#endif
