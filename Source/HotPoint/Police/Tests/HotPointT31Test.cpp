// T31 : sommation, bavure, fouille ; serveur dédié + 2 clients, 100 ms et 1 % de pertes.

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
#include "Carriere/HotPointCarriere.h"
#include "Player/HotPointATerrePack.h"
#include "Police/HotPointProcedure.h"
#include "Prison/HotPointArrestation.h"
#include "Salon/HotPointSalon.h"
#include "Sens/HotPointSens.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"

namespace HotPointT31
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
			UHotPointProcedure* PS = UHotPointProcedure::De(PolicierS.Get());
			UHotPointProcedure* PC = UHotPointProcedure::De(PolicierC.Get());
			UHotPointProcedure* VS = UHotPointProcedure::De(VoleurS.Get());
			UHotPointProcedure* VC = UHotPointProcedure::De(VoleurC.Get());
			UHotPointCarriere* Carriere = UHotPointCarriere::De(PolicierS.Get());
			UHotPointArrestation* Arr = VoleurS->FindComponentByClass<UHotPointArrestation>();
			AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(VoleurS.Get());
			if (!PS || !PC || !VS || !VC || !Carriere || !Arr || !Etat) { return Depuis > 15.0 ? (Test->AddError(TEXT("pas de procédure")), true) : false; }
			switch (Etape)
			{
			case 1:
				if (Depuis < 2.0) { return false; }
				UHotPointSalon::De(PolicierS->GetPlayerState())->ServeurDefinirNiveau(true, 10, false); // T36 : Lieutenant ; après son rapport de bavure, Brigadier : il fouille encore
				Etat->ServeurDefinirRecherche(true);
				Etat->ServeurDefinirPosture(false);
				Voir(!VS->Sommer(), TEXT("triche : un voleur ne somme personne"));
				Voir(!PS->Sommer(), TEXT("à 50 m : personne à sommer"));
				Placer(PolicierS.Get(), 1000.f);
				PolicierC->GetController()->SetControlRotation(FRotator(0.f, 180.f, 0.f)); // face au voleur
				Merite = Carriere->GetMeriteEnJeu();
				Passer();
				return false;
			case 2:
				if (Depuis < 2.5) { return false; }
				PC->Demander();
				Passer();
				return false;
			case 3:
				if (Depuis < 1.0) { return false; }
				Voir(VS->EstSomme() && VC->Invite.Contains(TEXT("POLICE")), TEXT("à 10 m : le voleur est sommé et le lit chez lui"));
				Voir(Carriere->GetMeriteEnJeu() > Merite, TEXT("une sommation correcte donne du mérite"));
				Voir(PS->ServeurJugerTir(VoleurS.Get()) == TEXT("BAVURE"), TEXT("sommé et immobile : tirer est une bavure"));
				Voir(PS->ServeurJugerTir(VoleurS.Get()).IsNone(), TEXT("la suite de la rafale ne compte pas en plus"));
				Placer(VoleurS.Get(), 500.f);
				Merite = Carriere->GetMeriteEnJeu();
				Passer();
				return false;
			case 4:
				if (Depuis < 11.0) { return false; } // la rafale est oubliée
				Voir(PC->Invite.IsEmpty(), TEXT("le message de bavure s'efface"));
				Voir(PS->ServeurJugerTir(VoleurS.Get()).IsNone() && Carriere->GetMeriteEnJeu() == Merite, TEXT("sommé puis parti : le tir est justifié, il ne coûte rien"));
				Etat->ServeurDefinirRecherche(false);
				Voir(PS->ServeurJugerTir(VoleurS.Get()) == TEXT("BAVURE_GRAVE") && Carriere->GetMeriteEnJeu() < Merite, TEXT("non recherché : bavure grave, le mérite baisse"));
				Voir(PS->NbBavures() == 0, TEXT("deux en 20 min : le rapport est parti"));
				Etat->ServeurDefinirRecherche(true);
				Etat->ServeurDefinirPosture(true);
				Voir(!UHotPointATerrePack::VerifierFouille(UHotPointATerrePack::LireCasCorps(PolicierS.Get(), VoleurS.Get()), UHotPointATerrePack::LigneMenottes(), 1e6f).IsEmpty(), TEXT("triche : on ne fouille pas un homme debout"));
				Placer(PolicierS.Get(), 620.f);
				Passer();
				return false;
			case 5:
				if (Depuis < 1.5) { return false; }
				Voir(Arr->ServeurPlaquer(PolicierS.Get(), 0.0), TEXT("plaqué"));
				UHotPointATerrePack::De(PolicierS.Get())->ServeurCommencerMenottes(VoleurS.Get()); // demandé au serveur, comme par sa touche
				Passer();
				return false;
			case 6:
				if (!Arr->EstMenotte())
				{
					if (Depuis > 7.0) { Voir(false, TEXT("plaqué : menotté en 4 s et non 8")); return true; }
					return false;
				}
				Voir(Depuis > 3.5 && Depuis < 6.5, TEXT("plaqué : menotté en 4 s et non 8"));
				UHotPointATerrePack::De(PolicierS.Get())->ServeurCommencerFouille(VoleurS.Get());
				Passer();
				return false;
			case 7:
				if (Depuis < 3.5) { return false; }
				Voir(PC->Invite.StartsWith(TEXT("FOUILLE")) && PC->Fouille.IsValid(), TEXT("2 s de fouille : la police sait ce qu'il porte"));
				Voir(VC->Invite.IsEmpty(), TEXT("le voleur ne reçoit pas ce message"));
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
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T31 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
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
		float Merite = 0.f;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<APawn> VoleurS, VoleurC, PolicierS, PolicierC;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT31Regles, "HotPoint.T31.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT31Regles::RunTest(const FString&)
{
	using namespace HotPointProcedure;
	FCas C;
	C.bRecherche = true;
	TestEqual(TEXT("recherché, pas sommé"), Juger(C), FName(TEXT("BAVURE")));
	C.bSomme = true;
	TestEqual(TEXT("sommé, il obéit"), Juger(C), FName(TEXT("BAVURE")));
	C.bFui = true;
	TestTrue(TEXT("sommé, il fuit"), Juger(C).IsNone());
	C.bSomme = false;
	TestEqual(TEXT("sommation trop vieille"), Juger(C), FName(TEXT("BAVURE")));
	C.bArme = true;
	TestTrue(TEXT("armé : toujours justifié"), Juger(C).IsNone());
	C.bMenotte = true;
	TestEqual(TEXT("menotté, même armé"), Juger(C), FName(TEXT("BAVURE_GRAVE")));
	C = FCas();
	TestEqual(TEXT("non recherché"), Juger(C), FName(TEXT("BAVURE_GRAVE")));
	C.bCivil = true;
	TestEqual(TEXT("civil"), Juger(C), FName(TEXT("BAVURE_CIVIL")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT31Reseau, "HotPoint.T31.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT31Reseau::RunTest(const FString&)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT31::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
