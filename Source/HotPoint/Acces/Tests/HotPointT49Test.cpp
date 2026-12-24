// T49 : les clés et le trousseau. Usure, serrure changée, clé jetée, saisie, poche sûre, débutant, tricheur : serveur dédié + 2 clients, 100 ms, 1 %.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Acces/HotPointCles.h"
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
#include "Sac/HotPointSacAuSol.h"
#include "Sac/HotPointSacTables.h"
#include "Salon/HotPointSalon.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"

namespace HotPointT49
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
				// le profil arrive un instant après le joueur (UHotPointSalons::Assurer) : sans lui, le niveau ne se règle pas
				if (!Trouver() || !UHotPointSalon::De(AS.Get()) || !UHotPointSalon::De(BS.Get())) { return false; }
				UHotPointPartie* P = UHotPointPartie::Get(Serveur.Get());
				P->ServeurAllerA(300.f);
				Camp(P, AS.Get(), EHotPointEquipe::Bandit);
				Camp(P, BS.Get(), EHotPointEquipe::Bandit);
				for (UWorld* W : { Serveur.Get(), AC->GetWorld(), BC->GetWorld() }) { PoserDalle(W); }
				PorteS = Porte(TEXT("MAISON_PORTE"), 0.f, TEXT("ESSAI_A"));
				SecondeS = Porte(TEXT("MAISON_PORTE"), 1500.f, TEXT("ESSAI_A"));
				Placer(AS.Get(), -90.f, 0.f);
				Placer(BS.Get(), 90.f, 0.f);
				for (APawn* J : { AS.Get(), BS.Get() }) { UHotPointSalon::De(J)->ServeurDefinirNiveau(false, 10, false); }
				Passer();
				return false;
			}
			if (!AS.IsValid() || !AC.IsValid() || !BS.IsValid() || !BC.IsValid() || !PorteS.IsValid() || !SecondeS.IsValid()) { Test->AddError(TEXT("un des joueurs ou une porte a disparu")); return true; }
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			UHotPointMains* MA = UHotPointMains::De(AC.Get());
			UHotPointSac* SA = UHotPointSac::De(AS.Get());
			UHotPointSac* SB = UHotPointSac::De(BS.Get());
			UHotPointSac* CA = UHotPointSac::De(AC.Get());
			UHotPointSac* CB = UHotPointSac::De(BC.Get());
			UHotPointCles* Cles = UHotPointCles::Get(Serveur.Get());
			AHotPointPorte* PA = Copie(AC->GetWorld(), PorteS.Get());
			AHotPointPorte* QA = Copie(AC->GetWorld(), SecondeS.Get());
			if (!MA || !SA || !SB || !CA || !CB || !Cles || !PA || !QA)
			{
				if (Depuis < 15.0) { return false; }
				Test->AddError(TEXT("un sac, des mains ou une porte manque chez un joueur"));
				return true;
			}
			switch (Etape)
			{
			case 1:
				if (Depuis < 2.0) { return false; }
				Voir(PA->DonnerInfoInteraction(AC.Get()).Message.ToString().Contains(TEXT("Crocheter (6 s)")), TEXT("sans clé, on crochète"));
				Voir(!HotPointCles::EstProtege(AS.Get()), TEXT("au niveau 10, plus de protection du débutant"));
				Voir(SA->ServeurRecevoirCle(TEXT("CLE_PORTE"), TEXT("ESSAI_A")), TEXT("il reçoit la clé du lieu A"));
				Voir(SA->ServeurRecevoirCle(TEXT("CLE_PORTE"), TEXT("ESSAI_B")), TEXT("et celle du lieu B"));
				Passer();
				return false;
			case 2:
				if (Depuis < 1.0) { return false; }
				Voir(PA->DonnerInfoInteraction(AC.Get()).Message.ToString().Contains(TEXT("Clé (2 s)")), TEXT("invite : ") + PA->DonnerInfoInteraction(AC.Get()).Message.ToString().Replace(TEXT("\n"), TEXT(" / ")));
				Voir(CA->GetContenu().Cles.Num() == 2 && !CA->AvisCles.IsEmpty(), TEXT("son écran le dit : ") + CA->AvisCles);
				{
					const UHotPointSac* AChezB = UHotPointSac::De(Chez(BC->GetWorld(), AS.Get()));
					Voir(AChezB && AChezB->GetContenu().Cles.IsEmpty(), TEXT("l'autre joueur ne reçoit pas son trousseau"));
				}
				Voir(CA->GetContenu().PlacesCles == 4, FString::Printf(TEXT("quatre places (%d)"), CA->GetContenu().PlacesCles));
				// un client modifié : il s'invente la clé sur sa copie, puis demande de jeter celle qu'il n'a pas
				CB->DemanderCle(TEXT("CLE_PORTE"), TEXT("ESSAI_A"), true);
				MA->ViserPourTest(PA);
				MA->Appuyer(false);
				DebutVol = Serveur->GetTimeSeconds();
				Passer();
				return false;
			case 3:
				if (!PorteS->EstOuverte() && Depuis < 8.0) { return false; }
				Voir(PorteS->EstOuverte() && FMath::IsNearlyEqual(Serveur->GetTimeSeconds() - DebutVol, 2.1, 0.6), FString::Printf(TEXT("la clé ouvre en %.1f s"), Serveur->GetTimeSeconds() - DebutVol));
				Voir(Reste(SA, TEXT("ESSAI_A")) == 39 && Reste(SA, TEXT("ESSAI_B")) == 40, FString::Printf(TEXT("un passage pris, sur la bonne clé (%d et %d)"), Reste(SA, TEXT("ESSAI_A")), Reste(SA, TEXT("ESSAI_B"))));
				Voir(Traces(TEXT("PORTE_CROCHETEE")) + Traces(TEXT("PORTE_FORCEE")) == 0, TEXT("la serrure ne garde aucune marque"));
				Voir(Sacs() == 0 && SB->GetContenu().Cles.IsEmpty(), TEXT("triche : jeter une clé qu'on n'a pas ne pose rien"));
				MA->Lacher();
				Placer(AS.Get(), -90.f, 1500.f);
				Passer();
				return false;
			case 4:
				if (Depuis < 2.0) { return false; }
				Voir(Reste(CA, TEXT("ESSAI_A")) == 39, TEXT("il lit 39 sur son écran"));
				MA->ViserPourTest(QA);
				MA->Appuyer(false);
				Passer();
				return false;
			case 5:
				if (Depuis < 1.0) { return false; }
				Voir(SecondeS->GetOccupant() == AS.Get(), TEXT("il tourne la clé dans la seconde porte"));
				Cles->ServeurChangerSerrure(TEXT("ESSAI_A"));
				Passer();
				return false;
			case 6:
				if (Depuis < 3.0) { return false; }
				Voir(!SecondeS->EstOuverte() && SecondeS->EstVerrouillee() && !SecondeS->GetOccupant(), TEXT("la serrure changée pendant qu'il tourne : la porte reste fermée"));
				Voir(Reste(SA, TEXT("ESSAI_A")) < 0 && Reste(CA, TEXT("ESSAI_A")) < 0 && Reste(CA, TEXT("ESSAI_B")) == 40, TEXT("la clé morte a disparu, l'autre reste"));
				MA->Lacher();
				// il passe la clé de B à l'autre joueur : jetée, puis ramassée
				CA->DemanderCle(TEXT("CLE_PORTE"), TEXT("ESSAI_B"), true);
				Passer();
				return false;
			case 7:
			{
				if (Sacs() == 0 && Depuis < 4.0) { return false; }
				Voir(Sacs() == 1 && SA->GetContenu().Cles.IsEmpty(), TEXT("jetée : elle est par terre, plus sur lui"));
				for (TActorIterator<AHotPointSacAuSol> It(Serveur.Get()); It; ++It) { It->Interagir(BS.Get()); }
				Voir(Reste(SB, TEXT("ESSAI_B")) == 40, TEXT("l'équipier la ramasse, entière"));
				// B : un badge exposé, la clé en poche sûre
				Voir(SB->ServeurRecevoirCle(TEXT("BADGE_1"), TEXT("ESSAI_C")), TEXT("il reçoit un badge"));
				Passer();
				return false;
			}
			case 8:
				if (Depuis < 1.0) { return false; }
				CB->DemanderCle(TEXT("CLE_PORTE"), TEXT("ESSAI_B"), false);
				Passer();
				return false;
			case 9:
				if (Depuis < 1.5) { return false; }
				Voir(CB->GetContenu().Cles.ContainsByPredicate([](const FHotPointCle& C) { return C.Lieu == TEXT("ESSAI_B") && C.bSure; }), TEXT("il la met en poche sûre depuis sa machine"));
				SB->ServeurArrestationConfirmee(1.f);
				Voir(SB->GetContenu().Cles.IsEmpty() && Cles->Version(TEXT("ESSAI_C")) == 1, TEXT("arrêté : badge saisi, la police change la serrure"));
				SB->ServeurReprendreGarde();
				Voir(SB->GetContenu().Cles.Num() == 1 && Reste(SB, TEXT("ESSAI_B")) == 40, TEXT("la clé de la poche sûre lui revient"));
				// anneau plein
				for (const TCHAR* L : { TEXT("ESSAI_D"), TEXT("ESSAI_E"), TEXT("ESSAI_F") }) { SB->ServeurRecevoirCle(TEXT("CLE_COFFRE"), L); }
				Voir(!SB->ServeurRecevoirCle(TEXT("CLE_COFFRE"), TEXT("ESSAI_G")) && SB->GetContenu().Cles.Num() == 4, TEXT("cinquième clé refusée"));
				Voir(SB->ServeurRecevoirCle(TEXT("CLE_COFFRE"), TEXT("ESSAI_D")), TEXT("la même clé ne prend pas de place"));
				// le porteur volé, réveillé : 3 min
				Cles->ServeurVol(TEXT("ESSAI_D"), nullptr);
				Cles->VieillirPourTest(170.0);
				Passer();
				return false;
			case 10:
				if (Depuis < 2.0) { return false; }
				Voir(Reste(SB, TEXT("ESSAI_D")) == 10, TEXT("à 172 s, la clé volée sert encore"));
				Cles->VieillirPourTest(10.0);
				Passer();
				return false;
			case 11:
				if (Depuis < 2.0) { return false; }
				Voir(Reste(SB, TEXT("ESSAI_D")) < 0 && Cles->VolsPourTest() == 0, TEXT("à 3 min, la serrure est changée"));
				Voir(CB->AvisCles.Contains(TEXT("changée")), TEXT("il lit : ") + CB->AvisCles);
				// mort : un joueur confirmé laisse tomber ses clés, un débutant non
				UHotPointSalon::De(BS.Get())->ServeurDefinirNiveau(false, 3, false);
				SB->ServeurLacher(EHotPointChuteSac::Tue);
				Voir(SB->GetContenu().Cles.Num() == 3, TEXT("niveau 3 : il garde son trousseau"));
				UHotPointSalon::De(BS.Get())->ServeurDefinirNiveau(false, 4, false);
				SB->ServeurLacher(EHotPointChuteSac::Tue);
				Voir(SB->GetContenu().Cles.Num() == 1 && SB->GetContenu().Cles[0].bSure, TEXT("niveau 4 : il ne garde que la poche sûre"));
				// les menottes
				Voir(AS->FindComponentByClass<UHotPointSac>()->ServeurRecevoirCle(TEXT("CLE_MENOTTES"), NAME_None), TEXT("clé de menottes reçue"));
				AHotPointEtatJoueur::De(AS.Get())->ServeurDefinirEquipe(EHotPointEquipe::Police);
				Voir(!SA->ServeurRecevoirCle(TEXT("CLE_PORTE"), TEXT("ESSAI_B")), TEXT("un policier ne prend pas de clé"));
				return true;
			default:
				return true;
			}
		}

		static int32 Reste(const UHotPointSac* S, FName Lieu)
		{
			const FHotPointCle* C = S->GetContenu().Cles.FindByPredicate([Lieu](const FHotPointCle& K) { return K.Lieu == Lieu; });
			return C ? C->Usages : -1;
		}
		int32 Sacs() const
		{
			int32 N = 0;
			for (TActorIterator<AHotPointSacAuSol> It(Serveur.Get()); It; ++It) { ++N; }
			return N;
		}
		int32 Traces(const TCHAR* Genre) const
		{
			int32 N = 0;
			for (const AHotPointTrace* T : UHotPointTraces::Get(Serveur.Get())->GetTraces()) { N += T && T->Genre == Genre; }
			return N;
		}

		AHotPointPorte* Porte(FName Serrure, float Est, FName Lieu) const
		{
			AHotPointPorte* P = Serveur->SpawnActorDeferred<AHotPointPorte>(AHotPointPorte::StaticClass(), FTransform(Ici(Est)));
			P->Serrure = Serrure;
			P->Lieu = Lieu;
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
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T49 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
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
		TWeakObjectPtr<APawn> AS, AC, BS, BC;
		TWeakObjectPtr<AHotPointPorte> PorteS, SecondeS;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT49Regles, "HotPoint.T49.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT49Regles::RunTest(const FString&)
{
	using namespace HotPointCles;
	const auto Cle = [](FName Nom, FName Lieu) { FHotPointCle C; C.Cle = Nom; C.Lieu = Lieu; C.Usages = Modele(Nom)->Usages; return C; };
	const auto Serrure = [](FName Nom) { return *HotPointSerrures::Trouver(Nom); };
	TestTrue(TEXT("la clé ouvre sa porte"), Ouvre(Cle(TEXT("CLE_PORTE"), TEXT("X")), Serrure(TEXT("MAISON_PORTE")), TEXT("X"), false));
	TestFalse(TEXT("pas celle d'un autre lieu"), Ouvre(Cle(TEXT("CLE_PORTE"), TEXT("Y")), Serrure(TEXT("MAISON_PORTE")), TEXT("X"), false));
	TestFalse(TEXT("une clé de porte n'ouvre pas un coffre"), Ouvre(Cle(TEXT("CLE_PORTE"), TEXT("X")), Serrure(TEXT("SUPERETTE_COFFRE")), TEXT("X"), false));
	TestTrue(TEXT("badge 2 : le niveau 1 aussi"), Ouvre(Cle(TEXT("BADGE_2"), TEXT("X")), Serrure(TEXT("BANQUE_BUREAUX")), TEXT("X"), false));
	TestFalse(TEXT("badge 1 : pas le niveau 2"), Ouvre(Cle(TEXT("BADGE_1"), TEXT("X")), Serrure(TEXT("BANQUE_COULOIR")), TEXT("X"), false));
	TestFalse(TEXT("badge de nuit, le jour"), Ouvre(Cle(TEXT("BADGE_NUIT"), TEXT("X")), Serrure(TEXT("BANQUE_BUREAUX")), TEXT("X"), false));
	TestTrue(TEXT("badge de nuit, la nuit"), Ouvre(Cle(TEXT("BADGE_NUIT"), TEXT("X")), Serrure(TEXT("BANQUE_BUREAUX")), TEXT("X"), true));

	TestEqual(TEXT("le badge du coffre de la banque"), DuObjet(TEXT("BADGE"), TEXT("BANQUE")), FName(TEXT("BADGE_2")));
	TestTrue(TEXT("une montre n'est pas une clé"), DuObjet(TEXT("MONTRE"), TEXT("BANQUE")).IsNone());
	TestEqual(TEXT("l'armurier donne sa réserve"), DuPorteur(TEXT("COMMERCANT"), TEXT("ARMURERIE"), TEXT("COFFRE")), FName(TEXT("CLE_PORTE")));
	TestEqual(TEXT("le bijoutier donne ses vitrines"), DuPorteur(TEXT("COMMERCANT"), TEXT("BIJOUTERIE"), TEXT("COFFRE")), FName(TEXT("CLE_VITRINE")));
	TestTrue(TEXT("le guichetier n'a rien"), DuPorteur(TEXT("COMMERCANT"), TEXT("BANQUE"), NAME_None).IsNone());

	// la plus usée d'abord, celle de la poche sûre en dernier
	TArray<FHotPointCle> Deux = { Cle(TEXT("BADGE_1"), TEXT("X")), Cle(TEXT("BADGE_2"), TEXT("X")) };
	TestEqual(TEXT("la plus usée d'abord"), Choisir(Deux, Serrure(TEXT("BANQUE_BUREAUX")), TEXT("X"), false), 1);
	Deux[1].bSure = true;
	TestEqual(TEXT("la poche sûre en dernier"), Choisir(Deux, Serrure(TEXT("BANQUE_BUREAUX")), TEXT("X"), false), 0);

	// aucune clé ne se perd ni ne se double en passant d'un sac à l'autre
	FHotPointContenuSac Plein, Sol;
	Plein.PlacesCles = 1;
	Sol.Cles = Deux;
	Plein.Verser(Sol);
	TestTrue(TEXT("une place : une prise, une laissée"), Plein.Cles.Num() == 1 && Sol.Cles.Num() == 1 && !Sol.EstVide());
	FHotPointLigneSacObjet Ligne;
	FHotPointContenuSac Garde;
	Plein.Cles = Deux;
	const FHotPointContenuSac Saisi = Plein.SortirPourArrestation(0, Garde);
	TestTrue(TEXT("arrestation : l'une saisie, l'autre gardée"), Saisi.Cles.Num() == 1 && Garde.Cles.Num() == 1 && Garde.Cles[0].bSure && Plein.Cles.IsEmpty());
	TestTrue(TEXT("clé, badge et manifeste ne prennent plus de place dans le sac"), !HotPointSacTables::Objet(TEXT("BADGE"), Ligne) && !HotPointSacTables::Objet(TEXT("MANIFESTE"), Ligne));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT49Reseau, "HotPoint.T49.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT49Reseau::RunTest(const FString&)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT49::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
