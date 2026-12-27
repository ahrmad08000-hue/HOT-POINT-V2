// 27/12 (fiche TASKS/POURSUITE-2712.md) : tirer à travers les vitres, sortir un conducteur, crocheter ou casser.
//   HotPoint.POURSUITE.Vitres : serveur dédié + 2 clients, 100 ms et 1 % de pertes.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Circulation/HotPointCirculationSousSysteme.h"
#include "Circulation/HotPointVoitureCirculation.h"
#include "Circulation/Tests/HotPointTM4Outils.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Equipement/HotPointArmure.h"
#include "FileHelpers.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HotPoint.h"
#include "Materials/MaterialInterface.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointFoule.h"
#include "Partie/HotPointPartie.h"
#include "Piste/HotPointPiste.h"
#include "PlayInEditorDataTypes.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointBalleVitres.h"
#include "Weapons/HotPointSante.h"

namespace HotPointVitresEssai
{
	class FReseau : public IAutomationLatentCommand
	{
	public:
		FReseau(FAutomationTestBase* InTest, TWeakObjectPtr<AWorldSettings> InReglages, TSubclassOf<AGameModeBase> InMode) : Test(InTest), Reglages(InReglages), ModeAvant(InMode) {}
		virtual bool Update() override
		{
			const bool bFini = Avancer();
			if (bFini && Reglages.IsValid()) { Reglages->DefaultGameMode = ModeAvant; }
			return bFini;
		}

	private:
		static FVector Ici(double X, double Y, double Z = 0.0) { return FVector(18000.0 + X, 8000.0 + Y, 20000.0 + Z); }
		static void Dalle(UWorld* W)
		{
			AActor* A = W->SpawnActor<AActor>();
			UBoxComponent* B = NewObject<UBoxComponent>(A);
			B->SetMobility(EComponentMobility::Static);
			B->InitBoxExtent(FVector(8000.f, 6000.f, 50.f));
			B->SetCollisionProfileName(TEXT("BlockAll"));
			B->SetWorldLocation(FVector(20000.f, 8000.f, 19950.f));
			A->SetRootComponent(B);
			B->RegisterComponent();
		}
		static APawn* Chez(UWorld* W, const APlayerState* Lui)
		{
			for (APlayerState* PS : ToRawPtrTArrayUnsafe(W->GetGameState()->PlayerArray)) { if (PS && Lui && PS->GetPlayerId() == Lui->GetPlayerId()) { return PS->GetPawn(); } }
			return nullptr;
		}
		static AHotPointVoiture* Voiture(UWorld* W, const FVector& Sol, bool bGaree, FName Type = TEXT("CIVILE_SPORT"))
		{
			const FTransform Ou(FRotator::ZeroRotator, Sol + FVector(0.0, 0.0, 60.0));
			AHotPointVoiture* V = W->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Ou, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			V->bGaree = bGaree;
			V->TypeVoiture = Type;
			V->FinishSpawning(Ou);
			return V;
		}
		void Voir(bool b, const FString& Quoi) { if (b) { UE_LOG(LogHotPoint, Display, TEXT("VITRES vu : %s"), *Quoi); } else { Test->AddError(Quoi); } }
		void Passer() { ++Etape; DebutEtape = FPlatformTime::Seconds(); }
		static float Corps(const APawn* P)
		{
			const UHotPointArmure* G = P->FindComponentByClass<UHotPointArmure>();
			return P->FindComponentByClass<UHotPointSante>()->GetSante() + (G ? G->GetArmure() : 0.f);
		}
		bool Trouver()
		{
			TArray<UWorld*> Clients;
			for (const FWorldContext& C : GEngine->GetWorldContexts())
			{
				UWorld* W = C.World();
				if (C.WorldType != EWorldType::PIE || !W) { continue; }
				if (W->GetNetMode() == NM_DedicatedServer) { S = W; }
				else if (W->GetNetMode() == NM_Client) { Clients.Add(W); }
			}
			if (!S.IsValid() || Clients.Num() < 2) { return false; }
			WA = Clients[0];
			WB = Clients[1];
			const auto Pion = [](UWorld* W) { const APlayerController* PC = W->GetFirstPlayerController(); return PC ? Cast<AHotPointJoueurFPS>(PC->GetPawn()) : nullptr; };
			AC = Pion(WA.Get());
			BC = Pion(WB.Get());
			if (!AC.IsValid() || !BC.IsValid() || !AC->GetPlayerState() || !BC->GetPlayerState()) { return false; }
			AS = Chez(S.Get(), AC->GetPlayerState());
			BS = Chez(S.Get(), BC->GetPlayerState());
			return AS.IsValid() && BS.IsValid() && UHotPointTirPack::De(BS.Get()) && UHotPointMunitionsJoueur::De(BS.Get());
		}
		/** Le tireur (B) tire du serveur, comme le modèle d'arme : de sa tête vers ce point ; vrai si le tir est parti */
		bool Tirer(const FVector& Vers)
		{
			const FVector Oeil = UHotPointArmes::PointDeTir(BS.Get());
			return UHotPointTirPack::De(BS.Get())->ServeurTirer(Oeil, (Vers - Oeil).GetSafeNormal(), true, false, 0.0, TEXT("PISTOLET"));
		}
		static void Poser(APawn* P, const FVector& Ou) { P->SetActorLocation(Ou + FVector(0.0, 0.0, 110.0), false, nullptr, ETeleportType::TeleportPhysics); }

		bool Avancer()
		{
			if (FPlatformTime::Seconds() - Debut > 150.0) { Test->AddError(FString::Printf(TEXT("étape %d : trop long"), Etape)); return true; }
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			switch (Etape)
			{
			case 0:
			{
				if (!Trouver()) { return false; }
				UHotPointPartie* P = UHotPointPartie::Get(S.Get());
				P->ServeurAllerA(300.f);
				// deux voleurs : l'un au volant, l'autre lui tire dessus (le tir ami compte dans ce jeu ; voir Corps)
				for (APawn* J : { AS.Get(), BS.Get() })
				{
					AHotPointEtatJoueur::De(J)->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
					P->ServeurDefinirCamp(J->GetPlayerState(), EHotPointEquipe::Bandit);
				}
				for (UWorld* W : { S.Get(), WA.Get(), WB.Get() }) { Dalle(W); }
				UHotPointPolice::Get(S.Get())->DefinirPlacesPourTest(0);
				Auto = Voiture(S.Get(), Ici(0.0, 0.0), false);
				Poser(AS.Get(), Ici(0.0, -230.0));
				Poser(BS.Get(), Ici(0.0, -800.0));
				UHotPointMunitionsJoueur::De(BS.Get())->ServeurDonnerArme(TEXT("PISTOLET"), 17);
				Passer();
				return false;
			}
			case 1:
			{
				if (Depuis < 3.0) { return false; }
				FString R;
				Voir(UHotPointConduitePack::De(AS.Get())->Monter(Auto.Get(), &R), TEXT("le voleur est au volant ") + R);
				Passer();
				return false;
			}
			case 2:
			{
				if (Depuis < 1.0) { return false; }
				TArray<FHotPointBalle::FAssis> Assis;
				FHotPointBalle::ListerAssis(*S, BS.Get(), Assis);
				Voir(Assis.Num() == 1 && Assis[0].Perso == AS.Get(), TEXT("il est à sa place au volant"));
				if (Assis.Num() != 1) { return true; }
				Tete = Assis[0].Tete;
				Vie = Corps(AS.Get());
				Voir(Tirer(Tete), TEXT("le tir part"));
				Voir(Corps(AS.Get()) < Vie, FString::Printf(TEXT("par la vitre : le conducteur est touché (%.0f points)"), Vie - Corps(AS.Get())));
				Vie = Corps(AS.Get());
				Passer();
				return false;
			}
			case 3:
				if (Depuis < 0.8) { return false; }
				// la portière arrête la balle : la même place, au ras du siège
				Voir(Tirer(FVector(Tete.X, Tete.Y, Auto->GetActorLocation().Z - 5.0)) && Corps(AS.Get()) == Vie, TEXT("dans la portière : il n'est pas touché"));
				Passer();
				return false;
			case 4:
			{
				if (Depuis < 0.8) { return false; }
				Voir(Tirer(Tete + FVector(0.0, 0.0, 75.0)) && Corps(AS.Get()) == Vie, TEXT("au-dessus du toit : rien"));
				// un vitrage entre les deux : la balle le traverse ; un mur l'arrête
				AStaticMeshActor* V = S->SpawnActor<AStaticMeshActor>(Ici(0.0, -500.0, 130.0), FRotator::ZeroRotator);
				V->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				V->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
				V->GetStaticMeshComponent()->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Demo/Materials/M_Glass.M_Glass")));
				V->SetActorScale3D(FVector(4.0, 0.06, 2.6));
				Vitre = V;
				Passer();
				return false;
			}
			case 5:
				if (Depuis < 0.8) { return false; }
				Voir(Tirer(Tete) && Corps(AS.Get()) < Vie, TEXT("à travers une porte vitrée puis la vitre de la voiture : touché"));
				Vie = Corps(AS.Get());
				Vitre->GetStaticMeshComponent()->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")));
				Passer();
				return false;
			case 6:
				if (Depuis < 0.8) { return false; }
				Voir(Tirer(Tete) && Corps(AS.Get()) == Vie, TEXT("un mur arrête toujours la balle"));
				Vitre->Destroy();
				// un policier IA au volant
				Patrouille = Voiture(S.Get(), Ici(900.0, 0.0), false, TEXT("POLICE"));
				Agent = UHotPointPolice::Get(S.Get())->PoserPolicier(Ici(900.0, 260.0), 0.f);
				Passer();
				return false;
			case 7:
			{
				if (Depuis < 1.0) { return false; }
				Voir(Agent.IsValid() && Agent->MonterEnVoiture(Patrouille.Get()), TEXT("un policier IA au volant"));
				Poser(BS.Get(), Ici(900.0, -800.0));
				Passer();
				return false;
			}
			case 8:
			{
				if (Depuis < 1.2) { return false; }
				const APawn* Corps8 = Agent.IsValid() ? Cast<APawn>(Patrouille->GetConducteur()) : nullptr;
				const FHotPointBalle::FAssis* Lui = nullptr;
				TArray<FHotPointBalle::FAssis> Assis;
				FHotPointBalle::ListerAssis(*S, BS.Get(), Assis);
				for (const FHotPointBalle::FAssis& Q : Assis) { if (Q.Perso == Corps8) { Lui = &Q; } }
				if (!Corps8 || !Lui)
				{
					// (à terre, il est déjà sorti)
					Voir(Tirs > 0 && !Patrouille->GetConducteur(), FString::Printf(TEXT("le policier touché %d fois par la vitre est sorti de sa voiture"), Tirs));
					Passer();
					return false;
				}
				const float Avant = Corps(Corps8);
				Tirer(Lui->Tete);
				++Tirs;
				if (Tirs == 1) { Voir(Corps(Corps8) < Avant, TEXT("le policier IA au volant est touché par la vitre")); }
				if (Tirs > 12) { Test->AddError(TEXT("le policier ne tombe pas")); return true; }
				DebutEtape = FPlatformTime::Seconds() - 0.8;
				return false;
			}
			case 9:
			{
				// la circulation : une rue droite sur la dalle, une voiture arrêtée
				if (Depuis < 0.5) { return false; }
				UHotPointCirculationSousSysteme* C = UHotPointCirculationSousSysteme::Get(S.Get());
				Voir(C->Forcer(HotPointTM4Outils::Grille(3, 150.0, TEXT("RUE"), 2, 16.0)), TEXT("les voies d'essai"));
				C->DefinirDensite(0, 0);
				int32 Voie = INDEX_NONE;
				for (int32 I = 0; I < C->GetReseau().NbVoies() && Voie == INDEX_NONE; ++I) { if (!C->GetReseau().Voie(I).bRaccord && C->GetReseau().Voie(I).Longueur > 8000.f) { Voie = I; } }
				const int32 A1 = C->Apparaitre(Voie, 3000.f, 0.f, 5);
				Roule = C->GetVoiture(A1);
				Voir(Roule.IsValid(), TEXT("une voiture de la circulation"));
				if (!Roule.IsValid()) { return true; }
				C->Retenir(A1, 60.f);
				// (sans joueur près d'elle, la circulation la retirerait)
				FHotPointCircJoueur Pres;
				Pres.Lieu = Roule->GetActorLocation();
				Pres.Regard = FVector::ForwardVector;
				C->DefinirJoueursFictifs({ Pres });
				C->DefinirDensite(1, 1);
				Lieu = Pres.Lieu;
				Passer();
				return false;
			}
			case 10:
			{
				if (!Roule.IsValid()) { Test->AddError(TEXT("la voiture de la circulation a disparu")); return true; }
				if (Depuis < 1.0) { return false; }
				const FHotPointCarrosserie* Rue = nullptr;
				for (const auto& P : HotPointCarrosserie::Legeres()) { if (P.Value.TypeGaree == TEXT("BERLINE_1")) { Rue = &P.Value; } }
				Voir(Rue && FMath::IsNearlyEqual(Roule->GetDemiCaisse().X, 0.5 * 467.2 * 1.08, 1.0), FString::Printf(TEXT("8 %% plus grande (%.0f cm de long)"), Roule->GetDemiCaisse().X * 2.0));
				Lieu = Roule->GetActorLocation();
				const FVector Cote = -Roule->GetActorRightVector();
				BS->SetActorLocation(Lieu + Cote * (Roule->GetDemiCaisse().Y + 70.0) + FVector(0.0, 0.0, 60.0), false, nullptr, ETeleportType::TeleportPhysics);
				Passer();
				return false;
			}
			case 11:
			{
				if (Depuis < 0.15) { return false; }
				UHotPointConduitePack* C = UHotPointConduitePack::De(BS.Get());
				Voir(C->PeutSortirConducteur(Roule.Get(), 50.f), TEXT("il est à la portière"));
				const int32 Refus = C->NbVolsRefuses;
				C->ServeurSortirConducteur_Implementation(Roule.Get(), true);
				Voir(C->NbVolsRefuses == Refus + 1 && Roule.IsValid(), TEXT("triche : sans tenir E, refusé"));
				C->ServeurSortirConducteur_Implementation(Roule.Get(), false);
				UHotPointFoule::Get(S.Get())->DefinirAuto(false);
				Passer();
				return false;
			}
			case 12:
			{
				// (il tombe si la rue d'essai n'a pas de sol : on le tient à sa place)
				if (Roule.IsValid()) { BS->SetActorLocation(Lieu - Roule->GetActorRightVector() * (Roule->GetDemiCaisse().Y + 70.0) + FVector(0.0, 0.0, 60.0), false, nullptr, ETeleportType::TeleportPhysics); }
				if (Depuis < 1.4) { return false; }
				UHotPointConduitePack* C = UHotPointConduitePack::De(BS.Get());
				C->ServeurSortirConducteur_Implementation(Roule.Get(), true);
				AHotPointVoiture* N = C->GetVoiture();
				Voir(N && N->bModeleDeRue && N->bVolDiscret && N->GetNomCarrosserie() == TEXT("Kestrane_Escale"), FString::Printf(TEXT("conducteur sorti, il est au volant de la même voiture (%s)"), N ? *N->GetNomCarrosserie() : TEXT("rien")));
				bool bDehors = false;
				for (const AHotPointCivil* Q : UHotPointFoule::Get(S.Get())->Civils()) { bDehors |= FVector::Dist2D(Q->GetActorLocation(), Lieu) < 400.0; }
				Voir(bDehors, TEXT("le conducteur est dehors, à côté"));
				Prise = N;
				Passer();
				return false;
			}
			case 13:
			{
				if (Depuis < 2.0) { return false; }
				const UHotPointConduitePack* C = UHotPointConduitePack::De(BC.Get());
				const AHotPointVoiture* Chez1 = C ? C->GetVoiture() : nullptr;
				Voir(Chez1 && Chez1->bModeleDeRue && Chez1->TeinteRue.A > 0.f, TEXT("chez lui aussi : la même voiture, sa couleur"));
				// une voiture garée : crochetée sans alarme, ou vitre cassée avec
				UHotPointPiste* Piste = UHotPointPiste::Get(S.Get());
				Etat = AS->GetPlayerState(); // (au volant, l'état du joueur est à la voiture)
				if (!Etat.IsValid()) { Etat = UHotPointConduitePack::De(AS.Get())->GetVoiture() ? UHotPointConduitePack::De(AS.Get())->GetVoiture()->GetPlayerState() : nullptr; }
				Piste->ServeurDefinirPalier(Etat.Get(), 4);
				Piste->ServeurEffacer(Etat.Get());
				UHotPointConduitePack::De(AS.Get())->ServeurDescendre_Implementation();
				Garee[0] = Voiture(S.Get(), Ici(-2500.0, 0.0), true);
				Garee[1] = Voiture(S.Get(), Ici(-2500.0, 900.0), true);
				Passer();
				return false;
			}
			case 14:
				if (Depuis < 1.0) { return false; }
				Poser(AS.Get(), Ici(-2500.0, -200.0));
				Passer();
				return false;
			case 15:
				if (Depuis < 0.8) { return false; }
				UHotPointConduitePack::De(AS.Get())->ServeurDebutVol_Implementation(Garee[0].Get(), false);
				Passer();
				return false;
			case 16:
			{
				UHotPointConduitePack* C = UHotPointConduitePack::De(AS.Get());
				if (Depuis < 2.0) { return false; }
				if (!bTot) { bTot = true; C->ServeurMonter_Implementation(Garee[0].Get()); Voir(!C->GetVoiture(), TEXT("crocheter : pas en deux secondes")); C->ServeurDebutVol_Implementation(Garee[0].Get(), false); DebutEtape = FPlatformTime::Seconds() + 2.0; bTot = true; Passer(); }
				return false;
			}
			case 17:
			{
				if (Depuis < 4.2) { return false; }
				UHotPointConduitePack* C = UHotPointConduitePack::De(AS.Get());
				C->ServeurMonter_Implementation(Garee[0].Get());
				Voir(C->GetVoiture() == Garee[0].Get(), TEXT("crochetée en quatre secondes"));
				C->ServeurDescendre_Implementation();
				Passer();
				return false;
			}
			case 18:
				// (palier 4 : une alarme serait traitée en deux secondes)
				if (Depuis < 3.0) { return false; }
				Voir(!UHotPointPiste::Get(S.Get())->GetPointPolice(Etat.Get()), TEXT("crochetée : aucune alarme"));
				Poser(AS.Get(), Ici(-2500.0, 700.0));
				Passer();
				return false;
			case 19:
				if (Depuis < 0.8) { return false; }
				UHotPointConduitePack::De(AS.Get())->ServeurDebutVol_Implementation(Garee[1].Get(), true);
				Passer();
				return false;
			case 20:
			{
				if (Depuis < 1.4) { return false; }
				UHotPointConduitePack* C = UHotPointConduitePack::De(AS.Get());
				C->ServeurMonter_Implementation(Garee[1].Get());
				Voir(C->GetVoiture() == Garee[1].Get(), TEXT("vitre cassée : prise en 1,2 seconde"));
				Passer();
				return false;
			}
			case 21:
			{
				const FHotPointPointChaud* P = UHotPointPiste::Get(S.Get())->GetPointPolice(Etat.Get());
				// (le bris de la vitre, entendu, peut être signalé juste avant)
				bAlarme |= P && P->Source == TEXT("ALARME_VOITURE");
				if (!bAlarme && Depuis < 5.0) { return false; }
				Voir(bAlarme, FString::Printf(TEXT("l'antivol prévient la police (%s)"), P ? *P->Source.ToString() : TEXT("rien")));
				return true;
			}
			default:
				return true;
			}
		}

		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<AWorldSettings> Reglages;
		TSubclassOf<AGameModeBase> ModeAvant;
		int32 Etape = 0;
		int32 Tirs = 0;
		bool bTot = false, bAlarme = false;
		float Vie = 0.f;
		FVector Tete = FVector::ZeroVector, Lieu = FVector::ZeroVector;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = FPlatformTime::Seconds();
		TWeakObjectPtr<UWorld> S, WA, WB;
		TWeakObjectPtr<APawn> AS, BS, AC, BC;
		TWeakObjectPtr<APlayerState> Etat;
		TWeakObjectPtr<AHotPointVoiture> Auto, Patrouille, Prise, Garee[2];
		TWeakObjectPtr<AHotPointPolicierIA> Agent;
		TWeakObjectPtr<AStaticMeshActor> Vitre;
		TWeakObjectPtr<AHotPointVoitureCirculation> Roule;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointVitresReseau, "HotPoint.POURSUITE.Vitres", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointVitresReseau::RunTest(const FString&)
{
	if (!TestTrue(TEXT("carte d'essai"), FEditorFileUtils::LoadMap(TEXT("/Game/Maps/L_Quartier_Proto"), false, false))) { return false; }
	AWorldSettings* Carte = GEditor->GetEditorWorldContext().World()->GetWorldSettings();
	const TSubclassOf<AGameModeBase> ModeAvant = Carte->DefaultGameMode;
	Carte->DefaultGameMode = AHotPointModeFPS::StaticClass();
	ULevelEditorPlaySettings* Jeu = NewObject<ULevelEditorPlaySettings>();
	Jeu->SetPlayNetMode(PIE_Client);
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointVitresEssai::FReseau(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
