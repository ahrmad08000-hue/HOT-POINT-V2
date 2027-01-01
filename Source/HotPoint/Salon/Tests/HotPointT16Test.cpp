// T16 : l'atelier d'armes et les accessoires (fiche TASKS/T16-atelier-armes.md).
// HotPoint.T16.Regles : les données. HotPoint.T16.Reseau : serveur dédié et deux clients ; acheter, monter, partir, perdre.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Core/HotPointEtatJoueur.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "FileHelpers.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HotPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "Partie/HotPointPartie.h"
#include "Planque/HotPointPlanque.h"
#include "Player/HotPointJoueurFPS.h"
#include "PlayInEditorDataTypes.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Weapons/HotPointMods.h"

namespace HotPointT16
{
	static const FName Mitraillette(TEXT("MITRAILLETTE"));
	static const FName Silencieux(TEXT("MOD_SILENCIEUX"));
	static const FName Chargeur(TEXT("MOD_CHARGEUR_ETENDU"));
	static const FName PointRouge(TEXT("MOD_POINT_ROUGE"));
	static const FName Lunette(TEXT("MOD_LUNETTE_8X"));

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
				Passer();
				return false;
			}
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			APlayerState* Etat = EtatVoleur.Get();
			UHotPointSalon* Salon = Etat ? UHotPointSalon::De(Etat) : nullptr;
			UHotPointPlanque* Planque = Etat ? UHotPointPlanque::De(Etat) : nullptr;
			if (!Salon || !Planque) { return Depuis > 15.0 ? (Test->AddError(TEXT("pas de salon ou de planque")), true) : false; }
			FString Raison;
			// le résultat est calculé avant d'entrer ici : la raison lue est bien la sienne
			const auto Fait = [this, &Raison](bool bVrai, const FString& Quoi) { Voir(bVrai, Raison.IsEmpty() ? Quoi : Quoi + TEXT(" : ") + Raison); Raison.Reset(); };
			switch (Etape)
			{
			case 1:
			{
				if (Depuis < 2.0) { return false; }
				Salon->ServeurProfilNeuf();
				Planque->ServeurProfilNeuf();
				Salon->ServeurDefinirNiveau(false, 16, false);
				Salon->ServeurDonnerArgent(50000, 50000);
				for (const FName Article : { FName(TEXT("ARME_MITRAILLETTE_V")), Silencieux, Chargeur, PointRouge, Lunette })
				{
					Fait(Salon->ServeurAcheter(Article, &Raison), TEXT("achat ") + Article.ToString());
				}
				Fait(!Salon->ServeurMonter(Mitraillette, Silencieux, &Raison), TEXT("sans établi, rien ne se monte"));
				Fait(Planque->ServeurConstruire(TEXT("ETABLI"), &Raison), TEXT("établi lancé"));
				Fait(Planque->ServeurFinir(TEXT("ETABLI"), &Raison), TEXT("établi prêt"));
				Voir(Salon->PlacesEtabli() == 1, FString::Printf(TEXT("établi niveau 1 : un accessoire (%d)"), Salon->PlacesEtabli()));
				Fait(!Salon->ServeurMonter(Mitraillette, Lunette, &Raison), TEXT("refusé : lunette de précision sur la mitraillette"));
				Fait(!Salon->ServeurMonter(TEXT("FUSIL_ASSAUT"), Silencieux, &Raison), TEXT("refusé : une arme qu'il n'a pas"));
				Fait(Salon->ServeurMonter(Mitraillette, Silencieux, &Raison) && Salon->Possede(Silencieux) == 0, TEXT("silencieux monté : il quitte la réserve"));
				Fait(!Salon->ServeurMonter(Mitraillette, Chargeur, &Raison), TEXT("niveau 1 : pas de deuxième accessoire"));
				Planque->ServeurDonnerButin(TEXT("CARTOUCHES"), 5);
				Fait(Planque->ServeurConstruire(TEXT("ETABLI"), &Raison) && Planque->ServeurFinir(TEXT("ETABLI"), &Raison), TEXT("établi niveau 2"));
				Fait(Salon->ServeurMonter(Mitraillette, Chargeur, &Raison), TEXT("chargeur étendu monté"));
				Fait(Salon->ServeurDemonter(Mitraillette, Chargeur, &Raison) && Salon->Possede(Chargeur) == 1, TEXT("démonté : il revient en réserve"));
				Fait(Salon->ServeurMonter(Mitraillette, Chargeur, &Raison), TEXT("remonté"));
				// triche : monter deux fois le même, ou un accessoire inventé
				Voir(!Salon->ServeurMonter(Mitraillette, Chargeur, &Raison) && !Salon->ServeurMonter(Mitraillette, TEXT("MOD_INVENTE"), &Raison), TEXT("ni doublon ni accessoire inventé"));
				Passer();
				return false;
			}
			case 2:
			{
				// son écran reçoit ses montages (le client lit la copie de son état)
				const UHotPointSalon* Chez = UHotPointSalon::De(EtatDe(VoleurC->GetWorld(), Etat));
				if ((!Chez || Chez->ModsDe(Mitraillette).Num() != 2) && Depuis < 5.0) { return false; }
				Voir(Chez && Chez->ModsDe(Mitraillette).Num() == 2, TEXT("le joueur voit ses deux accessoires montés"));
				FHotPointChoixSalon Choix;
				Choix.Arme = TEXT("ARME_MITRAILLETTE_V");
				Fait(Salon->ServeurChoisir(Choix, &Raison) && Salon->ServeurLancer(&Raison), TEXT("départ avec la mitraillette"));
				Reapparaitre();
				Passer();
				return false;
			}
			case 3:
			{
				VoleurS = Etat->GetPawn();
				VoleurC = VoleurS.IsValid() ? PionLocal(ClientVoleur.Get()) : nullptr;
				const bool bPret = VoleurS.IsValid() && VoleurC.IsValid() && Salon->EstApplique() && HotPointMods::PortesPar(VoleurS.Get(), Mitraillette).Num() == 2
					&& HotPointMods::PortesPar(VoleurC.Get(), Mitraillette).Num() == 2;
				const APawn* VuParPolice = PionVu(ClientPolicier.Get(), Etat);
				if ((!bPret || !VuParPolice || HotPointMods::PortesPar(VuParPolice, Mitraillette).Num() != 2) && Depuis < 15.0) { return false; }
				Voir(bPret, TEXT("en ville : les deux accessoires sont sur lui, chez le serveur et chez lui"));
				Voir(VuParPolice && HotPointMods::PortesPar(VuParPolice, Mitraillette).Contains(Silencieux), TEXT("le policier voit chez lui le silencieux du voleur"));
				if (!bPret) { return true; }
				const FHotPointEffetsMods E = HotPointMods::DuPersonnage(VoleurS.Get(), Mitraillette);
				Voir(E.Bruit < 0.3f && E.Flash == 0.f && E.Degats < 0.95f, FString::Printf(TEXT("silencieux : bruit ×%.2f, flamme ×%.2f, dégâts ×%.2f"), E.Bruit, E.Flash, E.Degats));
				const UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(VoleurS.Get());
				const int32* Balles = Mu ? Mu->GetRegistre().Chargeurs.Find(Mitraillette) : nullptr;
				Voir(Balles && *Balles == 45, FString::Printf(TEXT("chargeur étendu : %d balles au lieu de 30"), Balles ? *Balles : -1));
				// il sort vivant : il garde tout
				Salon->ServeurRendreEquipement(VoleurS.Get());
				Voir(Salon->ModsDe(Mitraillette).Num() == 2 && Salon->Possede(TEXT("ARME_MITRAILLETTE_V")) == 1, TEXT("sorti vivant : l'arme revient avec ses deux accessoires"));
				FHotPointChoixSalon Encore;
				Encore.Arme = TEXT("ARME_MITRAILLETTE_V");
				Fait(Salon->ServeurChoisir(Encore, &Raison) && Salon->ServeurLancer(&Raison), TEXT("deuxième départ"));
				Reapparaitre();
				Passer();
				return false;
			}
			case 4:
			{
				VoleurS = Etat->GetPawn();
				const bool bPret = VoleurS.IsValid() && Salon->EstApplique() && HotPointMods::PortesPar(VoleurS.Get(), Mitraillette).Num() == 2;
				if (!bPret && Depuis < 15.0) { return false; }
				Voir(bPret, TEXT("deuxième partie : les accessoires sont de nouveau sur lui"));
				// il ne sort pas : l'arme et ses accessoires sont perdus
				Salon->ServeurPerdreEquipement(VoleurS.Get());
				Voir(Salon->ModsDe(Mitraillette).Num() == 0 && Salon->Possede(Silencieux) == 0, TEXT("arme perdue : les accessoires montés partent avec elle"));
				UGameplayStatics::DeleteGameInSlot(Salon->CaseSauvegarde(), 0);
				return true;
			}
			default:
				return true;
			}
		}

		void Reapparaitre()
		{
			APlayerController* PC = VoleurS.IsValid() ? Cast<APlayerController>(VoleurS->GetController()) : nullptr;
			if (!PC) { return; }
			PC->UnPossess();
			VoleurS->Destroy();
			if (AGameModeBase* Mode = Serveur->GetAuthGameMode()) { Mode->RestartPlayer(PC); }
		}

		static void Camp(UHotPointPartie* P, APawn* Pion, EHotPointEquipe E)
		{
			AHotPointEtatJoueur::De(Pion)->ServeurDefinirEquipe(E);
			P->ServeurDefinirCamp(Pion->GetPlayerState(), E);
		}

		/** Le même joueur, dans le monde d'un client */
		static APlayerState* EtatDe(UWorld* W, const APlayerState* Lui)
		{
			const AGameStateBase* G = W ? W->GetGameState() : nullptr;
			for (APlayerState* PS : G ? ToRawPtrTArrayUnsafe(G->PlayerArray) : TArray<APlayerState*>())
			{
				if (PS && Lui && PS->GetPlayerId() == Lui->GetPlayerId()) { return PS; }
			}
			return nullptr;
		}
		static APawn* PionVu(UWorld* W, const APlayerState* Lui) { APlayerState* PS = EtatDe(W, Lui); return PS ? PS->GetPawn() : nullptr; }
		static APawn* PionLocal(UWorld* W) { const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr; return PC ? PC->GetPawn() : nullptr; }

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
			ClientVoleur = Clients[0];
			ClientPolicier = Clients[1];
			VoleurC = Cast<AHotPointJoueurFPS>(PionLocal(Clients[0]));
			APawn* PolicierC = Cast<AHotPointJoueurFPS>(PionLocal(Clients[1]));
			if (!VoleurC.IsValid() || !PolicierC) { return false; }
			VoleurS = PionVu(Serveur.Get(), VoleurC->GetPlayerState());
			PolicierS = PionVu(Serveur.Get(), PolicierC->GetPlayerState());
			if (!VoleurS.IsValid() || !PolicierS.IsValid() || !AHotPointEtatJoueur::De(VoleurS.Get()) || !AHotPointEtatJoueur::De(PolicierS.Get())) { return false; }
			EtatVoleur = VoleurS->GetPlayerState();
			return true;
		}

		void Voir(bool bVrai, const FString& Quoi) const
		{
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T16 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
		}

		void Passer()
		{
			++Etape;
			DebutEtape = FPlatformTime::Seconds();
		}

		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<AWorldSettings> Reglages;
		TSubclassOf<AGameModeBase> ModeAvant;
		int32 Etape = 0;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
		TWeakObjectPtr<UWorld> Serveur, ClientVoleur, ClientPolicier;
		TWeakObjectPtr<APawn> VoleurS, VoleurC, PolicierS;
		TWeakObjectPtr<APlayerState> EtatVoleur;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT16Regles, "HotPoint.T16.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT16Regles::RunTest(const FString&)
{
	HotPointMods::Recharger();
	HotPointBoutique::Recharger();
	TArray<FString> Erreurs;
	TestTrue(TEXT("Data/Mods.csv cohérent"), HotPointMods::Verifier(Erreurs));
	for (const FString& E : Erreurs) { AddError(E); }
	TestEqual(TEXT("quinze accessoires"), HotPointMods::Liste().Num(), 15);
	for (const HotPointMods::FMod& M : HotPointMods::Liste())
	{
		TestNotNull(M.Nom.ToString() + TEXT(" : en vente"), HotPointBoutique::Trouver(M.Nom));
		if (!M.Maillage.IsEmpty()) { TestNotNull(M.Nom.ToString() + TEXT(" : son modèle"), LoadObject<UObject>(nullptr, *M.Maillage)); }
		for (const FName Arme : M.Armes)
		{
			HotPointMods::FPlaces P;
			TestTrue(M.Nom.ToString() + TEXT(" : une place sur ") + Arme.ToString(), HotPointMods::Places(Arme, P));
		}
	}
	const FHotPointEffetsMods S = HotPointMods::Cumuler({ HotPointT16::Silencieux });
	TestTrue(TEXT("silencieux : bruit ÷4, −10 % de dégâts, plus de flamme"), FMath::IsNearlyEqual(S.Bruit, 0.25f) && FMath::IsNearlyEqual(S.Degats, 0.9f) && S.Flash == 0.f);
	TestEqual(TEXT("chargeur étendu : 12 balles deviennent 18"), HotPointMods::Chargeur(12, HotPointMods::Cumuler({ HotPointT16::Chargeur })), 18);
	TestEqual(TEXT("sans accessoire : 12 restent 12"), HotPointMods::Chargeur(12, HotPointMods::Cumuler({})), 12);
	for (const TCHAR* Module : { TEXT("ETABLI"), TEXT("ETABLI_P") })
	{
		const HotPointPlanque::FModule* M = HotPointPlanque::Trouver(Module);
		if (TestTrue(FString(Module) + TEXT(" : trois niveaux"), M && M->Niveaux.Num() == 3))
		{
			for (int32 I = 0; I < 3; ++I) { TestEqual(FString(Module) + TEXT(" : accessoires par arme"), FMath::RoundToInt(M->Niveaux[I].Valeur), I + 1); }
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT16Reseau, "HotPoint.T16.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT16Reseau::RunTest(const FString&)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT16::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
