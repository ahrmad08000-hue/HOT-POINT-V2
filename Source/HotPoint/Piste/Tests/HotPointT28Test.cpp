// T28 : le dossier du recherché ; serveur dédié + 2 clients, 100 ms et 1 % de pertes.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/BoxComponent.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HotPoint.h"
#include "Partie/HotPointPartie.h"
#include "PlayInEditorDataTypes.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointJoueurFPS.h"
#include "Crime/HotPointIndices.h"
#include "Crime/HotPointIndicesCarnet.h"
#include "Piste/HotPointDossiers.h"
#include "Piste/HotPointPiste.h"
#include "Sens/HotPointSens.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"

namespace HotPointT28
{
	class FCommande : public IAutomationLatentCommand
	{
	public:
		FCommande(FAutomationTestBase* InTest, TWeakObjectPtr<AWorldSettings> InReglages, TSubclassOf<AGameModeBase> InMode)
			: Test(InTest), Reglages(InReglages), ModeAvant(InMode) {}

		virtual bool Update() override
		{
			const bool bFini = Avancer();
			if (bFini && Reglages.IsValid()) { Reglages->DefaultGameMode = ModeAvant; }
			return bFini;
		}

	private:
		bool Avancer()
		{
			if (FPlatformTime::Seconds() - Debut > 170.0)
			{
				Test->AddError(FString::Printf(TEXT("étape %d : trop long"), Etape));
				return true;
			}
			if (Etape == 0)
			{
				if (!Trouver()) { return false; }
				UHotPointPartie* P = UHotPointPartie::Get(Serveur.Get());
				P->ServeurAllerA(300.f);
				Camp(P, VoleurS.Get(), EHotPointEquipe::Bandit);
				Camp(P, PolicierS.Get(), EHotPointEquipe::Police);
				for (UWorld* W : { Serveur.Get(), VoleurC->GetWorld(), PolicierC->GetWorld() }) { PoserDalle(W); }
				Placer(VoleurS.Get(), 0.f);
				Placer(PolicierS.Get(), 5000.f);
				Passer();
				return false;
			}
			if (!VoleurS.IsValid() || !VoleurC.IsValid() || !PolicierS.IsValid() || !PolicierC.IsValid()) { Test->AddError(TEXT("un des joueurs a disparu")); return true; }
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			UHotPointOuie* O = UHotPointOuie::Get(Serveur.Get());
			UHotPointIndices* I = UHotPointIndices::Get(Serveur.Get());
			UHotPointDossiers* D = UHotPointDossiers::Get(Serveur.Get());
			UHotPointPiste* Piste = UHotPointPiste::Get(Serveur.Get());
			APlayerState* Voleur = VoleurS->GetPlayerState();
			const AHotPointIndicesCarnet* CarnetPol = AHotPointIndicesCarnet::De(Cast<APlayerController>(PolicierC->GetController()));
			const AHotPointIndicesCarnet* CarnetVol = AHotPointIndicesCarnet::De(Cast<APlayerController>(VoleurC->GetController()));
			const int32 NbChezPol = CarnetPol ? CarnetPol->GetDossiers().Num() : 0;
			switch (Etape)
			{
			case 1:
			{
				if (Depuis < 2.0) { return false; }
				AHotPointEtatJoueur::De(VoleurS.Get())->ServeurDefinirRecherche(false);
				FHotPointConstat C;
				C.Policier = PolicierS->GetPlayerState();
				C.Suspect = Voleur;
				C.bArme = true;
				O->OnConstat.Broadcast(C);
				O->OnConstat.Broadcast(C);
				Voir(D->NbPreuves(Voleur) == 1 && !D->EstIdentifie(Voleur), TEXT("observer deux fois le même homme : une preuve"));
				C.Suspect = PolicierS->GetPlayerState();
				O->OnConstat.Broadcast(C);
				Voir(D->NbPreuves(PolicierS->GetPlayerState()) == 0, TEXT("jamais de dossier sur un policier"));
				Passer();
				return false;
			}
			case 2:
				if (Depuis < 2.5) { return false; }
				Voir(NbChezPol == 0, TEXT("pas recherché : la police ne voit pas son dossier"));
				AHotPointEtatJoueur::De(VoleurS.Get())->ServeurDefinirRecherche(true);
				{
					FHotPointSignalement S;
					S.Source = TEXT("ALARME_LIEU");
					S.Suspect = Voleur;
					S.Position = VoleurS->GetActorLocation();
					Voir(Piste->ServeurSignaler(S), TEXT("une alarme le signale"));
				}
				Passer();
				return false;
			case 3:
				if (NbChezPol == 0 && Depuis < 8.0) { return false; }
				if (Depuis < 4.0) { return false; }
				Voir(NbChezPol == 1 && CarnetPol->GetDossiers()[0].Nom == Voleur->GetPlayerName() && CarnetPol->GetDossiers()[0].Preuves.Contains(TEXT("armé")), TEXT("recherché : le policier lit son dossier"));
				Voir(NbChezPol == 1 && CarnetPol->GetDossiers()[0].Methode == TEXT("force les lieux"), TEXT("sa méthode vient de l'alarme"));
				Voir(!D->EstIdentifie(Voleur) && FMath::IsNearlyEqual(Piste->PorteeVueCm(Voleur), 5000.f), TEXT("une alarme n'est pas une preuve : reconnu à 50 m"));
				{
					FHotPointRapportIndice R;
					R.Genre = TEXT("DOUILLES");
					R.Calibre = TEXT("9 mm");
					R.EtatSuspect = AHotPointEtatJoueur::De(VoleurS.Get());
					R.Lieu = VoleurS->GetActorLocation();
					I->OnRapportIndice.Broadcast(R);
				}
				Voir(D->EstIdentifie(Voleur) && FMath::IsNearlyEqual(Piste->PorteeVueCm(Voleur), 7000.f), TEXT("deux preuves : identifié, reconnu à 70 m"));
				Passer();
				return false;
			case 4:
				if (Depuis < 3.0) { return false; }
				Voir(NbChezPol == 1 && CarnetPol->GetDossiers()[0].bIdentifie && CarnetPol->GetDossiers()[0].Preuves.Contains(TEXT("9 mm")), TEXT("le policier lit « identifié » et les douilles"));
				Voir(!CarnetVol || CarnetVol->GetDossiers().IsEmpty(), TEXT("le voleur ne reçoit aucun dossier"));
				Voir(CarnetVol && CarnetVol->GetLignes().ContainsByPredicate([](const FHotPointLigneCarnet& L) { return L.Texte.Contains(TEXT("identifié")); }), TEXT("mais il apprend qu'il est identifié"));
				D->ServeurFermer(Voleur);
				Passer();
				return false;
			case 5:
				if (Depuis < 3.0) { return false; }
				Voir(NbChezPol == 0 && FMath::IsNearlyEqual(Piste->PorteeVueCm(Voleur), 5000.f), TEXT("dossier refermé : tout repart de zéro"));
				return true;
			default:
				return true;
			}
		}

		/** Sur la dalle d'essai (posée en l'air, dans chaque monde), à cette distance à l'est */
		static void Placer(APawn* P, float Est) { P->SetActorLocation(FVector(18000.f + Est, 8000.f, 20110.f), false, nullptr, ETeleportType::TeleportPhysics); }

		static void PoserDalle(UWorld* W)
		{
			AActor* A = W->SpawnActor<AActor>();
			UBoxComponent* B = NewObject<UBoxComponent>(A);
			B->SetMobility(EComponentMobility::Static);
			B->InitBoxExtent(FVector(10000.f, 1000.f, 50.f));
			B->SetCollisionProfileName(TEXT("BlockAll"));
			B->SetWorldLocation(FVector(21000.f, 8000.f, 19950.f));
			A->SetRootComponent(B);
			B->RegisterComponent();
		}

		static void Camp(UHotPointPartie* P, APawn* Pion, EHotPointEquipe E)
		{
			AHotPointEtatJoueur::De(Pion)->ServeurDefinirEquipe(E);
			P->ServeurDefinirCamp(Pion->GetPlayerState(), E);
		}

		void Voir(bool bVrai, const FString& Quoi) const
		{
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T28 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
		}

		void Passer()
		{
			++Etape;
			DebutEtape = FPlatformTime::Seconds();
		}

		static APawn* Chez(UWorld* W, const APawn* Lui)
		{
			const AGameStateBase* G = W->GetGameState();
			for (APlayerState* PS : G ? ToRawPtrTArrayUnsafe(G->PlayerArray) : TArray<APlayerState*>())
			{
				if (PS && Lui && Lui->GetPlayerState() && PS->GetPlayerId() == Lui->GetPlayerState()->GetPlayerId()) { return PS->GetPawn(); }
			}
			return nullptr;
		}

		bool Trouver()
		{
			TArray<UWorld*> Clients;
			for (const FWorldContext& C : GEngine->GetWorldContexts())
			{
				UWorld* W = C.World();
				if (C.WorldType != EWorldType::PIE || !W) { continue; }
				if (W->GetNetMode() == NM_DedicatedServer) { Serveur = W; }
				else if (W->GetNetMode() == NM_Client) { Clients.Add(W); }
			}
			if (!Serveur.IsValid() || Clients.Num() < 2) { return false; }
			const auto Pion = [](UWorld* W) { const APlayerController* PC = W->GetFirstPlayerController(); return PC ? Cast<AHotPointJoueurFPS>(PC->GetPawn()) : nullptr; };
			VoleurC = Pion(Clients[0]);
			PolicierC = Pion(Clients[1]);
			VoleurS = Chez(Serveur.Get(), VoleurC.Get());
			PolicierS = Chez(Serveur.Get(), PolicierC.Get());
			return VoleurS.IsValid() && PolicierS.IsValid() && AHotPointEtatJoueur::De(VoleurS.Get()) && AHotPointEtatJoueur::De(PolicierS.Get());
		}

		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<AWorldSettings> Reglages;
		TSubclassOf<AGameModeBase> ModeAvant;
		int32 Etape = 0;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<APawn> VoleurS, VoleurC, PolicierS, PolicierC;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT28Reseau, "HotPoint.T28.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT28Reseau::RunTest(const FString&)
{
	if (!TestTrue(TEXT("carte d'essai"), FEditorFileUtils::LoadMap(TEXT("/Game/Maps/L_Quartier_Proto"), false, false))) { return false; }
	UWorld* Editeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* Carte = Editeur ? Editeur->GetWorldSettings() : nullptr;
	if (!TestNotNull(TEXT("réglages de la carte"), Carte)) { return false; }
	const TSubclassOf<AGameModeBase> ModeAvant = Carte->DefaultGameMode;
	Carte->DefaultGameMode = AHotPointModeFPS::StaticClass();

	ULevelEditorPlaySettings* Jeu = NewObject<ULevelEditorPlaySettings>();
	Jeu->SetPlayNetMode(PIE_Client); // serveur dédié
	Jeu->SetRunUnderOneProcess(true);
	Jeu->SetPlayNumberOfClients(2);
	Jeu->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& E = Jeu->NetworkEmulationSettings;
	E.bIsNetworkEmulationEnabled = true;
	E.EmulationTarget = NetworkEmulationTarget::Client;
	E.CurrentProfile = TEXT("Custom");
	E.OutPackets.MinLatency = E.OutPackets.MaxLatency = 50;
	E.InPackets.MinLatency = E.InPackets.MaxLatency = 50;
	E.OutPackets.PacketLossPercentage = E.InPackets.PacketLossPercentage = 1;
	Jeu->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Jeu;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT28::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
