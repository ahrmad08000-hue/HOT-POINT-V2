// Essais de la façon B de l'extraction, l'appel au passeur, écrite mais éteinte (atelier B, chose 15 ; page 96 « B ») :
// HotPoint.TR1.Passeur.*  — la façon est forcée « allumée » le temps de l'essai ; sans carte ni image.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/PlayerState.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPasseurExtraction.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"

namespace HotPointTR1PasseurEssai
{

using FExtr = UHotPointExtractionPartie;

/** Trois points (port à l'origine, plage à 300 m, nord à 1 km), un policier à 100 m du port ; la façon B allumée ; tout remis à la fin */
struct FBancPasseur
{
	HotPointTR1::FMonde W;
	UHotPointPartie* P = nullptr;
	UHotPointCompteurPartie* K = nullptr;
	UHotPointViesPartie* V = nullptr;
	UHotPointExtractionPartie* X = nullptr;
	UHotPointPasseurExtraction* Pa = nullptr;
	TMap<FString, FVector> Positions;
	TMap<FString, int32> Groupes;
	TArray<FHotPointForceExtraction> Forces;
	FExtr::FCrochets Avant;

	FBancPasseur()
	{
		HotPointPartieDonnees::Recharger();
		UHotPointPasseurExtraction::ForcerActive(true);
		P = W.Partie();
		K = UHotPointCompteurPartie::Get(W.Monde);
		V = UHotPointViesPartie::Get(W.Monde);
		X = UHotPointExtractionPartie::Get(W.Monde);
		Pa = UHotPointPasseurExtraction::Get(W.Monde);
		Avant = FExtr::Crochets();
		FExtr::FCrochets& C = FExtr::Crochets();
		C.Position = [this](const APlayerState* J) -> TOptional<FVector>
		{
			const FVector* Pos = J ? Positions.Find(J->GetPlayerName()) : nullptr;
			return Pos ? TOptional<FVector>(*Pos) : TOptional<FVector>();
		};
		C.Forces = [this]() { return Forces; };
		C.Vue = [](const FVector&, const FVector&) { return false; }; // aucune pause dans ces essais
		C.Groupe = [this](const APlayerState* J) { const int32* G = J ? Groupes.Find(J->GetPlayerName()) : nullptr; return G ? *G : 0; };
		C.Extraire = [](APlayerState*, bool bBonus) { return bBonus ? 1250 : 1000; };
		Forces = { { FVector(0.0, 10000.0, 170.0), true } };
		if (X)
		{
			X->ServeurDefinirPoints({ { TEXT("PORT"), FVector::ZeroVector }, { TEXT("PLAGE"), FVector(30000.0, 0.0, 0.0) }, { TEXT("NORD"), FVector(100000.0, 0.0, 0.0) } });
		}
	}

	~FBancPasseur()
	{
		FExtr::Crochets() = Avant;
		UHotPointPasseurExtraction::ForcerActive(TOptional<bool>());
	}

	bool Pret() const { return P && K && V && X && Pa; }

	APlayerState* Voleur(const TCHAR* Nom, int32 Groupe, const FVector& Ou)
	{
		Groupes.Add(Nom, Groupe);
		Positions.Add(Nom, Ou);
		return W.Joueur(EHotPointEquipe::Bandit, Nom);
	}

	bool Dite(const TCHAR* Cle) const
	{
		return P->GetAnnoncesDites().ContainsByPredicate([Cle](const UHotPointPartie::FAnnonceDite& A) { return A.Cle == FName(Cle); });
	}
};

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PasseurAppel, FHotPointTR1Test, "HotPoint.TR1.Passeur.Appel", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PasseurAppel::RunTest(const FString&)
{
	FBancPasseur B;
	if (!TestTrue(TEXT("services"), B.Pret()))
	{
		return false;
	}
	APlayerState* V1 = B.Voleur(TEXT("Voleur1"), 1, FVector(5000.0, 0.0, 90.0));
	APlayerState* V2 = B.Voleur(TEXT("Voleur2"), 1, FVector(5000.0, 300.0, 90.0));
	B.W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	TArray<bool> Repartis;
	B.Pa->OnPasseurReparti.AddLambda([&Repartis](int32, int32, bool bAVide) { Repartis.Add(bAVide); });
	B.P->ServeurAllerA(600.f);

	FString Raison;
	TestTrue(TEXT("appel au passeur accepté"), B.Pa->ServeurAppeler(V1, &Raison));
	const FHotPointAppelPasseur* A = B.Pa->GetAppel(1);
	TestTrue(TEXT("rendez-vous : la plage (le port est à 100 m d'un policier ; le nord à 1 km)"), A && A->Point == 1);
	TestTrue(TEXT("… la police reçoit l'appel (zone, pas le point)"), B.Dite(TEXT("APPEL_EXTRACTION")));
	TestTrue(TEXT("… son groupe apprend le rendez-vous"), B.Dite(TEXT("PASSEUR_EN_ROUTE")));
	TestFalse(TEXT("un second appel du même groupe : refusé"), B.Pa->ServeurAppeler(V2));

	B.W.Passer(59.f);
	TestFalse(TEXT("à 59 s, le passeur n'est pas là : point fermé"), B.X->EstOuvert(1, 1));
	B.W.Passer(2.f);
	TestTrue(TEXT("à 60 s, il est là : le point s'ouvre pour son groupe"), B.X->EstOuvert(1, 1));
	TestFalse(TEXT("… pas pour un autre groupe"), B.X->EstOuvert(1, 2));
	TestTrue(TEXT("… la police apprend le point exact"), B.Dite(TEXT("PASSEUR_ARRIVE")));

	B.Positions.Add(TEXT("Voleur1"), FVector(30000.0, 0.0, 90.0));
	B.W.Passer(31.f);
	TestEqual(TEXT("30 s au rendez-vous : 1 000 $ moins 20 % de commission (avant 15:00) = 800 $ comptés"), B.K->GetCompteur().DollarsVoleurs, 800);
	B.W.Passer(30.f);
	TestTrue(TEXT("60 s sur place : le passeur repart, pas à vide"), Repartis.Num() == 1 && !Repartis[0]);
	TestFalse(TEXT("… le point se ferme"), B.X->EstOuvert(1, 1));
	TestTrue(TEXT("… et le groupe peut rappeler tout de suite"), B.Pa->ServeurAppeler(V2));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PasseurVide, FHotPointTR1Test, "HotPoint.TR1.Passeur.Vide", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PasseurVide::RunTest(const FString&)
{
	FBancPasseur B;
	if (!TestTrue(TEXT("services"), B.Pret()))
	{
		return false;
	}
	APlayerState* V1 = B.Voleur(TEXT("Voleur1"), 1, FVector(5000.0, 0.0, 90.0));
	B.W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	TArray<bool> Repartis;
	B.Pa->OnPasseurReparti.AddLambda([&Repartis](int32, int32, bool bAVide) { Repartis.Add(bAVide); });
	B.P->ServeurAllerA(600.f);
	TestTrue(TEXT("appel"), B.Pa->ServeurAppeler(V1));
	B.W.Passer(121.f);
	TestTrue(TEXT("personne au rendez-vous : le passeur repart à vide"), Repartis.Num() == 1 && Repartis[0]);
	TestFalse(TEXT("… rappel refusé tout de suite"), B.Pa->ServeurAppeler(V1));
	B.W.Passer(121.f);
	TestTrue(TEXT("… et permis 2 min plus tard"), B.Pa->ServeurAppeler(V1));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PasseurInterrompu, FHotPointTR1Test, "HotPoint.TR1.Passeur.Interrompu", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PasseurInterrompu::RunTest(const FString&)
{
	FBancPasseur B;
	if (!TestTrue(TEXT("services"), B.Pret()))
	{
		return false;
	}
	APlayerState* V1 = B.Voleur(TEXT("Voleur1"), 1, FVector(5000.0, 0.0, 90.0));
	B.W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	int32 Interrompues = 0;
	B.X->OnInterrompue.AddLambda([&Interrompues](int32, int32) { ++Interrompues; });
	B.P->ServeurAllerA(600.f);
	TestTrue(TEXT("appel"), B.Pa->ServeurAppeler(V1));
	B.W.Passer(100.f); // le passeur est là depuis 40 s
	B.Positions.Add(TEXT("Voleur1"), FVector(30000.0, 0.0, 90.0));
	B.W.Passer(21.f); // il repart à 60 s sur place : le compteur n'en est qu'à 20 s
	TestEqual(TEXT("le passeur repart sans lui : compteur interrompu"), Interrompues, 1);
	TestEqual(TEXT("… rien n'est déposé"), B.K->GetCompteur().DollarsVoleurs, 0);
	TestTrue(TEXT("… il est toujours en jeu, avec son butin"), B.V->EstEnJeu(V1));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PasseurHeures, FHotPointTR1Test, "HotPoint.TR1.Passeur.Heures", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PasseurHeures::RunTest(const FString&)
{
	FBancPasseur B;
	if (!TestTrue(TEXT("services"), B.Pret()))
	{
		return false;
	}
	TestEqual(TEXT("commission avant 15:00 : 20 %"), UHotPointPasseurExtraction::CommissionPct(600.f), 20);
	TestEqual(TEXT("commission jusqu'à 30:00 : 10 %"), UHotPointPasseurExtraction::CommissionPct(1000.f), 10);
	TestEqual(TEXT("commission après 30:00 : 0 %"), UHotPointPasseurExtraction::CommissionPct(2000.f), 0);
	APlayerState* Tot = B.Voleur(TEXT("Tot"), 1, FVector(5000.0, 0.0, 90.0));
	APlayerState* Tard = B.Voleur(TEXT("Tard"), 2, FVector(5000.0, 0.0, 90.0));
	B.W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	B.P->ServeurAllerA(2410.f);
	TestTrue(TEXT("appel à 40:10"), B.Pa->ServeurAppeler(Tot));
	const FHotPointAppelPasseur* A = B.Pa->GetAppel(1);
	TestTrue(TEXT("… dès 40:00, le passeur arrive en 30 s"), A && FMath::IsNearlyEqual(A->ArriveeAS - A->AppelAS, 30.f, 0.01f));
	B.P->ServeurAllerA(2650.f);
	FString Raison;
	TestFalse(TEXT("après 44:00 : plus d'appel"), B.Pa->ServeurAppeler(Tard, &Raison));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PasseurRefus, FHotPointTR1Test, "HotPoint.TR1.Passeur.Refus", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PasseurRefus::RunTest(const FString&)
{
	FBancPasseur B;
	if (!TestTrue(TEXT("services"), B.Pret()))
	{
		return false;
	}
	APlayerState* V1 = B.Voleur(TEXT("Voleur1"), 1, FVector(5000.0, 0.0, 90.0));
	APlayerState* Policier = B.W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	B.P->ServeurAllerA(600.f);

	UHotPointPasseurExtraction::ForcerActive(false);
	TestFalse(TEXT("façon B pas choisie (table) : l'appel ne fait rien"), B.Pa->ServeurAppeler(V1));
	TestEqual(TEXT("… et aucune commission n'est prise"), B.X->Prelevement ? B.X->Prelevement(V1, 1000, 600.f) : 0, 0);
	UHotPointPasseurExtraction::ForcerActive(true);

	TestFalse(TEXT("un policier n'appelle pas le passeur"), B.Pa->ServeurAppeler(Policier));
	TFunction<bool(const APlayerState*)>& Tenu = UHotPointDeconnexionPartie::FournisseurTenu();
	const TFunction<bool(const APlayerState*)> AvantTenu = Tenu;
	Tenu = [V1](const APlayerState* J) { return J == V1; };
	TestFalse(TEXT("plaqué ou menotté : refusé"), B.Pa->ServeurAppeler(V1));
	Tenu = AvantTenu;
	TestTrue(TEXT("libre : accepté"), B.Pa->ServeurAppeler(V1));
	return true;
}

} // namespace HotPointTR1PasseurEssai

#endif
