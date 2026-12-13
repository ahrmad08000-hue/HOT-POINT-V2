// Essai réseau du modèle d'arme (autonome : rien de Partie/) : HotPoint.TR1.ModeleArme.Reseau
// Serveur dédié + 2 clients dans le même programme (PIE), 50 ms par sens et 1 % de pertes chez les clients, sur une carte vide à nous
// (/Game/ModeleArme/Tests/L_TR1_ModeleArme, fabriquée par l'essai si elle manque) sous le mode de jeu le plus nu (AGameModeBase).
// Vérifie : 10 tirs du client → le serveur retrouve EXACTEMENT les 10 traits (même générateur, même ordre d'appels, mêmes entrées) ;
// un client qui vise à 40° de ce que voit le serveur est refusé ; un client qui se dit immobile en visée alors que le serveur le voit
// courir tire avec la dispersion de la course.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "ModeleArme/HotPointTirModele.h"
#include "ModeleArme/Tests/HotPointModeleArmeOutils.h"

namespace HotPointTR1ArmeReseau
{
	static const TCHAR* Carte = TEXT("/Game/ModeleArme/Tests/L_TR1_ModeleArme");

	static bool OuvrirCarte(FAutomationTestBase* Test)
	{
		if (!FPackageName::DoesPackageExist(Carte))
		{
			UWorld* Nouveau = UEditorLoadingAndSavingUtils::NewBlankMap(false);
			if (!Test->TestNotNull(TEXT("carte vide fabriquée"), Nouveau))
			{
				return false;
			}
			Nouveau->GetWorldSettings()->DefaultGameMode = AGameModeBase::StaticClass();
			if (!Test->TestTrue(TEXT("carte vide enregistrée"), UEditorLoadingAndSavingUtils::SaveMap(Nouveau, Carte)))
			{
				return false;
			}
		}
		if (!Test->TestTrue(TEXT("ouverture de la carte d'essai"), FEditorFileUtils::LoadMap(Carte, false, false)))
		{
			return false;
		}
		UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		if (AWorldSettings* R = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr)
		{
			R->DefaultGameMode = AGameModeBase::StaticClass();
		}
		return true;
	}

	struct FEssai
	{
		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<UWorld> Client;
		TWeakObjectPtr<APlayerController> PCServeurDuClient;
		TWeakObjectPtr<AHotPointTireurEssai> TireurServeur;
		TArray<FHotPointResultatTir> TirsJoueur;
		TArray<FHotPointResultatTir> TirsServeur;
		double DernierTirReel = 0.0;
		int32 RefusAvant = 0;
		int32 CorrigesAvant = 0;
		double Depuis = 0.0;

		AHotPointTireurEssai* TireurClient() const
		{
			AHotPointTireurEssai* R = nullptr;
			for (TActorIterator<AHotPointTireurEssai> It(Client.Get()); It; ++It)
			{
				R = *It;
			}
			return R;
		}
	};

	struct FEtape
	{
		FString Nom;
		TFunction<void(FEssai&)> Debut;
		TFunction<bool(FEssai&)> Boucle;
		double DureeMaxS = 20.0;
	};

	class FCommande : public IAutomationLatentCommand
	{
	public:
		FCommande(FAutomationTestBase* InTest, TArray<FEtape>&& InEtapes) : Etapes(MoveTemp(InEtapes)) { E.Test = InTest; }

		virtual bool Update() override
		{
			const double Maintenant = FPlatformTime::Seconds();
			if (!bPret)
			{
				if (Maintenant - Debut > 90.0)
				{
					E.Test->AddError(TEXT("la partie réseau n'est pas prête après 90 s"));
					return true;
				}
				bPret = Preparer();
				return false;
			}
			if (Index >= Etapes.Num())
			{
				return true;
			}
			FEtape& Etape = Etapes[Index];
			if (!bDebute)
			{
				bDebute = true;
				DebutEtape = Maintenant;
				UE_LOG(LogHotPoint, Display, TEXT("ModeleArme réseau : étape « %s »"), *Etape.Nom);
				if (Etape.Debut)
				{
					Etape.Debut(E);
				}
			}
			E.Depuis = Maintenant - DebutEtape;
			if (E.Depuis > Etape.DureeMaxS)
			{
				E.Test->AddError(FString::Printf(TEXT("étape « %s » trop longue (> %.0f s)"), *Etape.Nom, Etape.DureeMaxS));
				return true;
			}
			if (!Etape.Boucle || Etape.Boucle(E))
			{
				++Index;
				bDebute = false;
			}
			return false;
		}

	private:
		bool Preparer()
		{
			UWorld* S = nullptr;
			UWorld* C = nullptr;
			for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
			{
				UWorld* W = Ctx.World();
				if (Ctx.WorldType != EWorldType::PIE || !W)
				{
					continue;
				}
				if (W->GetNetMode() == NM_DedicatedServer)
				{
					S = W;
				}
				else if (W->GetNetMode() == NM_Client && !C)
				{
					C = W;
				}
			}
			const APlayerController* PCC = C ? C->GetFirstPlayerController() : nullptr;
			if (!S || !PCC || !PCC->PlayerState)
			{
				return false;
			}
			// le contrôleur de ce client chez le serveur (même numéro de joueur)
			for (FConstPlayerControllerIterator It = S->GetPlayerControllerIterator(); It; ++It)
			{
				APlayerController* PC = It->Get();
				if (PC && PC->PlayerState && PC->PlayerState->GetPlayerId() == PCC->PlayerState->GetPlayerId())
				{
					E.Serveur = S;
					E.Client = C;
					E.PCServeurDuClient = PC;
					return true;
				}
			}
			return false;
		}

		FEssai E;
		TArray<FEtape> Etapes;
		int32 Index = 0;
		bool bPret = false;
		bool bDebute = false;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
	};

	static TArray<FEtape> Etapes()
	{
		TArray<FEtape> R;

		R.Add({ TEXT("le joueur tire 10 fois, le serveur refait les mêmes traits"), [](FEssai& E)
		{
			FActorSpawnParameters Param;
			Param.Owner = E.PCServeurDuClient.Get(); // lui seul reçoit le sel et peut appeler le serveur
			AHotPointTireurEssai* T = E.Serveur->SpawnActor<AHotPointTireurEssai>(Param);
			T->Arme = TEXT("FUSIL_ASSAUT");
			T->Etat.Allure = EHotPointAllure::Marche;
			T->Etat.AllurePrecedente = EHotPointAllure::Marche;
			T->Visee = FVector(1.f, 0.2f, 0.05f).GetSafeNormal();
			T->Tir->OnTirServeur.AddLambda([&E](const FVector&, const FHotPointResultatTir& Res) { E.TirsServeur.Add(Res); });
			E.TireurServeur = T;
		}, [](FEssai& E)
		{
			AHotPointTireurEssai* Chez = E.TireurClient();
			if (!Chez || !Chez->Tir || Chez->Tir->GetSel() == 0)
			{
				return false; // le sel n'est pas encore arrivé chez son propriétaire
			}
			Chez->Arme = TEXT("FUSIL_ASSAUT");
			Chez->Etat = E.TireurServeur->Etat;
			Chez->Visee = E.TireurServeur->Visee;
			if (E.TirsJoueur.Num() < 10)
			{
				const double Maintenant = FPlatformTime::Seconds();
				if (Maintenant - E.DernierTirReel >= 0.2)
				{
					FHotPointResultatTir Res;
					if (Chez->Tir->TirerLocal(Res))
					{
						E.TirsJoueur.Add(Res);
						E.DernierTirReel = Maintenant;
					}
				}
				return false;
			}
			if (E.TirsServeur.Num() < 10)
			{
				return false;
			}
			int32 Egaux = 0;
			for (int32 I = 0; I < 10; ++I)
			{
				Egaux += (E.TirsJoueur[I].Numero == E.TirsServeur[I].Numero && E.TirsJoueur[I].Directions[0] == E.TirsServeur[I].Directions[0]
					&& E.TirsJoueur[I].Recul == E.TirsServeur[I].Recul) ? 1 : 0;
			}
			E.Test->TestEqual(TEXT("10 tirs : le serveur trouve exactement le trait et le recul du joueur (écart 0)"), Egaux, 10);
			E.Test->TestEqual(TEXT("aucun trait corrigé"), E.TireurServeur->Tir->GetNbTraitsCorriges(), 0);
			E.Test->TestEqual(TEXT("aucune heure corrigée (l'horloge commune du joueur tient dans la fenêtre à 50 ms)"), E.TireurServeur->Tir->GetNbHeuresCorrigees(), 0);
			E.Test->TestTrue(TEXT("le cône de la marche est bien tiré (pas un trait droit)"), E.TirsServeur[0].DispersionDeg > 1.f);
			return true;
		}, 25.0 });

		R.Add({ TEXT("tricheur sur la direction et sur l'état"), [](FEssai& E)
		{
			AHotPointTireurEssai* Chez = E.TireurClient();
			E.RefusAvant = E.TireurServeur->Tir->GetNbRefus();
			E.CorrigesAvant = E.TireurServeur->Tir->GetNbEtatsCorriges();
			// 1. viser 40° hors de la visée que voit le serveur (avec le bon numéro : le suivant)
			const uint32 Suivant = Chez->Tir->GetModeleLocal().Numero + 1;
			FHotPointTirAnnonce A;
			A.Arme = TEXT("FUSIL_ASSAUT");
			A.Numero = Suivant;
			A.HeureS = Chez->Tir->HeureCommune();
			A.Etat = Chez->Etat;
			A.Visee = FHotPointVecteurExact(FRotator(0.f, 40.f, 0.f).RotateVector(E.TireurServeur->Visee));
			A.Trait = A.Visee;
			Chez->Tir->ServerTirer(A);
			// 2. se dire immobile en visée alors que le serveur le voit courir
			E.TireurServeur->Etat.Allure = EHotPointAllure::Course;
			E.TireurServeur->Etat.AllurePrecedente = EHotPointAllure::Course;
			FHotPointTirAnnonce B = A;
			B.Numero = Suivant + 1; // le numéro du tir refusé est consommé : celui-ci est le suivant
			B.HeureS = Chez->Tir->HeureCommune();
			B.Visee = FHotPointVecteurExact(E.TireurServeur->Visee);
			B.Trait = B.Visee;
			B.Etat.Allure = EHotPointAllure::Immobile;
			B.Etat.bVisee = true;
			Chez->Tir->ServerTirer(B);
			// 3. sauter loin devant (choisir d'avance une graine qui tire au centre)
			FHotPointTirAnnonce C = B;
			C.Numero = 1000;
			Chez->Tir->ServerTirer(C);
			E.TirsServeur.Reset();
		}, [](FEssai& E)
		{
			if (E.Depuis < 1.5)
			{
				return false;
			}
			UHotPointTirModele* S = E.TireurServeur->Tir;
			E.Test->TestEqual(TEXT("visée à 40° et numéro sauté : deux refus du serveur"), S->GetNbRefus(), E.RefusAvant + 2);
			E.Test->TestEqual(TEXT("… le dernier : numéro sauté"), S->GetDernierRefus(), EHotPointRefusTir::NumeroSaute);
			E.Test->TestEqual(TEXT("« immobile en visée » d'un coureur : état remplacé par celui du serveur"), S->GetNbEtatsCorriges(), E.CorrigesAvant + 1);
			E.Test->TestTrue(TEXT("… et sa balle part avec la dispersion de la course"), E.TirsServeur.Num() == 1 && E.TirsServeur[0].DispersionDeg > 5.f);
			return true;
		}, 10.0 });
		return R;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTR1ArmeTempsReel);
bool FHotPointTR1ArmeTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(60);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTR1ArmeTempsLibre);
bool FHotPointTR1ArmeTempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeReseau, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeReseau::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	if (!HotPointTR1ArmeReseau::OuvrirCarte(this))
	{
		return false;
	}
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(PIE_Client);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(2);
	Reglages->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
	Emulation.bIsNetworkEmulationEnabled = true;
	Emulation.EmulationTarget = NetworkEmulationTarget::Client;
	Emulation.CurrentProfile = TEXT("Custom");
	Emulation.OutPackets.MinLatency = 50;
	Emulation.OutPackets.MaxLatency = 50;
	Emulation.OutPackets.PacketLossPercentage = 1;
	Emulation.InPackets.MinLatency = 50;
	Emulation.InPackets.MaxLatency = 50;
	Emulation.InPackets.PacketLossPercentage = 1;
	Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTR1ArmeTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(HotPointTR1ArmeReseau::FCommande(this, HotPointTR1ArmeReseau::Etapes()));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTR1ArmeTempsLibre());
	return true;
}

#endif
