// T60 : l'arme sortie est une menace pour ceux qui la voient, et rien d'autre. Serveur dédié + 2 clients, 100 ms, 1 %.
// Rue : mains vides au départ, ruelle vide, passants (arme baissée, pointée), témoin qui appelle. Yeux : caméra, policier, premier tir.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/BoxComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Crime/HotPointArmeSortie.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HotPoint.h"
#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointCivilIA.h"
#include "PNJ/HotPointFoule.h"
#include "Partie/HotPointPartie.h"
#include "Piste/HotPointPiste.h"
#include "PlayInEditorDataTypes.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointJoueurFPS.h"
#include "Prison/HotPointArrestation.h"
#include "Salon/HotPointSalon.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Ville/Commerces/HotPointCommerceObjets.h"

namespace HotPointT60
{
	class FCommande : public IAutomationLatentCommand
	{
	public:
		FCommande(FAutomationTestBase* InTest, TWeakObjectPtr<AWorldSettings> InReglages, TSubclassOf<AGameModeBase> InMode, bool bInYeux)
			: Test(InTest), Reglages(InReglages), ModeAvant(InMode), bYeux(bInYeux) {}

		virtual bool Update() override
		{
			const bool bFini = Avancer();
			if (bFini)
			{
				if (Reglages.IsValid()) { Reglages->DefaultGameMode = ModeAvant; }
				if (UHotPointPiste* Piste = UHotPointPiste::Get(Serveur.Get())) { Piste->OnSignalementTraite.Remove(HSignal); }
			}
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
				if (!Trouver() || !UHotPointSalon::De(AS.Get()) || !UHotPointSalon::De(BS.Get())) { return false; }
				UHotPointPartie* P = UHotPointPartie::Get(Serveur.Get());
				P->ServeurAllerA(300.f);
				Camp(P, AS.Get(), EHotPointEquipe::Bandit);
				Camp(P, BS.Get(), EHotPointEquipe::Police);
				for (UWorld* W : { Serveur.Get(), AC->GetWorld(), BC->GetWorld() }) { PoserDalle(W); }
				UHotPointFoule::Get(Serveur.Get())->DefinirAuto(false);
				HSignal = UHotPointPiste::Get(Serveur.Get())->OnSignalementTraite.AddLambda([this](const FHotPointSignalement& S, const FHotPointPointChaud&) { Recus.Add(S); });
				Placer(AS.Get(), 0.f, 0.f);
				Placer(BS.Get(), 0.f, 8500.f);
				Passer();
				return false;
			}
			if (!AS.IsValid() || !AC.IsValid() || !BS.IsValid() || !BC.IsValid()) { Test->AddError(TEXT("un des joueurs a disparu")); return true; }
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(AS.Get());
			return bYeux ? Yeux(Depuis, Etat) : Rue(Depuis, Etat);
		}

		bool Rue(double Depuis, AHotPointEtatJoueur* Etat)
		{
			switch (Etape)
			{
			case 1:
				if (Depuis < 3.0) { return false; }
				Voir(FPS(AS)->CaseFPS() == -1 && FPS(AC)->CaseFPS() == -1, TEXT("un voleur commence les mains vides, aussi chez lui"));
				Voir(FPS(BS)->CaseFPS() >= 0 && FPS(BC)->CaseFPS() >= 0, TEXT("un policier a son arme de service"));
				Voir(!Etat->EstRecherche(), TEXT("mains vides : pas recherché"));
				Placer(AS.Get(), 0.f, 0.f);
				FPS(AC)->DemanderCaseFPS(1);
				Passer();
				return false;
			case 2:
				if (Depuis < 12.0) { return false; }
				Voir(HotPointActeur::ArmeAFeu(AS.Get()) && Etat->EstRecherche(), TEXT("ruelle vide, arme sortie 12 s : recherché"));
				Voir(EtatChez(BC->GetWorld(), AS.Get()) && EtatChez(BC->GetWorld(), AS.Get())->EstRecherche(), TEXT("le policier le saurait en le voyant"));
				Voir(Recus.IsEmpty() && Etat->GetChaleur() <= 0.f && Points(BC->GetWorld()) == 0, FString::Printf(TEXT("aucun signalement, aucune chaleur, rien sur la carte du policier (%d, %.0f, %d)"), Recus.Num(), Etat->GetChaleur(), Points(BC->GetWorld())));
				Voir(!Etat->EstArme(), TEXT("à interpeller, pas à abattre"));
				FPS(AC)->DemanderCaseFPS(-1);
				Passer();
				return false;
			case 3:
				if (Depuis < 25.0) { return false; }
				Voir(Etat->EstRecherche(), TEXT("arme rangée depuis 25 s : encore recherché"));
				Passer();
				return false;
			case 4:
				if (Etat->EstRecherche() && Depuis < 9.0) { return false; }
				Voir(!Etat->EstRecherche(), TEXT("arme rangée 30 s, hors de vue : plus recherché"));
				// six passants devant lui, qui le regardent ; l'arme est baissée
				for (int32 I = 0; I < 6; ++I) { Civils.Add(Poser(700.f + 80.f * I, -400.f + 160.f * I)); }
				FPS(AC)->DemanderCaseFPS(1);
				Passer();
				return false;
			case 5:
				if (Depuis < 2.0) { return false; }
				Voir(EnAlerte() == 0, FString::Printf(TEXT("arme baissée depuis moins de 3 s : personne ne bouge (%d)"), EnAlerte()));
				Passer();
				return false;
			case 6:
				if (EnAlerte() < 6 && Depuis < 6.0) { return false; }
				Voir(EnAlerte() == 6, FString::Printf(TEXT("après 3 s sous leurs yeux, tous réagissent (%d sur 6)%s"), EnAlerte(), *Detail()));
				for (const TWeakObjectPtr<AHotPointCivil>& C : Civils) { if (C.IsValid()) { C->GetCharacterMovement()->SetMovementMode(MOVE_Walking); } }
				Passer();
				return false;
			case 7:
				if (Depuis < 12.0) { return false; }
				Voir(Recus.IsEmpty() && Appels() == 0, FString::Printf(TEXT("tant qu'il est là, personne près de lui n'appelle (%d appels)"), Appels()));
				Vu = AS->GetActorLocation();
				Placer(AS.Get(), 0.f, -6000.f); // il s'en va
				Passer();
				return false;
			case 8:
				if (Recus.IsEmpty() && Depuis < 75.0) { return false; }
				Voir(Recus.Num() > 0 && Recus[0].Source == TEXT("TEMOIN"), FString::Printf(TEXT("%.0f s après son départ, un témoin a prévenu la police"), Depuis));
				if (Recus.Num() > 0)
				{
					const double Ecart = FVector::Dist2D(Recus[0].Position, Vu) / 100.0;
					Voir(Ecart > 5.0 && Ecart < 50.0, FString::Printf(TEXT("son adresse est approximative : à %.0f m de l'endroit"), Ecart));
					Voir(FVector::Dist2D(Recus[0].Position, AS->GetActorLocation()) > 3000.0, TEXT("et le voleur n'y est plus"));
				}
				Voir(Etat->GetChaleur() <= 0.f, TEXT("toujours aucune chaleur"));
				// un passant, et l'arme pointée à côté de lui (pas sur lui : ce serait un braquage)
				for (const TWeakObjectPtr<AHotPointCivil>& C : Civils) { if (C.IsValid()) { C->Destroy(); } }
				Civils.Reset();
				AC->GetController()->SetControlRotation(FRotator(0.f, 60.f, 0.f));
				if (UFunction* F = AC->FindFunction(TEXT("ServeurPostureFPS"))) { struct { bool C = false; bool V = true; } A; AC->ProcessEvent(F, &A); }
				Passer();
				return false;
			case 9:
				if (Depuis < 0.6) { return false; }
				if (Civils.IsEmpty()) { Civils.Add(Poser(-6000.f + 900.f, 0.f)); Voir(HotPointActeur::EnJoue(AS.Get()), TEXT("il vise")); }
				if (EnAlerte() == 0 && Depuis < 3.0) { return false; }
				Voir(EnAlerte() == 1, FString::Printf(TEXT("arme pointée : il réagit en une seconde environ (%.1f s)"), Depuis - 0.6));
				return true;
			default:
				return true;
			}
		}

		bool Yeux(double Depuis, AHotPointEtatJoueur* Etat)
		{
			switch (Etape)
			{
			case 1:
				if (Depuis < 3.0) { return false; }
				Camera = Serveur->SpawnActor<AHotPointCameraVille>(Ici(1000.f) + FVector(0.f, 0.f, 250.f), FRotator(-10.f, 180.f, 0.f));
				Camera->Initialiser(nullptr, 90.f, 15.f, 900.f, 2.f, FString());
				Placer(AS.Get(), 0.f, 0.f);
				Passer();
				return false;
			case 2:
				if (Depuis < 3.0) { return false; }
				Voir(Camera->Filme(AS->GetActorLocation(), AS.Get()) && !Etat->EstRecherche(), TEXT("filmé les mains vides : rien"));
				FPS(AC)->DemanderCaseFPS(1);
				Passer();
				return false;
			case 3:
				if (Recus.IsEmpty() && Depuis < 26.0) { return false; }
				Voir(Recus.Num() == 1 && Recus[0].Source == TEXT("CAMERA_LIEU") && Recus[0].Description == TEXT("arme visible"), FString::Printf(TEXT("la caméra prévient : « arme visible » (%.0f s, délai du central compris)"), Depuis));
				Voir(Etat->GetChaleur() <= 0.f, TEXT("sans chaleur"));
				Camera->Destroy();
				Recus.Reset();
				Placer(BS.Get(), 0.f, 1200.f);
				BC->GetController()->SetControlRotation(FRotator(0.f, 180.f, 0.f)); // face au voleur
				Passer();
				return false;
			case 4:
				// la caméra a pu le redire avant de disparaître : seul le signalement du policier compte
				if (!Recus.ContainsByPredicate([](const FHotPointSignalement& R) { return R.Source == TEXT("VU_POLICIER_HUMAIN"); }) && Depuis < 26.0) { return false; }
				Voir(Recus.ContainsByPredicate([](const FHotPointSignalement& R) { return R.Source == TEXT("VU_POLICIER_HUMAIN"); }), FString::Printf(TEXT("un policier joueur qui le voit le signale (%.0f s)"), Depuis));
				Voir(Etat->EstRecherche() && !Etat->EstArme() && Etat->GetChaleur() <= 0.f, TEXT("à interpeller, pas à abattre"));
				Recus.Reset();
				BC->GetController()->SetControlRotation(FRotator(0.f, 0.f, 0.f)); // il regarde ailleurs
				Placer(BS.Get(), 0.f, 8500.f);
				Passer();
				return false;
			case 5:
				if (Depuis < 22.0) { return false; } // les signalements déjà partis arrivent
				Recus.Reset();
				FPS(AC)->DebutTirFPS();
				Passer();
				return false;
			case 6:
				if (Depuis < 0.1) { return false; }
				FPS(AC)->FinTirFPS();
				if (Recus.IsEmpty() && Depuis < 26.0) { return false; }
				Voir(Recus.Num() > 0 && Recus[0].Source == TEXT("COUP_DE_FEU"), TEXT("premier coup de feu : la règle normale"));
				Voir(Etat->GetChaleur() > 0.f, FString::Printf(TEXT("et la chaleur monte (%.0f)"), Etat->GetChaleur()));
				Placer(BS.Get(), 0.f, 120.f);
				Passer();
				return false;
			case 7:
			{
				if (Depuis < 1.5) { return false; }
				UHotPointArrestation* Arr = AS->FindComponentByClass<UHotPointArrestation>();
				Voir(Arr && Arr->ServeurPlaquer(BS.Get(), 0.0), TEXT("le policier peut le plaquer"));
				return true;
			}
			default:
				return true;
			}
		}

		static AHotPointJoueurFPS* FPS(const TWeakObjectPtr<APawn>& P) { return CastChecked<AHotPointJoueurFPS>(P.Get()); }

		static const AHotPointEtatJoueur* EtatChez(UWorld* W, const APawn* Lui)
		{
			for (const APlayerState* PS : W->GetGameState()->PlayerArray) { if (PS && PS->GetPlayerId() == Lui->GetPlayerState()->GetPlayerId()) { return Cast<AHotPointEtatJoueur>(PS); } }
			return nullptr;
		}

		/** Les points chauds arrivés sur cette machine */
		static int32 Points(UWorld* W)
		{
			int32 N = 0;
			for (TActorIterator<AHotPointPisteJoueur> It(W); It; ++It) { N += It->GetPoints().Num(); }
			return N;
		}

		/** Un passant à `Est` cm, tourné vers le voleur ; il ne marche pas (en promenade, il lui tournerait parfois le dos) */
		AHotPointCivil* Poser(float Est, float Cote)
		{
			AHotPointCivil* C = UHotPointFoule::Get(Serveur.Get())->FaireApparaitre(TEXT("CIVIL_01"), EHotPointRoleCivil::Passant, Ici(Est) + FVector(0.f, Cote, 10.f), 180.f);
			if (C) { C->GetCharacterMovement()->DisableMovement(); }
			return C;
		}

		int32 Compter(TFunctionRef<bool(const AHotPointCivilIA*)> Test2) const
		{
			int32 N = 0;
			for (const TWeakObjectPtr<AHotPointCivil>& C : Civils)
			{
				const AHotPointCivilIA* IA = C.IsValid() ? Cast<AHotPointCivilIA>(C->GetController()) : nullptr;
				N += IA && Test2(IA) ? 1 : 0;
			}
			return N;
		}
		FString Detail() const
		{
			FString T;
			for (const TWeakObjectPtr<AHotPointCivil>& C : Civils)
			{
				const AHotPointCivilIA* IA = C.IsValid() ? Cast<AHotPointCivilIA>(C->GetController()) : nullptr;
				const FVector Vers = C.IsValid() ? AS->GetActorLocation() - C->GetActorLocation() : FVector::ZeroVector;
				T += IA ? FString::Printf(TEXT(" ; %s à %.1f m (hauteur %.1f), regard %.2f"), AHotPointCivilIA::NomMode(IA->GetMode()), Vers.Size2D() / 100.0, Vers.Z / 100.0,
					FVector::DotProduct(Vers.GetSafeNormal2D(), C->GetActorForwardVector())) : FString(TEXT(" ; disparu"));
			}
			return T;
		}
		int32 EnAlerte() const { return Compter([](const AHotPointCivilIA* IA) { return IA->EstEnAlerte(); }); }
		/** Ceux qui téléphonent à moins de 20 m du voleur */
		int32 Appels() const { return Compter([this](const AHotPointCivilIA* IA) { return IA->GetMode() == EHotPointModeCivil::Appel && FVector::Dist2D(IA->GetPawn()->GetActorLocation(), AS->GetActorLocation()) < 2000.0; }); }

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
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T60 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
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
		bool bYeux = false;
		int32 Etape = 0;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<APawn> AS, AC, BS, BC;
		TWeakObjectPtr<AHotPointCameraVille> Camera;
		TArray<TWeakObjectPtr<AHotPointCivil>> Civils;
		TArray<FHotPointSignalement> Recus;
		FDelegateHandle HSignal;
		FVector Vu = FVector::ZeroVector;
	};
}

static bool HotPointT60Lancer(FAutomationTestBase* Test, bool bYeux)
{
	if (!Test->TestTrue(TEXT("carte d'essai"), FEditorFileUtils::LoadMap(TEXT("/Game/Maps/L_Quartier_Proto"), false, false))) { return false; }
	UWorld* Editeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* Carte = Editeur ? Editeur->GetWorldSettings() : nullptr;
	if (!Test->TestNotNull(TEXT("réglages de la carte"), Carte)) { return false; }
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT60::FCommande(Test, Carte, ModeAvant, bYeux));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT60Rue, "HotPoint.T60.Rue", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT60Rue::RunTest(const FString&) { return HotPointT60Lancer(this, false); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT60Yeux, "HotPoint.T60.Yeux", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT60Yeux::RunTest(const FString&) { return HotPointT60Lancer(this, true); }

#endif
