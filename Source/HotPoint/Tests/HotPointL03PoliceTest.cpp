// 03.21 « la police fait la loi, mais ne vole pas » (R13, créateur 15/11 ; fiche 03 (m)) :
//   HotPoint.T04.PoliceSansDelit : un policier qui commet chacun des actes de ChaleurActes.csv (et prend une voiture) : ni chaleur
//                                  ni statut recherché ; un voleur qui fait le même premier acte, si (témoin de l'essai)
//   HotPoint.L03.PoliceNeVolePas : le serveur refuse au policier la voiture qui n'est pas de la police (invite ET demande directe,
//                                  comme un client tricheur qui saute l'invite) ; la balle d'un policier ne blesse ni un civil ni un
//                                  voleur non recherché, mais blesse un recherché ; la balle d'un voleur blesse
// Pas couvert ici : la vitre (sa cible n'existe qu'avec le monde de la casse : CasseVitresReseauTest), la fouille (T06a.VuPolice),
// le policier IA tireur (contrôleur IA : essais des forces).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationEditorCommon.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointCrimes.h"
#include "Heat/HotPointChaleur.h"
#include "Player/HotPointPersonnage.h"
#include "Player/HotPointInteractif.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointArmes.h"

namespace HotPointL03
{
	/** Les noms des actes de Data/ChaleurActes.csv (première colonne) */
	static TArray<FName> Actes()
	{
		TArray<FString> Lignes;
		TArray<FName> Noms;
		FFileHelper::LoadFileToStringArray(Lignes, *FPaths::Combine(FPaths::ProjectDir(), TEXT("Data/ChaleurActes.csv")));
		for (int32 I = 1; I < Lignes.Num(); ++I)
		{
			FString Nom;
			if (Lignes[I].Split(TEXT(","), &Nom, nullptr) && !Nom.IsEmpty())
			{
				Noms.Add(FName(*Nom));
			}
		}
		return Noms;
	}
}

// ============================================================================================================
// 1. Aucun délit pour la police
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04PoliceSansDelitTest, "HotPoint.T04.PoliceSansDelit", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT04PoliceSansDelitTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<UHotPointEvenements> Canal(NewObject<UHotPointEvenements>(GetTransientPackage()));
	TStrongObjectPtr<UHotPointChaleur> Chaleur(NewObject<UHotPointChaleur>(GetTransientPackage()));
	TStrongObjectPtr<UHotPointCrimes> Crimes(NewObject<UHotPointCrimes>(GetTransientPackage()));
	Chaleur->RechargerTables();
	Chaleur->Brancher(Canal.Get());
	Crimes->Brancher(Canal.Get());

	auto Joueur = [](EHotPointEquipe Equipe, TStrongObjectPtr<AHotPointEtatJoueur>& Etat, TStrongObjectPtr<APawn>& Pion, TStrongObjectPtr<USceneComponent>& Racine)
	{
		Etat.Reset(NewObject<AHotPointEtatJoueur>(GetTransientPackage()));
		Pion.Reset(NewObject<APawn>(GetTransientPackage()));
		Racine.Reset(NewObject<USceneComponent>(Pion.Get()));
		Pion->SetRootComponent(Racine.Get());
		Pion->SetPlayerState(Etat.Get());
		Etat->ServeurDefinirEquipe(Equipe);
	};
	TStrongObjectPtr<AHotPointEtatJoueur> EtatP, EtatV;
	TStrongObjectPtr<APawn> PionP, PionV;
	TStrongObjectPtr<USceneComponent> RacineP, RacineV;
	Joueur(EHotPointEquipe::Police, EtatP, PionP, RacineP);
	Joueur(EHotPointEquipe::Bandit, EtatV, PionV, RacineV);

	const TArray<FName> Actes = HotPointL03::Actes();
	if (!TestTrue(TEXT("ChaleurActes.csv lu (au moins 5 actes)"), Actes.Num() >= 5))
	{
		return false;
	}
	int32 Fautes = 0;
	for (const FName& Acte : Actes)
	{
		FHotPointCrime C;
		C.Type = EHotPointTypeCrime::Tir;
		C.Auteur = PionP.Get();
		C.Acte = Acte;
		Canal->DiffuserCrime(C);
		if (EtatP->GetChaleur() > 0.f || EtatP->EstRecherche())
		{
			AddError(FString::Printf(TEXT("Le policier prend de la chaleur ou le statut recherché par l'acte %s"), *Acte.ToString()));
			++Fautes;
		}
	}
	AActor* Voiture = NewObject<AActor>(GetTransientPackage());
	Canal->DiffuserVoitureVolee(Voiture, PionP.Get());
	TestTrue(FString::Printf(TEXT("Policier : %d actes et une voiture prise, chaleur 0 et jamais recherché"), Actes.Num()),
		Fautes == 0 && FMath::IsNearlyZero(EtatP->GetChaleur()) && !EtatP->EstRecherche());

	// témoin : le même tir rend un voleur recherché (l'essai sait voir un délit)
	FHotPointCrime C;
	C.Type = EHotPointTypeCrime::Tir;
	C.Auteur = PionV.Get();
	C.Acte = TEXT("TIR_PISTOLET");
	Canal->DiffuserCrime(C);
	TestTrue(TEXT("Témoin : un voleur qui tire prend de la chaleur et devient recherché"), EtatV->GetChaleur() > 0.f && EtatV->EstRecherche());
	return true;
}

// ============================================================================================================
// 2. Le policier ne vole pas : voiture refusée par le serveur, balles sans effet sur un innocent
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointL03PoliceNeVolePasTest, "HotPoint.L03.PoliceNeVolePas", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointL03PoliceNeVolePasTest::RunTest(const FString& Parameters)
{
	UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
	if (!TestNotNull(TEXT("Carte d'essai"), Monde))
	{
		return false;
	}
	FActorSpawnParameters Param;
	Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	auto Personnage = [&](EHotPointEquipe Equipe, const FVector& Lieu) -> AHotPointPersonnage*
	{
		AHotPointPersonnage* P = Monde->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), FTransform(Lieu), Param);
		AHotPointEtatJoueur* Etat = Monde->SpawnActor<AHotPointEtatJoueur>(AHotPointEtatJoueur::StaticClass(), FTransform::Identity, Param);
		if (P && Etat)
		{
			Etat->ServeurDefinirEquipe(Equipe);
			P->SetPlayerState(Etat);
		}
		return P;
	};
	AHotPointPersonnage* Policier = Personnage(EHotPointEquipe::Police, FVector(0.f, 0.f, 100.f));
	AHotPointPersonnage* Voleur = Personnage(EHotPointEquipe::Bandit, FVector(0.f, 300.f, 100.f));
	if (!TestNotNull(TEXT("Policier"), Policier) || !TestNotNull(TEXT("Voleur"), Voleur))
	{
		return false;
	}

	// --- voitures ---
	AHotPointVoiture* Civile = Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FVector(400.f, 0.f, 50.f)), Param);
	AHotPointVoiture* DePolice = Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FVector(400.f, 800.f, 50.f)), Param);
	if (!TestNotNull(TEXT("Voiture civile"), Civile) || !TestNotNull(TEXT("Voiture de police"), DePolice))
	{
		return false;
	}
	Civile->bGaree = true;
	DePolice->TypeVoiture = TEXT("POLICE_ESSAI");
	TestTrue(TEXT("La voiture d'essai civile n'est pas de la police, l'autre si"), !Civile->EstPolice() && DePolice->EstPolice());

	TestFalse(TEXT("Voiture garée civile : le policier n'a pas « Voler »"), Civile->DonnerInfoInteraction(Policier).bDisponible);
	TestTrue(TEXT("Voiture garée civile : le voleur a « Voler » (témoin)"), Civile->DonnerInfoInteraction(Voleur).bDisponible);
	TestTrue(TEXT("Voiture de police : le policier peut y monter"), DePolice->DonnerInfoInteraction(Policier).bDisponible);
	// le client tricheur : la demande arrive au serveur sans passer par l'invite
	Civile->Interagir(Policier);
	TestTrue(TEXT("Demande directe du policier sur la voiture civile : refusée (il reste à pied, la voiture reste garée)"),
		!Policier->EstEnVoiture() && Civile->bGaree && !Civile->GetConducteur());

	// --- balles ---
	APawn* Civil = Monde->SpawnActor<APawn>(APawn::StaticClass(), FTransform(FVector(0.f, -300.f, 100.f)), Param);
	TestTrue(TEXT("Balle de policier sur un voleur non recherché : sans effet"), UHotPointArmes::BalleDePoliceSansEffet(Policier, Voleur));
	TestTrue(TEXT("Balle de policier sur un civil : sans effet"), UHotPointArmes::BalleDePoliceSansEffet(Policier, Civil));
	TestFalse(TEXT("Balle de voleur sur un policier : normale"), UHotPointArmes::BalleDePoliceSansEffet(Voleur, Policier));
	TestFalse(TEXT("Balle de voleur sur un civil : normale (c'est un délit)"), UHotPointArmes::BalleDePoliceSansEffet(Voleur, Civil));
	TestFalse(TEXT("Balle de policier sur un policier : hors de cette règle"), UHotPointArmes::BalleDePoliceSansEffet(Policier, Policier));
	AHotPointEtatJoueur::De(Voleur)->ServeurDefinirRecherche(true);
	TestFalse(TEXT("Balle de policier sur un voleur recherché : normale"), UHotPointArmes::BalleDePoliceSansEffet(Policier, Voleur));
	return true;
}

#endif
