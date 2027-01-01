// Essais de la présence des joueurs (atelier B, lot 01 n° 13 et 15) : HotPoint.TR1.Presence.*  — sans carte ni image.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointPresencePartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Progression/HotPointProgression.h"

namespace HotPointTR1PresenceEssai
{

int32 RecuPresence(UHotPointPartie* P, APlayerState* PS, FName Cle)
{
	int32 N = 0;
	if (const AHotPointPartieJoueur* C = P->GetCanal(PS))
	{
		for (const FHotPointAnnonce& A : C->GetRecues()) { N += A.Cle == Cle ? 1 : 0; }
	}
	return N;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PresenceArrivee, FHotPointTR1Test, "HotPoint.TR1.Presence.Arrivee", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PresenceArrivee::RunTest(const FString&)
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
	TArray<FString> Refus;
	Pr->OnArriveeRefusee.AddLambda([&Refus](APlayerState*, const FString& R) { Refus.Add(R); });
	int32 Reprises = 0;
	Pr->OnPlaceReprise.AddLambda([&Reprises](APlayerState*) { ++Reprises; });
	for (int32 I = 1; I <= 3; ++I)
	{
		W.Joueur(EHotPointEquipe::Bandit, *FString::Printf(TEXT("Voleur%d"), I));
	}
	P->ServeurAllerA(600.f); // 10:00
	TestTrue(TEXT("10:00 : un voleur peut encore arriver"), Pr->PeutArriver(EHotPointEquipe::Bandit));
	APlayerState* Quatrieme = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur4"));
	W.Passer(0.5f);
	TestTrue(TEXT("le 4e voleur arrive (4 vies, en jeu)"), V->EstEnJeu(Quatrieme) && V->GetVies(Quatrieme) == 4);
	TestFalse(TEXT("plus de place pour un 5e voleur"), Pr->PeutArriver(EHotPointEquipe::Bandit));
	APlayerState* Cinquieme = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur5"));
	W.Passer(0.5f);
	TestFalse(TEXT("le 5e voleur est refusé"), V->EstEnJeu(Cinquieme));
	TestEqual(TEXT("un refus annoncé (camp plein)"), Refus.Num(), 1);
	// un policier prend une place prévue pour l'IA, aucun agent simulé ici
	APlayerState* Flic = W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	W.Passer(0.5f);
	TestEqual(TEXT("le policier arrivé prend une place d'IA (lot 03 prévenu)"), Reprises, 1);
	TestEqual(TEXT("seul le policier présent est compté"), (int32)P->GetCompteur().PoliceDebout, 1);
	TestTrue(TEXT("le policier est en jeu"), V->EstEnJeu(Flic));
	// après 15:00 : plus personne
	P->ServeurAllerA(901.f);
	TestFalse(TEXT("15:01 : plus d'arrivée"), Pr->PeutArriver(EHotPointEquipe::Police));
	APlayerState* Tard = W.Joueur(EHotPointEquipe::Police, TEXT("PolicierTard"));
	W.Passer(0.5f);
	TestFalse(TEXT("arrivé à 15:01 : refusé"), V->EstEnJeu(Tard));
	TestEqual(TEXT("deux refus en tout"), Refus.Num(), 2);
	// un camp redonné en cours de partie à un joueur déjà là ne le renvoie pas
	P->ServeurDefinirCamp(Flic, EHotPointEquipe::Police);
	W.Passer(0.5f);
	TestTrue(TEXT("camp redonné à 15:02 : toujours en jeu"), V->EstEnJeu(Flic));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PresenceInactif, FHotPointTR1Test, "HotPoint.TR1.Presence.Inactif", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PresenceInactif::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	UHotPointPresencePartie* Pr = UHotPointPresencePartie::Get(W.Monde);
	UHotPointProgressionPartie* X = UHotPointProgressionPartie::Get(W.Monde);
	APlayerState* Actif = W.Joueur(EHotPointEquipe::Bandit, TEXT("Actif"));
	APlayerState* Absent = W.Joueur(EHotPointEquipe::Police, TEXT("Absent"));
	APlayerState* SansPont = W.Joueur(EHotPointEquipe::Bandit, TEXT("SansPont"));
	TArray<TPair<APlayerState*, EHotPointRemplacant>> Places;
	V->OnPlaceRendueIA.AddLambda([&](APlayerState* J, EHotPointRemplacant R) { Places.Add({ J, R }); });
	int32 Retires = 0;
	Pr->OnRetireInactif.AddLambda([&](APlayerState*) { ++Retires; });

	P->ServeurAllerA(0.f);
	TestEqual(TEXT("sans pont branché (aucune intention reçue) : jamais retiré"), Pr->InactifDepuisS(Absent), 0.f);
	Pr->ServeurSignalerIntention(Absent); // son pont est branché : il est surveillé à partir d'ici
	// l'actif bouge chaque seconde ; l'absent ne fait rien
	auto Attendre = [&](float Secondes)
	{
		for (float T = 0.f; T < Secondes - 1e-3f; T += 0.5f)
		{
			W.Passer(FMath::Min(0.5f, Secondes - T));
			Pr->ServeurSignalerIntention(Actif);
		}
	};
	Attendre(89.f);
	TestEqual(TEXT("89 s : pas d'avertissement"), RecuPresence(P, Absent, TEXT("INACTIF")), 0);
	Attendre(1.5f);
	TestEqual(TEXT("90 s sans rien : avertissement au joueur seul"), RecuPresence(P, Absent, TEXT("INACTIF")), 1);
	TestEqual(TEXT("… pas à l'actif"), RecuPresence(P, Actif, TEXT("INACTIF")), 0);
	// il revient : tout repart de zéro
	Pr->ServeurSignalerIntention(Absent);
	Attendre(100.f);
	TestTrue(TEXT("revenu : toujours en jeu 100 s plus tard"), V->EstEnJeu(Absent));
	TestEqual(TEXT("… et averti une 2e fois après 90 s"), RecuPresence(P, Absent, TEXT("INACTIF")), 2);
	Attendre(81.f);
	TestFalse(TEXT("180 s sans rien : retiré"), V->EstEnJeu(Absent));
	TestEqual(TEXT("retrait annoncé au mode de jeu"), Retires, 1);
	TestTrue(TEXT("l'actif n'est jamais retiré"), V->EstEnJeu(Actif));
	TestTrue(TEXT("un joueur dont le pont n'envoie rien n'est jamais retiré (sécurité d'intégration)"), V->EstEnJeu(SansPont));
	Attendre(91.f);
	TestTrue(TEXT("sa place de policier passe à l'IA 90 s plus tard"), Places.Num() == 1 && Places[0].Key == Absent);
	// pas d'XP de temps pour le retiré
	P->ServeurAllerA(1800.f);
	const FHotPointXpPartie* F = X ? X->GetFeuille(Absent) : nullptr;
	TestTrue(TEXT("retiré : aucune XP de temps (L11)"), F && F->XpTotale == 0);
	return true;
}

} // namespace HotPointTR1PresenceEssai

#endif
