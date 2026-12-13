// GD §9 bis « Bonus de renfort » (fiche 02.30) : HotPoint.TR1.Renfort.* — sans carte ni image.
// Le camp qui a le moins de joueurs humains au moment du choix est RENFORT : qui le rejoint gagne +30 % d'XP et d'argent pour
// toute la partie ; le score des camps n'en profite pas ; décidé une fois (ni perdu ni gagné ensuite, même en revenant).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Core/HotPointEtatJoueur.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Progression/HotPointProgression.h"

namespace HotPointTR1RenfortEssai
{
	using namespace HotPointTR1;

	const FHotPointLigneBilan* LigneDe(const FHotPointBilanPartie& B, const APlayerState* J)
	{
		return B.Lignes.FindByPredicate([J](const FHotPointLigneBilan& L) { return L.Joueur == J; });
	}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1RenfortCamps, FHotPointTR1Test, "HotPoint.TR1.Renfort.Camps", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1RenfortCamps::RunTest(const FString&)
{
	FMonde M(TEXT("TR1_Renfort"));
	HotPointPartieDonnees::Recharger();
	UHotPointPartie* P = M.Partie();
	if (!TestNotNull(TEXT("partie"), P))
	{
		return false;
	}
	TestEqual(TEXT("bonus de la table : 30 %"), UHotPointPartie::RenfortPct(), 30);
	APlayerState* V1 = M.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));   // 0 contre 0 : rien
	TestFalse(TEXT("le 1er (0 contre 0) n'a rien"), P->EstRenfort(V1));
	TestEqual(TEXT("1 voleur, 0 policier : la police est en sous-nombre"), P->GetCampRenfort(), EHotPointEquipe::Police);
	APlayerState* V2 = M.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));   // 1 contre 0 : rien
	APlayerState* F1 = M.Joueur(EHotPointEquipe::Police, TEXT("Policier1")); // 0 contre 2 : RENFORT
	APlayerState* F2 = M.Joueur(EHotPointEquipe::Police, TEXT("Policier2")); // 1 contre 2 : RENFORT
	APlayerState* F3 = M.Joueur(EHotPointEquipe::Police, TEXT("Policier3")); // 2 contre 2 : rien (égalité)
	APlayerState* V3 = M.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur3"));   // 2 contre 3 : RENFORT
	TestFalse(TEXT("le voleur qui rejoint le plus gros camp n'a rien"), P->EstRenfort(V2));
	TestTrue(TEXT("le policier en face de 2 voleurs : RENFORT"), P->EstRenfort(F1));
	TestTrue(TEXT("le 2e policier, encore en sous-nombre : RENFORT"), P->EstRenfort(F2));
	TestFalse(TEXT("à égalité : rien"), P->EstRenfort(F3));
	TestTrue(TEXT("le voleur qui rejoint 2 contre 3 : RENFORT"), P->EstRenfort(V3));
	TestEqual(TEXT("3 contre 3 : aucun camp marqué"), P->GetCampRenfort(), EHotPointEquipe::Aucune);
	// abus : un policier change de camp après coup ; le renfort ne bouge plus pour personne
	P->ServeurDefinirCamp(F3, EHotPointEquipe::Bandit);
	TestFalse(TEXT("décidé une fois : changer de camp ne le donne pas"), P->EstRenfort(F3));
	TestTrue(TEXT("… ni ne le retire aux autres"), P->EstRenfort(F1) && P->EstRenfort(F2));
	// le canal privé porte le bonus (ce que voit son écran)
	// le « voleur » par défaut d'un joueur qui arrive n'est pas un choix : rien de décidé tant que le jeu ne lui donne pas son camp
	APlayerController* PCA = M.Monde->SpawnActor<APlayerController>();
	AHotPointEtatJoueur* EA = M.Monde->SpawnActor<AHotPointEtatJoueur>();
	EA->SetOwner(PCA);
	EA->SetPlayerName(TEXT("Arrivant"));
	PCA->PlayerState = EA;
	P->ServeurInscrire(PCA);
	P->Tick(0.1f); // le serveur, à chaque image (partie pas encore lancée)
	const AHotPointPartieJoueur* CA = P->GetCanal(EA);
	TestTrue(TEXT("arrivé, voleur par défaut : rien de décidé (0 %)"), !P->EstRenfort(EA) && (!CA || CA->GetRenfortPct() == 0));
	EA->ServeurDefinirEquipe(EHotPointEquipe::Police); // son vrai choix : la police, 2 contre 4 voleurs (F3 est passé voleur)
	P->Tick(0.1f); // le serveur, à chaque image (partie pas encore lancée)
	TestTrue(TEXT("au vrai choix (police, 2 contre 4) : RENFORT"), P->EstRenfort(EA));
	const AHotPointPartieJoueur* C1 = P->GetCanal(F1);
	const AHotPointPartieJoueur* C2 = P->GetCanal(V2);
	TestTrue(TEXT("son canal : 30 %"), C1 && C1->GetRenfortPct() == 30);
	TestTrue(TEXT("sans renfort : 0"), C2 && C2->GetRenfortPct() == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1RenfortBilan, FHotPointTR1Test, "HotPoint.TR1.Renfort.Bilan", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1RenfortBilan::RunTest(const FString&)
{
	FMonde M(TEXT("TR1_RenfortBilan"));
	HotPointPartieDonnees::Recharger();
	HotPointProgression::Recharger();
	UHotPointPartie* P = M.Partie();
	UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(M.Monde);
	UHotPointProgressionPartie* X = UHotPointProgressionPartie::Get(M.Monde);
	if (!TestTrue(TEXT("partie, compteur, progression"), P && K && X))
	{
		return false;
	}
	APlayerState* V1 = M.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* V2 = M.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));
	APlayerState* F1 = M.Joueur(EHotPointEquipe::Police, TEXT("Policier1")); // RENFORT
	P->ServeurAllerA(600.f);
	K->ServeurAjouterExtraction(V1, 1000);
	K->ServeurAjouterExtraction(V2, 1000);
	P->ServeurAllerA(2700.f); // 45:00 : bilan, puis les feuilles
	if (!TestTrue(TEXT("bilan fait"), K->ABilan()))
	{
		return false;
	}
	const FHotPointBilanPartie& B = K->GetBilan();
	TestEqual(TEXT("le score des camps n'a pas de renfort (2 000 $ extraits)"), B.DollarsVoleurs, 2000);
	const FHotPointLigneBilan* L1 = LigneDe(B, V1);
	const FHotPointLigneBilan* LF = LigneDe(B, F1);
	TestTrue(TEXT("voleur sans renfort : gagne ses 1 000 $"), L1 && !L1->bRenfort && L1->DollarsGagnes == 1000);
	TestTrue(TEXT("policier renfort : marqué, 30 %"), LF && LF->bRenfort && LF->RenfortPct == 30);
	// l'argent du policier : ce qu'il a saisi (0 ici) + 30 % ; l'XP : +30 % sous le plafond des bonus
	const FHotPointXpPartie* FF = X->GetFeuille(F1);
	const FHotPointXpPartie* FV = X->GetFeuille(V1);
	TestTrue(TEXT("feuilles"), FF && FV);
	if (FF && FV)
	{
		TestEqual(TEXT("policier perdant, renfort : +30 %"), FF->BonusPct, 30);
		TestEqual(TEXT("voleur gagnant sans renfort : +20 %"), FV->BonusPct, 20);
	}
	return true;
}

} // namespace HotPointTR1RenfortEssai

#endif
