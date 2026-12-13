// Essais de la mise en place et des 3 plus recherchés (atelier B, lot 01 n° 12) : HotPoint.TR1.Recherches.*  — sans carte ni image.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/Controller.h"
#include "GameFramework/PlayerState.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointRecherchesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"

namespace HotPointTR1RecherchesEssai
{

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1RecherchesClassement, FHotPointTR1Test, "HotPoint.TR1.Recherches.Classement", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1RecherchesClassement::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointRecherchesPartie* Rq = UHotPointRecherchesPartie::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && Rq))
	{
		return false;
	}
	// les primes du profil (lot 06), posées par le crochet ; retiré à la fin de l'essai
	TMap<FString, int32> Primes = { { TEXT("Alpha"), 4000 }, { TEXT("Bravo"), 250 }, { TEXT("Charlie"), 5000 }, { TEXT("Delta"), 0 },
		{ TEXT("Echo"), 1000 }, { TEXT("Foxtrot"), 1000 }, { TEXT("Policier"), 9000 }, { TEXT("Golf"), 9999 } };
	TFunction<int32(const APlayerState*)>& Crochet = UHotPointRecherchesPartie::FournisseurPrime();
	const TFunction<int32(const APlayerState*)> Avant = Crochet;
	Crochet = [&Primes](const APlayerState* J)
	{
		const int32* X = J ? Primes.Find(J->GetPlayerName()) : nullptr;
		return X ? *X : 0;
	};
	APlayerState* Alpha = W.Joueur(EHotPointEquipe::Bandit, TEXT("Alpha"));
	APlayerState* Bravo = W.Joueur(EHotPointEquipe::Bandit, TEXT("Bravo"));
	APlayerState* Charlie = W.Joueur(EHotPointEquipe::Bandit, TEXT("Charlie"));
	APlayerState* Delta = W.Joueur(EHotPointEquipe::Bandit, TEXT("Delta"));
	APlayerState* Echo = W.Joueur(EHotPointEquipe::Bandit, TEXT("Echo"));
	APlayerState* Foxtrot = W.Joueur(EHotPointEquipe::Bandit, TEXT("Foxtrot"));
	APlayerState* Policier = W.Joueur(EHotPointEquipe::Police, TEXT("Policier"));
	int32 Publiees = 0;
	P->OnRecherches.AddLambda([&Publiees](const TArray<FHotPointRecherche>&) { ++Publiees; });

	P->ServeurAllerA(-10.f);
	TestTrue(TEXT("mise en place : gel (personne ne bouge ni ne tire)"), P->EstGele());
	const TArray<FHotPointRecherche>& L = Rq->GetListe();
	TestEqual(TEXT("3 plus recherchés classés"), L.Num(), 3);
	TestTrue(TEXT("n°1 : la plus forte prime (Charlie, 5 000 $)"), L.Num() == 3 && L[0].Joueur == Charlie && L[0].Rang == 1 && L[0].Prime == 5000);
	TestTrue(TEXT("n°2 : Alpha (4 000 $)"), L.Num() == 3 && L[1].Joueur == Alpha && L[1].Rang == 2);
	TestTrue(TEXT("n°3 : Echo, à égalité avec Foxtrot mais inscrit avant"), L.Num() == 3 && L[2].Joueur == Echo && L[2].Rang == 3);
	TestEqual(TEXT("rang de Charlie"), Rq->GetRang(Charlie), 1);
	TestEqual(TEXT("Foxtrot pas classé"), Rq->GetRang(Foxtrot), 0);
	TestEqual(TEXT("Bravo pas classé"), Rq->GetRang(Bravo), 0);
	TestEqual(TEXT("prime nulle jamais classée (Delta)"), Rq->GetRang(Delta), 0);
	TestEqual(TEXT("un policier n'est jamais classé"), Rq->GetRang(Policier), 0);
	TestEqual(TEXT("prime du n°1 majorée ×1,5"), Rq->GetMajoration(Charlie), 1.5f);
	TestEqual(TEXT("prime du n°2 majorée ×1,25"), Rq->GetMajoration(Alpha), 1.25f);
	TestEqual(TEXT("pas classé : ×1"), Rq->GetMajoration(Bravo), 1.f);
	TestEqual(TEXT("liste envoyée aux deux camps (état public)"), P->GetRecherches().Num(), 3);
	TestTrue(TEXT("… et annoncée"), Publiees >= 1);
	TestTrue(TEXT("annonce RECHERCHES dite à tous"), P->GetAnnoncesDites().ContainsByPredicate([](const UHotPointPartie::FAnnonceDite& A) { return A.Cle == FName(TEXT("RECHERCHES")); }));

	W.Passer(11.f);
	TestFalse(TEXT("0:00 passé : plus de gel"), P->EstGele());
	TestTrue(TEXT("… la partie est jouée"), P->EstJouee());

	// un recherché qui se déconnecte et revient garde son rang ; un voleur arrivé ensuite n'est pas classé
	AController* Controleur = Cast<AController>(Charlie->GetOwner());
	P->ServeurDepart(Controleur);
	Charlie->Destroy();
	if (Controleur)
	{
		Controleur->Destroy();
	}
	W.Passer(10.f);
	APlayerState* CharlieRevenu = W.Joueur(EHotPointEquipe::Aucune, TEXT("Charlie"));
	TestEqual(TEXT("revenu : il garde son rang n°1"), Rq->GetRang(CharlieRevenu), 1);
	APlayerState* Golf = W.Joueur(EHotPointEquipe::Bandit, TEXT("Golf"));
	TestEqual(TEXT("arrivé après la mise en place : pas classé, même avec la plus forte prime"), Rq->GetRang(Golf), 0);
	Crochet = Avant;
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1RecherchesSansCrochet, FHotPointTR1Test, "HotPoint.TR1.Recherches.SansCrochet", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1RecherchesSansCrochet::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointRecherchesPartie* Rq = UHotPointRecherchesPartie::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && Rq))
	{
		return false;
	}
	TFunction<int32(const APlayerState*)>& Crochet = UHotPointRecherchesPartie::FournisseurPrime();
	const TFunction<int32(const APlayerState*)> Avant = Crochet;
	Crochet = nullptr;
	W.Joueur(EHotPointEquipe::Bandit, TEXT("Alpha"));
	W.Joueur(EHotPointEquipe::Police, TEXT("Policier"));
	P->ServeurAllerA(-10.f);
	TestEqual(TEXT("sans profil (aucune prime) : personne n'est classé"), Rq->GetListe().Num(), 0);
	TestFalse(TEXT("… et rien n'est annoncé"), P->GetAnnoncesDites().ContainsByPredicate([](const UHotPointPartie::FAnnonceDite& A) { return A.Cle == FName(TEXT("RECHERCHES")); }));
	Crochet = Avant;
	return true;
}

} // namespace HotPointTR1RecherchesEssai

#endif
