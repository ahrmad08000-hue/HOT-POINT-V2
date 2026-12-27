// Essais du cœur de la piste (atelier B, chose 5) : HotPoint.TR1.Piste.*  — sans carte ni image.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/Pawn.h"
#include "Core/HotPointEvenements.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Piste/HotPointPiste.h"
#include "Piste/HotPointPisteDonnees.h"

namespace HotPointTR1PisteEssai
{
	struct FBanc : public HotPointTR1::FMonde
	{
		UHotPointPartie* P = nullptr;
		UHotPointPiste* Pi = nullptr;
		FBanc()
		{
			HotPointPartieDonnees::Recharger();
			HotPointPisteDonnees::Recharger();
			P = Partie();
			Pi = UHotPointPiste::Get(Monde);
			Pi->DefinirGraine(7);
		}
		APlayerState* JoueurAvecPion(EHotPointEquipe Camp, const TCHAR* Nom, const FVector& PositionM)
		{
			APlayerState* PS = Joueur(Camp, Nom);
			APawn* Pion = Monde->SpawnActor<ADefaultPawn>(PositionM * 100.f, FRotator::ZeroRotator); // un pion avec une racine : sa position compte
			if (APlayerController* PC = Cast<APlayerController>(PS->GetOwner()))
			{
				PC->Possess(Pion);
			}
			Pion->SetPlayerState(PS);
			return PS;
		}
		bool Signaler(FName Source, APlayerState* Suspect, const FVector& PositionM, bool bVoiture = false, FName Lieu = NAME_None, AActor* Emetteur = nullptr)
		{
			FHotPointSignalement S;
			S.Source = Source;
			S.Suspect = Suspect;
			S.Position = PositionM * 100.f;
			S.bEnVoiture = bVoiture;
			S.Lieu = Lieu;
			S.Emetteur = Emetteur;
			return Pi->ServeurSignaler(S);
		}
		float Rayon(APlayerState* V) const
		{
			const FHotPointPointChaud* Pt = Pi->GetPointPolice(V);
			return Pt ? Pi->RayonActuelM(*Pt) : -1.f;
		}
	};

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PisteTables, FHotPointTR1Test, "HotPoint.TR1.Piste.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PisteTables::RunTest(const FString&)
{
	HotPointPisteDonnees::Recharger();
	TArray<FString> Erreurs;
	TestTrue(TEXT("tables de la piste sans erreur"), HotPointPisteDonnees::Verifier(Erreurs));
	for (const FString& E : Erreurs)
	{
		AddError(E);
	}
	TestEqual(TEXT("palier 1 : 20 s"), HotPointPisteDonnees::Palier(1).DelaiS, 20.f);
	TestEqual(TEXT("palier 4 : ×0,5"), HotPointPisteDonnees::Palier(4).PrecisionMult, 0.5f);
	const HotPointPisteDonnees::FSource* A = HotPointPisteDonnees::Source(TEXT("ALARME_SILENCIEUSE"));
	TestTrue(TEXT("alarme silencieuse : lieu exact, sans délai, rien chez le voleur (L21)"), A && A->bLieuExact && A->bSansDelaiCentral && !A->bVoleurVoit);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PistePointChaud, FHotPointTR1Test, "HotPoint.TR1.Piste.PointChaud", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PistePointChaud::RunTest(const FString&)
{
	FBanc B;
	APlayerState* V = B.JoueurAvecPion(EHotPointEquipe::Bandit, TEXT("Voleur1"), FVector(0, 0, 0));
	B.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	B.Pi->ServeurDefinirPalier(V, 1);
	B.P->ServeurAllerA(300.f);
	bool bPerdue = false;
	B.Pi->OnPistePerdue.AddLambda([&](APlayerState* J) { bPerdue = J == V; });

	// palier 1 : un coup de feu devient un cercle de 120 m (60 m × 2) 20 s plus tard (GAME_DESIGN §5)
	TestTrue(TEXT("coup de feu accepté"), B.Signaler(TEXT("COUP_DE_FEU"), V, FVector(10, 0, 0)));
	B.Passer(19.5f);
	TestNull(TEXT("rien pour la police avant 20 s"), B.Pi->GetPointPolice(V));
	B.Passer(0.75f);
	if (TestNotNull(TEXT("le point chaud apparaît à 20 s"), B.Pi->GetPointPolice(V)))
	{
		TestTrue(FString::Printf(TEXT("rayon 120 m (%.1f)"), B.Rayon(V)), FMath::IsNearlyEqual(B.Rayon(V), 120.f, 1.f));
		TestTrue(TEXT("au lieu du coup de feu"), B.Pi->GetPointPolice(V)->Centre.Equals(FVector(1000, 0, 0), 1.f));
	}
	// il grandit à 3 m/s à pied
	B.Passer(30.f);
	TestTrue(FString::Printf(TEXT("30 s après : 210 m (%.1f)"), B.Rayon(V)), FMath::IsNearlyEqual(B.Rayon(V), 210.f, 2.f));
	// 90 s sans signalement : piste perdue
	B.Passer(59.f);
	TestNotNull(TEXT("encore là à 89 s"), B.Pi->GetPointPolice(V));
	B.Passer(1.5f);
	TestNull(TEXT("disparu à 90 s"), B.Pi->GetPointPolice(V));
	TestTrue(TEXT("piste perdue annoncée"), bPerdue);

	// en voiture : 12 m/s, plafonné à 400 m
	B.Signaler(TEXT("ALARME_VOITURE"), V, FVector(0, 0, 0), true);
	B.Passer(20.5f);
	const float R0 = B.Rayon(V);
	B.Passer(10.f);
	TestTrue(FString::Printf(TEXT("en voiture : +120 m en 10 s (%.1f → %.1f)"), R0, B.Rayon(V)), FMath::IsNearlyEqual(B.Rayon(V) - R0, 120.f, 3.f));
	B.Passer(40.f);
	TestTrue(FString::Printf(TEXT("plafond 400 m (%.1f)"), B.Rayon(V)), FMath::IsNearlyEqual(B.Rayon(V), 400.f, 0.5f));

	// un nouveau signalement rafraîchit : le cercle se resserre et l'âge repart
	B.Signaler(TEXT("VU_POLICIER_IA"), V, FVector(50, 50, 0));
	B.Passer(20.5f);
	TestTrue(FString::Printf(TEXT("vu par une IA au palier 1 : 10 m (5 × 2) puis grandit (%.1f)"), B.Rayon(V)), B.Rayon(V) < 15.f);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PistePaliers, FHotPointTR1Test, "HotPoint.TR1.Piste.Paliers", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PistePaliers::RunTest(const FString&)
{
	FBanc B;
	APlayerState* V[4];
	for (int32 N = 0; N < 4; ++N)
	{
		V[N] = B.JoueurAvecPion(EHotPointEquipe::Bandit, *FString::Printf(TEXT("Voleur%d"), N + 1), FVector(N * 2000.f, 0, 0));
		B.Pi->ServeurDefinirPalier(V[N], N + 1);
	}
	B.P->ServeurAllerA(300.f);
	// même alarme de voiture (30 m) aux 4 paliers : 20 s ×2, 10 s ×1,5, 5 s ×1, 2 s ×0,5
	const float Delais[] = { 20.f, 10.f, 5.f, 2.f };
	const float Rayons[] = { 60.f, 45.f, 30.f, 15.f };
	for (int32 N = 0; N < 4; ++N)
	{
		B.Signaler(TEXT("ALARME_VOITURE"), V[N], FVector(N * 2000.f, 0, 0));
	}
	float T = 0.f;
	bool bVu[4] = { false, false, false, false };
	while (T < 21.f)
	{
		B.Passer(0.25f);
		T += 0.25f;
		for (int32 N = 0; N < 4; ++N)
		{
			if (!bVu[N] && B.Pi->GetPointPolice(V[N]) && B.Pi->GetPointPolice(V[N])->Source == FName(TEXT("ALARME_VOITURE")))
			{
				bVu[N] = true;
				TestTrue(FString::Printf(TEXT("palier %d : traité à %.2f s (attendu %.0f)"), N + 1, T, Delais[N]), FMath::Abs(T - Delais[N]) <= 0.26f);
				TestTrue(FString::Printf(TEXT("palier %d : %.0f m (%.1f)"), N + 1, Rayons[N], B.Pi->GetPointPolice(V[N])->RayonBaseM), FMath::IsNearlyEqual(B.Pi->GetPointPolice(V[N])->RayonBaseM, Rayons[N], 0.1f));
			}
		}
	}
	for (int32 N = 0; N < 4; ++N)
	{
		TestTrue(FString::Printf(TEXT("palier %d traité"), N + 1), bVu[N]);
	}

	// 27/12 : paliers 3 et 4 : rien tant que personne ne le voit ; un passant le reconnaît : une zone de 60 m, le voleur est dedans
	{
		FBanc C;
		APlayerState* W = C.JoueurAvecPion(EHotPointEquipe::Bandit, TEXT("Discret"), FVector(300, 300, 0));
		C.Pi->ServeurDefinirPalier(W, 3);
		C.P->ServeurAllerA(300.f);
		bool bPassant = false;
		float PorteeDemandee = 0.f;
		C.Pi->PassantPourTest = [&](const APawn*, float PorteeM) { PorteeDemandee = PorteeM; return bPassant; };
		C.Passer(35.f);
		TestNull(TEXT("palier 3, personne ne le voit : la police ne sait rien"), C.Pi->GetPointPolice(W));
		bPassant = true;
		C.Passer(10.5f);
		TestEqual(TEXT("un passant reconnaît à 25 m"), PorteeDemandee, 25.f);
		const FHotPointPointChaud* Pt = C.Pi->GetPointPolice(W);
		if (TestNotNull(TEXT("palier 3 : un passant l'a reconnu"), Pt))
		{
			TestEqual(TEXT("zone de 60 m"), Pt->RayonBaseM, 60.f);
			TestTrue(TEXT("le voleur est dans la zone"), FVector::Dist2D(Pt->Centre, FVector(30000, 30000, 0)) <= 60.f * 100.f);
			TestTrue(TEXT("… pas forcément au centre (tiré dans la moitié du rayon)"), FVector::Dist2D(Pt->Centre, FVector(30000, 30000, 0)) <= 30.f * 100.f + 1.f);
		}
		// palier 4 : 20 m toutes les 5 s tant qu'on le voit, rien en planque, et le cercle grandit dès que personne ne le voit plus
		C.Pi->ServeurDefinirPalier(W, 4);
		C.Passer(5.5f);
		C.Passer(5.5f);
		const FHotPointPointChaud* Tq = C.Pi->GetPointPolice(W);
		TestTrue(TEXT("palier 4 : reconnu à 20 m près"), Tq && Tq->Source == FName(TEXT("TRAQUE")) && FMath::IsNearlyEqual(Tq->RayonBaseM, 20.f));
		UHotPointEvenements::Get(C.Monde)->DiffuserPlanque(W->GetPawn(), true);
		const float Avant = Tq ? Tq->SignaleA : 0.f;
		C.Passer(12.f);
		const FHotPointPointChaud* Tq2 = C.Pi->GetPointPolice(W);
		TestTrue(TEXT("en planque : plus aucun signalement"), Tq2 && Tq2->SignaleA == Avant);
		UHotPointEvenements::Get(C.Monde)->DiffuserPlanque(W->GetPawn(), false);
		bPassant = false;
		C.Passer(20.f);
		const FHotPointPointChaud* Tq3 = C.Pi->GetPointPolice(W);
		TestTrue(TEXT("sorti sans être vu : la police n'a que son dernier cercle, qui grandit"), Tq3 && Tq3->SignaleA == Avant && C.Pi->RayonActuelM(*Tq3) > 80.f);
		C.Passer(60.f);
		TestNull(TEXT("90 s sans être vu : semée, même au palier 4"), C.Pi->GetPointPolice(W));
	}
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PisteRecoupement, FHotPointTR1Test, "HotPoint.TR1.Piste.Recoupement", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PisteRecoupement::RunTest(const FString&)
{
	// T37 (GDD 02 §2.6) : trois sources de 30 m sans délai ; positions en mètres
	FBanc B;
	APlayerState* V = B.JoueurAvecPion(EHotPointEquipe::Bandit, TEXT("Voleur1"), FVector(0, 0, 0));
	B.Pi->ServeurDefinirPalier(V, 1);
	B.P->ServeurAllerA(300.f);
	const auto Rayon = [&] { return B.Pi->GetPointPolice(V) ? B.Pi->GetPointPolice(V)->RayonBaseM : -1.f; };
	B.Signaler(TEXT("ALARME_LIEU"), V, FVector(0, 0, 0));
	TestEqual(TEXT("une source : 30 m"), Rayon(), 30.f);
	B.Signaler(TEXT("ALARME_LIEU"), V, FVector(20, 0, 0));
	TestEqual(TEXT("la même source répétée ne prouve rien"), Rayon(), 30.f);
	B.Signaler(TEXT("PIEGE_LIEU"), V, FVector(100, 0, 0));
	TestTrue(TEXT("deux sources proches : −35 %"), FMath::IsNearlyEqual(Rayon(), 19.5f, 0.01f));
	B.Signaler(TEXT("ALARME_SILENCIEUSE"), V, FVector(60, 0, 0));
	TestTrue(TEXT("trois : −50 %"), FMath::IsNearlyEqual(Rayon(), 15.f, 0.01f));
	B.Signaler(TEXT("PIEGE_LIEU"), V, FVector(500, 0, 0));
	TestEqual(TEXT("trop loin des autres : 30 m"), Rayon(), 30.f);
	B.Passer(61.f);
	B.Signaler(TEXT("ALARME_LIEU"), V, FVector(500, 0, 0));
	TestEqual(TEXT("trop tard : 30 m"), Rayon(), 30.f);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PisteLieuExact, FHotPointTR1Test, "HotPoint.TR1.Piste.LieuExact", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PisteLieuExact::RunTest(const FString&)
{
	FBanc B;
	APlayerState* V = B.JoueurAvecPion(EHotPointEquipe::Bandit, TEXT("Voleur1"), FVector(0, 0, 0));
	APlayerState* V2 = B.JoueurAvecPion(EHotPointEquipe::Bandit, TEXT("Voleur2"), FVector(900, 0, 0));
	APlayerState* F = B.JoueurAvecPion(EHotPointEquipe::Police, TEXT("Policier1"), FVector(500, 500, 0));
	B.Pi->ServeurDefinirPalier(V, 1);
	B.Pi->ServeurDefinirPalier(V2, 1);
	B.P->ServeurAllerA(300.f);

	// alarme d'un lieu : sans délai, au lieu exact, précision non doublée, au palier 1 (L21)
	TestTrue(TEXT("alarme du lieu"), B.Signaler(TEXT("ALARME_LIEU"), V, FVector(1, 2, 0), false, TEXT("SUPERETTE_QUAI")));
	const FHotPointPointChaud* Pt = B.Pi->GetPointPolice(V);
	if (TestNotNull(TEXT("alarme : tout de suite chez la police"), Pt))
	{
		TestEqual(TEXT("30 m, pas ×2"), Pt->RayonBaseM, 30.f);
		TestEqual(TEXT("le lieu exact pour la police"), Pt->Lieu, FName(TEXT("SUPERETTE_QUAI")));
	}
	const FHotPointPointChaud* Vu = B.Pi->GetPointVoleur(V);
	TestTrue(TEXT("le voleur voit son point chaud"), Vu != nullptr);
	TestTrue(TEXT("… sans le lieu exact"), Vu && Vu->Lieu.IsNone());

	// alarme silencieuse : la police l'a, le voleur ne voit rien (L21)
	TestTrue(TEXT("alarme silencieuse"), B.Signaler(TEXT("ALARME_SILENCIEUSE"), V2, FVector(900, 0, 0), false, TEXT("BIJOUTERIE")));
	TestNotNull(TEXT("silencieuse : chez la police"), B.Pi->GetPointPolice(V2));
	TestNull(TEXT("silencieuse : rien chez le voleur"), B.Pi->GetPointVoleur(V2));

	// ce que reçoit chaque canal
	B.Passer(0.25f);
	TestFalse(TEXT("une force de l'ordre n'est jamais signalée (N1)"), B.Signaler(TEXT("COUP_DE_FEU"), F, FVector(500, 500, 0)));
	TestFalse(TEXT("source inconnue refusée"), B.Signaler(TEXT("PAS_UNE_SOURCE"), V, FVector(0, 0, 0)));

	// répétition : un même policier qui voit le voleur ne le redit pas avant 5 s ; un autre émetteur, si
	APawn* Temoin = B.Monde->SpawnActor<APawn>();
	TestTrue(TEXT("vu par le policier"), B.Signaler(TEXT("VU_POLICIER_HUMAIN"), V, FVector(0, 0, 0), false, NAME_None, F->GetPawn()));
	TestFalse(TEXT("redit 1 s après : ignoré"), (B.Passer(1.f), B.Signaler(TEXT("VU_POLICIER_HUMAIN"), V, FVector(0, 0, 0), false, NAME_None, F->GetPawn())));
	TestTrue(TEXT("un autre émetteur : accepté"), B.Signaler(TEXT("VU_POLICIER_HUMAIN"), V, FVector(0, 0, 0), false, NAME_None, Temoin));
	B.Passer(4.5f);
	TestTrue(TEXT("5 s après : accepté"), B.Signaler(TEXT("VU_POLICIER_HUMAIN"), V, FVector(0, 0, 0), false, NAME_None, F->GetPawn()));

	// arrestation confirmée : sa recherche repart de zéro, la police perd la piste (R1)
	UHotPointViesPartie::Get(B.Monde)->ServeurSignalerArrestationConfirmee(V, {});
	TestNull(TEXT("arrêté : plus de point chaud"), B.Pi->GetPointPolice(V));
	TestEqual(TEXT("aucun signalement de lui en attente"), B.Pi->NbEnAttente(), 0);
	return true;
}

} // namespace HotPointTR1PisteEssai

#endif
