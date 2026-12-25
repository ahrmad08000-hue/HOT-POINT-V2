#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Player/HotPointPersonnage.h"
#include "Salon/HotPointSalon.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Vehicles/Habillage/HotPointStationnement.h"

namespace HotPointGarageVille
{
	class FEssai : public IAutomationLatentCommand
	{
	public:
		explicit FEssai(FAutomationTestBase* InTest) : Test(InTest) {}

		bool Update() override
		{
			if (FPlatformTime::Seconds() - Debut > 100.)
			{
				Test->AddError(FString::Printf(TEXT("Délai dépassé à l’étape %d du garage"), Etape));
				return true;
			}
			UWorld* Serveur = nullptr;
			TArray<UWorld*> Clients;
			for (const FWorldContext& C : GEngine->GetWorldContexts())
			{
				UWorld* W = C.World();
				if (!W || C.WorldType != EWorldType::PIE || !W->HasBegunPlay()) continue;
				if (W->GetNetMode() == NM_DedicatedServer) Serveur = W;
				if (W->GetNetMode() == NM_Client) Clients.Add(W);
			}
			if (!Serveur || Clients.Num() != 2) return false;
			TArray<AHotPointPersonnage*> Joueurs;
			for (FConstPlayerControllerIterator It = Serveur->GetPlayerControllerIterator(); It; ++It)
			{
				if (It->Get() && Cast<AHotPointPersonnage>(It->Get()->GetPawn()))
					Joueurs.Add(CastChecked<AHotPointPersonnage>(It->Get()->GetPawn()));
			}
			if (Joueurs.Num() != 2) return false;
			if (Etape == 0)
			{
				for (AHotPointPersonnage* P : Joueurs)
				{
					const UHotPointSalon* S = UHotPointSalon::De(P);
					if (!S || !S->GetVoitureDePartie()) return false;
				}
				Test->TestTrue(TEXT("Deux départs séparés de 300 m"), FVector::Dist2D(Joueurs[0]->GetActorLocation(), Joueurs[1]->GetActorLocation()) >= 30000.);
				for (AHotPointPersonnage* P : Joueurs)
				{
					AHotPointVoiture* V = UHotPointSalon::De(P)->GetVoitureDePartie();
					Test->TestTrue(TEXT("Voiture du garage à proximité"), FVector::Dist2D(P->GetActorLocation(), V->GetActorLocation()) <= 1020.);
					Test->TestFalse(TEXT("Pas de vol avec la clé"), V->DoitForcer(P));
					Test->TestEqual(TEXT("Déverrouillage"), V->DureeMontee(P, 2.f), 0.5f);
					AHotPointPersonnage* Rival = P == Joueurs[0] ? Joueurs[1] : Joueurs[0];
					Test->TestTrue(TEXT("Pas de clé pour le rival"), V->DoitForcer(Rival));
					Test->TestEqual(TEXT("Vol maintenu"), V->DureeMontee(Rival, 2.f), 2.f);
				}
				Etape = 1;
			}
			if (Etape == 1)
			{
				for (UWorld* C : Clients)
				{
					const APlayerController* PC = C->GetFirstPlayerController();
					const APawn* P = PC ? PC->GetPawn() : nullptr;
					if (!P || !P->GetPlayerState()) return false;
					int32 Cles = 0;
					for (TActorIterator<AHotPointVoiture> It(C); It; ++It)
					{
						if (It->ALesCles(P) && FVector::Dist2D(It->GetActorLocation(), P->GetActorLocation()) < 1100.) ++Cles;
					}
					if (Cles == 0) return false;
					Test->TestEqual(TEXT("Une seule clé répliquée par joueur"), Cles, 1);
				}
				for (int32 I = 0; I < 2; ++I)
				{
					const FVector Lieu = Rue + FVector(-470, 160 + I * 160, 105);
					if (!Joueurs[I]->TeleportTo(Lieu, FRotator::ZeroRotator))
					{
						Test->AddError(TEXT("Accès à la place de rue impossible"));
						return true;
					}
				}
				Etape = 2;
				return false;
			}
			auto RueActive = [this](UWorld* W)
			{
				AHotPointVoiture* V = nullptr;
				for (TActorIterator<AHotPointVoiture> It(W); It; ++It)
				{
					if (!It->bModeleDeRue || FVector::Dist2D(It->GetActorLocation(), Rue) > 75.) continue;
					Test->TestNull(TEXT("Pas de doublon sur une place"), V);
					V = *It;
				}
				return V;
			};
			if (Etape == 2)
			{
				for (UWorld* W : {Serveur, Clients[0], Clients[1]})
				{
					AHotPointVoiture* V = RueActive(W);
					if (!V || V->GetNomCarrosserie() != TEXT("Volute_Pastille")) return false;
					Test->TestTrue(TEXT("Place civile volable"), V->bGaree && !V->EstPolice());
				}
				AHotPointVoiture* V = RueActive(Serveur);
				const FVector Cote = V->GetActorLocation() - V->GetActorRightVector() * 165. + FVector(0,0,45);
				Joueurs[0]->TeleportTo(Cote, (V->GetActorLocation() - Cote).Rotation());
				// Interagir est la fin du maintien côté serveur, une fois la durée vérifiée.
				V->Interagir(Joueurs[0]);
				Test->TestTrue(TEXT("Le conducteur prend la voiture de rue"), V->GetController() && !V->bGaree);
				return true;
			}
			return false;
		}

	private:
		FAutomationTestBase* Test;
		const FVector Rue = FVector(-22767, -61958, 0);          // CITADINE_1 de VoituresGarees_VilleNeuve.csv (25/12, ville D)
		double Debut = FPlatformTime::Seconds();
		int32 Etape = 0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointGarageVilleTest, "HotPoint.TC1.GarageVille", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointGarageVilleTest::RunTest(const FString& Parameters)
{
	if (!FEditorFileUtils::LoadMap(TEXT("/Game/VilleNeuve/L_VilleNeuve"), false, false)) return false;
	ULevelEditorPlaySettings* R = NewObject<ULevelEditorPlaySettings>();
	R->SetPlayNetMode(PIE_Client);
	R->SetRunUnderOneProcess(true);
	R->SetPlayNumberOfClients(2);
	R->bLaunchSeparateServer = false;
	auto& E = R->NetworkEmulationSettings;
	E.bIsNetworkEmulationEnabled = true;
	E.EmulationTarget = NetworkEmulationTarget::Client;
	E.CurrentProfile = TEXT("Custom");
	E.OutPackets.MinLatency = E.OutPackets.MaxLatency = 100;
	E.InPackets.MinLatency = E.InPackets.MaxLatency = 100;
	E.OutPackets.PacketLossPercentage = E.InPackets.PacketLossPercentage = 1;
	R->AddToRoot();
	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = R;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(HotPointGarageVille::FEssai(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}
#endif
