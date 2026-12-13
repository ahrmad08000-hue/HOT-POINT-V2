// Tests automatiques de la tâche T04b, la piste (fiche TASKS/T04b-piste.md, lot 1 : les actes de chaleur et le statut recherché).
//   HotPoint.T04b.Tables : Data/ChaleurActes.csv dit ce que dit la fiche (points, sorte, signalement, rend_recherche ; A1 à A8)
//   HotPoint.T04b.Statut : un délit discret donne un peu de chaleur sans rendre recherché ; un vol remarqué, une alarme, un tir, oui
// Comme T04 : pas de monde, le canal d'événements, la chaleur et les crimes sont branchés à la main. Les CIBLES viennent de la fiche
// (écrites ici en dur, exprès : c'est la fiche que l'on vérifie).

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

namespace HotPointT04b
{
	/** Un joueur d'essai : son état et son pion */
	struct FJoueur
	{
		TStrongObjectPtr<AHotPointEtatJoueur> Etat;
		TStrongObjectPtr<APawn> Pion;
		TStrongObjectPtr<USceneComponent> Racine;
	};

	/** Une partie minimale : le canal, la chaleur et les crimes, branchés comme dans le jeu (même banc que T04) */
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

		TSharedPtr<FJoueur> NouveauJoueur(EHotPointEquipe Equipe)
		{
			TSharedPtr<FJoueur> J = MakeShared<FJoueur>();
			J->Etat.Reset(NewObject<AHotPointEtatJoueur>(GetTransientPackage()));
			J->Pion.Reset(NewObject<APawn>(GetTransientPackage()));
			J->Racine.Reset(NewObject<USceneComponent>(J->Pion.Get()));
			J->Pion->SetRootComponent(J->Racine.Get());
			J->Pion->SetPlayerState(J->Etat.Get());
			J->Etat->ServeurDefinirEquipe(Equipe);
			Joueurs.Add(J);
			return J;
		}

		void Crime(const FJoueur& J, FName Acte, EHotPointTypeCrime Type, float Butin = 0.f)
		{
			FHotPointCrime C;
			C.Type = Type;
			C.Auteur = J.Pion.Get();
			C.Acte = Acte;
			C.ValeurButin = Butin;
			Canal->DiffuserCrime(C);
		}
	};

	/** Une ligne attendue de ChaleurActes.csv (fiche T04b, A1 à A8 ; JEU-piste §6) */
	struct FActeAttendu
	{
		const TCHAR* Nom;
		float Points;
		bool bViolence;
		const TCHAR* Signalement;
		bool bRendRecherche;
	};
}

// ============================================================================================================
// 1. La table des actes
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04bTablesTest, "HotPoint.T04b.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT04bTablesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT04b;
	using namespace HotPointTablesJeu;

	const FActeAttendu Attendus[] = {
		{ TEXT("COUP_COUTEAU"), 1.f, true, TEXT(""), true },
		{ TEXT("TIR_PISTOLET"), 2.f, true, TEXT("COUP_DE_FEU"), true },
		{ TEXT("RAFALE_MITRAILLETTE"), 4.f, true, TEXT("RAFALE"), true },
		{ TEXT("RAFALE_MITRAILLEUSE"), 10.f, true, TEXT("RAFALE"), true },
		{ TEXT("CAMBRIOLAGE"), 15.f, false, TEXT(""), true },
		{ TEXT("BUTIN_PAR_100_PIECES"), 3.f, false, TEXT(""), false },
		{ TEXT("VOL_VOITURE"), 10.f, false, TEXT(""), true },
		{ TEXT("VOL_VOITURE_POLICE"), 20.f, true, TEXT(""), true },
		{ TEXT("PERCUTER_POLICIER"), 10.f, true, TEXT(""), true },
		{ TEXT("RENVERSER_POLICIER"), 20.f, true, TEXT(""), true },
		{ TEXT("CAMBRIOLAGE_DISCRET"), 2.f, false, TEXT(""), false },
		{ TEXT("VOL_CIVIL_DISCRET"), 2.f, false, TEXT(""), false },
		{ TEXT("VOL_CIVIL_REMARQUE"), 2.f, false, TEXT(""), true },
		{ TEXT("VOL_CIVIL_ARRACHE"), 5.f, false, TEXT(""), true },
		{ TEXT("DEGRADATION"), 2.f, false, TEXT(""), false },
		{ TEXT("SABOTAGE"), 10.f, false, TEXT(""), false },
		{ TEXT("ALARME_GRAND_COUP"), 20.f, false, TEXT(""), true },
		{ TEXT("CAISSE_LINGOTS"), 15.f, false, TEXT(""), true },
		{ TEXT("VOL_ETALAGE"), 2.f, false, TEXT(""), true },
		{ TEXT("RETRAIT_CARTE_VOLEE"), 2.f, false, TEXT(""), false },
		{ TEXT("BRAQUAGE_CIVIL"), 10.f, true, TEXT(""), true },
		{ TEXT("BRAQUAGE_GERANT"), 20.f, true, TEXT(""), true },
		{ TEXT("BRAQUAGE_GERANT_REUSSI"), 0.f, false, TEXT(""), false },
		{ TEXT("MENACE_EMPLOYE_CLE"), 0.f, false, TEXT(""), false },
		{ TEXT("CIVIL_TUE"), 10.f, true, TEXT(""), true },
		{ TEXT("GERANT_TUE"), 20.f, true, TEXT(""), true },
		{ TEXT("VITRE_BRISEE"), 2.f, false, TEXT(""), true },
	};

	const TArray<FName> Noms = NomsActesChaleur();
	TestEqual(TEXT("ChaleurActes.csv : autant de lignes que d'actes dans la fiche (27)"), Noms.Num(), (int32)UE_ARRAY_COUNT(Attendus));

	for (const FActeAttendu& A : Attendus)
	{
		FHotPointLigneActeChaleur Ligne;
		if (!TestTrue(FString::Printf(TEXT("%s : présent dans ChaleurActes.csv"), A.Nom), TrouverActeChaleur(A.Nom, Ligne)))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("%s : %.0f points"), A.Nom, A.Points), FMath::IsNearlyEqual(Ligne.points, A.Points));
		TestTrue(FString::Printf(TEXT("%s : sorte (violence = %d)"), A.Nom, A.bViolence ? 1 : 0), Ligne.violence == A.bViolence);
		TestTrue(FString::Printf(TEXT("%s : signalement « %s »"), A.Nom, A.Signalement), Ligne.signalement == FName(A.Signalement));
		TestTrue(FString::Printf(TEXT("%s : rend recherché = %d"), A.Nom, A.bRendRecherche ? 1 : 0), Ligne.rend_recherche == A.bRendRecherche);
	}

	// règle 10 : seuls les tirs ont un signalement à eux ; les marqueurs sont à 0 point et ne rendent pas recherché
	for (const FName Nom : Noms)
	{
		FHotPointLigneActeChaleur Ligne;
		if (!TrouverActeChaleur(Nom, Ligne))
		{
			continue;
		}
		if (!Ligne.signalement.IsNone())
		{
			TestTrue(FString::Printf(TEXT("%s : un signalement à lui, donc une violence (un tir)"), *Nom.ToString()), Ligne.violence);
		}
		if (FMath::IsNearlyZero(Ligne.points))
		{
			TestFalse(FString::Printf(TEXT("%s : marqueur à 0 point, ne rend pas recherché"), *Nom.ToString()), Ligne.rend_recherche);
		}
	}
	return true;
}

// ============================================================================================================
// 2. Le statut recherché
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04bStatutTest, "HotPoint.T04b.Statut", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT04bStatutTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT04b;

	// vol en douce, de dos, sans témoin : un peu de chaleur, pas recherché (décision du créateur du 07/11, « Ne s'aperçoit de rien »)
	{
		FBanc B;
		const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit);
		B.Crime(*A, TEXT("VOL_CIVIL_DISCRET"), EHotPointTypeCrime::ButinPorte, 30.f);
		TestTrue(TEXT("Vol discret : de la chaleur (2 + 3 x 0,3)"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 2.9f, 0.01f));
		TestFalse(TEXT("Vol discret : pas recherché"), A->Etat->EstRecherche());

		// le même bandit vole ensuite devant un témoin : remarqué, recherché
		B.Crime(*A, TEXT("VOL_CIVIL_REMARQUE"), EHotPointTypeCrime::ButinPorte, 0.f);
		TestTrue(TEXT("Vol devant un témoin : recherché"), A->Etat->EstRecherche());
	}

	// vol à l'arraché : recherché
	{
		FBanc B;
		const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit);
		B.Crime(*A, TEXT("VOL_CIVIL_ARRACHE"), EHotPointTypeCrime::ButinPorte, 0.f);
		TestTrue(TEXT("Vol à l'arraché : 5 de chaleur, recherché"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 5.f) && A->Etat->EstRecherche());
	}

	// petit lieu crocheté : 2 de chaleur, pas recherché ; gros lieu crocheté : l'alarme silencieuse rend recherché (S22)
	{
		FBanc B;
		const TSharedPtr<FJoueur> Petit = B.NouveauJoueur(EHotPointEquipe::Bandit);
		B.Crime(*Petit, TEXT("CAMBRIOLAGE_DISCRET"), EHotPointTypeCrime::ButinPorte, 0.f);
		TestTrue(TEXT("Petit lieu crocheté : 2 de chaleur, pas recherché"), FMath::IsNearlyEqual(Petit->Etat->GetChaleur(), 2.f) && !Petit->Etat->EstRecherche());

		const TSharedPtr<FJoueur> Gros = B.NouveauJoueur(EHotPointEquipe::Bandit);
		B.Crime(*Gros, TEXT("CAMBRIOLAGE_DISCRET"), EHotPointTypeCrime::Alarme, 0.f);
		TestTrue(TEXT("Gros lieu crocheté (Alarme / CAMBRIOLAGE_DISCRET) : recherché"), Gros->Etat->EstRecherche());
	}

	// marqueurs et sabotage : aucun statut ; un acte inconnu : recherché par prudence ; un tir : recherché
	{
		FBanc B;
		const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit);
		B.Crime(*A, TEXT("BRAQUAGE_GERANT_REUSSI"), EHotPointTypeCrime::ButinPorte, 0.f);
		B.Crime(*A, TEXT("MENACE_EMPLOYE_CLE"), EHotPointTypeCrime::ButinPorte, 0.f);
		TestTrue(TEXT("Marqueurs : ni chaleur ni statut"), FMath::IsNearlyZero(A->Etat->GetChaleur()) && !A->Etat->EstRecherche());
		B.Crime(*A, TEXT("SABOTAGE"), EHotPointTypeCrime::ButinPorte, 0.f);
		TestTrue(TEXT("Coffret coupé (SABOTAGE) : 10 de chaleur, pas recherché"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 10.f) && !A->Etat->EstRecherche());

		// l'acte inconnu est cherché deux fois (chaleur, statut) : deux lignes d'erreur attendues au journal
		AddExpectedErrorPlain(TEXT("Ligne introuvable dans Data/ChaleurActes.csv : 'ACTE_INCONNU_T04B'"), EAutomationExpectedErrorFlags::Contains, 2);
		const TSharedPtr<FJoueur> I = B.NouveauJoueur(EHotPointEquipe::Bandit);
		B.Crime(*I, TEXT("ACTE_INCONNU_T04B"), EHotPointTypeCrime::ButinPorte, 0.f);
		TestTrue(TEXT("Acte inconnu de la table : recherché, comme avant (prudence)"), I->Etat->EstRecherche());

		const TSharedPtr<FJoueur> T = B.NouveauJoueur(EHotPointEquipe::Bandit);
		B.Crime(*T, TEXT("TIR_PISTOLET"), EHotPointTypeCrime::Tir, 0.f);
		TestTrue(TEXT("Un tir : recherché"), T->Etat->EstRecherche());
	}

	// braquer un employé : violence, 20, recherché ; un policier n'est jamais recherché
	{
		FBanc B;
		const TSharedPtr<FJoueur> A = B.NouveauJoueur(EHotPointEquipe::Bandit);
		B.Crime(*A, TEXT("BRAQUAGE_GERANT"), EHotPointTypeCrime::ButinPorte, 0.f);
		TestTrue(TEXT("Braquage d'un employé : 20 de chaleur, recherché"), FMath::IsNearlyEqual(A->Etat->GetChaleur(), 20.f) && A->Etat->EstRecherche());

		const TSharedPtr<FJoueur> P = B.NouveauJoueur(EHotPointEquipe::Police);
		B.Crime(*P, TEXT("VOL_CIVIL_ARRACHE"), EHotPointTypeCrime::ButinPorte, 0.f);
		TestFalse(TEXT("Un policier n'est jamais recherché"), P->Etat->EstRecherche());
	}

	// la règle seule : les types de GAME_DESIGN §8 rendent toujours recherché
	{
		FHotPointCrime C;
		C.Acte = TEXT("VOL_CIVIL_DISCRET");
		C.Type = EHotPointTypeCrime::ObjetIllegalSorti;
		TestTrue(TEXT("Arme sortie dehors : recherché, quel que soit l'acte"), UHotPointCrimes::RendRecherche(C));
		C.Type = EHotPointTypeCrime::ButinPorte;
		TestFalse(TEXT("ButinPorte avec un acte discret : pas recherché"), UHotPointCrimes::RendRecherche(C));
		C.Acte = NAME_None;
		TestFalse(TEXT("ButinPorte sans acte : pas recherché (le sac visible a sa propre règle)"), UHotPointCrimes::RendRecherche(C));
	}
	return true;
}

#endif
