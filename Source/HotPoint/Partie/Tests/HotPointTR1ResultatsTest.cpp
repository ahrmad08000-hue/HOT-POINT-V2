// Essais des résultats envoyés à la fermeture et du serveur remis à neuf (atelier B, lot 01 n° 16) : HotPoint.TR1.Resultats.*
// — sans carte ni image.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/Controller.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointResultatsPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"

namespace HotPointTR1ResultatsEssai
{

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ResultatsPartie, FHotPointTR1Test, "HotPoint.TR1.Resultats.Partie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ResultatsPartie::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(W.Monde);
	UHotPointResultatsPartie* Rs = UHotPointResultatsPartie::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && V && D && Rs))
	{
		return false;
	}
	const FString Dossier = FPaths::ProjectSavedDir() / TEXT("HotPoint") / TEXT("Resultats_Essais");
	Rs->DefinirDossier(Dossier);
	APlayerState* Voleur = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* Partant = W.Joueur(EHotPointEquipe::Bandit, TEXT("Partant"));
	W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	int32 Envois = 0;
	FHotPointResultatsPartie Recu;
	Rs->OnResultats.AddLambda([&Envois, &Recu](const FHotPointResultatsPartie& R) { ++Envois; Recu = R; });

	P->ServeurAllerA(600.f);
	V->ServeurSignalerMort(Voleur, EHotPointCauseVie::Agonie);
	V->ServeurRetourEnJeu(Voleur);
	// « Partant » quitte et ne revient pas : partie quittée à 120 s
	AController* Controleur = Cast<AController>(Partant->GetOwner());
	P->ServeurDepart(Controleur);
	Partant->Destroy();
	if (Controleur)
	{
		Controleur->Destroy();
	}
	W.Passer(121.f);
	TestEqual(TEXT("rien n'est envoyé avant la fermeture"), Envois, 0);

	P->ServeurAllerA(2770.f); // bilan à 45:00, fermeture à 46:00
	TestEqual(TEXT("fermeture : les résultats partent une seule fois"), Envois, 1);
	TestEqual(TEXT("… une ligne par joueur, le joueur parti compris"), Recu.Joueurs.Num(), 3);
	const FHotPointResultatJoueur* LeVoleur = Recu.Joueurs.FindByPredicate([](const FHotPointResultatJoueur& J) { return J.Nom == TEXT("Voleur1"); });
	const FHotPointResultatJoueur* LePartant = Recu.Joueurs.FindByPredicate([](const FHotPointResultatJoueur& J) { return J.Nom == TEXT("Partant"); });
	TestTrue(TEXT("… le voleur : une vie perdue, pas parti"), LeVoleur && LeVoleur->ViesPerdues == 1 && !LeVoleur->bPartieQuittee);
	TestTrue(TEXT("… le joueur parti : « partie quittée », sans bonus de victoire"), LePartant && LePartant->bPartieQuittee && !LePartant->bGagnant);
	const FString Fichier = Rs->GetDernierFichier();
	FString Texte;
	TestTrue(TEXT("écrit en local (L35)"), !Fichier.IsEmpty() && FFileHelper::LoadFileToString(Texte, *Fichier));
	TestTrue(TEXT("… et le fichier dit la partie quittée"), Texte.Contains(TEXT("\"Partant\"")) && Texte.Contains(TEXT("\"partie_quittee\": true")));
	if (!Fichier.IsEmpty())
	{
		IFileManager::Get().Delete(*Fichier);
	}

	// le serveur remis à neuf : une seconde partie repart de zéro
	P->ServeurAllerA(600.f);
	TestTrue(TEXT("seconde partie jouée"), P->EstJouee());
	TestEqual(TEXT("… les vies reviennent (4)"), V->GetVies(Voleur), 4);
	TestEqual(TEXT("… aucun absent"), D->NbAbsents(EHotPointEquipe::Bandit), 0);
	TestEqual(TEXT("… compteur à zéro"), P->GetCompteur().DollarsVoleurs + P->GetCompteur().DollarsPolice, 0);
	P->ServeurAllerA(2770.f);
	TestEqual(TEXT("… et ses résultats partent aussi, une fois"), Envois, 2);
	TestEqual(TEXT("… sans le joueur parti de la partie d'avant"), Recu.Joueurs.Num(), 2);
	if (!Rs->GetDernierFichier().IsEmpty())
	{
		IFileManager::Get().Delete(*Rs->GetDernierFichier());
	}
	IFileManager::Get().DeleteDirectory(*Dossier, false, true);
	return true;
}

} // namespace HotPointTR1ResultatsEssai

#endif
