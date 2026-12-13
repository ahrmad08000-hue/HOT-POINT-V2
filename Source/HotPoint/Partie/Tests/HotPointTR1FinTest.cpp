// Essais de l'éliminé et de la fin de partie (atelier B, lot 01 n° 10 et 9) : HotPoint.TR1.Fin.*  — sans carte ni image.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Partie/HotPointFinPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"

namespace HotPointTR1FinEssai
{

void EliminerFin(UHotPointViesPartie* V, APlayerState* J)
{
	for (int32 I = 0; I < 4; ++I)
	{
		V->ServeurSignalerMort(J, EHotPointCauseVie::Agonie);
		V->ServeurRetourEnJeu(J);
	}
	// GD §9 bis : un voleur sans vie attend d'abord une réanimation ; l'essai le veut éliminé (40:00 ou plus personne pour payer)
	V->ServeurEliminerAttentes(TEXT("essai"));
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1FinElimine, FHotPointTR1Test, "HotPoint.TR1.Fin.Elimine", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1FinElimine::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	UHotPointFinPartie* F = UHotPointFinPartie::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && V && F))
	{
		return false;
	}
	APlayerState* V1 = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* V2 = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));
	APlayerState* V3 = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur3"));
	APlayerState* F1 = W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	int32 Salon = 0;
	F->OnRetourSalon.AddLambda([&Salon](APlayerState*) { ++Salon; });
	P->ServeurAllerA(600.f);

	TestFalse(TEXT("un joueur en jeu ne choisit pas « regarder »"), F->ServeurApresElimination(V2, true));
	EliminerFin(V, V1);
	TestTrue(TEXT("éliminé : il choisit de regarder son camp"), F->ServeurApresElimination(V1, true));
	TestTrue(TEXT("il regarde un voleur en jeu"), F->GetCible(V1) == V2);
	const AHotPointPartieJoueur* C = P->GetCanal(V1);
	TestTrue(TEXT("… et sa machine le sait (canal privé)"), C && C->GetCibleSpectateur() == V2);
	TestFalse(TEXT("tricheur : regarder un policier est refusé"), F->ServeurRegarder(V1, F1));
	TestTrue(TEXT("… il regarde toujours son camp"), F->GetCible(V1) == V2);
	TestTrue(TEXT("regarder un autre voleur en jeu"), F->ServeurRegarder(V1, V3));
	EliminerFin(V, V3);
	TestTrue(TEXT("celui qu'il regardait est éliminé : il passe au suivant de son camp"), F->GetCible(V1) == V2);
	V->ServeurSignalerParti(V2);
	TestTrue(TEXT("plus aucun voleur en jeu : il ne regarde personne"), F->GetCible(V1) == nullptr);
	TestTrue(TEXT("l'autre éliminé choisit le salon"), F->ServeurApresElimination(V3, false));
	TestEqual(TEXT("retour au salon annoncé au mode de jeu"), Salon, 1);
	TestFalse(TEXT("un non-spectateur ne peut rien regarder"), F->ServeurRegarder(V3, V1));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1FinNonSortis, FHotPointTR1Test, "HotPoint.TR1.Fin.NonSortis", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1FinNonSortis::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	UHotPointFinPartie* F = UHotPointFinPartie::Get(W.Monde);
	APlayerState* Libre = W.Joueur(EHotPointEquipe::Bandit, TEXT("Libre"));
	APlayerState* Parti = W.Joueur(EHotPointEquipe::Bandit, TEXT("Parti"));
	APlayerState* Elimine = W.Joueur(EHotPointEquipe::Bandit, TEXT("Elimine"));
	APlayerState* Mort = W.Joueur(EHotPointEquipe::Bandit, TEXT("EnAttente"));
	W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	TArray<APlayerState*> Recus;
	int32 Appels = 0;
	F->OnVoleursNonSortis.AddLambda([&](const TArray<APlayerState*>& L) { Recus = L; ++Appels; });
	P->ServeurAllerA(2200.f);
	V->ServeurSignalerParti(Parti);
	EliminerFin(V, Elimine);
	V->ServeurSignalerMort(Mort, EHotPointCauseVie::Agonie); // en attente de réapparition à 45:00 : encore dans la partie
	P->ServeurAllerA(2700.f);
	TestEqual(TEXT("une seule liste, juste avant le bilan"), Appels, 1);
	TestEqual(TEXT("deux voleurs pas sortis"), Recus.Num(), 2);
	TestTrue(TEXT("le libre et celui qui attendait sa réapparition"), Recus.Contains(Libre) && Recus.Contains(Mort));
	TestFalse(TEXT("pas le parti avec le convoi"), Recus.Contains(Parti));
	TestFalse(TEXT("pas l'éliminé (il a déjà tout perdu à chaque vie)"), Recus.Contains(Elimine));
	return true;
}

} // namespace HotPointTR1FinEssai

#endif
