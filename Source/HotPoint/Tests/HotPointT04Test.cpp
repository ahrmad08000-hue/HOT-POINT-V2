// Tests automatiques de la tâche T04 : chaleur et zone de recherche (fiche, étape 5).
//   HotPoint.T04.Chaleur   : les crimes font monter la chaleur selon les CSV ; paliers ; plafond ; la police n'en a pas
//   HotPoint.T04.Oubli     : « Se faire oublier » (60 s, vu, butin, planque, palier 4, changer de voiture)
//   HotPoint.T04.Zone      : la zone de recherche donnée à la police, par palier
//   HotPoint.T04.Recherche : le statut recherché et l'alarme d'une voiture volée
// Les tests jouent le temps à la main (Avancer) : un test d'une minute de jeu dure une fraction de seconde. Ils n'ont pas besoin de
// monde : le canal d'événements, la chaleur et les crimes sont des objets que l'on branche l'un à l'autre, comme le fait une partie.
// Les CIBLES viennent de GAME_DESIGN.md (écrites ici en dur, exprès : c'est le document que l'on vérifie). Aucun test réseau.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/SceneComponent.h"
#include "GameFramework/Pawn.h"
#include "UObject/StrongObjectPtr.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointCrimes.h"
#include "Data/HotPointTablesJeu.h"
#include "Heat/HotPointChaleur.h"

namespace HotPointT04
{
	static constexpr float Pas = 0.25f;

	/** Un joueur d'essai : son état, son personnage (un pion posé quelque part) */
	struct FJoueur
	{
		TStrongObjectPtr<AHotPointEtatJoueur> Etat;
		TStrongObjectPtr<APawn> Pion;
		TStrongObjectPtr<USceneComponent> Racine;
	};

	/** Une partie minimale : le canal, la chaleur et les crimes, branchés comme dans le jeu */
	class FBanc
	{
	public:
		TStrongObjectPtr<UHotPointEvenements> Canal;
		TStrongObjectPtr<UHotPointChaleur> Chaleur;
		TStrongObjectPtr<UHotPointCrimes> Crimes;
		TArray<TSharedPtr<FJoueur>> Joueurs;

		FBanc()
		{
			Canal.Reset(NewObject<UHotPointEvenements>(GetTransientPackage()));
			Chaleur.Reset(NewObject<UHotPointChaleur>(GetTransientPackage()));
			Crimes.Reset(NewObject<UHotPointCrimes>(GetTransientPackage()));
			Chaleur->RechargerTables();
			Chaleur->Brancher(Canal.Get());
			Crimes->Brancher(Canal.Get());
		}

		TSharedPtr<FJoueur> NouveauJoueur(EHotPointEquipe Equipe, const FVector& Position)
		{
			TSharedPtr<FJoueur> J = MakeShared<FJoueur>();
			J->Etat.Reset(NewObject<AHotPointEtatJoueur>(GetTransientPackage()));
			J->Pion.Reset(NewObject<APawn>(GetTransientPackage()));
			J->Racine.Reset(NewObject<USceneComponent>(J->Pion.Get()));
			J->Pion->SetRootComponent(J->Racine.Get());
			J->Racine->SetWorldLocation(Position);
			J->Pion->SetPlayerState(J->Etat.Get());
			J->Etat->ServeurDefinirEquipe(Equipe);
			Joueurs.Add(J);
			return J;
		}

		/** Un crime de `Acte` (un nom de ChaleurActes.csv) commis par ce joueur, au lieu donné */
		void Crime(const FJoueur& J, FName Acte, const FVector& Lieu = FVector::ZeroVector, EHotPointTypeCrime Type = EHotPointTypeCrime::Tir, float Butin = 0.f)
		{
			FHotPointCrime C;
			C.Type = Type;
			C.Auteur = J.Pion.Get();
			C.Acte = Acte;
			C.Lieu = Lieu;
			C.ValeurButin = Butin;
			Canal->DiffuserCrime(C);
		}

		/** Fait passer `Secondes` de jeu, par petits pas */
		void Passer(float Secondes)
		{
			for (float T = 0.f; T < Secondes - 1e-4f; T += Pas)
			{
				Chaleur->Avancer(FMath::Min(Pas, Secondes - T));
			}
		}

		/** Met la chaleur à `Valeur` par des tirs de pistolet (2 points chacun), valeur paire */
		void MonterA(const FJoueur& J, int32 Valeur, const FVector& Lieu = FVector::ZeroVector)
		{
			for (int32 I = 0; I < Valeur / 2; ++I)
			{
				Crime(J, TEXT("TIR_PISTOLET"), Lieu);
			}
		}
	};
}

// ============================================================================================================
// 1. La chaleur monte
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04ChaleurTest, "HotPoint.T04.Chaleur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT04ChaleurTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT04;
	FBanc Banc;
	const TSharedPtr<FJoueur> A = Banc.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);

	int32 NbChaleur = 0;
	float Ancienne = -1.f;
	float Nouvelle = -1.f;
	Banc.Canal->OnChaleurChangee.AddLambda([&](AActor*, float Av, float Ap) { ++NbChaleur; Ancienne = Av; Nouvelle = Ap; });

	// vol de voiture : +10 (GAME_DESIGN : ChaleurActes.csv)
	Banc.Crime(*A, NAME_None, FVector::ZeroVector, EHotPointTypeCrime::VolVoiture);
	TestTrue(TEXT("Vol de voiture : chaleur 10, palier 1"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 10.f) && A->Etat->GetPalier() == 1);
	TestTrue(TEXT("« Chaleur changée » : une fois, de 0 à 10"), NbChaleur == 1 && FMath::IsNearlyEqual(Ancienne, 0.f) && FMath::IsNearlyEqual(Nouvelle, 10.f));

	// cambriolage de 450 pièces : 15 + 3 x 4,5 = 28,5
	Banc.Crime(*A, NAME_None, FVector::ZeroVector, EHotPointTypeCrime::Alarme, 450.f);
	TestTrue(TEXT("Cambriolage de 450 pièces : +28,5 (15 + 3 x 4,5) : chaleur 38,5, palier 2"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 38.5f, 0.01f) && A->Etat->GetPalier() == 2);

	// les actes des armes (GAME_DESIGN §6) : +1 couteau, +2 pistolet, +4 rafale de mitraillette, +10 rafale de mitrailleuse
	{
		FBanc B2;
		const TSharedPtr<FJoueur> X = B2.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);
		const struct { const TCHAR* Acte; float Points; } Cas[] = { { TEXT("COUP_COUTEAU"), 1.f }, { TEXT("TIR_PISTOLET"), 2.f }, { TEXT("RAFALE_MITRAILLETTE"), 4.f }, { TEXT("RAFALE_MITRAILLEUSE"), 10.f } };
		float Attendu = 0.f;
		for (const auto& C : Cas)
		{
			B2.Crime(*X, C.Acte);
			Attendu += C.Points;
			TestTrue(FString::Printf(TEXT("%s : +%.0f (chaleur %.0f)"), C.Acte, C.Points, Attendu), FMath::IsNearlyEqual(X->Etat->GetChaleur(), Attendu, 0.01f));
		}
	}

	// les paliers (GAME_DESIGN §5 : 1 à 25, 26 à 50, 51 à 75, 76 à 100)
	{
		FBanc B3;
		const TSharedPtr<FJoueur> X = B3.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);
		const struct { int32 Tirs; int32 Palier; } Cas[] = { { 12, 1 }, { 13, 2 }, { 25, 2 }, { 26, 3 }, { 37, 3 }, { 38, 4 }, { 50, 4 } };
		int32 Tires = 0;
		for (const auto& C : Cas)
		{
			while (Tires < C.Tirs)
			{
				B3.Crime(*X, TEXT("TIR_PISTOLET"));
				++Tires;
			}
			TestEqual(FString::Printf(TEXT("%d tirs de pistolet (chaleur %d) : palier %d"), C.Tirs, C.Tirs * 2, C.Palier), X->Etat->GetPalier(), C.Palier);
		}
		TestTrue(TEXT("Plafond : la chaleur ne dépasse pas 100"), FMath::IsNearlyEqual(X->Etat->GetChaleur(), 100.f));
		B3.Crime(*X, TEXT("RAFALE_MITRAILLEUSE"));
		TestTrue(TEXT("Toujours 100 après un crime de plus"), FMath::IsNearlyEqual(X->Etat->GetChaleur(), 100.f));
	}

	// la police n'a jamais de chaleur, un acte inconnu n'en donne pas
	{
		FBanc B4;
		const TSharedPtr<FJoueur> Policier = B4.NouveauJoueur(EHotPointEquipe::Police, FVector::ZeroVector);
		const TSharedPtr<FJoueur> Bandit = B4.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);
		B4.Crime(*Policier, TEXT("TIR_PISTOLET"));
		B4.Crime(*Policier, NAME_None, FVector::ZeroVector, EHotPointTypeCrime::VolVoiture);
		TestTrue(TEXT("Un policier n'a pas de chaleur et n'est pas recherché"), FMath::IsNearlyEqual(Policier->Etat->GetChaleur(), 0.f) && !Policier->Etat->EstRecherche());
		AddExpectedError(TEXT("Ligne introuvable dans Data/ChaleurActes.csv"), EAutomationExpectedErrorFlags::Contains, 1); // une faute de donnée se voit dans le journal
		B4.Crime(*Bandit, TEXT("ACTE_QUI_N_EXISTE_PAS"));
		TestTrue(TEXT("Un acte inconnu ne donne aucun point"), FMath::IsNearlyEqual(Bandit->Etat->GetChaleur(), 0.f));
	}
	return true;
}

// ============================================================================================================
// 2. « Se faire oublier »
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04OubliTest, "HotPoint.T04.Oubli", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT04OubliTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT04;

	// ---- 20 de chaleur (palier 1) : 0 après 60 s ----
	{
		FBanc B;
		const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);
		B.MonterA(*A, 20);
		int32 NbStatut = 0;
		bool bDernierStatut = true;
		B.Canal->OnStatutRechercheChange.AddLambda([&](AActor*, bool b) { ++NbStatut; bDernierStatut = b; });
		TestTrue(TEXT("20 de chaleur, recherché"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 20.f) && A->Etat->EstRecherche());
		B.Passer(30.f);
		TestTrue(TEXT("Après 30 s sans être vu : la barre est à moitié, la chaleur n'a pas bougé"), FMath::IsNearlyEqual(A->Etat->GetOubli(), 0.5f, 0.02f) && FMath::IsNearlyEqual(A->Etat->GetChaleur(), 20.f));
		B.Passer(29.f);
		TestTrue(TEXT("Après 59 s : toujours 20"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 20.f));
		B.Passer(2.f);
		TestTrue(TEXT("Après 61 s : chaleur 0 et la barre repart de zéro"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 0.f) && FMath::IsNearlyEqual(A->Etat->GetOubli(), 0.f));
		TestTrue(TEXT("Chaleur 0 : le statut recherché disparaît (événement « plus recherché »)"), !A->Etat->EstRecherche() && NbStatut == 1 && !bDernierStatut);
	}

	// ---- 60 de chaleur (palier 3) : 50 après 60 s, 25 après 120 s, 0 après 180 s ----
	{
		FBanc B;
		const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);
		B.MonterA(*A, 60);
		TestEqual(TEXT("60 de chaleur : palier 3"), A->Etat->GetPalier(), 3);
		B.Passer(61.f);
		TestTrue(TEXT("60 s plus tard : la chaleur est au sommet du palier 2 (50)"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 50.f) && A->Etat->GetPalier() == 2);
		B.Passer(60.f);
		TestTrue(TEXT("60 s de plus : sommet du palier 1 (25)"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 25.f) && A->Etat->GetPalier() == 1);
		B.Passer(60.f);
		TestTrue(TEXT("60 s de plus : 0, plus recherché"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 0.f) && !A->Etat->EstRecherche());
	}

	// ---- vu par un policier : la barre se fige ; vu plus de 3 s : retour à zéro ----
	{
		FBanc B;
		const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);
		B.MonterA(*A, 20);
		B.Passer(30.f);
		const float Barre = A->Etat->GetOubli();
		B.Canal->DiffuserVuParPolice(A->Pion.Get(), true);
		B.Passer(2.f);
		TestTrue(TEXT("Vu depuis 2 s : la barre est figée"), FMath::IsNearlyEqual(A->Etat->GetOubli(), Barre, 0.001f) && Barre > 0.4f);
		B.Passer(1.5f);
		TestTrue(TEXT("Vu depuis 3,5 s : la barre est retombée à zéro"), FMath::IsNearlyEqual(A->Etat->GetOubli(), 0.f));
		B.Passer(20.f);
		TestTrue(TEXT("Toujours vu : rien ne se remplit"), FMath::IsNearlyEqual(A->Etat->GetOubli(), 0.f) && FMath::IsNearlyEqual(A->Etat->GetChaleur(), 20.f));
		B.Canal->DiffuserVuParPolice(A->Pion.Get(), false);
		B.Passer(30.f);
		TestTrue(TEXT("Plus vu : la barre se remplit de nouveau"), FMath::IsNearlyEqual(A->Etat->GetOubli(), 0.5f, 0.02f));
	}

	// ---- butin (x0,5), planque (x2), les deux ----
	{
		const struct { bool bButin; bool bPlanque; float Duree; const TCHAR* Nom; } Cas[] = {
			{ true, false, 120.f, TEXT("Avec du butin : 120 s au lieu de 60") },
			{ false, true, 30.f, TEXT("En planque : 30 s au lieu de 60") },
			{ true, true, 60.f, TEXT("En planque avec du butin : 60 s (x2 puis x0,5)") } };
		for (const auto& C : Cas)
		{
			FBanc B;
			const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);
			B.MonterA(*A, 20);
			B.Canal->DiffuserButinPorte(A->Pion.Get(), C.bButin);
			B.Canal->DiffuserPlanque(A->Pion.Get(), C.bPlanque);
			B.Passer(C.Duree - 2.f);
			const bool bAvant = FMath::IsNearlyEqual(A->Etat->GetChaleur(), 20.f);
			B.Passer(4.f);
			TestTrue(FString::Printf(TEXT("%s (encore 20 à %.0f s, 0 à %.0f s)"), C.Nom, C.Duree - 2.f, C.Duree + 2.f), bAvant && FMath::IsNearlyEqual(A->Etat->GetChaleur(), 0.f));
		}
	}

	// ---- palier 4 : on ne se fait oublier qu'en planque ----
	{
		FBanc B;
		const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);
		B.MonterA(*A, 80);
		TestEqual(TEXT("80 de chaleur : palier 4"), A->Etat->GetPalier(), 4);
		B.Passer(200.f);
		TestTrue(TEXT("Palier 4 sans planque : rien ne bouge en 200 s"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 80.f) && FMath::IsNearlyEqual(A->Etat->GetOubli(), 0.f));
		B.Canal->DiffuserPlanque(A->Pion.Get(), true);
		B.Passer(32.f);
		TestTrue(TEXT("Palier 4 en planque : −1 palier en 30 s (chaleur 75)"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 75.f) && A->Etat->GetPalier() == 3);
	}

	// ---- changer de voiture : +1/3 de barre, une seule fois par palier ----
	{
		FBanc B;
		const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);
		AActor* Voiture1 = NewObject<AActor>(GetTransientPackage());
		AActor* Voiture2 = NewObject<AActor>(GetTransientPackage());
		B.MonterA(*A, 20);

		B.Canal->DiffuserMonte(A->Pion.Get(), Voiture1);
		TestTrue(TEXT("Première voiture : pas de bonus"), FMath::IsNearlyEqual(A->Etat->GetOubli(), 0.f));
		B.Canal->DiffuserMonte(A->Pion.Get(), Voiture2);
		TestTrue(TEXT("Une autre voiture : +1/3 de barre"), FMath::IsNearlyEqual(A->Etat->GetOubli(), 1.f / 3.f, 0.001f));
		B.Canal->DiffuserMonte(A->Pion.Get(), Voiture1);
		TestTrue(TEXT("Encore une autre : pas de deuxième bonus dans le même palier"), FMath::IsNearlyEqual(A->Etat->GetOubli(), 1.f / 3.f, 0.001f));

		// un nouveau délit remet la barre à zéro ; en changeant de palier le bonus se renouvelle
		B.MonterA(*A, 10);
		TestTrue(TEXT("Nouveau délit : la barre repart de zéro, nouveau palier (2)"), FMath::IsNearlyEqual(A->Etat->GetOubli(), 0.f) && A->Etat->GetPalier() == 2);
		B.Canal->DiffuserMonte(A->Pion.Get(), Voiture2);
		TestTrue(TEXT("Nouveau palier : le bonus de voiture se renouvelle"), FMath::IsNearlyEqual(A->Etat->GetOubli(), 1.f / 3.f, 0.001f));
	}

	// ---- un nouveau délit remet la barre à zéro ----
	{
		FBanc B;
		const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);
		B.MonterA(*A, 20);
		B.Passer(30.f);
		TestTrue(TEXT("Barre à moitié"), A->Etat->GetOubli() > 0.4f);
		B.Crime(*A, TEXT("COUP_COUTEAU"));
		TestTrue(TEXT("Un coup de couteau de plus : la chaleur monte (21) et la barre est à zéro"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 21.f) && FMath::IsNearlyEqual(A->Etat->GetOubli(), 0.f));
	}
	return true;
}

// ============================================================================================================
// 3. La zone de recherche donnée à la police
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04ZoneTest, "HotPoint.T04.Zone", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT04ZoneTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT04;

	// palier, chaleur de départ, rayon [cm], période [s], durée de l'essai [s], nombre de zones attendu (une tout de suite, puis une par période)
	const struct { int32 Palier; int32 Chaleur; float RayonCm; float Periode; float Duree; int32 Zones; } Cas[] = {
		{ 1, 20, 30000.f, 60.f, 125.f, 3 },
		{ 2, 30, 15000.f, 30.f, 125.f, 5 },
		{ 3, 60, 5000.f, 10.f, 55.f, 6 },
		{ 4, 90, 1000.f, 5.f, 22.f, 5 } };

	const FVector Joueur(10000.0, -4000.0, 0.0);
	const FVector Delit(2000.0, 1500.0, 0.0);

	for (const auto& C : Cas)
	{
		FBanc B;
		const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit, Joueur);
		TArray<FVector> Centres;
		TArray<float> Rayons;
		B.Canal->OnZoneRecherche.AddLambda([&](AActor*, const FVector& Centre, float Rayon) { Centres.Add(Centre); Rayons.Add(Rayon); });
		B.MonterA(*A, C.Chaleur, Delit);
		TestEqual(FString::Printf(TEXT("%d de chaleur : palier %d"), C.Chaleur, C.Palier), A->Etat->GetPalier(), C.Palier);

		// vu en permanence : la chaleur ne redescend pas pendant l'essai
		B.Canal->DiffuserVuParPolice(A->Pion.Get(), true);
		Centres.Reset();
		Rayons.Reset();
		B.Crime(*A, TEXT("COUP_COUTEAU"), Delit); // un délit de plus : la première zone est donnée tout de suite
		B.Passer(C.Duree);

		TestEqual(FString::Printf(TEXT("Palier %d : %d zones en %.0f s (une tout de suite, puis toutes les %.0f s)"), C.Palier, C.Zones, C.Duree, C.Periode), Centres.Num(), C.Zones);
		bool bRayon = Rayons.Num() > 0;
		bool bDedans = Centres.Num() > 0;
		bool bBouge = false;
		for (int32 I = 0; I < Centres.Num(); ++I)
		{
			bRayon &= FMath::IsNearlyEqual(Rayons[I], C.RayonCm, 0.5f);
			if (C.Palier >= 2)
			{
				bDedans &= FVector::Dist(Centres[I], Joueur) <= Rayons[I]; // le joueur est toujours dans la zone des paliers 2 à 4
				bDedans &= FVector::Dist(Centres[I], Joueur) <= Rayons[I] * 0.5 + 1.0; // mais pas au milieu : décalage d'au plus la moitié du rayon
				bBouge |= I > 0 && !Centres[I].Equals(Centres[I - 1], 1.0);
			}
			else
			{
				bDedans &= Centres[I].Equals(Delit, 1.0); // palier 1 : centrée sur le dernier délit
			}
		}
		TestTrue(FString::Printf(TEXT("Palier %d : rayon %.0f m"), C.Palier, C.RayonCm / 100.f), bRayon);
		TestTrue(C.Palier >= 2 ? FString::Printf(TEXT("Palier %d : le joueur est toujours dans la zone (décalage d'au plus la moitié du rayon)"), C.Palier) : FString(TEXT("Palier 1 : zone centrée sur le dernier délit")), bDedans);
		if (C.Palier >= 2)
		{
			TestTrue(FString::Printf(TEXT("Palier %d : le centre change d'une zone à l'autre (jamais la position exacte, jamais en continu)"), C.Palier), bBouge);
		}

		UHotPointChaleur::FZone Derniere;
		TestTrue(FString::Printf(TEXT("Palier %d : la dernière zone se relit"), C.Palier), B.Chaleur->DerniereZone(A->Etat.Get(), Derniere) && FMath::IsNearlyEqual(Derniere.RayonCm, C.RayonCm, 0.5f));
	}

	// sans chaleur : aucune zone ; un policier : aucune zone
	{
		FBanc B;
		const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit, Joueur);
		int32 Zones = 0;
		B.Canal->OnZoneRecherche.AddLambda([&](AActor*, const FVector&, float) { ++Zones; });
		B.Passer(130.f);
		TestEqual(TEXT("Sans chaleur : aucune zone donnée à la police"), Zones, 0);
	}
	return true;
}

// ============================================================================================================
// 4. Le statut recherché et l'alarme d'une voiture volée
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04RechercheTest, "HotPoint.T04.Recherche", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT04RechercheTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT04;

	FBanc B;
	const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);
	const TSharedPtr<FJoueur> Policier = B.NouveauJoueur(EHotPointEquipe::Police, FVector::ZeroVector);

	int32 NbStatut = 0;
	bool bStatut = false;
	B.Canal->OnStatutRechercheChange.AddLambda([&](AActor* J, bool b) { ++NbStatut; bStatut = b; });
	int32 NbCrimes = 0;
	FHotPointCrime Dernier;
	B.Canal->OnCrime.AddLambda([&](const FHotPointCrime& C) { ++NbCrimes; Dernier = C; });

	TestFalse(TEXT("Au départ, personne n'est recherché"), A->Etat->EstRecherche());

	// un crime rend recherché, une seule fois
	B.Crime(*A, TEXT("TIR_PISTOLET"));
	TestTrue(TEXT("Un tir : recherché, événement « recherché » diffusé"), A->Etat->EstRecherche() && NbStatut == 1 && bStatut);
	B.Crime(*A, TEXT("TIR_PISTOLET"));
	TestEqual(TEXT("Un deuxième tir : toujours une seule annonce"), NbStatut, 1);

	// un policier n'est jamais recherché
	B.Crime(*Policier, TEXT("TIR_PISTOLET"));
	TestFalse(TEXT("Un policier qui tire n'est pas recherché"), Policier->Etat->EstRecherche());

	// chaleur 0 : plus recherché
	B.Passer(120.f);
	TestTrue(TEXT("Après 120 s sans être vu (chaleur 4) : chaleur 0, plus recherché"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 0.f) && !A->Etat->EstRecherche() && NbStatut == 2 && !bStatut);

	// l'alarme d'une voiture volée : crime « vol de voiture », +10, recherché
	{
		AActor* Voiture = NewObject<AActor>(GetTransientPackage());
		NbCrimes = 0;
		NbStatut = 0;
		B.Canal->DiffuserVoitureVolee(Voiture, A->Pion.Get());
		TestTrue(TEXT("Voiture volée : l'alarme déclenche un crime « vol de voiture » commis par le voleur"), NbCrimes == 1 && Dernier.Type == EHotPointTypeCrime::VolVoiture && Dernier.Auteur == A->Pion.Get());
		TestTrue(TEXT("Voiture volée : chaleur 10 (palier 1) et recherché"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 10.f) && A->Etat->EstRecherche() && NbStatut == 1 && bStatut);
	}

	// un policier qui vole une voiture : crime signalé, mais pas de chaleur ni de statut
	{
		AActor* Voiture = NewObject<AActor>(GetTransientPackage());
		B.Canal->DiffuserVoitureVolee(Voiture, Policier->Pion.Get());
		TestTrue(TEXT("Un policier qui prend une voiture garée : ni chaleur ni statut recherché"), FMath::IsNearlyEqual(Policier->Etat->GetChaleur(), 0.f) && !Policier->Etat->EstRecherche());
	}

	// l'état d'un personnage assis dans une voiture se retrouve par la voiture qui l'emporte
	{
		TSharedPtr<FJoueur> C = B.NouveauJoueur(EHotPointEquipe::Bandit, FVector::ZeroVector);
		TStrongObjectPtr<APawn> Voiture(NewObject<APawn>(GetTransientPackage()));
		TStrongObjectPtr<USceneComponent> RacineVoiture(NewObject<USceneComponent>(Voiture.Get()));
		Voiture->SetRootComponent(RacineVoiture.Get());
		Voiture->SetPlayerState(C->Etat.Get());
		// le personnage n'a plus d'état propre (il n'est plus possédé) mais il est attaché à la voiture
		C->Pion->SetPlayerState(nullptr);
		C->Racine->AttachToComponent(RacineVoiture.Get(), FAttachmentTransformRules::KeepWorldTransform);
		TestTrue(TEXT("Un personnage dans une voiture retrouve l'état de son joueur"), AHotPointEtatJoueur::De(C->Pion.Get()) == C->Etat.Get());
	}
	return true;
}

#endif
