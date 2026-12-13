// Essai réseau de la réserve de munitions (atelier B, chose 16) : HotPoint.TR1.Munitions.Reseau — serveur dédié + 2 clients dans
// l'éditeur, 50 ms à l'aller et 50 ms au retour (100 ms), 1 % de pertes ; sans image. La carte vide est celle du modèle d'arme.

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
#include "Munitions/HotPointMunitionsJoueur.h"

namespace HotPointTR1MunitionsReseau
{
	static const TCHAR* Carte = TEXT("/Game/ModeleArme/Tests/L_TR1_ModeleArme");
	static const FName Fusil(TEXT("FUSIL_ASSAUT"));
	static const FName Lourd(TEXT("LOURD"));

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
		TWeakObjectPtr<UHotPointMunitionsJoueur> MunitionsServeur;
		int32 RefusAvant = 0;
		double Depuis = 0.0;

		UHotPointMunitionsJoueur* MunitionsClient() const
		{
			for (TActorIterator<AHotPointTireurEssai> It(Client.Get()); It; ++It)
			{
				if (UHotPointMunitionsJoueur* M = UHotPointMunitionsJoueur::De(*It))
				{
					return M;
				}
			}
			return nullptr;
		}

		static int32 Balles(const TArray<FHotPointBallesMunitions>& Liste, FName Nom)
		{
			const FHotPointBallesMunitions* B = Liste.FindByPredicate([Nom](const FHotPointBallesMunitions& X) { return X.Nom == Nom; });
			return B ? B->Balles : -1;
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
				UE_LOG(LogHotPoint, Display, TEXT("Munitions réseau : étape « %s »"), *Etape.Nom);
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

		R.Add({ TEXT("le serveur pose le registre : fusil vide, 8 balles en réserve ; le joueur le voit"), [](FEssai& E)
		{
			FActorSpawnParameters Param;
			Param.Owner = E.PCServeurDuClient.Get(); // lui seul reçoit l'état et peut demander une recharge
			AHotPointTireurEssai* T = E.Serveur->SpawnActor<AHotPointTireurEssai>(Param);
			T->Arme = Fusil;
			UHotPointMunitionsJoueur* M = NewObject<UHotPointMunitionsJoueur>(T, TEXT("Munitions"));
			T->AddInstanceComponent(M);
			M->RegisterComponent();
			M->ServeurDonnerArme(Fusil, 0);
			M->ServeurDonner(Lourd, 8);
			E.MunitionsServeur = M;
		}, [](FEssai& E)
		{
			const UHotPointMunitionsJoueur* C = E.MunitionsClient();
			if (!C || FEssai::Balles(C->GetEtat().Reserve, Lourd) != 8)
			{
				return false;
			}
			E.Test->TestEqual(TEXT("chez le joueur : 8 balles en réserve"), FEssai::Balles(C->GetEtat().Reserve, Lourd), 8);
			E.Test->TestEqual(TEXT("chez le joueur : chargeur vide"), FEssai::Balles(C->GetEtat().Chargeurs, Fusil), 0);
			return true;
		}, 15.0 });

		R.Add({ TEXT("le joueur demande la recharge deux fois de suite : partielle, une seule fois"), [](FEssai& E)
		{
			UHotPointMunitionsJoueur* C = E.MunitionsClient();
			E.RefusAvant = E.MunitionsServeur->GetNbRefus();
			C->ServerRecharger(Fusil);
			C->ServerRecharger(Fusil); // la demande doublée (le pack la traitait parfois deux fois)
		}, [](FEssai& E)
		{
			const UHotPointMunitionsJoueur* C = E.MunitionsClient();
			if (E.Depuis < 3.0 || !C || FEssai::Balles(C->GetEtat().Chargeurs, Fusil) != 8)
			{
				return false;
			}
			const FHotPointRegistreMunitions& S = E.MunitionsServeur->GetRegistre();
			E.Test->TestEqual(TEXT("chez le serveur : 8 au chargeur (ce qui restait)"), S.GetChargeur(Fusil), 8);
			E.Test->TestEqual(TEXT("chez le serveur : réserve vide"), S.GetReserve(Lourd), 0);
			E.Test->TestEqual(TEXT("chez le joueur : 8 au chargeur, 0 en réserve"), FEssai::Balles(C->GetEtat().Reserve, Lourd), 0);
			E.Test->TestEqual(TEXT("la demande doublée n'a rien fait (aucun refus)"), E.MunitionsServeur->GetNbRefus(), E.RefusAvant);
			return true;
		}, 15.0 });

		R.Add({ TEXT("le joueur tire 8 fois, puis demande une recharge sans munitions"), [](FEssai& E)
		{
			for (int32 I = 0; I < 8; ++I)
			{
				E.MunitionsServeur->ServeurTirer(Fusil);
			}
			E.RefusAvant = E.MunitionsServeur->GetNbRefus();
			E.MunitionsClient()->ServerRecharger(Fusil);
		}, [](FEssai& E)
		{
			if (E.Depuis < 3.0)
			{
				return false;
			}
			E.Test->TestEqual(TEXT("recharge sans munitions : refusée par le serveur"), E.MunitionsServeur->GetNbRefus(), E.RefusAvant + 1);
			E.Test->TestFalse(TEXT("… aucune recharge en cours"), E.MunitionsServeur->GetRegistre().EstEnRecharge());
			EHotPointRefusMunitions Raison = EHotPointRefusMunitions::Aucun;
			E.Test->TestFalse(TEXT("… et son tir est refusé"), E.MunitionsServeur->ServeurTirer(Fusil, &Raison));
			const UHotPointMunitionsJoueur* C = E.MunitionsClient();
			E.Test->TestTrue(TEXT("chez le joueur : chargeur à 0 (l'affichage suit le serveur)"), C && FEssai::Balles(C->GetEtat().Chargeurs, Fusil) == 0);
			return true;
		}, 15.0 });
		return R;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTR1MunitionsTempsReel);
bool FHotPointTR1MunitionsTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(60);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTR1MunitionsTempsLibre);
bool FHotPointTR1MunitionsTempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1MunitionsReseau, FHotPointModeleArmeTest, "HotPoint.TR1.Munitions.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1MunitionsReseau::RunTest(const FString&)
{
	if (!HotPointTR1MunitionsReseau::OuvrirCarte(this))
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

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTR1MunitionsTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(HotPointTR1MunitionsReseau::FCommande(this, HotPointTR1MunitionsReseau::Etapes()));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTR1MunitionsTempsLibre());
	return true;
}

#endif
