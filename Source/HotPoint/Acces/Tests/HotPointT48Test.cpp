// T48 : le moteur de serrure. Règles lues dans les tables ; deux voleurs sur la même porte, un tricheur, un outil : serveur dédié + 2 clients, 100 ms, 1 %.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Acces/HotPointSerrures.h"
#include "Components/BoxComponent.h"
#include "Crime/HotPointTraces.h"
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
#include "Sac/HotPointSac.h"
#include "Signature/HotPointSignature.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"

namespace HotPointT48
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
				Camp(P, BS.Get(), EHotPointEquipe::Bandit);
				for (UWorld* W : { Serveur.Get(), AC->GetWorld(), BC->GetWorld() }) { PoserDalle(W); }
				PorteS = Porte(TEXT("MAISON_PORTE"), 0.f);
				ReserveS = Porte(TEXT("ARMURERIE_RESERVE"), 1500.f);
				Placer(AS.Get(), -90.f, 0.f);
				Placer(BS.Get(), 90.f, 0.f);
				Passer();
				return false;
			}
			if (!AS.IsValid() || !AC.IsValid() || !BS.IsValid() || !BC.IsValid() || !PorteS.IsValid()) { Test->AddError(TEXT("un des joueurs ou la porte a disparu")); return true; }
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			UHotPointMains* MA = UHotPointMains::De(AC.Get());
			UHotPointMains* MB = UHotPointMains::De(BC.Get());
			AHotPointPorte* PA = Copie(AC->GetWorld(), PorteS.Get());
			AHotPointPorte* PB = Copie(BC->GetWorld(), PorteS.Get());
			switch (Etape)
			{
			case 1:
				if ((!MA || !MB || !PA || !PB || Depuis < 2.0) && Depuis < 15.0) { return false; }
				if (!MA || !MB || !PA || !PB) { Test->AddError(TEXT("les deux clients n'ont pas la porte")); return true; }
				Voir(PA->EstVerrouillee() && PB->EstVerrouillee(), TEXT("la porte est fermée à clé chez les deux"));
				Voir(PA->DonnerInfoInteraction(AC.Get()).Message.ToString().Contains(TEXT("Crocheter (6 s)")), TEXT("invite : ") + PA->DonnerInfoInteraction(AC.Get()).Message.ToString().Replace(TEXT("\n"), TEXT(" / ")));
				// un client modifié : il ouvre sa copie, puis annonce au serveur la fin sans avoir commencé
				PB->Interagir(BC.Get());
				Appeler(MB, TEXT("ServeurFin"));
				Passer();
				return false;
			case 2:
				if (Depuis < 1.0) { return false; }
				Voir(!PorteS->EstOuverte() && PorteS->EstVerrouillee() && !PB->EstOuverte(), TEXT("triche : « porte ouverte » annoncée par un client, le serveur n'ouvre rien"));
				// les deux ensemble
				for (UHotPointMains* M : { MA, MB }) { M->ViserPourTest(M == MA ? PA : PB); M->Appuyer(false); }
				DebutVol = Serveur->GetTimeSeconds();
				Passer();
				return false;
			case 3:
			{
				if (Depuis < 1.5) { return false; }
				APawn* O = PorteS->GetOccupant();
				Voir(O == AS.Get() || O == BS.Get(), TEXT("un seul des deux tient la serrure"));
				if (!O) { return true; }
				Gagnant = O;
				const bool bA = O == AS.Get();
				Voir(!UHotPointMains::De(bA ? BS.Get() : AS.Get())->GetCibleTenue(), TEXT("l'autre est refusé par le serveur"));
				const FHotPointInfoInteraction I = (bA ? PB : PA)->DonnerInfoInteraction(bA ? BC.Get() : AC.Get());
				Voir(!I.bDisponible && I.Message.ToString().Contains(TEXT("Quelqu'un")), TEXT("l'autre lit : ") + I.Message.ToString());
				TArray<FName> Actions;
				UHotPointSignature::Lire(O, &Actions);
				Voir(Actions.Contains(TEXT("CROCHETER")), TEXT("il émet « crocheter » pendant qu'il travaille"));
				Triche(bA ? MB : MA, bA ? PB : PA);
				Passer();
				return false;
			}
			case 4:
				if (!PorteS->EstOuverte() && Depuis < 12.0) { return false; }
				Voir(PorteS->EstOuverte() && !PorteS->EstVerrouillee(), TEXT("la porte s'ouvre"));
				Voir(Serveur->GetTimeSeconds() - DebutVol >= 5.9, FString::Printf(TEXT("le temps est celui du serveur : %.1f s pour 6 s"), Serveur->GetTimeSeconds() - DebutVol));
				Voir(Traces(TEXT("PORTE_CROCHETEE")) == 1 && Traces(TEXT("PORTE_FORCEE")) == 0, TEXT("elle garde une trace : serrure crochetée, une seule"));
				Passer();
				return false;
			case 5:
				if (Depuis < 1.0) { return false; }
				Voir(PA->EstOuverte() && PB->EstOuverte() && !PorteS->GetOccupant(), TEXT("ouverte chez les deux, la serrure est libre"));
				MA->Lacher();
				MB->Lacher();
				// la réserve blindée, au pied-de-biche
				UHotPointSac::De(AS.Get())->RecevoirObjet(TEXT("PIED_DE_BICHE"));
				Placer(AS.Get(), -90.f, 1500.f);
				Placer(BS.Get(), 90.f, 1500.f);
				Passer();
				return false;
			case 6:
			{
				if (Depuis < 2.0) { return false; }
				AHotPointPorte* RA = Copie(AC->GetWorld(), ReserveS.Get());
				AHotPointPorte* RB = Copie(BC->GetWorld(), ReserveS.Get());
				if (!RA || !RB) { Test->AddError(TEXT("la réserve n'est pas chez les clients")); return true; }
				const FString TA = RA->DonnerInfoInteraction(AC.Get()).Message.ToString(), TB = RB->DonnerInfoInteraction(BC.Get()).Message.ToString();
				Voir(TA.Contains(TEXT("Pied-de-biche (15 s)")), TEXT("celui qui a le pied-de-biche lit : ") + TA.Replace(TEXT("\n"), TEXT(" / ")));
				Voir(TB.Contains(TEXT("Forcer (20 s)")), TEXT("celui qui n'a rien lit : ") + TB.Replace(TEXT("\n"), TEXT(" / ")));
				MA->ViserPourTest(RA);
				MA->Appuyer(true);
				DebutVol = Serveur->GetTimeSeconds();
				Passer();
				return false;
			}
			case 7:
				if (Depuis < 1.5) { return false; }
				Voir(ReserveS->GetOccupant() == AS.Get() && Traces(TEXT("PORTE_FORCEE")) == 1, TEXT("forcer marque la serrure dès le début"));
				Passer();
				return false;
			case 8:
				if (!ReserveS->EstOuverte() && Depuis < 22.0) { return false; }
				Voir(ReserveS->EstOuverte(), FString::Printf(TEXT("la porte blindée cède au pied-de-biche en %.1f s"), Serveur->GetTimeSeconds() - DebutVol));
				Voir(FMath::IsNearlyEqual(Serveur->GetTimeSeconds() - DebutVol, 15.0, 1.0), TEXT("15 s, comme la table"));
				return true;
			default:
				return true;
			}
		}

		int32 Traces(const TCHAR* Genre) const
		{
			int32 N = 0;
			for (const AHotPointTrace* T : UHotPointTraces::Get(Serveur.Get())->GetTraces()) { N += T && T->Genre == Genre; }
			return N;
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
		static void Appeler(UHotPointMains* M, const TCHAR* Nom) { if (UFunction* F = M->FindFunction(Nom)) { M->ProcessEvent(F, nullptr); } }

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

		void Voir(bool bVrai, const FString& Quoi) const
		{
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T48 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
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
		double DebutVol = 0.0;
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<APawn> AS, AC, BS, BC, Gagnant;
		TWeakObjectPtr<AHotPointPorte> PorteS, ReserveS;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT48Regles, "HotPoint.T48.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT48Regles::RunTest(const FString&)
{
	using namespace HotPointSerrures;
	TestEqual(TEXT("aucune erreur de lecture"), Erreurs().Num(), 0);
	TestTrue(TEXT("toutes les serrures"), Toutes().Num() >= 48);
	const auto Duree = [this](const TCHAR* Lieu, const TCHAR* Point, bool bForte, const TCHAR* Quoi, float S)
	{
		const FSerrure* X = DuPoint(Lieu, Point);
		const FFacon F = X ? Choisir(*X, nullptr, bForte) : FFacon();
		TestTrue(FString::Printf(TEXT("%s %s : %s en %g s"), Lieu, Point, Quoi, S), F.Methode && F.Methode->Nom == Quoi && FMath::IsNearlyEqual(F.DureeS, S, 0.01f));
	};
	// les durées du jeu d'avant sont gardées, mains nues
	Duree(TEXT("SUPERETTE"), TEXT("COFFRE"), false, TEXT("CROCHETER"), 6.f);
	Duree(TEXT("SUPERETTE"), TEXT("COFFRE"), true, TEXT("FORCER"), 2.f);
	Duree(TEXT("BIJOUTERIE"), TEXT("COFFRE"), false, TEXT("CROCHETER"), 10.f);
	Duree(TEXT("BIJOUTERIE"), TEXT("VITRINE"), true, TEXT("CASSER_VITRE"), 3.f);
	Duree(TEXT("BANQUE"), TEXT("COFFRE"), false, TEXT("CROCHETER"), 12.f);
	Duree(TEXT("BANQUE"), TEXT("COFFRE"), true, TEXT("FORCER"), 3.f);
	// une porte blindée résiste
	Duree(TEXT("ARMURERIE"), TEXT("RESERVE"), false, TEXT("CROCHETER"), 18.f);
	Duree(TEXT("ARMURERIE"), TEXT("RESERVE"), true, TEXT("FORCER"), 20.f);
	TestNull(TEXT("une caisse n'a pas de serrure"), DuPoint(TEXT("SUPERETTE"), TEXT("CAISSE")));
	TestNull(TEXT("une serrure inconnue"), Trouver(TEXT("RIEN")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT48Reseau, "HotPoint.T48.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT48Reseau::RunTest(const FString&)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT48::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
