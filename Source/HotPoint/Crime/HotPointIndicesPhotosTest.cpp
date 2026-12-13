// Photos de la fiche T04c (preuve en image, AGENTS.md §8), dans le jeu (PIE, éditeur AVEC écran : Tools/lancer_tests.ps1 -Editeur) :
//   HotPoint.T04c.Photos : sur la rue de /Game/Maps/L_Quartier_Proto, le serveur pose de vraies scènes avec le code du jeu (tirs, personne
//   à terre, relevé par le joueur policier, mort couvert, housse, ruban cassé, dessins à la craie) ; une caméra devant chacune ; le carnet
//   du policier à l'écran ; puis le pire cas (24 scènes graves relevées, 96 tas, 24 rubans) : images par seconde mesurées avant et après.
//   Images dans Saved/Claude/T04c/photos/. Rien n'est enregistré dans la carte. (Les assets du créateur ne sont ni essayés ni photographiés
//   pour eux-mêmes, règle du 11/11 : seules nos scènes le sont.)

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Camera/CameraActor.h"
#include "Components/SceneComponent.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "UnrealClient.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointIndices.h"
#include "Crime/HotPointIndicesActeurs.h"
#include "Crime/HotPointIndicesDonnees.h"
#include "Player/HotPointJeuGameMode.h"

namespace HotPointT04cPhotos
{
	static FString Dossier()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Claude/T04c/photos"));
	}

	static UWorld* MondeJeu()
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

	static APawn* Figurant(UWorld* W, EHotPointEquipe Equipe, const FString& Nom, const FVector& Lieu)
	{
		AHotPointEtatJoueur* Etat = W->SpawnActor<AHotPointEtatJoueur>();
		Etat->SetPlayerName(Nom);
		Etat->ServeurDefinirEquipe(Equipe);
		APawn* Pion = W->SpawnActor<APawn>(APawn::StaticClass(), FTransform(Lieu));
		USceneComponent* Racine = NewObject<USceneComponent>(Pion);
		Pion->SetRootComponent(Racine);
		Racine->RegisterComponent();
		Pion->SetActorLocation(Lieu);
		Pion->SetPlayerState(Etat);
		return Pion;
	}
}

/** Les photos des scènes, une par une (le monde tourne : le sous-système suit la fuite du tireur en vrai temps) */
class FHotPointT04cPhotos : public IAutomationLatentCommand
{
public:
	explicit FHotPointT04cPhotos(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		if (Maintenant - Debut > 180.0)
		{
			Test->AddError(TEXT("Photos : plus de 180 s"));
			return true;
		}
		if (Maintenant < Attente)
		{
			return false;
		}
		UWorld* W = HotPointT04cPhotos::MondeJeu();
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		APawn* Joueur = PC ? PC->GetPawn() : nullptr;
		UHotPointIndices* I = UHotPointIndices::Get(W);
		UHotPointEvenements* Canal = UHotPointEvenements::Get(W);
		if (!W || !Joueur || !I || !Canal)
		{
			return false;
		}
		switch (Etape)
		{
		case 0:
		{
			// le joueur est policier ; la rue du quartier (T07a : X de 0 à 500 m, milieu Y = 0)
			Dossier = HotPointT04cPhotos::Dossier();
			IFileManager::Get().MakeDirectory(*Dossier, true);
			AHotPointEtatJoueur::De(Joueur)->ServeurDefinirEquipe(EHotPointEquipe::Police);
			FHitResult Sol;
			const FVector Haut(25000.f, 0.f, 3000.f);
			Origine = W->LineTraceSingleByObjectType(Sol, Haut, Haut - FVector(0.f, 0.f, 6000.f), FCollisionObjectQueryParams(ECC_WorldStatic)) ? Sol.ImpactPoint : FVector(25000.f, 0.f, 0.f);
			Tireur = HotPointT04cPhotos::Figurant(W, EHotPointEquipe::Bandit, TEXT("Renard"), Origine + FVector(0.f, -600.f, 90.f));
			Victime = HotPointT04cPhotos::Figurant(W, EHotPointEquipe::Bandit, TEXT("Loup"), Origine + FVector(500.f, 400.f, 90.f));
			// scène A : 8 tirs, douilles au sol
			for (int32 k = 0; k < 8; ++k)
			{
				Tir(Canal, Tireur.Get(), nullptr);
			}
			// scène B : 14 tirs vers la victime, qui tombe ; le tireur s'enfuit vers -X (suivi par le serveur)
			Tireur->SetActorLocation(Origine + FVector(0.f, 400.f, 90.f));
			for (int32 k = 0; k < 14; ++k)
			{
				Tir(Canal, Tireur.Get(), Victime.Get());
			}
			Canal->DiffuserMisATerre(Victime.Get(), Tireur.Get());
			// les dessins à la craie de la carte
			int32 k = 0;
			for (const FName& Nom : HotPointIndicesDonnees::NomsDessins())
			{
				const FTransform Place(FRotator(0.f, 90.f, 0.f), Origine + FVector(-1400.f, -900.f + 600.f * k++, 2.f));
				AHotPointIndicesDessin* D = W->SpawnActorDeferred<AHotPointIndicesDessin>(AHotPointIndicesDessin::StaticClass(), Place);
				D->NomDessin = Nom;
				D->FinishSpawning(Place);
			}
			Pas = 0;
			Etape = 1;
			return false;
		}
		case 1:
			// la fuite : 6 pas de 70 cm en 1,5 s (le serveur suit le tireur 3 s après son dernier tir)
			Tireur->SetActorLocation(Origine + FVector(-70.f * (Pas + 1), 400.f - 30.f * Pas, 90.f));
			Attente = Maintenant + 0.25;
			if (++Pas >= 6)
			{
				Etape = 2;
				Tireur->SetActorLocation(Origine + FVector(-6000.f, 0.f, 90.f));
			}
			return false;
		case 2:
		{
			// la victime est relevée et part ; le joueur policier relève les douilles de la scène B : ruban, silhouette
			Victime->SetActorLocation(Victime->GetActorLocation() + FVector(0.f, 250.f, 0.f));
			AHotPointIndicesTas* TasB = nullptr;
			for (AHotPointIndicesTas* T : I->GetTas())
			{
				if (FVector::Dist2D(T->GetActorLocation(), Origine + FVector(0.f, 400.f, 0.f)) < 400.f)
				{
					TasB = T;
				}
			}
			Joueur->SetActorLocation((TasB ? TasB->GetActorLocation() : Origine) + FVector(-150.f, -150.f, 100.f));
			Test->TestTrue(TEXT("Photos : le joueur policier relève les douilles de la scène B"), TasB && I->ServeurAgirSurTas(TasB, Joueur));
			// un mort dans la même scène (drap), et un deuxième que l'on montre en housse
			I->SignalerMort(nullptr, Tireur.Get(), Origine + FVector(350.f, 650.f, 0.f), 20.f, TEXT("commerçant"));
			Victime->SetActorLocation(Origine + FVector(5000.f, 5000.f, 90.f)); // partie : la scène est sécurisée
			Etape = 3;
			Attente = Maintenant + 1.0;
			return false;
		}
		case 3:
		{
			// un passant traverse le ruban : une travée tombe
			if (!I->GetPerimetres().IsEmpty())
			{
				AHotPointIndicesPerimetre* P = I->GetPerimetres().Last();
				if (!Passant.IsValid())
				{
					Passant = HotPointT04cPhotos::Figurant(W, EHotPointEquipe::Bandit, TEXT("Passant"), P->GetActorLocation() + FVector(0.f, 0.f, 90.f));
					Attente = Maintenant + 0.6;
					return false;
				}
				Passant->SetActorLocation(P->GetActorLocation() + FVector(-(P->RayonCm + 1500.f), 0.f, 90.f));
			}
			// une housse : une autre scène, traitée par le joueur, l'état avancé à la main pour la photo
			AHotPointIndicesMarque* Housse = I->SignalerMort(nullptr, nullptr, Origine + FVector(1300.f, -500.f, 0.f), -30.f, TEXT("vigile"));
			Tir(Canal, HotPointT04cPhotos::Figurant(W, EHotPointEquipe::Bandit, TEXT("Corbeau"), Origine + FVector(1250.f, -350.f, 90.f)), nullptr);
			for (AHotPointIndicesTas* T : I->GetTas())
			{
				if (Housse && FVector::Dist2D(T->GetActorLocation(), Housse->GetActorLocation()) < 600.f && T->Etat == EHotPointEtatTas::AuSol)
				{
					Joueur->SetActorLocation(T->GetActorLocation() + FVector(-100.f, 0.f, 100.f));
					I->ServeurAgirSurTas(T, Joueur);
				}
			}
			if (Housse)
			{
				Housse->Etat = EHotPointEtatMarque::Housse;
				Housse->EtatChange();
			}
			Camera = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform(Origine + FVector(0.f, 0.f, 500.f)));
			// le joueur policier reste 7 s dans la scène B (sécurisée) : le mort arrivé après son relevé est couvert d'un drap
			Joueur->SetActorLocation(Origine + FVector(0.f, 250.f, 100.f));
			Etape = 4;
			Attente = Maintenant + 8.0;
			return false;
		}
		default:
			break;
		}

		// les photos
		struct FVue { const TCHAR* Nom; FVector Cible; FVector Oeil; };
		const FVue Vues[] = {
			{ TEXT("01_douilles_au_sol"), Origine + FVector(-20.f, -530.f, 0.f), Origine + FVector(-170.f, -650.f, 140.f) },
			{ TEXT("02_douilles_relevees_craie"), Origine + FVector(-20.f, 470.f, 0.f), Origine + FVector(-200.f, 330.f, 190.f) },
			{ TEXT("03_scene_ruban_silhouette"), Origine + FVector(150.f, 470.f, 0.f), Origine + FVector(-1100.f, -300.f, 650.f) },
			{ TEXT("04_mort_drap"), Origine + FVector(350.f, 650.f, 20.f), Origine + FVector(130.f, 430.f, 220.f) },
			{ TEXT("05_housse"), Origine + FVector(1300.f, -500.f, 20.f), Origine + FVector(1050.f, -750.f, 260.f) },
			{ TEXT("06_dessins_craie"), Origine + FVector(-1400.f, 0.f, 0.f), Origine + FVector(-1400.f, -100.f, 1300.f) },
		};
		const int32 NbVues = UE_ARRAY_COUNT(Vues);
		if (Index < NbVues)
		{
			const FVue& V = Vues[Index];
			if (!bVuePosee)
			{
				Camera->SetActorLocationAndRotation(V.Oeil, FRotationMatrix::MakeFromX(V.Cible - V.Oeil).Rotator());
				PC->SetViewTarget(Camera.Get());
				bVuePosee = true;
				Attente = Maintenant + 1.5;
				return false;
			}
			Prendre(W, V.Nom, false);
			bVuePosee = false;
			++Index;
			Attente = Maintenant + 2.0;
			return false;
		}
		if (Index == NbVues)
		{
			// le carnet du policier, vu par ses yeux (interface comprise) : un relevé de plus, devant lui
			if (!bVuePosee)
			{
				AHotPointIndicesTas* TasA = nullptr;
				for (AHotPointIndicesTas* T : I->GetTas())
				{
					if (T->Etat == EHotPointEtatTas::AuSol && T->bLisible)
					{
						TasA = T;
					}
				}
				if (TasA)
				{
					Joueur->SetActorLocation(TasA->GetActorLocation() + FVector(-160.f, 0.f, 100.f));
					PC->SetControlRotation(FRotator(-35.f, 0.f, 0.f));
					I->ServeurAgirSurTas(TasA, Joueur);
				}
				PC->SetViewTarget(Joueur);
				bVuePosee = true;
				Attente = Maintenant + 1.5;
				return false;
			}
			Prendre(W, TEXT("07_carnet_du_policier"), true);
			++Index;
			Attente = Maintenant + 2.0;
			return false;
		}
		// le pire cas : images par seconde sans, puis avec 24 scènes graves relevées (96 tas, 24 rubans) devant la caméra
		if (Index == NbVues + 1)
		{
			if (Sous == 0)
			{
				I->ToutEffacer();
				Camera->SetActorLocationAndRotation(Origine + FVector(-3500.f, 0.f, 1500.f), FRotator(-25.f, 0.f, 0.f));
				PC->SetViewTarget(Camera.Get());
				Images = 0;
				Temps = 0.0;
				Sous = 1;
				Attente = Maintenant + 1.0;
				return false;
			}
			if (Sous == 1 || Sous == 3)
			{
				// 3 s de mesure, image par image
				Temps += FApp::GetDeltaTime();
				++Images;
				if (Temps < 3.0)
				{
					return false;
				}
				const double Moyenne = Temps / FMath::Max(1, Images) * 1000.0;
				if (Sous == 1)
				{
					MsSans = Moyenne;
					APawn* PireTireur = HotPointT04cPhotos::Figurant(W, EHotPointEquipe::Bandit, TEXT("Pire"), Origine);
					for (int32 s = 0; s < 24; ++s)
					{
						const FVector Coin = Origine + FVector((s % 6) * 2500.f - 2000.f, (s / 6) * 2500.f - 3750.f, 0.f);
						for (int32 t = 0; t < 4; ++t)
						{
							PireTireur->SetActorLocation(Coin + FVector(t * 350.f, 0.f, 90.f));
							for (int32 k = 0; k < 12; ++k)
							{
								Tir(Canal, PireTireur, nullptr);
							}
						}
					}
					PireTireur->SetActorLocation(Origine + FVector(0.f, 0.f, -5000.f));
					for (AHotPointIndicesTas* T : I->GetTas())
					{
						I->Relever(T, Joueur, false);
					}
					Sous = 2;
					Attente = Maintenant + 3.0;
					Images = 0;
					Temps = 0.0;
					return false;
				}
				MsAvec = Moyenne;
				Prendre(W, TEXT("08_pire_cas_96_tas_24_rubans"), false);
				Test->AddInfo(FString::Printf(TEXT("Pire cas : %d tas relevés, %d rubans ; %.2f ms par image sans, %.2f ms avec (+%.2f ms)"),
					I->GetTas().Num(), I->GetPerimetres().Num(), MsSans, MsAvec, MsAvec - MsSans));
				UE_LOG(LogTemp, Display, TEXT("T04c pire cas : %.2f ms sans, %.2f ms avec (+%.2f ms)"), MsSans, MsAvec, MsAvec - MsSans);
				Test->TestTrue(TEXT("Pire cas : moins de 4 ms de plus par image (budget à 60 images/s : 16,7 ms)"), MsAvec - MsSans < 4.0);
				++Index;
				Attente = Maintenant + 2.0;
				return false;
			}
			if (Sous == 2)
			{
				Sous = 3;
				return false;
			}
		}
		Test->AddInfo(FString::Printf(TEXT("Photos : %d images dans %s"), NbVues + 2, *Dossier));
		return true;
	}

private:
	static void Tir(UHotPointEvenements* Canal, APawn* Tireur, AActor* Victime)
	{
		FHotPointCrime C;
		C.Type = EHotPointTypeCrime::Tir;
		C.Auteur = Tireur;
		C.Victime = Victime;
		C.Lieu = Tireur->GetActorLocation();
		C.Acte = TEXT("TIR_PISTOLET");
		Canal->DiffuserCrime(C);
	}

	void Prendre(UWorld* W, const TCHAR* Nom, bool bInterface)
	{
		const FString Chemin = Dossier / (FString(Nom) + TEXT(".png"));
		IFileManager::Get().Delete(*Chemin);
		// la vue du jeu (HighResShot prendrait la vue de l'éditeur) ; avec l'interface pour la photo du carnet
		FScreenshotRequest::RequestScreenshot(Chemin, bInterface, false);
	}

	FAutomationTestBase* Test = nullptr;
	double Debut = FPlatformTime::Seconds();
	double Attente = 0.0;
	int32 Etape = 0;
	int32 Pas = 0;
	int32 Index = 0;
	int32 Sous = 0;
	int32 Images = 0;
	double Temps = 0.0;
	double MsSans = 0.0;
	double MsAvec = 0.0;
	bool bVuePosee = false;
	FVector Origine = FVector::ZeroVector;
	FString Dossier;
	TWeakObjectPtr<APawn> Tireur;
	TWeakObjectPtr<APawn> Victime;
	TWeakObjectPtr<APawn> Passant;
	TWeakObjectPtr<ACameraActor> Camera;
};

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointT04cRemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointT04cRemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

namespace HotPointT04cPhotos
{
	static void Jouer()
	{
		ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
		Reglages->SetPlayNetMode(PIE_Standalone);
		Reglages->SetRunUnderOneProcess(true);
		Reglages->SetPlayNumberOfClients(1);
		Reglages->AddToRoot();
		FRequestPlaySessionParams Parametres;
		Parametres.EditorPlaySettings = Reglages;
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04cPhotosTest, "HotPoint.T04c.Photos", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT04cPhotosTest::RunTest(const FString& Parameters)
{
	if (!TestTrue(TEXT("Ouverture de L_Quartier_Proto"), FEditorFileUtils::LoadMap(TEXT("/Game/Maps/L_Quartier_Proto"), false, false)))
	{
		return false;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!TestNotNull(TEXT("Réglages de la carte"), ReglagesCarte))
	{
		return false;
	}
	const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
	ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
	HotPointT04cPhotos::Jouer();
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShareable(new FHotPointT04cPhotos(this)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT04cRemettreMode(ReglagesCarte, ModeAvant));

	return true;
}

#endif
