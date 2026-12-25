// Essais du tronc commun de l'extraction (atelier B, chose 14 ; page 96 « Commun aux trois », fiche 01 B6, L31) :
// HotPoint.TR1.Extraction.*  — sans carte ni image (positions, forces et butin donnés par les crochets).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/BoxComponent.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/PlayerState.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"

namespace HotPointTR1ExtractionEssai
{

using FExtr = UHotPointExtractionPartie;

/** Un banc : un monde, deux points, des voleurs placés à la main, un butin connu de chacun ; les crochets sont remis à la fin */
struct FBancExtraction
{
	HotPointTR1::FMonde W;
	UHotPointPartie* P = nullptr;
	UHotPointViesPartie* V = nullptr;
	UHotPointCompteurPartie* K = nullptr;
	UHotPointExtractionPartie* X = nullptr;
	TMap<FString, FVector> Positions;
	TMap<FString, int32> Groupes;
	TMap<FString, int32> Butins;
	TMap<FString, bool> Bonus;
	TArray<FHotPointForceExtraction> Forces;
	bool bVue = true;
	FExtr::FCrochets Avant;

	FBancExtraction()
	{
		HotPointPartieDonnees::Recharger();
		P = W.Partie();
		V = UHotPointViesPartie::Get(W.Monde);
		K = UHotPointCompteurPartie::Get(W.Monde);
		X = UHotPointExtractionPartie::Get(W.Monde);
		Avant = FExtr::Crochets();
		FExtr::FCrochets& C = FExtr::Crochets();
		C.Position = [this](const APlayerState* J) -> TOptional<FVector>
		{
			const FVector* Pos = J ? Positions.Find(J->GetPlayerName()) : nullptr;
			return Pos ? TOptional<FVector>(*Pos) : TOptional<FVector>();
		};
		C.Forces = [this]() { return Forces; };
		C.Vue = [this](const FVector&, const FVector&) { return bVue; };
		C.Groupe = [this](const APlayerState* J) { const int32* G = J ? Groupes.Find(J->GetPlayerName()) : nullptr; return G ? *G : 0; };
		C.Extraire = [this](APlayerState* J, bool bBonus)
		{
			const FString Nom = J->GetPlayerName();
			Bonus.Add(Nom, bBonus);
			const int32 B = Butins.FindRef(Nom);
			Butins.Add(Nom, 0); // le sac est vidé
			return bBonus ? B * 125 / 100 : B;
		};
		if (X)
		{
			X->ServeurDefinirPoints({ { TEXT("PORT"), FVector::ZeroVector }, { TEXT("PLAGE"), FVector(100000.0, 0.0, 0.0) } });
		}
	}

	~FBancExtraction()
	{
		FExtr::Crochets() = Avant;
	}

	bool Pret() const { return P && V && K && X; }

	APlayerState* Voleur(const TCHAR* Nom, int32 Groupe, int32 Butin)
	{
		Groupes.Add(Nom, Groupe);
		Butins.Add(Nom, Butin);
		return W.Joueur(EHotPointEquipe::Bandit, Nom);
	}
};

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ExtractionCercle, FHotPointTR1Test, "HotPoint.TR1.Extraction.Cercle", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ExtractionCercle::RunTest(const FString&)
{
	FBancExtraction B;
	if (!TestTrue(TEXT("services"), B.Pret()))
	{
		return false;
	}
	APlayerState* V1 = B.Voleur(TEXT("Voleur1"), 1, 1000);
	APlayerState* V2 = B.Voleur(TEXT("Voleur2"), 1, 500);
	APlayerState* V3 = B.Voleur(TEXT("Voleur3"), 2, 700);
	B.W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	int32 Lancees = 0;
	B.X->OnLancee.AddLambda([&Lancees](int32, int32) { ++Lancees; });
	TArray<FString> Deposes;
	B.X->OnDepose.AddLambda([&Deposes](APlayerState* J, int32, int32) { Deposes.Add(J->GetPlayerName()); });
	B.P->ServeurAllerA(600.f);

	B.Positions.Add(TEXT("Voleur1"), FVector(0.0, 0.0, 90.0));
	B.W.Passer(5.f);
	TestTrue(TEXT("point fermé : rien ne se lance"), B.X->GetFait(0, 1) < 0.f && Lancees == 0);

	B.X->ServeurOuvrir(0, FExtr::TousLesGroupes, 2700.f);
	B.W.Passer(10.f);
	TestTrue(FString::Printf(TEXT("point ouvert : le compteur du groupe avance (%.2f s sur 10)"), B.X->GetFait(0, 1)), FMath::IsNearlyEqual(B.X->GetFait(0, 1), 10.f, 0.3f));
	TestEqual(TEXT("… lancé une fois"), Lancees, 1);
	B.Positions.Add(TEXT("Voleur2"), FVector(300.0, 0.0, 90.0)); // son coéquipier entre à 3 m
	B.Positions.Add(TEXT("Voleur3"), FVector(0.0, 200.0, 90.0)); // un autre groupe, même point
	B.W.Passer(20.5f);
	TestTrue(TEXT("30 s : les deux membres du groupe présents déposent ensemble"), Deposes.Contains(TEXT("Voleur1")) && Deposes.Contains(TEXT("Voleur2")));
	TestFalse(TEXT("… l'autre groupe, arrivé plus tard, n'a pas fini"), Deposes.Contains(TEXT("Voleur3")));
	TestEqual(TEXT("… butin compté pour les voleurs (1 000 + 500 $)"), B.K->GetCompteur().DollarsVoleurs, 1500);
	TestFalse(TEXT("… sans le +25 % (avant 40:00)"), B.Bonus.FindRef(TEXT("Voleur1")));
	const AHotPointPartieJoueur* Canal = B.P->GetCanal(V1);
	TestTrue(TEXT("… sa barre dit « fini, Partir possible »"), Canal && Canal->GetExtraction().bPeutPartir);
	TestTrue(TEXT("… ils restent en jeu (déposer, c'est continuer)"), B.V->EstEnJeu(V1) && B.V->EstEnJeu(V2));

	// le groupe fini qui reste dans le cercle ne relance pas
	B.W.Passer(5.f);
	TestTrue(TEXT("le groupe fini, resté dans le cercle, ne relance pas de compteur"), B.X->GetFait(0, 1) < 0.f);

	// remise à zéro : plus personne dans le cercle depuis 3 s
	const float Fait3 = B.X->GetFait(0, 2);
	TestTrue(FString::Printf(TEXT("l'autre groupe compte de son côté (%.1f s)"), Fait3), Fait3 > 20.f);
	B.Positions.Add(TEXT("Voleur3"), FVector(5000.0, 0.0, 90.0));
	B.W.Passer(2.f);
	TestTrue(TEXT("sorti du cercle depuis 2 s : le compteur attend"), FMath::IsNearlyEqual(B.X->GetFait(0, 2), Fait3, 0.01f));
	B.W.Passer(2.f);
	TestTrue(TEXT("sorti depuis plus de 3 s : remis à zéro"), B.X->GetFait(0, 2) < 0.f);
	TestFalse(TEXT("… et rien de déposé"), Deposes.Contains(TEXT("Voleur3")));

	// menotté (ou à terre) dans le cercle : rien ne se lance ; libéré, son compteur part
	FString Pris = TEXT("Voleur3");
	FExtr::Crochets().Neutralise = [&Pris](const APlayerState* J) { return J && J->GetPlayerName() == Pris; };
	B.Positions.Add(TEXT("Voleur3"), FVector(0.0, 200.0, 90.0));
	B.W.Passer(35.f);
	TestTrue(TEXT("menotté dans le cercle : ni compteur, ni butin sauvé"), B.X->GetFait(0, 2) < 0.f && !Deposes.Contains(TEXT("Voleur3")));
	Pris.Empty();
	B.W.Passer(5.f);
	TestTrue(TEXT("… libéré par un allié : son compteur part"), B.X->GetFait(0, 2) > 3.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ExtractionPause, FHotPointTR1Test, "HotPoint.TR1.Extraction.Pause", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ExtractionPause::RunTest(const FString&)
{
	FBancExtraction B;
	if (!TestTrue(TEXT("services"), B.Pret()))
	{
		return false;
	}
	B.Voleur(TEXT("Voleur1"), 1, 1000);
	B.W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	B.P->ServeurAllerA(600.f);
	B.X->ServeurOuvrir(0, FExtr::TousLesGroupes, 2700.f);
	B.Positions.Add(TEXT("Voleur1"), FVector(0.0, 0.0, 90.0));
	B.Forces = { { FVector(2000.0, 0.0, 170.0), true } };
	B.W.Passer(5.f);
	TestTrue(TEXT("une force debout à 20 m qui voit le cercle : en pause"), B.X->EstEnPause(0, 1) && FMath::IsNearlyEqual(B.X->GetFait(0, 1), 0.f, 0.01f));
	B.Forces[0].bDebout = false;
	B.W.Passer(5.f);
	TestTrue(FString::Printf(TEXT("la même, à terre : le compteur repart (%.2f s)"), B.X->GetFait(0, 1)), !B.X->EstEnPause(0, 1) && FMath::IsNearlyEqual(B.X->GetFait(0, 1), 5.f, 0.3f));
	B.Forces = { { FVector(4000.0, 0.0, 170.0), true } };
	B.W.Passer(5.f);
	TestTrue(TEXT("debout mais à 40 m : pas de pause"), FMath::IsNearlyEqual(B.X->GetFait(0, 1), 10.f, 0.3f));
	B.Forces = { { FVector(2000.0, 0.0, 170.0), true } };
	B.bVue = false;
	B.W.Passer(5.f);
	TestTrue(TEXT("debout à 20 m mais derrière un mur : pas de pause"), FMath::IsNearlyEqual(B.X->GetFait(0, 1), 15.f, 0.3f));
	B.bVue = true;
	B.W.Passer(5.f);
	TestTrue(TEXT("il voit de nouveau : en pause, rien ne s'ajoute"), B.X->EstEnPause(0, 1) && FMath::IsNearlyEqual(B.X->GetFait(0, 1), 15.f, 0.3f));
	const AHotPointPartieJoueur* Canal = B.P->GetCanal(B.P->GetJoueurs()[0]);
	TestTrue(TEXT("… sa barre dit « Pause : police en vue »"), Canal && Canal->GetExtraction().bPause);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ExtractionPartir, FHotPointTR1Test, "HotPoint.TR1.Extraction.Partir", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ExtractionPartir::RunTest(const FString&)
{
	FBancExtraction B;
	if (!TestTrue(TEXT("services"), B.Pret()))
	{
		return false;
	}
	APlayerState* Tot = B.Voleur(TEXT("Tot"), 1, 1000);
	APlayerState* Apres = B.Voleur(TEXT("Apres"), 2, 1000);
	APlayerState* Tard = B.Voleur(TEXT("Tard"), 3, 1000);
	B.W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	TArray<FString> Partis;
	B.X->OnParti.AddLambda([&Partis](APlayerState* J, int32) { Partis.Add(J->GetPlayerName()); });
	B.P->ServeurAllerA(600.f);
	B.X->ServeurOuvrir(0, FExtr::TousLesGroupes, 2700.f);
	B.Positions.Add(TEXT("Tot"), FVector(0.0, 0.0, 90.0));
	B.Positions.Add(TEXT("Apres"), FVector(100.0, 0.0, 90.0));
	B.Positions.Add(TEXT("Tard"), FVector(0.0, 100.0, 90.0));
	B.W.Passer(10.f);
	TestFalse(TEXT("« Partir » au milieu du compteur : refusé"), B.X->ServeurPartir(Tot));
	B.W.Passer(19.f);
	TestTrue(TEXT("« Partir » dans les 2 dernières secondes (E maintenu) : accepté pour la fin"), B.X->ServeurPartir(Tot));
	B.W.Passer(1.5f);
	TestEqual(TEXT("… à la fin, il quitte la partie avec tout"), B.V->GetEtat(Tot), EHotPointEtatVie::Parti);
	TestTrue(TEXT("… annoncé (réserve et salon : lots 05 et 08)"), Partis.Contains(TEXT("Tot")));

	B.Positions.Add(TEXT("Apres"), FVector(5000.0, 0.0, 90.0));
	TestFalse(TEXT("fini, mais hors du cercle : « Partir » refusé"), B.X->ServeurPartir(Apres));
	B.Positions.Add(TEXT("Apres"), FVector(100.0, 0.0, 90.0));
	B.W.Passer(3.f);
	TestTrue(TEXT("revenu dans le cercle, 3 s après la fin : « Partir » accepté"), B.X->ServeurPartir(Apres));
	TestEqual(TEXT("… il quitte la partie"), B.V->GetEtat(Apres), EHotPointEtatVie::Parti);

	B.W.Passer(8.f);
	TestFalse(TEXT("plus de 10 s après la fin : « Partir » refusé"), B.X->ServeurPartir(Tard));
	TestTrue(TEXT("… il reste en jeu, son butin déposé"), B.V->EstEnJeu(Tard) && B.Butins.FindRef(TEXT("Tard")) == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ExtractionHeures, FHotPointTR1Test, "HotPoint.TR1.Extraction.Heures", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ExtractionHeures::RunTest(const FString&)
{
	FBancExtraction B;
	if (!TestTrue(TEXT("services"), B.Pret()))
	{
		return false;
	}
	B.Voleur(TEXT("Ferme"), 1, 1000);
	B.Voleur(TEXT("Convoi"), 2, 1000);
	B.Voleur(TEXT("Tard"), 3, 1000);
	B.W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	TArray<FString> Deposes;
	B.X->OnDepose.AddLambda([&Deposes](APlayerState* J, int32, int32) { Deposes.Add(J->GetPlayerName()); });

	// un point fermé pendant le compteur : le compteur va jusqu'au bout (B6)
	B.P->ServeurAllerA(600.f);
	B.X->ServeurOuvrir(0, 1, 610.f);
	B.Positions.Add(TEXT("Ferme"), FVector(0.0, 0.0, 90.0));
	B.W.Passer(31.f);
	TestTrue(TEXT("point fermé à 10:10, compteur lancé à 10:00 : il va jusqu'au bout"), Deposes.Contains(TEXT("Ferme")));
	TestFalse(TEXT("… et le point n'est plus ouvert"), B.X->EstOuvert(0, 1));

	// +25 % après 40:00 (le pourcentage reste dans Sac.csv)
	B.P->ServeurAllerA(2390.f);
	B.X->ServeurOuvrir(1, FExtr::TousLesGroupes, 2700.f);
	B.Positions.Add(TEXT("Convoi"), FVector(100000.0, 0.0, 90.0));
	B.W.Passer(31.f);
	TestTrue(TEXT("fini à 40:20 : avec le +25 % du convoi"), Deposes.Contains(TEXT("Convoi")) && B.Bonus.FindRef(TEXT("Convoi")));
	TestEqual(TEXT("… 1 250 $ comptés"), B.K->GetCompteur().DollarsVoleurs, 1000 + 1250);

	// à 45:00, tout s'arrête : un compteur en cours ne finit pas
	B.P->ServeurAllerA(2690.f);
	B.Positions.Add(TEXT("Tard"), FVector(100000.0, 300.0, 90.0));
	B.W.Passer(5.f);
	TestTrue(TEXT("lancé à 44:50"), B.X->GetFait(1, 3) > 0.f);
	B.W.Passer(30.f);
	TestFalse(TEXT("45:00 : la partie est finie, rien n'est déposé (il n'est pas sorti : M1)"), Deposes.Contains(TEXT("Tard")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ExtractionVue, FHotPointTR1Test, "HotPoint.TR1.Extraction.Vue", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ExtractionVue::RunTest(const FString&)
{
	FBancExtraction B;
	if (!TestTrue(TEXT("services"), B.Pret()))
	{
		return false;
	}
	FExtr::Crochets().Vue = nullptr; // la vue par défaut : le tracé de visibilité dans le monde
	B.Voleur(TEXT("Voleur1"), 1, 1000);
	B.W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	B.P->ServeurAllerA(600.f);
	B.X->ServeurOuvrir(0, FExtr::TousLesGroupes, 2700.f);
	B.Positions.Add(TEXT("Voleur1"), FVector(0.0, 0.0, 90.0));
	B.Forces = { { FVector(2000.0, 0.0, 170.0), true } };
	B.W.Passer(3.f);
	TestTrue(TEXT("rien entre lui et le cercle : il le voit, pause"), B.X->EstEnPause(0, 1));
	// un mur de 2 m d'épaisseur, 10 m de large, 5 m de haut, à 10 m du cercle
	AActor* Mur = B.W.Monde->SpawnActor<AActor>();
	UBoxComponent* Boite = Mur ? NewObject<UBoxComponent>(Mur, TEXT("Mur")) : nullptr;
	if (!TestNotNull(TEXT("mur posé"), Boite))
	{
		return false;
	}
	Boite->SetBoxExtent(FVector(100.0, 500.0, 250.0));
	Boite->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Mur->SetRootComponent(Boite);
	Boite->RegisterComponent();
	Boite->SetWorldLocation(FVector(1000.0, 0.0, 250.0));
	B.W.Passer(3.f);
	TestFalse(TEXT("un mur entre son œil et le cercle : il ne le voit pas, le compteur avance"), B.X->EstEnPause(0, 1));
	TestTrue(TEXT("… le temps compte"), B.X->GetFait(0, 1) > 2.f);
	Mur->Destroy();
	return true;
}

} // namespace HotPointTR1ExtractionEssai

#endif
