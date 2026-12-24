// Revue du 24/12 : ce qui ignorait le joueur actuel (AHotPointJoueurFPS), rejoué avec lui : civil mis en joue, sirène, retour en jeu protégé,
// geste à travers un mur, E lâché aussitôt, réserve comptée deux fois. Serveur dédié + 2 clients, 100 ms, 1 %. A : voleur ; B : policier.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/BoxComponent.h"
#include "Carriere/HotPointCarriere.h"
#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointCivilIA.h"
#include "PNJ/HotPointFoule.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Player/HotPointATerrePack.h"
#include "Player/HotPointJoueurPack.h"
#include "Salon/HotPointSalon.h"
#include "Vehicles/Voiture/HotPointSonVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointSante.h"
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
#include "Player/HotPointActeur.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointMains.h"
#include "Player/HotPointPorte.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"

namespace HotPointRevue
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
				Camp(P, AS.Get(), EHotPointEquipe::Bandit);
				Camp(P, BS.Get(), EHotPointEquipe::Police);
				for (UWorld* W : { Serveur.Get(), AC->GetWorld(), BC->GetWorld() }) { PoserDalle(W); }
				PorteS = Porte(TEXT("MAISON_PORTE"), 0.f);
				Placer(AS.Get(), 0.f, 1500.f);
				Placer(BS.Get(), 0.f, 0.f);
				Passer();
				return false;
			}
			if (!AS.IsValid() || !AC.IsValid() || !BS.IsValid() || !BC.IsValid() || !PorteS.IsValid()) { Test->AddError(TEXT("un des joueurs ou la porte a disparu")); return true; }
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			UHotPointMains* MA = UHotPointMains::De(AC.Get());
			UHotPointMains* MB = UHotPointMains::De(BC.Get());
			AHotPointPorte* PB = Copie(BC->GetWorld(), PorteS.Get());
			UHotPointSante* Sante = BS->FindComponentByClass<UHotPointSante>();
			UHotPointReapparitionPartie* Reap = UHotPointReapparitionPartie::Get(Serveur.Get());
			switch (Etape)
			{
			case 1:
			{
				if ((!MA || !MB || !PB || Depuis < 2.0) && Depuis < 15.0) { return false; }
				if (!MB || !PB || !Sante || !Reap) { Test->AddError(TEXT("il manque la porte, les mains ou la santé")); return true; }
				// 1. le policier appuie avec Maj et lâche tout de suite
				MB->ViserPourTest(PB);
				MB->Appuyer(true);
				// 2. la réserve : une seule trousse, comptée deux fois
				UHotPointSalon* Salon = UHotPointSalon::De(AS->GetPlayerState());
				if (Salon)
				{
					Salon->ServeurDonnerArgent(5000, 5000);
					FString Raison;
					Voir(Salon->ServeurAcheter(TEXT("SOIN_PANSEMENT"), &Raison), TEXT("il achète un objet : ") + Raison);
					FHotPointChoixSalon C;
					FHotPointStock S;
					S.Article = TEXT("SOIN_PANSEMENT");
					S.Quantite = 1;
					C.Objets = { S };
					Voir(Salon->ServeurChoisir(C, &Raison), TEXT("une ligne passe : ") + Raison);
					C.Objets = { S, S };
					Voir(!Salon->ServeurChoisir(C, &Raison), TEXT("la même deux fois est refusée : ") + Raison);
				}
				else { Test->AddError(TEXT("pas de salon sur le voleur")); }
				// 3. un civil devant le voleur, qui ne vise pas
				UHotPointFoule* Foule = UHotPointFoule::Get(Serveur.Get());
				Civil = Foule ? Foule->FaireApparaitre(TEXT("CIVIL_01"), EHotPointRoleCivil::Passant, AS->GetActorLocation() + FVector(300.f, 0.f, -90.f), 180.f) : nullptr;
				Passer();
				return false;
			}
			case 2:
				if (Depuis < 0.15) { return false; }
				if (!bLache) { bLache = true; MB->Lacher(); }
				if (Depuis < 1.5) { return false; }
				Voir(!PorteS->GetOccupant() && !PorteS->EstOuverte(), TEXT("E lâché : le serveur a lâché la serrure aussi"));
				if (!Civil.IsValid()) { Test->AddError(TEXT("pas de civil")); return true; }
				Voir(Mode() != EHotPointModeCivil::Menace, TEXT("l'arme en main sans viser ne menace pas"));
				Passer();
				return false;
			case 3:
			{
				// il vise la poitrine du civil, depuis sa machine
				const FVector Vers = Civil->GetActorLocation() + FVector(0, 0, 30) - AS->GetPawnViewLocation();
				AC->GetController()->SetControlRotation(Vers.Rotation());
				Posture(true);
				if (Mode() != EHotPointModeCivil::Menace && Depuis < 6.0) { return false; }
				Voir(Mode() == EHotPointModeCivil::Menace, FString::Printf(TEXT("mis en joue par le joueur actuel, il lève les mains (%s, %.1f s)"), AHotPointCivilIA::NomMode(Mode()), Depuis));
				Posture(false);
				Civil->Destroy();
				// 4. le policier au volant d'une voiture de police
				const FTransform Ou(Ici(3000.f) + FVector(0, 0, 120.f));
				Voiture = Serveur->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Ou, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				Voiture->TypeVoiture = TEXT("POLICE");
				Voiture->FinishSpawning(Ou);
				BS->SetActorLocation(Ou.GetLocation() + FVector(0.f, 190.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
				Passer();
				return false;
			}
			case 4:
			{
				if (Depuis < 2.0) { return false; }
				FString Raison;
				Voir(UHotPointConduitePack::De(BS.Get())->Monter(Voiture.Get(), &Raison), TEXT("le policier monte ") + Raison);
				Voir(HotPointActeur::Conducteur(Voiture.Get()) == BS.Get(), TEXT("le serveur sait qui conduit"));
				Passer();
				return false;
			}
			case 5:
			{
				if (Depuis < 2.0) { return false; }
				APawn* VC = BC->GetWorld()->GetFirstPlayerController()->GetPawn();
				UHotPointSonVoiture* Son = VC ? VC->FindComponentByClass<UHotPointSonVoiture>() : nullptr;
				Voir(Son && HotPointActeur::Conducteur(Cast<AHotPointVoiture>(VC)) != nullptr, TEXT("sa machine aussi"));
				if (Son) { Son->DemanderSignaux(true, EHotPointSirene::DeuxTons, true); }
				Passer();
				return false;
			}
			case 6:
			{
				const UHotPointSonVoiture* Son = Voiture->FindComponentByClass<UHotPointSonVoiture>();
				if (Son->GetSirene() == EHotPointSirene::Eteinte && Depuis < 1.0) { return false; }
				Voir(Son->GetSirene() == EHotPointSirene::DeuxTons, TEXT("sa sirène est acceptée"));
				Passer();
				return false;
			}
			case 7:
				if (Depuis < 0.5) { return false; }
				Voir(Voiture->FindComponentByClass<UHotPointSonVoiture>()->GetSirene() == EHotPointSirene::DeuxTons, TEXT("elle reste allumée tant qu'il conduit"));
				UHotPointConduitePack::De(BS.Get())->Descendre();
				Passer();
				return false;
			case 8:
			{
				if (Depuis < 1.5) { return false; }
				Voir(Voiture->FindComponentByClass<UHotPointSonVoiture>()->GetSirene() == EHotPointSirene::Eteinte, TEXT("elle s'éteint quand il descend"));
				// 5. plaquer à travers une cloison
				Placer(AS.Get(), 0.f, 4500.f);
				Placer(BS.Get(), 100.f, 4500.f);
				const FHotPointCasCorps Libre = UHotPointATerrePack::LireCasCorps(BS.Get(), AS.Get());
				AActor* Mur = Serveur->SpawnActor<AActor>();
				UBoxComponent* M = NewObject<UBoxComponent>(Mur);
				M->InitBoxExtent(FVector(300.f, 5.f, 300.f));
				M->SetCollisionProfileName(TEXT("BlockAll"));
				M->SetWorldLocation(Ici(4500.f) + FVector(55.f, 50.f, 100.f));
				Mur->SetRootComponent(M);
				M->RegisterComponent();
				const FHotPointCasCorps Cloison = UHotPointATerrePack::LireCasCorps(BS.Get(), AS.Get());
				Voir(!Libre.bMur && Cloison.bMur, FString::Printf(TEXT("à %.0f cm : libre d'abord (mur : %d), puis une cloison entre les deux arrête le geste (mur : %d)"), Cloison.DistanceCm, Libre.bMur, Cloison.bMur));
				Mur->Destroy();
				// 6. le policier (il a plusieurs vies) perd une vie et revient
				UHotPointJoueurPackSysteme* Sys = Serveur->GetSubsystem<UHotPointJoueurPackSysteme>();
				if (!Sys) { Test->AddError(TEXT("pas de système du joueur")); return true; }
				Sante->RecevoirDegats(Sante->GetSante() + 1.f, nullptr, true);
				Sys->PerdreUneVie(BS.Get(), EHotPointCauseVie::Agonie, nullptr);
				Passer();
				return false;
			}
			case 9:
				if (Depuis < 1.0) { return false; }
				Voir(Reap->ServeurReapparaitreIci(BS->GetPlayerState(), BS->GetActorTransform()), TEXT("il revient en jeu"));
				Avant = Sante->GetSante();
				Sante->RecevoirDegats(20.f, AS.Get(), true);
				Voir(Reap->EstProtege(BS->GetPlayerState()) && FMath::IsNearlyEqual(Sante->GetSante(), Avant), FString::Printf(TEXT("touché aussitôt : aucun dégât (%.0f)"), Sante->GetSante()));
				Reap->ServeurSignalerTir(BS->GetPlayerState());
				Passer();
				return false;
			case 10:
				if (Depuis < 0.5) { return false; }
				Sante->RecevoirDegats(20.f, AS.Get(), true);
				Voir(Sante->GetSante() < Avant, FString::Printf(TEXT("il a tiré : la protection est finie (%.0f sur %.0f)"), Sante->GetSante(), Avant));
				return true;
			default:
				return true;
			}
		}

		EHotPointModeCivil Mode() const
		{
			const AHotPointCivilIA* IA = Civil.IsValid() ? Cast<AHotPointCivilIA>(Civil->GetController()) : nullptr;
			return IA ? IA->GetMode() : EHotPointModeCivil::Mort;
		}

		void Posture(bool bVise) const
		{
			UFunction* F = AC->FindFunction(TEXT("ServeurPostureFPS"));
			struct { bool Course; bool Visee; } P{false, bVise};
			if (F) { AC->ProcessEvent(F, &P); }
		}

		AHotPointPorte* Porte(FName Serrure, float Est) const
		{
			AHotPointPorte* P = Serveur->SpawnActorDeferred<AHotPointPorte>(AHotPointPorte::StaticClass(), FTransform(Ici(Est)));
			P->Serrure = Serrure;
			P->FinishSpawning(FTransform(Ici(Est)));
			return P;
		}
		static AHotPointPorte* Copie(UWorld* W, const AHotPointPorte* De)
		{
			for (TActorIterator<AHotPointPorte> It(W); It && De; ++It) { if (FVector::Dist(It->GetActorLocation(), De->GetActorLocation()) < 50.0) { return *It; } }
			return nullptr;
		}
		static FVector Ici(float Est) { return FVector(18000.f + Est, 8000.f, 20000.f); }
		static void Placer(APawn* P, float Cote, float Est) { P->SetActorLocation(Ici(Est) + FVector(55.f, Cote, 110.f), false, nullptr, ETeleportType::TeleportPhysics); }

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
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("REVUE : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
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
			AC = Pion(Clients[0]);
			BC = Pion(Clients[1]);
			AS = Chez(Serveur.Get(), AC.Get());
			BS = Chez(Serveur.Get(), BC.Get());
			return AS.IsValid() && BS.IsValid() && AHotPointEtatJoueur::De(AS.Get()) && AHotPointEtatJoueur::De(BS.Get());
		}

		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<AWorldSettings> Reglages;
		TSubclassOf<AGameModeBase> ModeAvant;
		int32 Etape = 0;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<APawn> AS, AC, BS, BC;
		TWeakObjectPtr<AHotPointCivil> Civil;
		TWeakObjectPtr<AHotPointVoiture> Voiture;
		bool bLache = false;
		float Avant = 0.f;
		TWeakObjectPtr<AHotPointPorte> PorteS;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointRevueReseau, "HotPoint.Revue.JoueurActuel", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointRevueReseau::RunTest(const FString&)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointRevue::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
