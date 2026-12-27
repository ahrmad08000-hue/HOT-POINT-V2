// 04.5 : les pièges d'une supérette, serveur dédié + 2 clients, 100 ms et 1 % de pertes. La nuit, le magasin fermé :
// le policier ouvre d'un E ; la caméra prévient sans sonner ; crochetée, la porte se tait ; courant coupé aussi ; forcée, elle fait sonner.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Core/HotPointEtatJoueur.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Data/HotPointHorloge.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointTablesLieux.h"
#include "Editor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HotPoint.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieEtat.h"
#include "Pieges/HotPointSuperette.h"
#include "PlayInEditorDataTypes.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointMains.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Ville/Commerces/HotPointCommerce.h"
#include "Ville/Commerces/HotPointCommerceObjets.h"
#include "Ville/Commerces/HotPointCommerces.h"

namespace HotPointSuperetteReseau
{
	using EP = EHotPointEtatPiege;
	const FName Code(TEXT("SUPERETTE_2")); // fermée de minuit à 6 h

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
				Mettre(PolicierS.Get(), 480.0, 280.0);
				Mettre(VoleurS.Get(), -900.0, 600.0);
				Passer();
				return false;
			}
			if (!VoleurS.IsValid() || !VoleurC.IsValid() || !PolicierS.IsValid() || !PolicierC.IsValid() || !S.IsValid() || !PorteS.IsValid() || !PorteC.IsValid() || !PorteP.IsValid() || !CoffretC.IsValid() || !CoffretP.IsValid() || !Magasin.IsValid())
			{
				Test->AddError(TEXT("un des joueurs ou le magasin a disparu"));
				return true;
			}
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			UHotPointMains* MC = UHotPointMains::De(VoleurC.Get());
			UHotPointMains* MP = UHotPointMains::De(PolicierC.Get());
			UHotPointPieges* Pieges = UHotPointPieges::Get(Serveur.Get());
			AHotPointCapteurMagasin* Contact = S->GetSeuil();
			AHotPointCapteurMagasin* Oeil = S->GetObjectifCamera();
			AHotPointLieu* Lieu = Magasin->GetLieu();
			if (!MC || !MP || !Pieges || !Contact || !Oeil || !Lieu) { return Depuis > 15.0 ? (Test->AddError(TEXT("les mains ou les capteurs manquent")), true) : false; }
			switch (Etape)
			{
			case 1: // le policier ouvre d'un E
				if (Depuis < 1.5) { return false; }
				Voir(Magasin->GetEtat() == EHotPointEtatCommerce::Ferme, TEXT("à 2 h du matin, le magasin est fermé"));
				Voir(!PorteS->EstOuverte() && Barre(), TEXT("la porte est fermée et on ne passe pas"));
				MP->ViserPourTest(PorteP.Get());
				MP->Appuyer(false);
				Passer();
				return false;
			case 2:
				if (!PorteC->EstOuverte() && Depuis < 5.0) { return false; }
				Voir(PorteS->EstOuverte() && PorteC->EstOuverte() && !Barre(), TEXT("le policier ouvre : le voleur la voit ouverte, le passage est libre"));
				Voir(Contact->GetEtat() == EP::Actif && !Pieges->AlerteDonnee(Code), TEXT("aucune alerte pour un policier"));
				Mettre(PolicierS.Get(), 1500.0, 1500.0);
				// le voleur est déjà dedans, venu par derrière, devant le coffre
				Point = nullptr;
				for (AHotPointObjectif* O : Lieu->GetObjectifs()) { if (O && O->GetTypeObjectif() == TEXT("COFFRE")) { Point = O; } }
				if (!Point.IsValid()) { Test->AddError(TEXT("pas de coffre")); return true; }
				Devant(VoleurS.Get());
				Passer();
				return false;
			case 3:
			{
				if (Depuis < 1.5) { return false; }
				Voir(!Pieges->AlerteDonnee(Code), TEXT("entré par derrière : aucune alerte"));
				Voir(Magasin->GetCamera()->Filme(VoleurS->GetActorLocation() + FVector(0.0, 0.0, 40.0), VoleurS.Get()), TEXT("la caméra voit celui qui est au coffre"));
				AHotPointObjectif* PointC = nullptr;
				for (TActorIterator<AHotPointObjectif> It(VoleurC->GetWorld()); It; ++It)
				{
					if (It->GetTypeObjectif() == TEXT("COFFRE") && FVector::Dist(It->GetActorLocation(), Point->GetActorLocation()) < 50.0) { PointC = *It; }
				}
				if (!PointC) { return Depuis > 10.0 ? (Test->AddError(TEXT("le client ne voit pas le coffre")), true) : false; }
				Demander(MC, PointC, false); // sa vraie demande, sans dépendre de son regard : le serveur juge portée et vue
				Passer();
				return false;
			}
			case 4:
				if (!Pieges->AlerteDonnee(Code) && Depuis < 8.0) { return false; }
				Voir(Oeil->GetEtat() == EP::Declenche, TEXT("la caméra a filmé le crochetage"));
				Passer();
				return false;
			case 5:
				if (Depuis < 1.5) { return false; }
				Voir(Pieges->AlerteDonnee(Code) && Recu(PolicierC.Get()) == 1, TEXT("la police est prévenue, chez elle"));
				Voir(Lieu->EstAlarmeMuette(), TEXT("la caméra prévient sans faire sonner"));
				Finir(MC);
				UHotPointPartie::Get(Serveur.Get())->ServeurAllerA(1000.f); // la visite d'après
				Mettre(VoleurS.Get(), 480.0, 280.0);
				MC->ViserPourTest(PorteC.Get());
				Passer();
				return false;
			case 6: // la nuit, il crochète : rien ne sonne
				if (Depuis < 2.0 || (PorteC->EstOuverte() && Depuis < 10.0)) { return false; }
				Voir(Contact->GetEtat() == EP::Actif && Oeil->GetEtat() == EP::Actif && !PorteS->EstOuverte(), TEXT("à la visite d'après, les pièges sont revenus et la porte s'est refermée"));
				Voir(PorteC->DonnerInfoInteraction(VoleurC.Get()).Message.ToString().Contains(TEXT("Crocheter")), TEXT("fermé la nuit : crocheter ou forcer"));
				MC->Appuyer(false);
				DebutS = Serveur->GetTimeSeconds();
				Passer();
				return false;
			case 7:
				if (!PorteS->EstOuverte() && Depuis < 12.0) { return false; }
				Voir(PorteS->EstOuverte() && Serveur->GetTimeSeconds() - DebutS >= Lieu->DureeFouille(false) - 0.1, FString::Printf(TEXT("crochetée en %.1f s, comptées par le serveur"), Serveur->GetTimeSeconds() - DebutS));
				Voir(Contact->GetEtat() == EP::Actif && !Pieges->AlerteDonnee(Code), TEXT("crocheter n'alerte personne"));
				MC->Lacher();
				Mettre(VoleurS.Get(), -560.0, -150.0);
				MC->ViserPourTest(CoffretC.Get());
				Passer();
				return false;
			case 8: // le coffret : la police d'abord, refusée
				if (Depuis < 2.0) { return false; }
				Voir(CoffretC->DonnerInfoInteraction(VoleurC.Get()).Message.ToString().Contains(TEXT("Couper le courant")) && !CoffretC->DonnerInfoInteraction(PolicierC.Get()).bDisponible,
					TEXT("le coffret : proposé au voleur, pas au policier"));
				Demander(MP, CoffretP.Get(), false);
				Demander(MP, PorteP.Get(), true); // et de trop loin
				MC->Appuyer(false);
				DebutS = Serveur->GetTimeSeconds();
				Passer();
				return false;
			case 9:
				if (Contact->GetEtat() != EP::Coupe && Depuis < 12.0) { return false; }
				Voir(Contact->GetEtat() == EP::Coupe && Oeil->GetEtat() == EP::Coupe && !Magasin->GetCamera()->EstActive(), TEXT("le courant est coupé : contact et caméra"));
				Voir(Serveur->GetTimeSeconds() - DebutS >= 5.9, FString::Printf(TEXT("6 s comptées par le serveur : %.1f"), Serveur->GetTimeSeconds() - DebutS));
				MC->Lacher();
				Mettre(VoleurS.Get(), 480.0, 280.0);
				MC->ViserPourTest(PorteC.Get());
				Passer();
				return false;
			case 10: // forcer, courant coupé
				if (Depuis < 2.0 || (PorteC->EstOuverte() && Depuis < 10.0)) { return false; }
				Voir(!PorteS->EstOuverte(), TEXT("le policier n'a pas ouvert de loin"));
				MC->Appuyer(true);
				Passer();
				return false;
			case 11:
				if (!PorteS->EstOuverte() && Depuis < 8.0) { return false; }
				Voir(PorteS->EstOuverte() && !Pieges->AlerteDonnee(Code) && (!Lieu->AlarmeSonne() || Lieu->EstAlarmeMuette()), TEXT("courant coupé : la porte forcée ne dit rien"));
				MC->Lacher();
				Contact->RetablirPourTest();
				Mettre(VoleurS.Get(), 1500.0, -1500.0);
				Passer();
				return false;
			case 12:
				if (Depuis < 1.0 || (PorteC->EstOuverte() && Depuis < 10.0)) { return false; }
				Mettre(VoleurS.Get(), 480.0, 280.0);
				Passer();
				return false;
			case 13:
				if (Depuis < 2.0) { return false; }
				MC->ViserPourTest(PorteC.Get()); // ouverte, elle n'était plus une cible
				MC->Appuyer(true);
				Passer();
				return false;
			case 14: // il lâche avant la fin : trop tard, le contact est parti
				if (Depuis < 0.6) { return false; }
				MC->Lacher();
				Passer();
				return false;
			case 15:
				if (Depuis < 2.0) { return false; }
				Voir(!PorteS->EstOuverte(), TEXT("lâchée trop tôt : la porte reste fermée"));
				Voir(Contact->GetEtat() == EP::Declenche && Pieges->AlerteDonnee(Code), TEXT("forcée : le contact est parti dès l'appui"));
				Voir(Lieu->AlarmeSonne() && !Lieu->EstAlarmeMuette(), TEXT("le magasin sonne"));
				Voir(Recu(PolicierC.Get()) == 2 && Recu(VoleurC.Get()) == 2, FString::Printf(TEXT("une alerte par visite, chez chacun : police %d, voleur %d"), Recu(PolicierC.Get()), Recu(VoleurC.Get())));
				return true;
			default:
				return true;
			}
		}

		/** Un corps bute-t-il dans la porte de la rue ? */
		bool Barre() const
		{
			const FTransform R = Magasin->GetLieu()->GetPose().Repere;
			return Serveur->SweepTestByChannel(R.TransformPosition(FVector(480.0, 280.0, 110.0)), R.TransformPosition(FVector(320.0, 280.0, 110.0)), FQuat::Identity, ECC_WorldDynamic, FCollisionShape::MakeCapsule(30.f, 85.f), Ignorer());
		}
		FCollisionQueryParams Ignorer() const
		{
			FCollisionQueryParams Q(NAME_None, false, VoleurS.Get());
			Q.AddIgnoredActor(PolicierS.Get());
			return Q;
		}

		/** Les alertes de lieu arrivées sur la machine de ce joueur */
		static int32 Recu(const APawn* Pion)
		{
			int32 N = 0;
			for (TActorIterator<AHotPointPartieJoueur> It(Pion->GetWorld()); It; ++It)
			{
				for (const auto& A : It->GetRecues()) { N += A.Cle == TEXT("ALERTE_LIEU") ? 1 : 0; }
			}
			return N;
		}

		/** Une demande envoyée au serveur sans la vérification du client (un client modifié le peut) */
		static void Demander(UHotPointMains* M, AActor* Sur, bool bForcer)
		{
			UFunction* F = M->FindFunction(TEXT("ServeurDebut"));
			struct { AActor* Sur; bool bForcer; } P{Sur, bForcer};
			if (F) { M->ProcessEvent(F, &P); }
		}
		static void Finir(UHotPointMains* M) { if (UFunction* F = M->FindFunction(TEXT("ServeurFin"))) { M->ProcessEvent(F, nullptr); } }

		static void Camp(UHotPointPartie* P, APawn* Pion, EHotPointEquipe E)
		{
			AHotPointEtatJoueur::De(Pion)->ServeurDefinirEquipe(E);
			P->ServeurDefinirCamp(Pion->GetPlayerState(), E);
		}

		/** À cette place du magasin (repère du lieu, cm) */
		void Mettre(APawn* P, double X, double Y) const
		{
			P->SetActorLocation(Magasin->GetLieu()->GetPose().Repere.TransformPosition(FVector(X, Y, 100.0)), false, nullptr, ETeleportType::TeleportPhysics);
		}

		void Devant(APawn* P) const
		{
			const FBox B = HotPointActeur::Boite(Point.Get());
			const double Sol = Magasin->GetLieu()->GetPose().Repere.GetLocation().Z;
			for (int32 I = 0; I < 16; ++I)
			{
				const FVector Ou = FVector(B.GetCenter().X, B.GetCenter().Y, Sol + 98.0) + FRotator(0.f, 22.5f * I, 0.f).Vector() * 120.0;
				FCollisionQueryParams Q(NAME_None, false, P);
				Q.AddIgnoredActor(Point.Get());
				FHitResult H;
				const FVector Haut(B.GetCenter().X, B.GetCenter().Y, B.Max.Z - 2.0);
				if (Serveur->LineTraceSingleByChannel(H, Ou + FVector(0.0, 0.0, 64.0), Haut, ECC_Visibility, Q)
					|| Serveur->OverlapBlockingTestByChannel(Ou, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(30.f, 85.f), Q)
					|| !Magasin->GetCamera()->Filme(Ou + FVector(0.0, 0.0, 40.0), P)) { continue; }
				P->SetActorLocation(Ou, false, nullptr, ETeleportType::TeleportPhysics);
				return;
			}
			Test->AddError(TEXT("aucune place devant le coffre sous la caméra"));
		}

		void Voir(bool bVrai, const FString& Quoi) const
		{
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("04.5 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
		}

		void Passer()
		{
			++Etape;
			DebutEtape = FPlatformTime::Seconds();
		}

		/** Un terrain vide au nord du quartier d'essai */
		static FVector Terrain() { return FVector(18000.0, 8000.0, 0.0); }

		/** Un lieu de la Ville Neuve n'a pas de sol à lui (la ville le porte) : le même sol d'essai sur les trois machines */
		static void Sol(UWorld* W)
		{
			FActorSpawnParameters Parametres;
			Parametres.Name = TEXT("SolDEssaiSuperette");
			AStaticMeshActor* A = W->SpawnActor<AStaticMeshActor>(Terrain() - FVector(0.0, 0.0, 50.0), FRotator::ZeroRotator, Parametres);
			UStaticMeshComponent* C = A->GetStaticMeshComponent();
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			C->SetCollisionProfileName(TEXT("BlockAll"));
			A->SetActorScale3D(FVector(60.0, 60.0, 1.0));
			A->SetNetAddressable();
		}

		static bool PoserMagasin(UWorld* W)
		{
			HotPointLieuxGeometrie::FHotPointLieuPose Pose;
			FHotPointLigneLieu Ligne;
			FString Raison;
			const FVector Ou = Terrain();
			if (!HotPointTablesLieux::TrouverLieu(Code, Ligne)) { return false; }
			Ligne.x_m = Ou.X / 100.0;
			Ligne.y_m = Ou.Y / 100.0;
			Ligne.z_m = Ou.Z / 100.0;
			Ligne.lacet_deg = 0.f;
			Ligne.longueur_m = 8.f; // dites ici, sinon il part à son adresse de la ville
			Ligne.largeur_m = 12.f;
			UHotPointHorloge::Get(W)->ForcerHeurePourTest(2.f);
			if (!HotPointLieuxGeometrie::PoserLigne(Code, Ligne, Pose, Raison)) { return false; }
			UHotPointCommerces::Get(W)->PoserPour(UHotPointLieux::Get(W)->PoserPourTest(Pose));
			return true;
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

		/** Le même acteur sur une autre machine */
		template <class T> static T* Pres(UWorld* W, const AActor* Lui)
		{
			for (TActorIterator<T> It(W); It; ++It) { if (FVector::Dist(It->GetActorLocation(), Lui->GetActorLocation()) < 50.0) { return *It; } }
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
			if (!VoleurS.IsValid() || !PolicierS.IsValid()) { return false; }
			if (!bPose) { bPose = true; for (UWorld* W : { Serveur.Get(), Clients[0], Clients[1] }) { Sol(W); } if (!PoserMagasin(Serveur.Get())) { Test->AddError(TEXT("le magasin ne se pose pas")); } }
			for (TActorIterator<AHotPointCommerce> It(Serveur.Get()); It && !Magasin.IsValid(); ++It) { if (It->GetLieu() && It->GetLieu()->GetNomLieu() == Code) { Magasin = *It; } }
			S = Magasin.IsValid() ? Magasin->GetBoutique() : nullptr;
			if (!S.IsValid()) { return false; }
			if (!bPres) { bPres = true; Mettre(PolicierS.Get(), 1500.0, 1500.0); Mettre(VoleurS.Get(), -900.0, 600.0); }
			PorteS = S->GetPorte();
			if (!PorteS.IsValid() || !S->GetCoffret()) { return false; }
			PorteC = Pres<AHotPointPorteMagasin>(Clients[0], PorteS.Get());
			PorteP = Pres<AHotPointPorteMagasin>(Clients[1], PorteS.Get());
			CoffretC = Pres<AHotPointCoffretMagasin>(Clients[0], S->GetCoffret());
			CoffretP = Pres<AHotPointCoffretMagasin>(Clients[1], S->GetCoffret());
			return PorteC.IsValid() && PorteC->Commerce && PorteP.IsValid() && PorteP->Commerce && CoffretC.IsValid() && CoffretC->Seuil && CoffretP.IsValid()
				&& AHotPointEtatJoueur::De(VoleurS.Get()) && AHotPointEtatJoueur::De(PolicierS.Get());
		}

		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<AWorldSettings> Reglages;
		TSubclassOf<AGameModeBase> ModeAvant;
		int32 Etape = 0;
		bool bPose = false;
		bool bPres = false;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
		double DebutS = 0.0;
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<APawn> VoleurS, VoleurC, PolicierS, PolicierC;
		TWeakObjectPtr<AHotPointCommerce> Magasin;
		TWeakObjectPtr<AHotPointSuperette> S;
		TWeakObjectPtr<AHotPointPorteMagasin> PorteS, PorteC, PorteP;
		TWeakObjectPtr<AHotPointCoffretMagasin> CoffretC, CoffretP;
		TWeakObjectPtr<AHotPointObjectif> Point;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointSuperetteReseau, "HotPoint.L04.Reseau.Superette", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointSuperetteReseau::RunTest(const FString&)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointSuperetteReseau::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
