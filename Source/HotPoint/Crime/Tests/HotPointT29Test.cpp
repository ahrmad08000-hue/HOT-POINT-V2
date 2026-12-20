// T29 : les traces d'une scène : posées, relevées, effacées ; serveur dédié + 2 clients, 100 ms et 1 % de pertes.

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
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointTraces.h"
#include "Sens/HotPointSens.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"

namespace HotPointT29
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
			UHotPointTraces* Tr = UHotPointTraces::Get(Serveur.Get());
			UHotPointDossiers* D = UHotPointDossiers::Get(Serveur.Get());
			APlayerState* Voleur = VoleurS->GetPlayerState();
			const auto Lignes = [](const APawn* P, const TCHAR* Mot)
			{
				const AHotPointIndicesCarnet* C = AHotPointIndicesCarnet::De(Cast<APlayerController>(P->GetController()));
				return C && C->GetLignes().ContainsByPredicate([Mot](const FHotPointLigneCarnet& L) { return L.Texte.Contains(Mot); });
			};
			const auto Vues = [](UWorld* W) { int32 N = 0; for (TActorIterator<AHotPointTrace> It(W); It; ++It) { N += It->Genre.IsNone() ? 0 : 1; } return N; };
			const auto Crime = [&](const TCHAR* Acte, const FVector& Ou)
			{
				FHotPointCrime C;
				C.Type = EHotPointTypeCrime::Coup;
				C.Auteur = VoleurS.Get();
				C.Acte = Acte;
				C.Lieu = Ou;
				Serveur->GetSubsystem<UHotPointEvenements>()->DiffuserCrime(C);
			};
			switch (Etape)
			{
			case 1:
				if (Depuis < 2.0) { return false; }
				AHotPointEtatJoueur::De(VoleurS.Get())->ServeurDefinirRecherche(true);
				Ici = VoleurS->GetActorLocation();
				Crime(TEXT("VITRE_BRISEE"), Ici);
				Crime(TEXT("VITRE_BRISEE"), Ici + FVector(100, 0, 0));
				Crime(TEXT("CAMBRIOLAGE_DISCRET"), Ici + FVector(0, 100, 0));
				Crime(TEXT("VOL_CIVIL_DISCRET"), Ici + FVector(0, -100, 0));
				Voir(Tr->GetTraces().Num() == 3, TEXT("vitre (une fois), serrure, sac : trois traces"));
				Voir(Tr->ServeurPoser(TEXT("PNEUS"), PolicierS.Get(), Ici) == nullptr, TEXT("un policier ne laisse pas de trace"));
				for (AHotPointTrace* X : Tr->GetTraces()) { Trace.Add(X->Genre, X); }
				Placer(VoleurS.Get(), 2000.f); // il s'enfuit vers l'est du monde (+X : le nord du jeu)
				Passer();
				return false;
			case 2:
				if (Depuis < 3.0) { return false; }
				Voir(Vues(PolicierC->GetWorld()) == 3, TEXT("le policier les voit chez lui"));
				Voir(!Tr->ServeurAgir(Trace.FindRef(TEXT("VITRE")).Get(), PolicierS.Get()), TEXT("triche : relever de 50 m, refusé"));
				Placer(PolicierS.Get(), 0.f);
				Passer();
				return false;
			case 3:
				if (Depuis < 1.0) { return false; }
				Voir(FMath::IsNearlyEqual(Trace.FindRef(TEXT("PORTE_CROCHETEE"))->DonnerInfoInteraction(PolicierS.Get()).DureeMaintienS, 4.f)
					&& FMath::IsNearlyEqual(Trace.FindRef(TEXT("PORTE_CROCHETEE"))->DonnerInfoInteraction(VoleurS.Get()).DureeMaintienS, 1.f), TEXT("4 s pour relever, 1 s pour effacer"));
				Voir(Tr->ServeurAgir(Trace.FindRef(TEXT("SAC_VIDE")).Get(), PolicierS.Get()) && D->NbPreuves(Voleur) == 0, TEXT("le sac : une direction, pas une preuve"));
				Voir(Tr->ServeurAgir(Trace.FindRef(TEXT("VITRE")).Get(), PolicierS.Get()) && D->NbPreuves(Voleur) == 1, TEXT("la vitre : une preuve au dossier"));
				Voir(!Tr->ServeurAgir(Trace.FindRef(TEXT("VITRE")).Get(), PolicierS.Get()), TEXT("une trace ne se relève qu'une fois"));
				Placer(VoleurS.Get(), 100.f);
				Passer();
				return false;
			case 4:
				if (Depuis < 2.0) { return false; }
				Voir(Lignes(PolicierC.Get(), TEXT("parti vers le nord")), TEXT("le carnet du policier donne la direction de fuite"));
				Voir(Lignes(VoleurC.Get(), TEXT("La police a relevé les éclats")), TEXT("le voleur apprend ce qui le trahit"));
				Voir(Tr->ServeurAgir(Trace.FindRef(TEXT("PORTE_CROCHETEE")).Get(), VoleurS.Get()), TEXT("le voleur efface la serrure"));
				Passer();
				return false;
			case 5:
				if (Depuis < 2.0) { return false; }
				Voir(Vues(PolicierC->GetWorld()) == 2 && D->NbPreuves(Voleur) == 1, TEXT("effacée : disparue chez tous, aucune preuve"));
				Trace.FindRef(TEXT("VITRE"))->FinA = 0.0;
				Passer();
				return false;
			case 6:
				if (Depuis < 2.5) { return false; }
				Voir(Vues(PolicierC->GetWorld()) == 1, TEXT("au bout de sa durée, une trace s'en va"));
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
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T29 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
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
		FVector Ici = FVector::ZeroVector;
		TMap<FName, TWeakObjectPtr<AHotPointTrace>> Trace;
		TWeakObjectPtr<APawn> VoleurS, VoleurC, PolicierS, PolicierC;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT29Reseau, "HotPoint.T29.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT29Reseau::RunTest(const FString&)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT29::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
