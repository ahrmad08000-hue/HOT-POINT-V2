// T30 : la radio du policier ; serveur dédié + 2 clients, 100 ms et 1 % de pertes.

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
#include "Piste/HotPointPiste.h"
#include "Sens/HotPointRadio.h"
#include "Sens/HotPointSens.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"

namespace HotPointT30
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
			UHotPointRadio* RS = UHotPointRadio::De(PolicierS.Get());
			UHotPointRadio* RC = UHotPointRadio::De(PolicierC.Get());
			UHotPointRadio* RVol = UHotPointRadio::De(VoleurS.Get());
			UHotPointRadio* RVolC = UHotPointRadio::De(VoleurC.Get());
			const UHotPointSens* OuieVol = UHotPointSens::De(VoleurC.Get());
			UHotPointPiste* Piste = UHotPointPiste::Get(Serveur.Get());
			if (!RS || !RC || !RVol || !RVolC || !OuieVol) { return Depuis > 15.0 ? (Test->AddError(TEXT("pas de radio")), true) : false; }
			switch (Etape)
			{
			case 1:
				if (Depuis < 2.0) { return false; }
				AHotPointEtatJoueur::De(VoleurS.Get())->ServeurDefinirRecherche(false);
				Voir(!RS->Appeler(TEXT("VU")), TEXT("personne de recherché en vue : « Vu » refusé"));
				Voir(!RVol->Appeler(TEXT("BARRAGE")), TEXT("triche : un voleur n'a pas la radio"));
				Voir(!RS->Appeler(TEXT("ZONE_SURE")), TEXT("aucune recherche ici : rien à vérifier"));
				Placer(PolicierS.Get(), 1500.f);
				RC->Demander(TEXT("BARRAGE"));
				Passer();
				return false;
			case 2:
				if (Depuis < 2.0) { return false; }
				Voir(RC->Reprise(TEXT("BARRAGE")) > 10.f && !RS->Appeler(TEXT("BARRAGE")), TEXT("appel parti ; le refaire tout de suite est refusé"));
				Voir(OuieVol->GetEntendus().ContainsByPredicate([](const FHotPointSonEntendu& E) { return E.Son == TEXT("RADIO"); }), TEXT("le voleur à 15 m entend la radio"));
				Voir(RVolC->GetMarques().IsEmpty(), TEXT("mais il ne reçoit pas la marque"));
				// les deux dans la police : l'autre reçoit la marque
				Camp(UHotPointPartie::Get(Serveur.Get()), VoleurS.Get(), EHotPointEquipe::Police);
				Passer();
				return false;
			case 3:
				if (Depuis < 1.0) { return false; }
				Voir(RS->Appeler(TEXT("POURSUITE")) && RS->Appeler(TEXT("CIVIL")), TEXT("deux appels différents à la suite"));
				Passer();
				return false;
			case 4:
				if (Depuis < 1.5) { return false; }
				Voir(RVolC->GetMarques().Num() == 2 && RVolC->GetMarques()[0].Suivi.IsValid(), TEXT("le coéquipier les reçoit, la poursuite suit le policier"));
				Camp(UHotPointPartie::Get(Serveur.Get()), VoleurS.Get(), EHotPointEquipe::Bandit);
				AHotPointEtatJoueur::De(VoleurS.Get())->ServeurDefinirRecherche(true);
				PolicierC->GetController()->SetControlRotation(FRotator(0.f, 180.f, 0.f)); // face au voleur
				Passer();
				return false;
			case 5:
			{
				if (Depuis < 1.5) { return false; }
				RC->Demander(TEXT("VU"));
				Placer(PolicierS.Get(), 700.f); // dans le cercle de 10 m du signalement
				Passer();
				return false;
			}
			case 6:
				if (Depuis < 1.5) { return false; }
				Voir(RC->Reprise(TEXT("VU")) > 0.f, TEXT("recherché en vue : « Vu » part"));
				{
					// au palier 1 le central met 20 s à traiter « vu » : une alarme, immédiate, pose la recherche ici
					FHotPointSignalement Alarme;
					Alarme.Source = TEXT("ALARME_LIEU");
					Alarme.Suspect = VoleurS->GetPlayerState();
					Alarme.Position = PolicierS->GetActorLocation();
					Piste->ServeurSignaler(Alarme);
				}
				Passer();
				return false;
			case 7:
			{
				if (Depuis < 1.0) { return false; }
				const auto Rayon = [&]() { const FHotPointPointChaud* C = Piste->GetPointPolice(VoleurS->GetPlayerState()); return C ? C->RayonBaseM : -1.f; };
				const float Avant = Rayon();
				Voir(RS->Appeler(TEXT("ZONE_SURE")), TEXT("une recherche couvre l'endroit : zone vérifiée"));
				Voir(Avant > 0.f && Rayon() > 0.f && Rayon() < Avant - 3.f, TEXT("le cercle de recherche se resserre"));
				Voir(!RS->Appeler(TEXT("ZONE_SURE")), TEXT("sa reprise est respectée"));
				return true;
			}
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
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T30 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT30Regles, "HotPoint.T30.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT30Regles::RunTest(const FString&)
{
	for (const TCHAR* N : { TEXT("VU"), TEXT("POURSUITE"), TEXT("RENFORT"), TEXT("BARRAGE"), TEXT("ZONE_SURE"), TEXT("CIVIL") })
	{
		const HotPointRadio::FAppel* A = HotPointRadio::Appel(N);
		TestTrue(FString::Printf(TEXT("%s : reprise et nom"), N), A && A->RepriseS > 0.f && !A->Nom.IsEmpty());
	}
	TestEqual(TEXT("souris immobile : aucun appel"), HotPointRadio::Case(FVector2D(2, 3), 6), -1);
	TestEqual(TEXT("vers le haut : le premier"), HotPointRadio::Case(FVector2D(0, 40), 6), 0);
	TestEqual(TEXT("vers la droite, un peu haut : le deuxième"), HotPointRadio::Case(FVector2D(40, 23), 6), 1);
	TestEqual(TEXT("vers le bas : le quatrième"), HotPointRadio::Case(FVector2D(0, -40), 6), 3);
	TestEqual(TEXT("vers la gauche, un peu haut : le sixième"), HotPointRadio::Case(FVector2D(-40, 23), 6), 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT30Reseau, "HotPoint.T30.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT30Reseau::RunTest(const FString&)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT30::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
