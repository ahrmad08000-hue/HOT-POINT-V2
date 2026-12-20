// Essais de la Signature (T65, fiche TASKS/T65-signature.md).
//   HotPoint.T65.Tables    : tables cohérentes ; le jeu donne exactement les chiffres du fichier ; chaque arme a son tir.
//   HotPoint.T65.Regles    : masques, écran, précision d'un détecteur, éveil d'un lieu ; « arme sortie » n'est lue que par les yeux.
//   HotPoint.T65.Reseau    : serveur dédié + 2 joueurs, 100 ms et 1 % de pertes : le serveur lit le tir, aucun des deux clients n'en reçoit rien.
//   HotPoint.T65.Composant : un vrai personnage : posture, tir, action tenue, oubli après sa durée ; un client ne lit ni n'écrit rien.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/Character.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "FileHelpers.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointProfilPartie.h"
#include "PlayInEditorDataTypes.h"
#include "Player/HotPointJeuGameMode.h"
#include "Progression/HotPointProgression.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HotPoint.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Player/HotPointJoueurPack.h"
#include "Signature/HotPointSignature.h"
#include "UI/HotPointTextes.h"

namespace
{
	FHotPointIntensites T65(int32 B, int32 V, int32 M, int32 C, int32 O)
	{
		FHotPointIntensites I;
		I.V[0] = B; I.V[1] = V; I.V[2] = M; I.V[3] = C; I.V[4] = O;
		return I;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT65Tables, "HotPoint.T65.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT65Tables::RunTest(const FString&)
{
	namespace T = HotPointSignatureTables;
	T::Recharger();
	TArray<FString> Erreurs;
	T::Verifier(Erreurs);
	for (const FString& E : Erreurs) { AddError(E); }
	// chaque ligne du fichier, relue à part, se retrouve telle quelle dans le jeu
	TArray<TMap<FString, FString>> Lignes;
	HotPointUI::LireCsv(TEXT("Data/Signature/Emissions.csv"), Lignes);
	TestTrue(TEXT("au moins 30 actions"), Lignes.Num() >= 30);
	for (const TMap<FString, FString>& L : Lignes)
	{
		const FString Nom = L.FindRef(TEXT("Name"));
		const T::FEmission* E = T::Emission(FName(*Nom));
		const auto N = [&L](const TCHAR* C) { return FCString::Atoi(*L.FindRef(C)); };
		TestTrue(Nom + TEXT(" : les chiffres du fichier"), E && E->I == T65(N(TEXT("bruit")), N(TEXT("vue")), N(TEXT("mouvement")), N(TEXT("chaleur")), N(TEXT("ondes"))) && E->DureeS == FCString::Atof(*L.FindRef(TEXT("duree_s"))));
	}
	TestNull(TEXT("une action inconnue n'émet rien"), T::Emission(TEXT("PAS_UNE_ACTION")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT65Regles, "HotPoint.T65.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT65Regles::RunTest(const FString&)
{
	namespace T = HotPointSignatureTables;
	T::Recharger();
	const T::FEmission* Sortie = T::Emission(TEXT("ARME_SORTIE"));
	const T::FEmission* Pistolet = T::Tir(TEXT("PISTOLET"));
	const T::FEmission* Courir = T::Emission(TEXT("COURIR"));
	if (!TestTrue(TEXT("lignes présentes"), Sortie && Pistolet && Courir)) { return false; }

	// la règle d'Ahrmad : une arme sortie ne dévoile jamais la position, parce que rien d'autre que les yeux ne la lit
	for (const TPair<FName, T::FDetecteur>& P : T::Detecteurs())
	{
		if (P.Value.Canal != EHotPointCanal::Vue)
		{
			TestTrue(FString::Printf(TEXT("%s ne lit pas une arme sortie"), *P.Key.ToString()), T::PrecisionM(P.Value, Sortie->I[P.Value.Canal]) < 0.f);
		}
	}
	TestTrue(TEXT("brouillard : une course ne se voit plus, s'entend toujours"), T::Efficace(Courir->I, { FName(TEXT("BROUILLARD")) }) == T65(1, 0, 3, 1, 0));
	TestTrue(TEXT("orage et centre-ville : le tir de pistolet ne s'entend plus"), T::Efficace(Pistolet->I, { FName(TEXT("ORAGE")), FName(TEXT("FOULE")) })[EHotPointCanal::Bruit] == 0);
	TestTrue(TEXT("quartier calme la nuit : le tir s'entend plus"), T::Efficace(Pistolet->I, { FName(TEXT("CALME_NUIT")) })[EHotPointCanal::Bruit] == 3);
	TestTrue(TEXT("… mais le silence reste le silence"), T::Efficace(Sortie->I, { FName(TEXT("CALME_NUIT")) })[EHotPointCanal::Bruit] == 0);
	TestTrue(TEXT("chambre forte : plus rien"), T::Efficace(T65(3, 3, 3, 3, 3), { FName(TEXT("BLINDAGE")) }) == T65(0, 0, 0, 0, 0));
	TestTrue(TEXT("jamais plus de 3"), T::Efficace(T65(3, 0, 0, 0, 0), { FName(TEXT("CALME_NUIT")) })[EHotPointCanal::Bruit] == 3);

	const T::FDetecteur* Gonio = T::Detecteur(TEXT("GONIOMETRE"));
	if (TestNotNull(TEXT("goniomètre"), Gonio))
	{
		TestEqual(TEXT("émission faible : 120 m"), T::PrecisionM(*Gonio, 1), 120.f);
		TestEqual(TEXT("nette : 60 m"), T::PrecisionM(*Gonio, 2), 60.f);
		TestEqual(TEXT("forte : 30 m"), T::PrecisionM(*Gonio, 3), 30.f);
		TestTrue(TEXT("rien émis : rien lu"), T::PrecisionM(*Gonio, 0) < 0.f);
	}
	const auto Etat = [](float V, bool bGrand) { const T::FEveil* E = T::Eveil(V, bGrand); return E ? E->Nom : NAME_None; };
	TestTrue(TEXT("éveil 24,9 : calme ; 25 : éveillé ; 55 : alerte"), Etat(24.9f, true) == TEXT("CALME") && Etat(25.f, true) == TEXT("EVEILLE") && Etat(55.f, true) == TEXT("ALERTE"));
	TestTrue(TEXT("éveil 100 : un grand lieu se verrouille, un petit reste en alerte"), Etat(100.f, true) == TEXT("VERROUILLE") && Etat(100.f, false) == TEXT("ALERTE"));
	TestTrue(TEXT("portées d'écoute : 9, 10, 31 et 81 m"), T::IntensiteBruit(9.f) == 0 && T::IntensiteBruit(10.f) == 1 && T::IntensiteBruit(31.f) == 2 && T::IntensiteBruit(81.f) == 3);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT65Composant, FHotPointTR1Test, "HotPoint.T65.Composant", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT65Composant::RunTest(const FString&)
{
	HotPointSignatureTables::Recharger();
	HotPointTR1::FMonde W(TEXT("T65_Composant"));
	ACharacter* P = W.Monde->SpawnActor<ACharacter>();
	if (!TestNotNull(TEXT("personnage"), P)) { return false; }
	UCharacterMovementComponent* M = P->GetCharacterMovement();
	// pas de sol dans ce monde : on impose la marche et la vitesse, sans laisser le personnage tomber
	M->SetComponentTickEnabled(false);
	const auto Faire = [M](double VitesseCmS, EMovementMode Mode = MOVE_Walking) { M->SetMovementMode(Mode); M->Velocity = FVector(VitesseCmS, 0.0, 0.0); };
	const auto Emet = [this, P](const TCHAR* Quoi, const FHotPointIntensites& Attendu)
	{
		TArray<FName> Actions;
		const FHotPointIntensites I = UHotPointSignature::Lire(P, &Actions);
		UE_LOG(LogHotPoint, Display, TEXT("T65 : %s : %s"), Quoi, *I.Decrire());
		TestTrue(FString::Printf(TEXT("%s : %s, attendu %s"), Quoi, *I.Decrire(), *Attendu.Decrire()), I == Attendu);
	};
	Faire(0.0);
	Emet(TEXT("immobile"), T65(0, 2, 0, 1, 0));
	TestNull(TEXT("lire ne pose rien sur le personnage"), UHotPointSignature::De(P));
	Faire(300.0);
	Emet(TEXT("marche"), T65(0, 2, 1, 1, 0));
	Faire(600.0);
	Emet(TEXT("course"), T65(1, 2, 3, 1, 0));
	Faire(0.0, MOVE_Falling);
	Emet(TEXT("saut"), T65(1, 2, 3, 1, 0));
	Faire(0.0);
	P->bIsCrouched = true;
	Emet(TEXT("accroupi immobile"), T65(0, 1, 0, 1, 0));
	Faire(150.0);
	Emet(TEXT("accroupi en marche"), T65(0, 1, 1, 1, 0));
	Faire(0.0);

	// une action tenue, puis lâchée
	TestTrue(TEXT("il crochette"), UHotPointSignature::ServeurTenir(P, TEXT("CROCHETER"), true));
	Emet(TEXT("crochetage"), T65(1, 1, 1, 1, 0));
	UHotPointSignature::ServeurTenir(P, TEXT("CROCHETER"), false);
	Emet(TEXT("crochetage fini"), T65(0, 1, 0, 1, 0));
	P->bIsCrouched = false;
	UHotPointSignature::ServeurTenir(P, TEXT("ARME_SORTIE"), true);
	Emet(TEXT("arme sortie"), T65(0, 2, 0, 1, 0));

	// un tir, par le chemin du vrai jeu : le serveur le déclare, il reste lisible 2 s
	UHotPointPackJoueur::DeclarerTir(P, TEXT("PISTOLET"), W.Monde->GetTimeSeconds());
	Emet(TEXT("tir au pistolet"), T65(2, 2, 2, 2, 0));
	W.Monde->TimeSeconds += 1.0; // l'horloge du monde (FMonde::Passer n'avance que la partie)
	Faire(0.0);
	Emet(TEXT("1 s après"), T65(2, 2, 2, 2, 0));
	W.Monde->TimeSeconds += 1.5;
	Faire(0.0);
	Emet(TEXT("2,5 s après : oublié"), T65(0, 2, 0, 1, 0));
	TestFalse(TEXT("une action inconnue est refusée"), UHotPointSignature::ServeurEmettre(P, TEXT("PAS_UNE_ACTION")));
	TestFalse(TEXT("le couteau ne fait pas de tir"), UHotPointSignature::ServeurTir(P, TEXT("COUTEAU")));
	UHotPointSignature* S = UHotPointSignature::De(P);
	TestTrue(TEXT("le composant ne part jamais sur le réseau et ne tourne pas à chaque image"), S && !S->GetIsReplicated() && !S->PrimaryComponentTick.bCanEverTick);

	// chez un client : rien à lire, rien à écrire
	P->SetRole(ROLE_AutonomousProxy);
	TestFalse(TEXT("client : il n'émet rien lui-même"), UHotPointSignature::ServeurEmettre(P, TEXT("RADAR")));
	TestFalse(TEXT("client : il ne tient rien"), UHotPointSignature::ServeurTenir(P, TEXT("ARME_SORTIE"), false));
	Emet(TEXT("client : il ne lit rien"), T65(0, 0, 0, 0, 0));
	P->SetRole(ROLE_Authority);
	return true;
}

namespace HotPointT65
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
			const double Maintenant = FPlatformTime::Seconds();
			if (Maintenant - Debut > 150.0) { Test->AddError(FString::Printf(TEXT("étape %d : trop long"), Etape)); return true; }
			if (Etape == 0)
			{
				if (!Trouver()) { return false; }
				UHotPointPackJoueur::DeclarerTir(Serveur.Get(), TEXT("PISTOLET"), Serveur->GetWorld()->GetTimeSeconds());
				UHotPointSignature::ServeurTenir(Serveur.Get(), TEXT("ARME_SORTIE"), true);
				DebutJeu = Serveur->GetWorld()->GetTimeSeconds();
				Etape = 1;
				return false;
			}
			if (!Serveur.IsValid() || !Soi.IsValid() || !Autre.IsValid()) { Test->AddError(TEXT("un des joueurs a disparu")); return true; }
			const double Depuis = Serveur->GetWorld()->GetTimeSeconds() - DebutJeu;
			TArray<FName> Actions;
			const FHotPointIntensites I = UHotPointSignature::Lire(Serveur.Get(), &Actions);
			if (Etape == 1)
			{
				if (Depuis < 1.2) { return false; } // largement de quoi arriver chez un client à 100 ms
				Voir(Actions.Contains(FName(TEXT("TIR_PISTOLET"))) && I[EHotPointCanal::Bruit] == 2, TEXT("serveur : le tir se lit encore après 1 s : ") + I.Decrire());
				for (const APawn* P : { Soi.Get(), Autre.Get() })
				{
					Voir(!UHotPointSignature::De(P) && UHotPointSignature::Lire(P) == FHotPointIntensites(), TEXT("client : il ne reçoit rien de la signature"));
				}
				Voir(!UHotPointSignature::ServeurTenir(Soi.Get(), TEXT("ARME_SORTIE"), false) && Actions.Contains(FName(TEXT("ARME_SORTIE"))), TEXT("triche : un client n'efface pas sa signature"));
				Etape = 2;
				return false;
			}
			if (Depuis < 2.3) { return false; }
			Voir(!Actions.Contains(FName(TEXT("TIR_PISTOLET"))) && Actions.Contains(FName(TEXT("ARME_SORTIE"))), TEXT("serveur : après 2 s le tir est oublié, l'arme sortie reste : ") + I.Decrire());
			return true;
		}

		void Voir(bool bVrai, const FString& Quoi) const
		{
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T65 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
		}

		bool Trouver()
		{
			UWorld* MondeServeur = nullptr;
			TArray<UWorld*> Clients;
			for (const FWorldContext& C : GEngine->GetWorldContexts())
			{
				UWorld* W = C.World();
				if (C.WorldType != EWorldType::PIE || !W) { continue; }
				if (W->GetNetMode() == NM_DedicatedServer) { MondeServeur = W; }
				else if (W->GetNetMode() == NM_Client) { Clients.Add(W); }
			}
			if (!MondeServeur || Clients.Num() < 2) { return false; }
			const APlayerController* PC = Clients[0]->GetFirstPlayerController();
			const APlayerState* Moi = PC ? PC->PlayerState : nullptr;
			if (!Moi) { return false; }
			const int32 Id = Moi->GetPlayerId();
			const auto Chez = [Id](const UWorld* W) -> APawn*
			{
				const AGameStateBase* G = W->GetGameState();
				for (APlayerState* PS : G ? ToRawPtrTArrayUnsafe(G->PlayerArray) : TArray<APlayerState*>()) { if (PS && PS->GetPlayerId() == Id) { return PS->GetPawn(); } }
				return nullptr;
			};
			Serveur = Chez(MondeServeur);
			Soi = Chez(Clients[0]);
			Autre = Chez(Clients[1]);
			return Serveur.IsValid() && Soi.IsValid() && Autre.IsValid();
		}

		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<AWorldSettings> Reglages;
		TSubclassOf<AGameModeBase> ModeAvant;
		int32 Etape = 0;
		double Debut = FPlatformTime::Seconds();
		double DebutJeu = 0.0;
		TWeakObjectPtr<APawn> Serveur, Soi, Autre;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT65Reseau, "HotPoint.T65.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT65Reseau::RunTest(const FString&)
{
	if (!TestTrue(TEXT("carte d'essai"), FEditorFileUtils::LoadMap(TEXT("/Game/Maps/L_Quartier_Proto"), false, false))) { return false; }
	UWorld* Editeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* Carte = Editeur ? Editeur->GetWorldSettings() : nullptr;
	if (!TestNotNull(TEXT("réglages de la carte"), Carte)) { return false; }
	const TSubclassOf<AGameModeBase> ModeAvant = Carte->DefaultGameMode;
	Carte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();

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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT65::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
