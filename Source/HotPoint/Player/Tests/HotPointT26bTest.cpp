// Le pont de la touche E (T26b) : le joueur à pied actuel vole vraiment un lieu, serveur dédié + 2 clients, 100 ms et 1 % de pertes.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointTablesLieux.h"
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
#include "Sac/HotPointSac.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"

namespace HotPointT26b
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
				Devant(VoleurS.Get());
				Passer();
				return false;
			}
			if (!VoleurS.IsValid() || !VoleurC.IsValid() || !PolicierS.IsValid() || !PolicierC.IsValid() || !PointS.IsValid() || !PointC.IsValid())
			{
				Test->AddError(TEXT("un des joueurs ou le point a disparu"));
				return true;
			}
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			UHotPointMains* MC = UHotPointMains::De(VoleurC.Get());
			const UHotPointMains* MS = UHotPointMains::De(VoleurS.Get());
			const UHotPointSac* Sac = UHotPointSac::De(VoleurS.Get());
			if (!MC || !MS || !Sac) { return Depuis > 15.0 ? (Test->AddError(TEXT("le joueur actuel n'a pas ses mains ou son sac")), true) : false; }
			APlayerController* PC = CastChecked<APlayerController>(VoleurC->GetController());
			const FVector Vise = HotPointActeur::Boite(PointC.Get()).GetCenter();
			PC->SetControlRotation((Vise - VoleurC->GetPawnViewLocation()).Rotation());
			switch (Etape)
			{
			case 1: // il vise vraiment, au regard
				if ((!MC->AUneCible() || Depuis < 2.0) && Depuis < 15.0) { return false; }
				Voir(MC->AUneCible() && MC->Invite.Contains(TEXT("Crocheter")), TEXT("il regarde la caisse : l'invite s'affiche : ") + MC->Invite.Replace(TEXT("\n"), TEXT(" / ")));
				ArgentAvant = Butin(Sac);
				MC->Appuyer(true);
				Passer();
				return false;
			case 2:
				if (!MS->GetCibleTenue() && Depuis < 5.0) { return false; }
				Voir(MS->GetCibleTenue() == PointS.Get() && PointS->GetOccupant() == VoleurS.Get(), TEXT("le serveur le voit forcer la caisse"));
				if (Depuis < 1.5) { return false; }
				Voir(MC->InviteAvancee > 0.f, TEXT("sa barre avance"));
				MC->Lacher();
				Passer();
				return false;
			case 3:
				if (Depuis < 1.5) { return false; }
				Voir(!MS->GetCibleTenue() && !PointS->GetOccupant() && Butin(Sac) == ArgentAvant, TEXT("lâché trop tôt : rien pris, la caisse est libre"));
				// les triches : le policier, puis le voleur de trop loin
				Devant(PolicierS.Get());
				Passer();
				return false;
			case 4:
			{
				if (Depuis < 2.0) { return false; }
				UHotPointMains* MP = UHotPointMains::De(PolicierC.Get());
				if (!MP) { Test->AddError(TEXT("le policier n'a pas ses mains")); return true; }
				Triche(MP, PointC2.Get());
				VoleurS->SetActorLocation(PointS->GetActorLocation() + FVector(1500.f, 0.f, 100.f), false, nullptr, ETeleportType::TeleportPhysics);
				Passer();
				return false;
			}
			case 5:
				if (Depuis < 1.5) { return false; }
				Triche(MC, PointC.Get());
				Passer();
				return false;
			case 6:
				if (Depuis < 2.0) { return false; }
				Voir(!PointS->GetOccupant() && !MS->GetCibleTenue() && PointS->GetEtat() != EHotPointEtatObjectif::Vide, TEXT("triche : le policier et le voleur à 15 m sont refusés par le serveur"));
				PolicierS->SetActorLocation(PointS->GetActorLocation() + FVector(3000.f, 0.f, 100.f), false, nullptr, ETeleportType::TeleportPhysics);
				Devant(VoleurS.Get());
				Passer();
				return false;
			case 7:
				if ((!MC->AUneCible() || Depuis < 2.0) && Depuis < 15.0) { return false; }
				MC->Appuyer(true);
				DebutVol = Serveur->GetTimeSeconds();
				Duree = PointS->GetLieu()->DureeFouille(true);
				Passer();
				return false;
			case 8:
				if (PointS->GetEtat() != EHotPointEtatObjectif::Vide && Depuis < Duree + 12.0) { return false; }
				Voir(PointS->GetEtat() == EHotPointEtatObjectif::Vide, TEXT("la caisse est vidée"));
				Voir(Butin(Sac) > ArgentAvant, FString::Printf(TEXT("le butin est dans son sac : %d, avant %d"), Butin(Sac), ArgentAvant));
				Voir(Serveur->GetTimeSeconds() - DebutVol >= Duree - 0.1, FString::Printf(TEXT("le temps est celui du serveur : %.1f s pour %.1f s"), Serveur->GetTimeSeconds() - DebutVol, Duree));
				return true;
			default:
				return true;
			}
		}

		static int32 Butin(const UHotPointSac* S) { return S->GetArgent() + S->GetValeurButin(); }

		/** Un client modifié : il envoie sa demande sans passer par sa propre vérification */
		static void Triche(UHotPointMains* M, AActor* Sur)
		{
			UFunction* F = M->FindFunction(TEXT("ServeurDebut"));
			struct { AActor* Sur; bool bForcer; } P{Sur, true};
			if (F) { M->ProcessEvent(F, &P); }
		}

		static void Camp(UHotPointPartie* P, APawn* Pion, EHotPointEquipe E)
		{
			AHotPointEtatJoueur::De(Pion)->ServeurDefinirEquipe(E);
			P->ServeurDefinirCamp(Pion->GetPlayerState(), E);
		}

		/** Debout devant la caisse, du côté où il y a la place et d'où on la voit */
		void Devant(APawn* P) const
		{
			const FBox B = HotPointActeur::Boite(PointS.Get());
			const float Sol = PointS->GetLieu()->GetPose().Repere.GetLocation().Z;
			for (int32 I = 0; I < 16; ++I)
			{
				const FVector Ou = FVector(B.GetCenter().X, B.GetCenter().Y, Sol + 98.f) + FRotator(0.f, 22.5f * I, 0.f).Vector() * 120.f;
				FCollisionQueryParams Q(NAME_None, false, P);
				Q.AddIgnoredActor(PointS.Get());
				FHitResult H;
				const FVector Haut(B.GetCenter().X, B.GetCenter().Y, B.Max.Z - 2.f);
				if (Serveur->LineTraceSingleByChannel(H, Ou + FVector(0.f, 0.f, 64.f), Haut, ECC_Visibility, Q)
					|| Serveur->OverlapBlockingTestByChannel(Ou, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(30.f, 85.f), Q)) { continue; }
				P->SetActorLocation(Ou, false, nullptr, ETeleportType::TeleportPhysics);
				return;
			}
			Test->AddError(TEXT("aucune place devant la caisse"));
		}

		void Voir(bool bVrai, const FString& Quoi) const
		{
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T26b : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
		}

		void Passer()
		{
			++Etape;
			DebutEtape = FPlatformTime::Seconds();
		}

		/** Un terrain vide au nord du quartier d'essai : la supérette du quartier est un bloc fermé */
		static FVector Terrain() { return FVector(18000.f, 8000.f, 0.f); }

		static void PoserSuperette(UWorld* W)
		{
			HotPointLieuxGeometrie::FHotPointLieuPose Pose;
			FHotPointLigneLieu Ligne;
			FString Raison;
			if (!HotPointTablesLieux::TrouverLieu(TEXT("SUPERETTE_QUARTIER"), Ligne)) { return; }
			Ligne.x_m = 180.f;
			Ligne.y_m = 80.f;
			Ligne.lacet_deg = 0.f;
			if (HotPointLieuxGeometrie::PoserLigne(TEXT("SUPERETTE_QUARTIER"), Ligne, Pose, Raison)) { UHotPointLieux::Get(W)->PoserPourTest(Pose); }
		}

		static AHotPointObjectif* Caisse(UWorld* W)
		{
			for (TActorIterator<AHotPointObjectif> It(W); It; ++It)
			{
				if (It->GetTypeObjectif() == TEXT("CAISSE") && It->GetLieu() && FVector::Dist2D(It->GetActorLocation(), Terrain()) < 1500.0) { return *It; }
			}
			return nullptr;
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
			PointS = Caisse(Serveur.Get());
			if (!PointS.IsValid() && VoleurS.IsValid() && !bPosee) { bPosee = true; PoserSuperette(Serveur.Get()); }
			if (PointS.IsValid() && VoleurS.IsValid() && PolicierS.IsValid() && !PointC.IsValid())
			{
				for (APawn* X : { VoleurS.Get(), PolicierS.Get() }) { X->SetActorLocation(Terrain() + FVector(1200.f, X == VoleurS.Get() ? 0.f : 300.f, 150.f), false, nullptr, ETeleportType::TeleportPhysics); }
			}
			PointC = Caisse(Clients[0]);
			PointC2 = Caisse(Clients[1]);
			return VoleurS.IsValid() && PolicierS.IsValid() && PointS.IsValid() && PointC.IsValid() && PointC2.IsValid() && AHotPointEtatJoueur::De(VoleurS.Get()) && AHotPointEtatJoueur::De(PolicierS.Get());
		}

		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<AWorldSettings> Reglages;
		TSubclassOf<AGameModeBase> ModeAvant;
		int32 Etape = 0;
		bool bPosee = false;
		int32 ArgentAvant = 0;
		float Duree = 0.f;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
		double DebutVol = 0.0;
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<APawn> VoleurS, VoleurC, PolicierS, PolicierC;
		TWeakObjectPtr<AHotPointObjectif> PointS, PointC, PointC2;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT26bReseau, "HotPoint.T26b.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT26bReseau::RunTest(const FString&)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT26b::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
