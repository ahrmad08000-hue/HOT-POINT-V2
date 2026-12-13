// Tests automatiques de TP1 (personnalisation des joueurs), tâche 4 : l'écran de création et le profil enregistré.
// Un seul joueur (jeu dans l'éditeur, sans réseau), une partie par essai :
//   HotPoint.TP1.Ecran.Neuf   : sans profil, l'écran s'ouvre ; tenue, peau et corpulence changent la vitrine ; « Confirmer » envoie,
//                               enregistre, ferme ;
//   HotPoint.TP1.Ecran.Profil : avec un profil valable, pas d'écran ; l'apparence est rangée par le serveur telle qu'enregistrée ;
//   HotPoint.TP1.Ecran.Abime  : avec un profil abîmé (tenue retirée), l'écran s'ouvre sur un choix valable.
// L'écran est forcé pour ce test (HotPoint.Personnage.Ecran 2) : sinon il ne s'ouvre jamais pendant les essais automatiques.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Player/HotPointJeuGameMode.h"
#include "Personnages/HotPointApparenceEtat.h"
#include "Personnages/HotPointAssemblage.h"
#include "Personnages/HotPointEcranCreation.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "Personnages/HotPointProfilPersonnage.h"
#include "Personnages/HotPointVitrine.h"

namespace HotPointTP1Ecran
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");

	static UWorld* MondeDeJeu()
	{
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			if (Contexte.WorldType == EWorldType::PIE && Contexte.World())
			{
				return Contexte.World();
			}
		}
		return nullptr;
	}

	static UHotPointApparenceEtat* EtatLocal(UWorld* Monde)
	{
		APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
		return PC ? UHotPointApparenceEtat::De(PC) : nullptr;
	}

	static void ForcerEcran(int32 Valeur)
	{
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Personnage.Ecran")))
		{
			Variable->Set(Valeur);
		}
	}

	static void EffacerProfils()
	{
		for (int32 Instance = 0; Instance < 4; ++Instance)
		{
			UGameplayStatics::DeleteGameInSlot(UHotPointProfilPersonnage::EmplacementEditeur(Instance), 0);
		}
	}

	/** Les maillages des pièces de la vitrine correspondent-ils à cette apparence ? */
	static bool VitrineConforme(const AHotPointVitrine* Vitrine, const FHotPointApparence& Apparence)
	{
		if (!Vitrine)
		{
			return false;
		}
		TArray<FString> Attendus;
		for (const FHotPointLignePiece& Ligne : HotPointPersonnages::PiecesDe(Apparence))
		{
			Attendus.Add(FSoftObjectPath(Ligne.maillage).ToString());
		}
		TArray<FString> Trouves;
		for (const USkeletalMeshComponent* Piece : HotPointAssemblage::Pieces(Vitrine))
		{
			Trouves.Add(Piece->GetSkeletalMeshAsset() ? FSoftObjectPath(Piece->GetSkeletalMeshAsset()).ToString() : FString());
		}
		Attendus.Sort();
		Trouves.Sort();
		return Attendus.Num() > 0 && Attendus == Trouves;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FHotPointTP1ForcerEcran, int32, Valeur);
bool FHotPointTP1ForcerEcran::Update()
{
	FApp::SetUseFixedTimeStep(false);
	HotPointTP1Ecran::ForcerEcran(Valeur);
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FHotPointTP1EcrireProfil, FHotPointApparence, Apparence);
bool FHotPointTP1EcrireProfil::Update()
{
	HotPointTP1Ecran::EffacerProfils();
	for (int32 Instance = 0; Instance < 4; ++Instance)
	{
		UHotPointProfilPersonnage::EnregistrerDans(UHotPointProfilPersonnage::EmplacementEditeur(Instance), Apparence);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTP1EffacerProfils);
bool FHotPointTP1EffacerProfils::Update()
{
	HotPointTP1Ecran::EffacerProfils();
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointTP1RemettreModeEcran, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointTP1RemettreModeEcran::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	HotPointTP1Ecran::ForcerEcran(1);
	return true;
}

/** Partie 1 : sans profil */
class FHotPointTP1EcranNeuf : public IAutomationLatentCommand
{
public:
	FHotPointTP1EcranNeuf(FAutomationTestBase* InTest, TSharedRef<FHotPointApparence> InConfirme) : Test(InTest), Confirme(InConfirme) {}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		if (Maintenant - Debut > 120.0)
		{
			Test->AddError(FString::Printf(TEXT("Écran (partie 1) : délai dépassé à l'étape %d"), Etape));
			return true;
		}
		UWorld* Monde = HotPointTP1Ecran::MondeDeJeu();
		UHotPointApparenceEtat* Etat = HotPointTP1Ecran::EtatLocal(Monde);
		FHotPointEcranCreation* Ecran = Etat ? Etat->GetEcran() : nullptr;
		if (Etape == 0)
		{
			if (!Ecran || !Ecran->EstOuvert() || !HotPointTP1Ecran::VitrineConforme(Ecran->GetVitrine(), Ecran->GetChoix()))
			{
				return false;
			}
			Test->TestFalse(TEXT("Sans profil : rien n'est encore choisi"), Etat->EstChoisie());
			const FName TenueDepart = Ecran->GetChoix().Tenue;
			Ecran->ChangerTenue(1);
			Test->TestTrue(TEXT("Tenue suivante : la vitrine change de pièces"), HotPointTP1Ecran::VitrineConforme(Ecran->GetVitrine(), Ecran->GetChoix()));
			Ecran->ChangerTenue(-1);
			Test->TestEqual(TEXT("Tenue précédente : retour à la tenue de départ"), Ecran->GetChoix().Tenue, TenueDepart);
			Ecran->ChangerTenue(1);
			Ecran->ChoisirPeau(3);
			Ecran->DefinirCorpulence(1.f);
			Test->TestEqual(TEXT("Peau choisie : n° 3"), Ecran->GetChoix().Peau, static_cast<uint8>(3));
			Test->TestEqual(TEXT("Curseur au bout : corpulence 255 (fort)"), Ecran->GetChoix().Corpulence, static_cast<uint8>(255));
			const AHotPointVitrine* Vitrine = Ecran->GetVitrine();
			Test->TestEqual(TEXT("Vitrine : morph Fort à 1"), Vitrine->GetMesh()->GetMorphTarget(HotPointPersonnages::NomMorphFort()), 1.f);
			bool bPeau = false;
			const FVector4f Peau = HotPointAssemblage::ValeursPeau(3);
			for (const USkeletalMeshComponent* Piece : HotPointAssemblage::Pieces(Vitrine))
			{
				if (Piece->ComponentHasTag(HotPointAssemblage::EtiquettePeau()))
				{
					const TArray<float>& D = Piece->GetCustomPrimitiveData().Data;
					bPeau = D.Num() >= 4 && FMath::IsNearlyEqual(D[0], Peau.X, 1e-4f) && FMath::IsNearlyEqual(D[3], Peau.W, 1e-4f);
				}
			}
			Test->TestTrue(TEXT("Vitrine : teinte n° 3 sur les pièces de peau"), bPeau);

			// cheveux, barbe, couleur (demande du créateur, 06/11) : avec la tenue de départ (la cagoule les cache)
			Ecran->ChangerTenue(-1);
			Ecran->ChangerCheveux(1);
			Test->TestTrue(TEXT("Coupe suivante : la vitrine change de pièces"), HotPointTP1Ecran::VitrineConforme(Ecran->GetVitrine(), Ecran->GetChoix()));
			Ecran->ChangerBarbe(1);
			Test->TestFalse(TEXT("Barbe suivante : une barbe est choisie"), Ecran->GetChoix().Barbe.IsNone());
			Test->TestTrue(TEXT("Barbe suivante : la vitrine change de pièces"), HotPointTP1Ecran::VitrineConforme(Ecran->GetVitrine(), Ecran->GetChoix()));
			Ecran->ChoisirCouleurCheveux(5);
			int32 PoilsColores = 0;
			for (const USkeletalMeshComponent* Piece : HotPointAssemblage::Pieces(Ecran->GetVitrine()))
			{
				UMaterialInstanceDynamic* Dynamique = Cast<UMaterialInstanceDynamic>(Piece->GetMaterial(0));
				if (Piece->ComponentHasTag(HotPointAssemblage::EtiquettePoils()) && Dynamique
					&& Dynamique->K2_GetVectorParameterValue(TEXT("TipColor")).Equals(HotPointAssemblage::ValeursCheveux(5), 1e-4f))
				{
					++PoilsColores;
				}
			}
			Test->TestEqual(TEXT("Couleur n° 5 : sur la coupe et la barbe"), PoilsColores, 2);
			*Confirme = Ecran->GetChoix();
			Ecran->Confirmer();
			Etape = 1;
			return false;
		}
		if (!Etat || !Etat->EstChoisie() || Etat->GetApparence() != *Confirme)
		{
			return false;
		}
		Test->TestFalse(TEXT("Après « Confirmer » : l'écran est fermé"), Ecran && Ecran->EstOuvert());
		FHotPointApparence Lu;
		Test->TestTrue(TEXT("Après « Confirmer » : le choix est enregistré sur ce PC"), UHotPointProfilPersonnage::Charger(Monde, Lu) && Lu == *Confirme);
		APlayerController* PC = Monde->GetFirstPlayerController();
		Test->TestTrue(TEXT("Après « Confirmer » : la vue revient au personnage"), PC && PC->GetViewTarget() == PC->GetPawn());
		int32 Vitrines = 0;
		for (TActorIterator<AHotPointVitrine> It(Monde); It; ++It)
		{
			Vitrines += IsValid(*It) ? 1 : 0;
		}
		Test->TestEqual(TEXT("Après « Confirmer » : plus de vitrine"), Vitrines, 0);
		return true;
	}

private:
	FAutomationTestBase* Test;
	TSharedRef<FHotPointApparence> Confirme;
	int32 Etape = 0;
	double Debut = FPlatformTime::Seconds();
};

/** Partie 2 : un profil valable est renvoyé au serveur sans écran */
class FHotPointTP1EcranProfil : public IAutomationLatentCommand
{
public:
	FHotPointTP1EcranProfil(FAutomationTestBase* InTest, TSharedRef<FHotPointApparence> InConfirme) : Test(InTest), Confirme(InConfirme) {}

	virtual bool Update() override
	{
		if (FPlatformTime::Seconds() - Debut > 120.0)
		{
			Test->AddError(TEXT("Écran (partie 2) : le profil enregistré n'a jamais été appliqué"));
			return true;
		}
		UHotPointApparenceEtat* Etat = HotPointTP1Ecran::EtatLocal(HotPointTP1Ecran::MondeDeJeu());
		if (!Etat || !Etat->EstChoisie())
		{
			return false;
		}
		Test->TestEqual(TEXT("Profil enregistré : appliqué tel quel par le serveur"), Etat->GetApparence(), *Confirme);
		Test->TestTrue(TEXT("Profil enregistré : pas d'écran de création"), Etat->GetEcran() == nullptr || !Etat->GetEcran()->EstOuvert());
		return true;
	}

private:
	FAutomationTestBase* Test;
	TSharedRef<FHotPointApparence> Confirme;
	double Debut = FPlatformTime::Seconds();
};

/** Partie 3 : un profil abîmé ouvre l'écran, sur un choix valable */
class FHotPointTP1EcranAbime : public IAutomationLatentCommand
{
public:
	explicit FHotPointTP1EcranAbime(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		if (FPlatformTime::Seconds() - Debut > 120.0)
		{
			Test->AddError(TEXT("Écran (partie 3) : l'écran ne s'est pas ouvert avec un profil abîmé"));
			return true;
		}
		UHotPointApparenceEtat* Etat = HotPointTP1Ecran::EtatLocal(HotPointTP1Ecran::MondeDeJeu());
		FHotPointEcranCreation* Ecran = Etat ? Etat->GetEcran() : nullptr;
		if (!Ecran || !Ecran->EstOuvert())
		{
			return false;
		}
		FString Raison;
		Test->TestTrue(TEXT("Profil abîmé : l'écran s'ouvre sur un choix valable"), HotPointPersonnages::Valider(Ecran->GetChoix(), EHotPointEquipe::Bandit, Raison));
		Test->TestFalse(TEXT("Profil abîmé : rien n'est choisi"), Etat->EstChoisie());
		Ecran->Fermer();
		return true;
	}

private:
	FAutomationTestBase* Test;
	double Debut = FPlatformTime::Seconds();
};

namespace HotPointTP1Ecran
{
	/** Une partie à un joueur (une seule par essai : en 5.8, chaque commande de lancement écoute la fin de toutes les parties
	 *  dès sa création, AutomationEditorCommon.cpp:1180-1233) ; ProfilAvant : le profil écrit avant de jouer (nul : aucun) */
	static bool Lancer(FAutomationTestBase* Test, const FHotPointApparence* ProfilAvant, IAutomationLatentCommand* Scenario)
	{
		if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de la carte %s"), Carte), FEditorFileUtils::LoadMap(Carte, false, false)))
		{
			delete Scenario;
			return false;
		}
		UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
		if (!Test->TestNotNull(TEXT("Réglages de la carte ouverte"), ReglagesCarte))
		{
			delete Scenario;
			return false;
		}
		const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
		ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();

		ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
		Reglages->SetPlayNetMode(PIE_Standalone);
		Reglages->SetRunUnderOneProcess(true);
		Reglages->SetPlayNumberOfClients(1);
		Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE
		FRequestPlaySessionParams Parametres;
		Parametres.EditorPlaySettings = Reglages;

		ADD_LATENT_AUTOMATION_COMMAND(FHotPointTP1ForcerEcran(2));
		if (ProfilAvant)
		{
			ADD_LATENT_AUTOMATION_COMMAND(FHotPointTP1EcrireProfil(*ProfilAvant));
		}
		else
		{
			ADD_LATENT_AUTOMATION_COMMAND(FHotPointTP1EffacerProfils());
		}
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
		FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShareable(Scenario));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointTP1EffacerProfils());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointTP1RemettreModeEcran(ReglagesCarte, ModeAvant));
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTP1EcranNeufTest, "HotPoint.TP1.Ecran.Neuf", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTP1EcranNeufTest::RunTest(const FString& Parameters)
{
	return HotPointTP1Ecran::Lancer(this, nullptr, new FHotPointTP1EcranNeuf(this, MakeShared<FHotPointApparence>()));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTP1EcranProfilTest, "HotPoint.TP1.Ecran.Profil", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTP1EcranProfilTest::RunTest(const FString& Parameters)
{
	// un choix valable autre que celui par défaut : la dernière tenue des bandits, peau 4, plutôt mince
	const TSharedRef<FHotPointApparence> Profil = MakeShared<FHotPointApparence>(HotPointPersonnages::ParDefaut(EHotPointEquipe::Bandit));
	for (const FHotPointLigneTenue& Tenue : HotPointPersonnages::ToutesLesTenues())
	{
		if (Tenue.camp == TEXT("Bandit"))
		{
			Profil->Tenue = Tenue.Nom;
		}
	}
	Profil->Peau = 4;
	Profil->Corpulence = 40;
	return HotPointTP1Ecran::Lancer(this, &Profil.Get(), new FHotPointTP1EcranProfil(this, Profil));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTP1EcranAbimeTest, "HotPoint.TP1.Ecran.Abime", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTP1EcranAbimeTest::RunTest(const FString& Parameters)
{
	FHotPointApparence Abime = HotPointPersonnages::ParDefaut(EHotPointEquipe::Bandit);
	Abime.Tenue = TEXT("TENUE_RETIREE");
	Abime.Peau = 200;
	return HotPointTP1Ecran::Lancer(this, &Abime, new FHotPointTP1EcranAbime(this));
}

#endif
