// T27 : qui entend quoi, et l'observation ; serveur dédié + 2 clients, 100 ms et 1 % de pertes.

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
#include "Salon/HotPointSalon.h"
#include "Sens/HotPointSens.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"

namespace HotPointT27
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
			UHotPointSens* PolC = UHotPointSens::De(PolicierC.Get());
			UHotPointSens* PolS = UHotPointSens::De(PolicierS.Get());
			UHotPointSens* VolC = UHotPointSens::De(VoleurC.Get());
			UHotPointOuie* O = UHotPointOuie::Get(Serveur.Get());
			if (!PolC || !PolS || !VolC || !O) { return Depuis > 15.0 ? (Test->AddError(TEXT("le joueur actuel n'a pas ses sens")), true) : false; }
			const auto Entendu = [](const UHotPointSens* S, FName Son) { return S->GetEntendus().FindByPredicate([Son](const FHotPointSonEntendu& E) { return E.Son == Son; }); };
			const auto Bruit = [&](FName Son) { return O->ServeurBruit(Son, VoleurS->GetActorLocation(), VoleurS.Get()); };
			switch (Etape)
			{
			case 1:
				if (Depuis < 2.0) { return false; }
				UHotPointSalon::De(PolicierS->GetPlayerState())->ServeurDefinirNiveau(true, 5, false); // T36 : observer demande le grade de Brigadier
				O->OnConstat.AddLambda([this](const FHotPointConstat& C) { ++Constats; Dernier = C; });
				Voir(Bruit(TEXT("TIR_LEGER")) == 1, TEXT("coup de feu à 50 m : le policier l'entend"));
				Voir(Bruit(TEXT("TIR_LEGER")) == 0, TEXT("le même bruit tout de suite après : compté une fois"));
				Voir(Bruit(TEXT("PAS")) == 0, TEXT("des pas à 50 m : personne"));
				Passer();
				return false;
			case 2:
			{
				if (!Entendu(PolC, TEXT("TIR_LEGER")) && Depuis < 5.0) { return false; }
				const FHotPointSonEntendu* E = Entendu(PolC, TEXT("TIR_LEGER"));
				const float Vrai = (VoleurS->GetActorLocation() - PolicierS->GetActorLocation()).Rotation().Yaw;
				Voir(E && FMath::Abs(FRotator::NormalizeAxis(E->CapDeg - Vrai)) <= 20.f, FString::Printf(TEXT("direction reçue %.0f°, vraie %.0f°"), E ? E->CapDeg : 999.f, Vrai));
				Voir(VolC->GetEntendus().IsEmpty(), TEXT("celui qui tire ne reçoit rien"));
				Voir(Bruit(TEXT("PORTE_FORCEE")) == 0, TEXT("porte forcée à 50 m : trop loin sans écouter"));
				PolC->DemanderEcoute(true);
				Passer();
				return false;
			}
			case 3:
				if (!PolS->EcouteAttentive() && Depuis < 5.0) { return false; }
				if (Depuis < 5.5) { return false; } // la répétition du bruit (5 s)
				Voir(PolS->EcouteAttentive() && Bruit(TEXT("PORTE_FORCEE")) == 1, TEXT("écoute attentive : il l'entend"));
				Placer(PolicierS.Get(), 4000.f);
				Passer();
				return false;
			case 4:
				if (Depuis < 1.5) { return false; }
				PolC->DemanderObserver(VoleurVuDuPolicier());
				Passer();
				return false;
			case 5:
				if (Depuis < 1.0) { return false; }
				Voir(Constats == 0, TEXT("pas de constat avant 1,5 s"));
				Passer();
				return false;
			case 6:
				if (Constats == 0 && Depuis < 5.0) { return false; }
				if (Depuis < 1.5) { return false; }
				Voir(Constats == 1 && Dernier.Suspect.Get() == VoleurS->GetPlayerState() && !Dernier.bEnVoiture, TEXT("à 40 m, 1,5 s : un constat, sur le bon voleur"));
				Voir(PolC->Invite.Contains(TEXT("CONSTAT")), TEXT("il le lit : ") + PolC->Invite);
				// triches, au même endroit et en vue : le voleur observe ; puis le policier, de trop loin
				VolC->DemanderObserver(PolicierVuDuVoleur());
				Passer();
				return false;
			case 7:
				if (Depuis < 2.5) { return false; }
				Voir(Constats == 1, TEXT("triche : un voleur n'observe pas"));
				Placer(PolicierS.Get(), 7000.f);
				Passer();
				return false;
			case 8:
				if (Depuis < 1.0) { return false; }
				PolC->DemanderObserver(VoleurVuDuPolicier());
				Passer();
				return false;
			case 9:
				if (Depuis < 2.5) { return false; }
				Voir(Constats == 1, TEXT("triche : à 70 m, refusé"));
				return true;
			default:
				return true;
			}
		}

		APawn* PolicierVuDuVoleur() const { return Chez(VoleurC->GetWorld(), PolicierS.Get()); }
		APawn* VoleurVuDuPolicier() const { return Chez(PolicierC->GetWorld(), VoleurS.Get()); }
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
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T27 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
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
		int32 Constats = 0;
		FHotPointConstat Dernier;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT27Regles, "HotPoint.T27.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT27Regles::RunTest(const FString&)
{
	for (const TCHAR* N : { TEXT("TIR_LEGER"), TEXT("RAFALE"), TEXT("TIR_LOURD"), TEXT("ALARME"), TEXT("VITRE"), TEXT("PORTE_FORCEE"), TEXT("DERAPAGE"), TEXT("COLLISION"), TEXT("ARRESTATION"), TEXT("PAS") })
	{
		const HotPointSens::FSon* S = HotPointSens::Son(N);
		TestTrue(FString::Printf(TEXT("%s : portée, répétition et nom"), N), S && S->PorteeCm > 0.f && S->RepetitionS > 0.f && !S->Affiche.IsEmpty());
	}
	const HotPointSens::FSon* Tir = HotPointSens::Son(TEXT("TIR_LEGER"));
	if (!Tir) { return false; }
	TestTrue(TEXT("60 m, et 90 m en écoutant"), HotPointSens::Entend(*Tir, 5990.f, false) && !HotPointSens::Entend(*Tir, 6010.f, false) && HotPointSens::Entend(*Tir, 8990.f, true) && !HotPointSens::Entend(*Tir, 9010.f, true));
	FRandomStream H(7);
	float Max = 0.f, Somme = 0.f;
	for (int32 I = 0; I < 2000; ++I)
	{
		const float Vrai = H.FRandRange(-180.f, 180.f);
		const float E = FRotator::NormalizeAxis(HotPointSens::CapAnnonce(Vrai, H) - Vrai);
		Max = FMath::Max(Max, FMath::Abs(E));
		Somme += FMath::Abs(E);
	}
	TestTrue(FString::Printf(TEXT("écart au plus 20° : %.1f"), Max), Max <= 20.01f);
	TestTrue(FString::Printf(TEXT("et vraiment faux : %.1f° en moyenne"), Somme / 2000.f), Somme / 2000.f > 5.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT27Reseau, "HotPoint.T27.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT27Reseau::RunTest(const FString&)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT27::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
