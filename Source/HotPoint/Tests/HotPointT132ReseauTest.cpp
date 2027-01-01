// T132 « le tir » (GDD maître §9) en réseau, avec le joueur actuel : serveur dédié + 2 clients, 100 ms, 1 % de perte (HotPoint.T132.Reseau).
// A : voleur, tire depuis sa machine ; B : policier. 3 balles honnêtes → 3 touches et à terre ; caméra de la mort chez B ;
// course puis tir accepté par le serveur ; geste net au rechargement ; franchir un mur de 1,2 m, puis passer un muret mince.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/BoxComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Equipement/HotPointArmure.h"
#include "FileHelpers.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HotPoint.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "ModeleArme/HotPointTireurPersonnage.h"
#include "ModeleArme/HotPointTirModele.h"
#include "Partie/HotPointPartie.h"
#include "PlayInEditorDataTypes.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointJoueurPack.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Weapons/HotPointSante.h"

namespace HotPointT132Reseau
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
				Camp(P, AS, EHotPointEquipe::Bandit);
				Camp(P, BS, EHotPointEquipe::Police);
				for (UWorld* W : { Serveur.Get(), AC->GetWorld(), BC->GetWorld() }) { PoserDalle(W); }
				Placer(AS, 0.f);
				Placer(BS, 500.f);
				Passer();
				return false;
			}
			if (!AS.IsValid() || !AC.IsValid() || !BS.IsValid() || !BC.IsValid()) { Test->AddError(TEXT("un des joueurs a disparu")); return true; }
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			APawn* BVuParA = Chez(AC->GetWorld(), BS.Get());
			UHotPointSante* Sante = BS->FindComponentByClass<UHotPointSante>();
			UHotPointMunitionsJoueur* MuS = UHotPointMunitionsJoueur::De(AS.Get());
			UHotPointMunitionsJoueur* MuC = UHotPointMunitionsJoueur::De(AC.Get());
			if (!BVuParA || !Sante || !MuS || !MuC)
			{
				if (Depuis < 10.0) { return false; } // la réplication arrive
				Test->AddError(FString::Printf(TEXT("il manque : copie %d, santé %d, munitions serveur %d, client %d"), BVuParA != nullptr, Sante != nullptr, MuS != nullptr, MuC != nullptr));
				return true;
			}
			switch (Etape)
			{
			case 1:
				if (Depuis < 3.0) { return false; }
				MuS->ServeurDonner(TEXT("LEGER"), 60);
				AS->EquiperFPS(1);
				if (UHotPointArmure* Gilet = BS->FindComponentByClass<UHotPointArmure>()) { Gilet->ServeurRetirerGilet(); }
				Sante->ServeurRemettreDebout(Sante->GetSanteMax(), nullptr, false);
				Passer();
				return false;
			case 2:
				// il vise B depuis sa machine, arme à l'œil
				Viser(BVuParA);
				AC->ViserEssaiFPS(true);
				if (Depuis < 1.5) { return false; }
				Voir(AC->CaseFPS() == 1, TEXT("le pistolet est en main sur sa machine"));
				Passer();
				return false;
			case 3:
			{
				// trois balles : chacune compte (« aucun tir honnête perdu ») et la troisième le couche (34 de dégâts)
				Viser(BVuParA);
				if (!bTire)
				{
					if (Depuis < 0.3) { return false; }
					Avant = Sante->GetSante();
					AC->DebutTirFPS();
					AC->FinTirFPS();
					bTire = true;
					return false;
				}
				if (Depuis < 1.4) { return false; }
				const float Perdu = Avant - Sante->GetSante();
				const float Attendu = FMath::Min(Avant, 34.f);
				Voir(Perdu >= Attendu - 0.5f, FString::Printf(TEXT("balle %d : %.1f de santé en moins (au moins %.0f)"), Balle + 1, Perdu, Attendu));
				bTire = false;
				if (++Balle < 3) { DebutEtape = FPlatformTime::Seconds(); return false; }
				Voir(Sante->EstATerre(), TEXT("trois balles de pistolet : à terre"));
				Passer();
				return false;
			}
			case 4:
			{
				// la caméra de la mort, chez celui qui est tombé : tournée vers l'endroit du tir, figé
				FVector Origine;
				const bool bVue = BC->VueMortFPS(&Origine);
				if (!bVue && Depuis < 1.5) { return false; }
				Voir(bVue && FVector::Dist2D(Origine, AS->GetActorLocation()) < 200.0,
					FString::Printf(TEXT("caméra de la mort chez le tombé, tournée vers le tireur (%d, à %.0f cm de lui)"), bVue ? 1 : 0, bVue ? FVector::Dist2D(Origine, AS->GetActorLocation()) : -1.0));
				AC->ViserEssaiFPS(false);
				Placer(AS, -700.f);
				Passer();
				return false;
			}
			case 5:
				// il court sur sa machine…
				AC->GetController()->SetControlRotation(FRotator(0.f, 180.f, 0.f));
				AC->CourirEssaiFPS(true);
				AC->AddMovementInput(-FVector::ForwardVector, 1.f);
				if (Depuis < 1.6) { return false; }
				Voir(AC->CourtFPS(), TEXT("il court"));
				Balles = Chargeur(MuS);
				// … et appuie en pleine course : l'arme remonte, le coup part, le serveur l'accepte
				AC->DebutTirFPS();
				AC->FinTirFPS();
				AC->CourirEssaiFPS(false);
				Passer();
				return false;
			case 6:
				if (Depuis < 1.0) { return false; }
				Voir(Chargeur(MuS) == Balles - 1, FString::Printf(TEXT("course puis tir : une balle partie et acceptée (chargeur %d -> %d)"), Balles, Chargeur(MuS)));
				AC->RechargerFPS();
				Passer();
				return false;
			case 7:
			{
				// le geste net : il attend le clic de SA machine, puis 0,25 s, et appuie une seconde fois
				const FHotPointEtatMunitions& Chez_A = MuC->GetEtat();
				const AGameStateBase* Partie = AC->GetWorld()->GetGameState();
				if ((Chez_A.ArmeEnRecharge.IsNone() || Partie->GetServerWorldTimeSeconds() < Chez_A.ClicRechargeS + 0.25) && Depuis < 4.0) { return false; }
				if (!Voir(!Chez_A.ArmeEnRecharge.IsNone() && !MuS->GetEtat().ArmeEnRecharge.IsNone(), TEXT("la recharge est en cours quand le clic est passé"))) { return true; }
				FinAvant = MuS->GetEtat().FinRechargeS;
				AC->RechargerFPS();
				Passer();
				return false;
			}
			case 8:
			{
				if (!MuS->GetEtat().ArmeEnRecharge.IsNone() && Depuis < 4.0) { return false; }
				const double Gagne = FinAvant - Serveur->GetTimeSeconds();
				Voir(Gagne > 0.15, FString::Printf(TEXT("geste net accepté par le serveur : la recharge finit %.2f s plus tôt"), Gagne));
				// un mur de 1,2 m devant lui, sur les trois machines
				for (UWorld* W : { Serveur.Get(), AC->GetWorld(), BC->GetWorld() }) { PoserBloc(W, FVector(17470.f, 8000.f, 20060.f), FVector(100.f, 200.f, 60.f)); }
				Placer(AS, -700.f);
				Passer();
				return false;
			}
			case 9:
				AC->GetController()->SetControlRotation(FRotator::ZeroRotator);
				if (Depuis < 2.0) { return false; }
				Avant = AS->FindComponentByClass<UHotPointEnduranceJoueur>() ? AS->FindComponentByClass<UHotPointEnduranceJoueur>()->GetEndurance() : -1.f;
				AC->SautFPS();
				Voir(AC->FranchitFPS(), TEXT("il franchit le mur chez lui"));
				Passer();
				return false;
			case 10:
			{
				const UHotPointEnduranceJoueur* Souffle = AS->FindComponentByClass<UHotPointEnduranceJoueur>();
				if (!bTire && Depuis > 0.4)
				{
					// juste après le départ, avant que la réserve ne remonte
					bTire = true;
					Voir(Souffle && Souffle->GetEndurance() < Avant - 1.f, FString::Printf(TEXT("franchir coûte de l'endurance au serveur (%.1f -> %.1f)"), Avant, Souffle ? Souffle->GetEndurance() : -1.f));
				}
				if (Depuis < 2.0) { return false; }
				const double HautS = AS->GetActorLocation().Z - 20000.0;
				const double HautC = AC->GetActorLocation().Z - 20000.0;
				Voir(HautS > 180.0 && HautC > 180.0 && !AS->FranchitFPS() && FVector::Dist(AS->GetActorLocation(), AC->GetActorLocation()) < 60.0,
					FString::Printf(TEXT("sur le mur, au serveur comme chez lui (hauteurs %.0f et %.0f cm)"), HautS, HautC));
				// un muret de 20 cm d'épaisseur et 1 m de haut, plus loin
				for (UWorld* W : { Serveur.Get(), AC->GetWorld(), BC->GetWorld() }) { PoserBloc(W, FVector(16580.f, 8000.f, 20050.f), FVector(10.f, 200.f, 50.f)); }
				Placer(AS, -1500.f);
				Passer();
				return false;
			}
			case 11:
				AC->GetController()->SetControlRotation(FRotator::ZeroRotator);
				if (Depuis < 2.0) { return false; }
				AC->SautFPS();
				Passer();
				return false;
			case 12:
			{
				if (Depuis < 2.0) { return false; }
				// le muret est à 16 570 - 16 590 : de l'autre côté, au sol
				Voir(AS->GetActorLocation().X > 16600.0 && AC->GetActorLocation().X > 16600.0 && AS->GetActorLocation().Z - 20000.0 < 120.0,
					FString::Printf(TEXT("muret mince passé, au sol de l'autre côté (x %.0f et %.0f, hauteur %.0f)"), AS->GetActorLocation().X, AC->GetActorLocation().X, AS->GetActorLocation().Z - 20000.0));
				Placer(AS, 2000.f);
				Passer();
				return false;
			}
			case 13:
			{
				// Cas inverse du 5 : la posture de course arrive du client mais ce tir
				// est soumis directement au contrôle serveur avant la remontée de l'arme.
				if (Depuis < 1.0) { return false; }
				AC->GetController()->SetControlRotation(FRotator::ZeroRotator);
				AC->CourirEssaiFPS(true);
				AC->AddMovementInput(FVector::ForwardVector, 1.f);
				auto* Tireur = AS->FindComponentByClass<UHotPointTireurPersonnage>();
				auto* Modele = UHotPointTirModele::De(AS.Get());
				if (!Modele || !Tireur || !AC->CourtFPS() || !Tireur->CourtMaintenant())
				{
					if (Depuis < 4.0) { return false; }
					Test->AddError(TEXT("course non confirmée sur le client et le serveur"));
					return true;
				}
				const int32 Acceptes = Modele->GetNbAcceptes();
				const int32 Refus = Modele->GetNbRefus();
				const int32 EnFile = Modele->GetNbEnFile();
				Balles = Chargeur(MuS);
				FHotPointTirAnnonce Tir;
				Tir.Numero = Modele->GetModeleServeur().Numero + 1;
				Tir.Arme = Tireur->DonnerArmeEnMain();
				Tir.HeureS = Modele->HeureCommune();
				Tir.Etat = Tireur->DonnerEtatTireur();
				Tir.Oeil = FHotPointVecteurExact(Tireur->DonnerOeil());
				Tir.Visee = FHotPointVecteurExact(Tireur->DonnerVisee());
				Tir.Trait = Tir.Visee;
				Voir(Balles > 0 && !Modele->ServeurRecevoir(Tir) && Modele->GetDernierRefus() == EHotPointRefusTir::Sprint
					&& Modele->GetNbRefus() == Refus + 1, TEXT("tir en plein sprint refusé pour la course par le serveur"));
				Voir(Modele->GetNbAcceptes() == Acceptes && Modele->GetNbEnFile() == EnFile && Chargeur(MuS) == Balles,
					TEXT("aucun tir accepté ou différé, aucune balle consommée pendant le sprint"));
				AC->CourirEssaiFPS(false);
				return true;
			}
			default:
				return true;
			}
		}

		static int32 Chargeur(const UHotPointMunitionsJoueur* Mu)
		{
			for (const FHotPointBallesMunitions& C : Mu->GetEtat().Chargeurs)
			{
				if (C.Nom == TEXT("PISTOLET")) { return C.Balles; }
			}
			return -1;
		}

		void Viser(const APawn* Cible) const
		{
			const FVector Vers = Cible->GetActorLocation() + FVector(0.f, 0.f, 20.f) - AC->GetPawnViewLocation();
			AC->GetController()->SetControlRotation(Vers.Rotation());
		}

		static FVector Ici(float Est) { return FVector(18000.f + Est, 8000.f, 20000.f); }
		static void Placer(const TWeakObjectPtr<AHotPointJoueurFPS>& P, float Est) { P->SetActorLocation(Ici(Est) + FVector(0.f, 0.f, 110.f), false, nullptr, ETeleportType::TeleportPhysics); }

		static void PoserDalle(UWorld* W) { PoserBloc(W, FVector(21000.f, 8000.f, 19950.f), FVector(10000.f, 1000.f, 50.f)); }

		static void PoserBloc(UWorld* W, const FVector& Centre, const FVector& Demi)
		{
			AActor* A = W->SpawnActor<AActor>();
			UBoxComponent* B = NewObject<UBoxComponent>(A);
			B->SetMobility(EComponentMobility::Static);
			B->InitBoxExtent(Demi);
			B->SetCollisionProfileName(TEXT("BlockAll"));
			B->SetWorldLocation(Centre);
			A->SetRootComponent(B);
			B->RegisterComponent();
		}

		static void Camp(UHotPointPartie* P, const TWeakObjectPtr<AHotPointJoueurFPS>& Pion, EHotPointEquipe E)
		{
			AHotPointEtatJoueur::De(Pion.Get())->ServeurDefinirEquipe(E);
			P->ServeurDefinirCamp(Pion->GetPlayerState(), E);
		}

		bool Voir(bool bVrai, const FString& Quoi) const
		{
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T132 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
			return bVrai;
		}

		void Passer()
		{
			++Etape;
			DebutEtape = FPlatformTime::Seconds();
		}

		static AHotPointJoueurFPS* Chez(UWorld* W, const APawn* Lui)
		{
			const AGameStateBase* G = W->GetGameState();
			for (APlayerState* PS : G ? ToRawPtrTArrayUnsafe(G->PlayerArray) : TArray<APlayerState*>())
			{
				if (PS && Lui && Lui->GetPlayerState() && PS->GetPlayerId() == Lui->GetPlayerState()->GetPlayerId()) { return Cast<AHotPointJoueurFPS>(PS->GetPawn()); }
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
			AS = AC.IsValid() ? Chez(Serveur.Get(), AC.Get()) : nullptr;
			BS = BC.IsValid() ? Chez(Serveur.Get(), BC.Get()) : nullptr;
			return AS.IsValid() && BS.IsValid() && AHotPointEtatJoueur::De(AS.Get()) && AHotPointEtatJoueur::De(BS.Get());
		}

		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<AWorldSettings> Reglages;
		TSubclassOf<AGameModeBase> ModeAvant;
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<AHotPointJoueurFPS> AS, AC, BS, BC;
		int32 Etape = 0;
		int32 Balle = 0;
		int32 Balles = 0;
		bool bTire = false;
		float Avant = 0.f;
		double FinAvant = 0.0;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT132ReseauTest, "HotPoint.T132.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT132ReseauTest::RunTest(const FString&)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT132Reseau::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
