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
#include "GameFramework/GameNetworkManager.h"
#include "Kismet/GameplayStatics.h"
#include "Salon/HotPointLobby.h"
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
		FCommande(FAutomationTestBase* InTest, TWeakObjectPtr<AWorldSettings> InReglages, TSubclassOf<AGameModeBase> InMode, bool bInTricheur)
			: Test(InTest), Reglages(InReglages), ModeAvant(InMode), bTricheur(bInTricheur) {}

		virtual bool Update() override
		{
			const bool bFini = Avancer();
			if (bFini)
			{
				if (Reglages.IsValid()) { Reglages->DefaultGameMode = ModeAvant; }
				if (bTricheur) { UHotPointLobby::ForcerActif(TOptional<bool>()); Parade(true); }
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
			if (bTricheur) { return Tricher(Depuis); }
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
				// 3. un civil devant le voleur, qui sort son arme et ne vise pas (T60 : il commence les mains vides)
				CastChecked<AHotPointJoueurFPS>(AS.Get())->EquiperFPS(1);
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

		/** Le voleur a une machine trafiquée : tout part de chez lui, on regarde ce que le serveur en fait */
		bool Tricher(double Depuis)
		{
			UHotPointSalon* S = UHotPointSalon::De(AS->GetPlayerState());
			UHotPointSalon* C = UHotPointSalon::De(AC->GetPlayerState());
			APlayerController* PC = Cast<APlayerController>(AC->GetController());
			const FName Soin(TEXT("SOIN_PANSEMENT"));
			switch (Etape)
			{
			case 1:
				if ((!S || !C || Depuis < 2.0) && Depuis < 15.0) { return false; }
				if (!S || !C || !PC) { Test->AddError(TEXT("pas de salon sur le voleur")); return true; }
				S->ServeurDonnerArgent(5000, 5000);
				Objets = S->Possede(Soin);
				// 1. quarante achats d'un coup (la boutique est ouverte : sans lobby, rien d'autre ne les retient)
				for (int32 I = 0; I < 40; ++I) { C->DemanderAchat(Soin); }
				Passer();
				return false;
			case 2:
			{
				if (Depuis < 2.0) { return false; }
				Voir(S->Possede(Soin) - Objets == 15, FString::Printf(TEXT("40 demandes d'un coup : %d servies (15 par seconde)"), S->Possede(Soin) - Objets));
				Objets = S->Possede(Soin);
				ChoixAvant = S->GetChoix().Objets.Num();
				// 2. il est en ville et passe quand même des commandes à la boutique
				UHotPointLobby* L = UHotPointLobby::Get(Serveur.Get());
				if (!L) { Test->AddError(TEXT("pas de lobby")); return true; }
				FHotPointLobbyRegles& R = const_cast<FHotPointLobbyRegles&>(L->GetRegles());
				const int32 Id = AS->GetPlayerState()->GetPlayerId();
				R.Arriver(Id, TEXT("REVUE"), 1);
				R.Membre(Id)->bEnVille = true;
				UHotPointLobby::ForcerActif(true);
				Commander(C, Soin);
				Passer();
				return false;
			}
			case 3:
				if (Depuis < 1.5) { return false; }
				Voir(S->Possede(Soin) == Objets && S->GetChoix().Objets.Num() == ChoixAvant, FString::Printf(TEXT("en ville : ni achat (%d, %d avant) ni changement de matériel"), S->Possede(Soin), Objets));
				const_cast<FHotPointLobbyRegles&>(UHotPointLobby::Get(Serveur.Get())->GetRegles()).Membre(AS->GetPlayerState()->GetPlayerId())->bEnVille = false;
				UHotPointLobby::Get(Serveur.Get())->EssaiCanal(AS->GetPlayerState(), true);
				Commander(C, Soin);
				Passer();
				return false;
			case 4:
				if (Depuis < 1.5) { return false; }
				Voir(S->Possede(Soin) == Objets + 1 && S->GetChoix().Objets.Num() == 1, TEXT("au lobby : les mêmes demandes passent"));
				// T103, T104 : le garage par le canal du lobby : tout part de chez lui, le serveur juge
				S->ServeurDefinirNiveau(false, 8);
				S->ServeurDonnerArgent(0, 10000 - S->GetArgentPropre());
				if (AHotPointLobbyJoueur* Canal = AHotPointLobbyJoueur::Local(AC->GetWorld()))
				{
					Canal->ServerDemander(EHotPointDemandeLobby::Revendre, TEXT("VOITURE_Taipan"), 0, nullptr); // pas à lui
					Canal->ServerDemander(EHotPointDemandeLobby::Assurer, TEXT("VOITURE_Taipan"), 1, nullptr);
					Canal->ServerDemander(EHotPointDemandeLobby::AcheterExpress, TEXT("VOITURE_Taipan"), 0, nullptr); // niveau 14
					Canal->ServerDemander(EHotPointDemandeLobby::AcheterExpress, TEXT("VOITURE_car_017"), 0, nullptr);
					Canal->ServerDemander(EHotPointDemandeLobby::Assurer, TEXT("VOITURE_car_017"), 1, nullptr);
					Canal->ServerDemander(EHotPointDemandeLobby::Acheter, TEXT("VOITURE_car_051"), 0, nullptr);
				}
				else { Test->AddError(TEXT("pas de canal du lobby chez lui")); }
				Passer();
				return false;
			case 5:
			{
				if (Depuis < 1.5) { return false; }
				const FHotPointStock* Chez = C->EnReserve(TEXT("VOITURE_car_017"));
				const FHotPointStock* Commandee = C->EnReserve(TEXT("VOITURE_car_051"));
				Voir(S->Possede(TEXT("VOITURE_Taipan")) == 0 && S->GetArgentPropre() == 10000 - (3000 + 340 + 300) - (1100 + 188), FString::Printf(TEXT("garage : seules les deux voitures permises sont payées (%d $ restent)"), S->GetArgentPropre()));
				Voir(Chez && Chez->bAssuree && Chez->Attente == 0 && Commandee && Commandee->Attente == 1 && C->GetArgentPropre() == S->GetArgentPropre(), TEXT("il voit chez lui : l'une livrée et assurée, l'autre en route, son argent juste"));
				FString Refus;
				Voir(!C->ServeurRevendre(TEXT("VOITURE_car_017"), &Refus) && !C->ServeurAssurer(TEXT("VOITURE_car_051"), true, &Refus), TEXT("sa machine ne décide de rien seule"));
				for (int32 I = 0; I < 3; ++I) { if (AHotPointLobbyJoueur* Canal = AHotPointLobbyJoueur::Local(AC->GetWorld())) { Canal->ServerDemander(EHotPointDemandeLobby::Revendre, TEXT("VOITURE_car_017"), 0, nullptr); } }
				Passer();
				return false;
			}
			case 6:
				if (Depuis < 1.5) { return false; }
				Voir(S->Possede(TEXT("VOITURE_car_017")) == 0 && S->GetArgentPropre() == 10000 - 3640 - 1288 + 1350, TEXT("trois demandes de revente : une seule voiture, payée une fois"));
				UHotPointLobby::Get(Serveur.Get())->EssaiCanal(AS->GetPlayerState(), false);
				UHotPointLobby::ForcerActif(TOptional<bool>());
				// 3. il prend le nom d'un autre, puis fait écrire son profil
				Case = S->CaseSauvegarde();
				PC->SetName(TEXT("RevueVictime"));
				Passer();
				return false;
			case 7:
				if (AS->GetPlayerState()->GetPlayerName() != TEXT("RevueVictime") && Depuis < 5.0) { return false; }
				Voir(AS->GetPlayerState()->GetPlayerName() == TEXT("RevueVictime"), TEXT("le serveur a bien pris le nouveau nom"));
				C->DemanderAchat(Soin);
				Passer();
				return false;
			case 8:
				if (Depuis < 1.5) { return false; }
				Voir(S->Possede(Soin) == Objets + 2, TEXT("l'achat d'après est servi"));
				Voir(S->CaseSauvegarde() == Case && UGameplayStatics::DoesSaveGameExist(Case, 0) && !UGameplayStatics::DoesSaveGameExist(TEXT("HotPointSalon_RevueVictime"), 0),
					TEXT("son profil reste le sien ; celui de l'autre n'est ni lu ni écrit"));
				UGameplayStatics::DeleteGameInSlot(Case, 0); // le profil de cet essai
				Passer();
				return false;
			// 4. son horloge va trois fois trop vite : honnête, puis triche sans la parade (elle marche vraiment), puis avec
			case 9: return Courir(Depuis, 1.f, true, Honnete);
			case 10: return Courir(Depuis, 3.f, false, SansParade);
			case 11: return Courir(Depuis, 3.f, true, AvecParade);
			default:
				Voir(Honnete > 500.0, FString::Printf(TEXT("4 s de course honnête : %.1f m"), Honnete / 100.0));
				Voir(SansParade > Honnete * 2.0, FString::Printf(TEXT("horloge x3, parade éteinte : %.1f m (la triche marche)"), SansParade / 100.0));
				Voir(AvecParade < Honnete * 1.25, FString::Printf(TEXT("horloge x3, parade allumée : %.1f m"), AvecParade / 100.0));
				return true;
			}
		}

		static void Commander(UHotPointSalon* C, FName Article)
		{
			C->DemanderAchat(Article);
			FHotPointChoixSalon Choix;
			FHotPointStock Un;
			Un.Article = Article;
			Un.Quantite = 1;
			Choix.Objets = { Un };
			C->DemanderChoix(Choix);
		}

		static void Parade(bool bAllumee) { GetMutableDefault<AGameNetworkManager>()->bMovementTimeDiscrepancyDetection = bAllumee; }

		/** Court 4 s vers l'est depuis sa machine ; la distance est celle du serveur. Ne finit jamais l'essai */
		bool Courir(double Depuis, float Horloge, bool bParade, double& Distance)
		{
			if (Depart.IsZero())
			{
				Parade(bParade);
				Placer(AS.Get(), 500.f, -6500.f);
				Depart = AS->GetActorLocation();
				return false;
			}
			if (Depuis < 1.5) { return false; }
			if (Depuis < 5.5)
			{
				AC->CustomTimeDilation = Horloge;
				AC->AddMovementInput(FVector::ForwardVector, 1.f, true);
				return false;
			}
			AC->CustomTimeDilation = 1.f;
			if (Depuis < 7.0) { return false; }
			Distance = FVector::Dist2D(AS->GetActorLocation(), Depart);
			Depart = FVector::ZeroVector;
			Passer();
			return false;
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
		bool bTricheur = false;
		int32 Objets = 0;
		int32 ChoixAvant = 0;
		FString Case;
		FVector Depart = FVector::ZeroVector;
		double Honnete = 0.0;
		double SansParade = 0.0;
		double AvecParade = 0.0;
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

static bool HotPointRevueLancer(FAutomationTestBase* Test, bool bTricheur)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointRevue::FCommande(Test, Carte, ModeAvant, bTricheur));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointRevueReseau, "HotPoint.Revue.JoueurActuel", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointRevueReseau::RunTest(const FString&) { return HotPointRevueLancer(this, false); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointRevueTricheur, "HotPoint.Revue.Tricheur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointRevueTricheur::RunTest(const FString&) { return HotPointRevueLancer(this, true); }

#endif
