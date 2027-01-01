// T11 (19/12) : les cinq armes du joueur neuf et le personnage du lobby (fiche TASKS/T11-armes-lobby.md)

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Core/HotPointEtatJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Personnages/HotPointApparenceEtat.h"
#include "Personnages/HotPointProfilPersonnage.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointLobby.h"
#include "Salon/HotPointSalon.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "Weapons/HotPointArmesMains.h"

namespace
{
	AHotPointEtatJoueur* JoueurT11(UWorld* Monde, EHotPointEquipe Camp)
	{
		APlayerController* PC = Monde->SpawnActor<APlayerController>();
		AHotPointEtatJoueur* PS = Monde->SpawnActor<AHotPointEtatJoueur>();
		PS->SetOwner(PC);
		PS->SetPlayerName(TEXT("T11Essai"));
		PC->PlayerState = PS;
		PS->ServeurDefinirEquipe(Camp);
		return PS;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT11Armes, FHotPointTR1Test, "HotPoint.T11.ArmesEnMain", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT11Armes::RunTest(const FString&)
{
	HotPointBoutique::Recharger();
	auto Existe = [this](FName Arme, const TCHAR* Quoi, const FString& Chemin)
	{
		if (!Chemin.IsEmpty())
		{
			TestTrue(FString::Printf(TEXT("%s : %s présent (%s)"), *Arme.ToString(), Quoi, *Chemin), FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Chemin)));
		}
	};
	// toute arme vendue se tient, et tout ce que sa ligne nomme existe
	int32 Armes = 0;
	for (const FHotPointArticle& A : HotPointBoutique::Articles())
	{
		if (A.Categorie == EHotPointCategorieArticle::Arme)
		{
			++Armes;
			TestTrue(FString::Printf(TEXT("%s : se tient en main"), *A.Nom.ToString()), UHotPointLobby::ArmeTenable(A.Objet));
		}
	}
	TestTrue(TEXT("la boutique vend des armes"), Armes >= 7);
	TestEqual(TEXT("sept armes à feu tenues"), HotPointArmesMains::Toutes().Num(), 7);
	for (const TPair<FName, FHotPointArmeMains>& P : HotPointArmesMains::Toutes())
	{
		const FHotPointArmeMains& M = P.Value;
		FHotPointLigneArme L;
		FHotPointLigneArmeTir T;
		TestTrue(FString::Printf(TEXT("%s : a ses règles et son tir"), *P.Key.ToString()), HotPointTablesJeu::TrouverArme(P.Key, L) && HotPointArmesDonnees::TrouverTir(P.Key, T));
		TestEqual(FString::Printf(TEXT("%s : sa case"), *P.Key.ToString()), M.Case, P.Key == TEXT("PISTOLET") ? 1 : 0);
		TestFalse(FString::Printf(TEXT("%s : a un objet"), *P.Key.ToString()), M.Classe.IsEmpty());
		Existe(P.Key, TEXT("objet"), M.Classe);
		Existe(P.Key, TEXT("modèle"), M.Corps);
		Existe(P.Key, TEXT("geste"), M.GesteTir);
		Existe(P.Key, TEXT("son"), M.SonTir);
		Existe(P.Key, TEXT("éclair"), M.Eclair);
		for (const FHotPointPieceMains& Q : M.Pieces) { Existe(P.Key, TEXT("pièce"), Q.Maillage); }
		if (T.lunette) { TestTrue(FString::Printf(TEXT("%s : sa lunette a une mire"), *P.Key.ToString()), M.bMire); }
		if (M.bMire) { TestTrue(FString::Printf(TEXT("%s : le guidon est devant la hausse"), *P.Key.ToString()), M.Guidon.Y > M.Hausse.Y + 10.f); }
	}

	// le prêt d'essai : fermé de base, et seulement son camp
	HotPointTR1::FMonde W(TEXT("T11_Armes"));
	AHotPointEtatJoueur* PS = JoueurT11(W.Monde, EHotPointEquipe::Police);
	UHotPointSalon* S = UHotPointSalon::De(PS);
	if (!S)
	{
		S = NewObject<UHotPointSalon>(PS, TEXT("SalonEssai"));
		S->RegisterComponent();
	}
	UGameplayStatics::DeleteGameInSlot(S->CaseSauvegarde(), 0);
	S->ServeurProfilNeuf();
	IConsoleVariable* Pret = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Lobby.ArmesOuvertes"));
	const FHotPointArticle* Precision = HotPointBoutique::Articles().FindByPredicate([](const FHotPointArticle& A) { return A.Objet == TEXT("FUSIL_PRECISION") && A.PourCamp(true); });
	const FHotPointArticle* Interdite = HotPointBoutique::Articles().FindByPredicate([](const FHotPointArticle& A) { return A.Categorie == EHotPointCategorieArticle::Arme && !A.PourCamp(true); });
	if (TestNotNull(TEXT("fusil de précision de la police"), Precision) && TestNotNull(TEXT("une arme de voleur"), Interdite))
	{
		FString Raison;
		UHotPointLobby::EstPretee(*Precision); // crée l'interrupteur
		Pret = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Lobby.ArmesOuvertes"));
		const int32 Avant = Pret->GetInt();
		Pret->Set(0, ECVF_SetByConsole);
		TestFalse(TEXT("sans prêt : il faut l'acheter"), S->ServeurEquiper(Precision->Nom, 1, &Raison));
		Pret->Set(1, ECVF_SetByConsole);
		TestTrue(TEXT("prêtée : elle s'équipe sans achat"), S->ServeurEquiper(Precision->Nom, 1, &Raison) && S->GetChoix().Arme == Precision->Nom);
		TestFalse(TEXT("prêtée : pas celle de l'autre camp"), S->ServeurEquiper(Interdite->Nom, 1, &Raison));
		Pret->Set(Avant, ECVF_SetByConsole);
	}
	UGameplayStatics::DeleteGameInSlot(S->CaseSauvegarde(), 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT11Personnage, FHotPointTR1Test, "HotPoint.T11.Personnage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT11Personnage::RunTest(const FString&)
{
	// jamais le personnage enregistré du créateur : un emplacement d'essai
	const FString LigneAvant = FCommandLine::Get();
	FCommandLine::Append(TEXT(" -ProfilPersonnage=EssaiT11"));
	const FString Case = UHotPointProfilPersonnage::Emplacement(nullptr);
	if (!TestTrue(TEXT("emplacement d'essai"), Case.Contains(TEXT("EssaiT11"))))
	{
		FCommandLine::Set(*LigneAvant);
		return false;
	}
	UGameplayStatics::DeleteGameInSlot(Case, 0);
	{
		HotPointTR1::FMonde W(TEXT("T11_Personnage"));
		AHotPointEtatJoueur* PS = JoueurT11(W.Monde, EHotPointEquipe::Bandit);
		UHotPointApparenceEtat* E = UHotPointApparenceEtat::De(PS);
		if (!E)
		{
			E = NewObject<UHotPointApparenceEtat>(PS, TEXT("ApparenceEssai"));
			E->RegisterComponent();
		}
		FString Raison;
		FHotPointApparence A = HotPointPersonnages::ParDefaut(EHotPointEquipe::Bandit);
		A.Tenue = TEXT("CAGOULE");
		A.Peau = 5;
		UHotPointLobby::ForcerActif(true);
		TestTrue(TEXT("au lobby : choix accepté"), E->ServeurAppliquer(A, Raison) && E->GetApparence() == A);
		A.Peau = 2;
		TestTrue(TEXT("au lobby : on change encore"), E->ServeurAppliquer(A, Raison) && E->GetApparence().Peau == 2);
		FHotPointApparence Triche = A;
		Triche.Tenue = TEXT("UNIFORME");
		TestFalse(TEXT("au lobby : pas l'uniforme chez les voleurs"), E->ServeurAppliquer(Triche, Raison));
		UHotPointLobby::ForcerActif(false);
		Triche = A;
		Triche.Peau = 7;
		TestFalse(TEXT("en ville : plus de changement"), E->ServeurAppliquer(Triche, Raison));
		TestTrue(TEXT("en ville : rien n'a bougé"), E->GetApparence() == A);
		UHotPointLobby::ForcerActif(TOptional<bool>());
	}
	// une tenue par camp, le même visage
	UGameplayStatics::DeleteGameInSlot(Case, 0);
	FHotPointApparence V = HotPointPersonnages::ParDefaut(EHotPointEquipe::Bandit), P = V, Lu;
	V.Tenue = TEXT("CAGOULE");
	V.Peau = P.Peau = 4;
	P.Tenue = TEXT("UNIFORME_KEPI");
	TestTrue(TEXT("enregistrer les deux camps"), UHotPointProfilPersonnage::EnregistrerPourCamp(nullptr, V, false) && UHotPointProfilPersonnage::EnregistrerPourCamp(nullptr, P, true));
	TestTrue(TEXT("voleur : sa cagoule"), UHotPointProfilPersonnage::ChargerPourCamp(nullptr, false, Lu) && Lu == V);
	TestTrue(TEXT("policier : son képi"), UHotPointProfilPersonnage::ChargerPourCamp(nullptr, true, Lu) && Lu == P);
	UGameplayStatics::DeleteGameInSlot(Case, 0);
	TestTrue(TEXT("police d'abord"), UHotPointProfilPersonnage::EnregistrerPourCamp(nullptr, P, true) && UHotPointProfilPersonnage::ChargerPourCamp(nullptr, false, Lu));
	TestTrue(TEXT("policier d'abord : le voleur a une tenue de voleur"), Lu.Tenue == HotPointPersonnages::ParDefaut(EHotPointEquipe::Bandit).Tenue && Lu.Peau == 4);
	UGameplayStatics::DeleteGameInSlot(Case, 0);
	FCommandLine::Set(*LigneAvant);
	return true;
}

#endif
