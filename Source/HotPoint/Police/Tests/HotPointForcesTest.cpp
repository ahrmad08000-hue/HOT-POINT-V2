// Essais automatiques de la sous-session S10 (forces de l'ordre) : fiches TASKS/T07s-swat-militaires.md et TASKS/T08c-commissariat.md.
//   HotPoint.T07s.Tables         : les 5 CSV (colonnes = champs), les chiffres de GAME_DESIGN §1 et §3, chaque pièce et matière existe,
//                                  tirages et « anti-clones », pièces sans doublon d'emplacement, matières sœurs, tables livrées identiques
//   HotPoint.T07s.Allure         : un policier IA, un SWAT, un militaire habillés (pièces construites, teintes, mannequin caché) ; 7 policiers variés
//   HotPoint.T07s.Swat           : 1 SWAT par recherché au palier 3, 2 au palier 4, 6 au plus ; ils repartent après la perte de la piste
//   HotPoint.T07s.Assaut         : 19:00 alerte, 20:00 assaut (2 SWAT par voleur), 27:00 militaires : ils arrêtent au contact (3 m, 2 s), pas avant ;
//                                  intouchables ; 30:00 : fin
//   HotPoint.T07s.Postes         : policiers IA postés (banque) : sur les places qui restent après la poursuite, un seul lieu, retirés si besoin
//   HotPoint.T07s.Charge         : 7 policiers + 12 SWAT + 16 militaires (35 agents habillés) : coût de l'état-major et de l'habillage
//   HotPoint.T07s.Reseau / ServeurDedie : l'invité voit les agents habillés (même allure), la phase et l'heure ; arrêté par un militaire
//                                  (décidé par le serveur) ; le client tricheur ne change rien ; un agent qui devient pertinent arrive habillé
//   HotPoint.T08c.Pose           : un commissariat : 10 points, armoire, décor, 10 voitures de police (10 modèles) ; repères réels de la ville neuve
//   HotPoint.T08c.Reapparition   : un policier humain réapparaît au commissariat, protégé 15 s (aucun dégât), perdu au premier coup ou au délai ;
//                                  un voleur jamais ; un policier IA à terre n'est jamais refait au point de départ
//   HotPoint.T08c.Armoire        : 10 munitions → 90 ; au plein : rien ; un voleur : 2 s, et il devient recherché
//   HotPoint.T08c.Voitures       : une voiture abandonnée revient à sa place ; une place occupée la fait attendre
//   HotPoint.T08c.Reseau / ServeurDedie : l'invité policier réapparaît au commissariat, voit sa protection et l'armoire ; tricheur refusé
//   HotPoint.T07b.Interpeller    : lot A : la posture (délit / violence, retombe avec un palier) ; un « à interpeller » plaqué et menotté sans tir
//   HotPoint.T07b.Tirer          : lot A : un « armé » face à 4 policiers : 2 tireurs au plus (jetons), couverture, mis à terre, menotté sans tir de plus
//   HotPoint.T07b.Reseau / ServeurDedie : lot A : l'invité « armé » : tirs au serveur, santé et effets vus chez lui
//   Atelier.CreerTablesPolice    : fabrique les 5 tables livrées /Game/Police/Donnees d'après les CSV (Unreal fermé)
// Les CIBLES viennent des CSV et de GAME_DESIGN.md ; seules les tolérances sont des constantes.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "Factories/DataTableFactory.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UObject/UnrealType.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Partie/HotPointPartie.h"
#include "Salon/HotPointSalon.h"
#include "Engine/DamageEvents.h"
#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointFoule.h"
#include "Prison/HotPointBlessure.h"
#include "Camera/CameraActor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sens/HotPointSens.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointTypes.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Personnages/HotPointAssemblage.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointAllure.h"
#include "Police/HotPointCommissariat.h"
#include "Police/HotPointForces.h"
#include "Police/HotPointForcesDonnees.h"
#include "Police/HotPointMilitaireIA.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointSante.h"
#include "Weapons/HotPointArmesVisuel.h"
#include "Prison/HotPointArrestation.h"
#include "NavigationSystem.h"
#include "NavigationData.h"

namespace HotPointS10
{
	static constexpr double PasDeTemps = 1.0 / 60.0;
	static constexpr float DureeMaxEtapeS = 120.f;
	static const TCHAR* CarteQuartier = TEXT("/Game/Maps/L_Quartier_Proto");

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("S10 %s"), *Texte);
		// le rapport des essais (preuve, AGENTS.md §8)
		const FString Fichier = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Claude/S10/essais/rapport.txt"));
		FFileHelper::SaveStringToFile(FDateTime::Now().ToString(TEXT("%H:%M:%S ")) + Texte + LINE_TERMINATOR, *Fichier,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
	}

	/** Les forces IA agissent pendant l'essai (elles sont coupées pendant les essais automatiques des autres tâches) */
	static void ActiverForces(bool bOui)
	{
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Forces")))
		{
			V->Set(bOui ? 2 : 1);
		}
	}

	/** Le banc solo : un sol plat de 2 km, le mode de jeu du jeu, un point de départ */
	static bool CreerMonde(FAutomationTestBase* Test)
	{
		UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
		if (!Test->TestNotNull(TEXT("Nouvelle carte de test"), Monde))
		{
			return false;
		}
		Monde->GetWorldSettings()->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		AStaticMeshActor* Sol = Monde->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, -50.f), FRotator::ZeroRotator);
		if (!Test->TestNotNull(TEXT("Sol"), Sol) || !Test->TestNotNull(TEXT("Cube de base"), Cube))
		{
			return false;
		}
		Sol->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		Sol->GetStaticMeshComponent()->SetStaticMesh(Cube);
		Sol->SetActorScale3D(FVector(2000.f, 2000.f, 1.f));
		Sol->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		Monde->SpawnActor<APlayerStart>(FVector(-4000.f, 0.f, 120.f), FRotator::ZeroRotator);
		return true;
	}

	/** Le mur de la cour d'un commissariat d'essai (sol, face à +Y comme sur la ville neuve) et ses 10 places (l'avant vers -X) */
	static void CommissariatEssai(const FVector& Origine, FTransform& MurOut, TArray<FTransform>& PlacesOut)
	{
		MurOut = FTransform(FRotator(0.f, 90.f, 0.f), Origine);
		PlacesOut.Reset();
		// comme la cour de la ville neuve : places de 2,6 m le long du mur, 3,25 m vers l'arrière, à partir de 3,3 m du mur
		for (int32 I = 0; I < 10; ++I)
		{
			PlacesOut.Add(FTransform(FRotator(0.f, 180.f, 0.f), Origine + FVector(325.f, 330.f + 260.f * I, 0.f)));
		}
	}

	static AHotPointEtatJoueur* Etat(const AActor* A) { return AHotPointEtatJoueur::De(A); }

	/** Rend un personnage recherché au palier voulu par des tirs (2 points chacun, comme T07a) : la piste donne ensuite sa zone */
	static void Tirs(UWorld* Monde, AActor* Qui, int32 Nb)
	{
		UHotPointEvenements* Canal = UHotPointEvenements::Get(Monde);
		for (int32 I = 0; Canal && Qui && I < Nb; ++I)
		{
			FHotPointCrime Crime;
			Crime.Type = EHotPointTypeCrime::Tir;
			Crime.Auteur = Qui;
			Crime.Lieu = Qui->GetActorLocation();
			Crime.Acte = TEXT("TIR_PISTOLET");
			Canal->DiffuserCrime(Crime);
		}
	}

	static void Oublier(UWorld* Monde, AActor* Qui)
	{
		AHotPointEtatJoueur* E = Etat(Qui);
		UHotPointEvenements* Canal = UHotPointEvenements::Get(Monde);
		if (E && Canal)
		{
			const float Avant = E->GetChaleur();
			E->ServeurDefinirChaleur(0.f);
			Canal->DiffuserChaleurChangee(Qui, Avant, 0.f);
		}
	}

	/** Pose un personnage sans joueur mais avec un état (camp), comme T07a */
	static AHotPointPersonnage* Poser(UWorld* Monde, const FVector& Pieds, EHotPointEquipe Equipe)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointPersonnage* Nouveau = Monde->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), FTransform(Pieds + FVector(0.f, 0.f, 95.f)), Param);
		if (Nouveau)
		{
			AHotPointEtatJoueur* NouvelEtat = Monde->SpawnActor<AHotPointEtatJoueur>();
			Nouveau->SetPlayerState(NouvelEtat);
			NouvelEtat->ServeurDefinirEquipe(Equipe);
		}
		return Nouveau;
	}

	/** La pièce construite d'un emplacement (Piece_<emplacement>) */
	static USkeletalMeshComponent* PieceA(const AActor* Acteur, const TCHAR* Emplacement)
	{
		for (USkeletalMeshComponent* Piece : HotPointAssemblage::Pieces(Acteur))
		{
			if (Piece->GetName().StartsWith(FString::Printf(TEXT("Piece_%s"), Emplacement)))
			{
				return Piece;
			}
		}
		return nullptr;
	}

	static bool MatieresFinissentPar(const USkeletalMeshComponent* Piece, const TCHAR* Suffixe)
	{
		bool bUne = false;
		for (int32 I = 0; Piece && I < Piece->GetNumMaterials(); ++I)
		{
			const UMaterialInterface* M = Piece->GetMaterial(I);
			bUne = bUne || (M && M->GetName().EndsWith(Suffixe));
		}
		return bUne;
	}

	static bool AssetExiste(const FString& CheminObjet)
	{
		return !CheminObjet.IsEmpty() && FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(CheminObjet));
	}

// (tout le reste du fichier est dans l'espace de noms HotPointS10 : la compilation groupée réunit plusieurs fichiers d'essais)

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointS10TempsFixe);
bool FHotPointS10TempsFixe::Update()
{
	FApp::SetUseFixedTimeStep(true);
	FApp::SetFixedDeltaTime(PasDeTemps);
	ActiverForces(true);
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointS10TempsReel);
bool FHotPointS10TempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(60);
	}
	ActiverForces(true);
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointS10TempsLibre);
bool FHotPointS10TempsLibre::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	ActiverForces(false);
	if (IConsoleVariable* Combat = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Police.Combat")))
	{
		Combat->Set(1); // lot A : le combat des policiers IA redevient coupé pour les essais des autres tâches
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointS10RemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointS10RemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

// ============================================================================================================
// Le banc : des étapes jouées l'une après l'autre (solo ou réseau)
// ============================================================================================================

struct FHotPointS10Essai
{
	FAutomationTestBase* Test = nullptr;
	/** Le serveur (solo : le seul monde) et le premier client (réseau) */
	TWeakObjectPtr<UWorld> Serveur;
	TWeakObjectPtr<UWorld> Client;
	TWeakObjectPtr<APlayerController> PCServeur;     // le joueur local (solo) ou le contrôleur de l'invité sur le serveur
	TWeakObjectPtr<APawn> PionServeur;               // son personnage, sur le serveur
	TWeakObjectPtr<APawn> PionClient;                // le même, chez l'invité
	bool bReseau = false;
	bool bDedie = false;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	TMap<FString, double> Mesures;
	TArray<TWeakObjectPtr<AActor>> Acteurs;
	TWeakObjectPtr<AActor> A1;
	TWeakObjectPtr<AActor> A2;
	int32 Compteur = 0;

	UWorld* S() const { return Serveur.Get(); }
	UWorld* C() const { return Client.Get(); }
	UHotPointPolice* Police() const { return UHotPointPolice::Get(S()); }
	UHotPointForces* Forces() const { return UHotPointForces::Get(S()); }
	UHotPointCommissariat* Commissariat() const { return UHotPointCommissariat::Get(S()); }
	AHotPointPersonnage* P() const { return Cast<AHotPointPersonnage>(PionServeur.Get()); }

	bool Verifier(bool bCondition, const FString& Message) const
	{
		Test->TestTrue(Message, bCondition);
		if (!bCondition)
		{
			Ecrire(FString::Printf(TEXT("ROUGE : %s"), *Message));
		}
		return bCondition;
	}
};

struct FHotPointS10Etape
{
	FString Nom;
	TFunction<void(FHotPointS10Essai&)> Debut;
	TFunction<bool(FHotPointS10Essai&)> Boucle;
	float DureeMaxS = DureeMaxEtapeS;
};

class FHotPointS10Commande : public IAutomationLatentCommand
{
public:
	FHotPointS10Commande(FAutomationTestBase* InTest, bool bInReseau, bool bInDedie, TFunction<void(FHotPointS10Essai&, TArray<FHotPointS10Etape>&)> InConstruire)
		: Construire(MoveTemp(InConstruire))
	{
		Essai.Test = InTest;
		Essai.bReseau = bInReseau;
		Essai.bDedie = bInDedie;
	}

	virtual bool Update() override
	{
		const double Reel = FPlatformTime::Seconds();
		if (!bPrepare)
		{
			if (Reel - DebutReel > 150.0)
			{
				Essai.Test->AddError(TEXT("La partie d'essai n'est pas prête après 150 s"));
				return true;
			}
			if (!Preparer())
			{
				return false;
			}
			bPrepare = true;
			Construire(Essai, Etapes);
		}
		UWorld* Monde = Essai.S();
		if (!Monde)
		{
			Essai.Test->AddError(TEXT("Le monde du serveur a disparu"));
			return true;
		}
		Essai.Maintenant = Essai.bReseau ? Reel : Monde->GetTimeSeconds();
		if (Index >= Etapes.Num())
		{
			return true;
		}
		FHotPointS10Etape& Etape = Etapes[Index];
		if (!bDebute)
		{
			bDebute = true;
			Essai.DebutEtape = Essai.Maintenant;
			Essai.Depuis = 0.0;
			Ecrire(FString::Printf(TEXT("étape : %s"), *Etape.Nom));
			if (Etape.Debut)
			{
				Etape.Debut(Essai);
			}
		}
		Essai.Depuis = Essai.Maintenant - Essai.DebutEtape;
		if (Essai.Depuis > Etape.DureeMaxS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("Étape '%s' trop longue (> %.0f s)"), *Etape.Nom, Etape.DureeMaxS));
			Ecrire(FString::Printf(TEXT("ROUGE : étape '%s' trop longue"), *Etape.Nom));
			return true;
		}
		if (!Etape.Boucle || Etape.Boucle(Essai))
		{
			++Index;
			bDebute = false;
		}
		return false;
	}

private:
	bool Preparer()
	{
		if (!Essai.bReseau)
		{
			UWorld* Monde = AutomationCommon::GetAnyGameWorld();
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			if (!PC || !PC->GetPawn() || ++Images < 20)
			{
				return false;
			}
			Essai.Serveur = Monde;
			Essai.PCServeur = PC;
			Essai.PionServeur = PC->GetPawn();
			return UHotPointForces::Get(Monde) && UHotPointCommissariat::Get(Monde) && UHotPointPolice::Get(Monde);
		}
		UWorld* MS = nullptr;
		UWorld* MC = nullptr;
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType != EWorldType::PIE || !W)
			{
				continue;
			}
			if (W->GetNetMode() == NM_ListenServer || W->GetNetMode() == NM_DedicatedServer)
			{
				MS = W;
			}
			else if (W->GetNetMode() == NM_Client && !MC)
			{
				MC = W;
			}
		}
		if (!MS || !MC)
		{
			return false;
		}
		APlayerController* PCInvite = MC->GetFirstPlayerController();
		APawn* PionInvite = PCInvite ? PCInvite->GetPawn() : nullptr;
		if (!PionInvite || !PionInvite->GetPlayerState())
		{
			return false;
		}
		// le contrôleur de cet invité, sur le serveur : celui dont l'état de joueur a le même numéro
		for (FConstPlayerControllerIterator It = MS->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (PC && !PC->IsLocalController() && PC->PlayerState && PC->PlayerState->GetPlayerId() == PionInvite->GetPlayerState()->GetPlayerId() && PC->GetPawn())
			{
				Essai.PCServeur = PC;
				Essai.PionServeur = PC->GetPawn();
			}
		}
		if (!Essai.PionServeur.IsValid() || ++Images < 30)
		{
			return false;
		}
		Essai.Serveur = MS;
		Essai.Client = MC;
		Essai.PionClient = PionInvite;
		Ecrire(FString::Printf(TEXT("réseau (%s) : partie prête après %.1f s"), Essai.bDedie ? TEXT("dédié") : TEXT("écoute"), FPlatformTime::Seconds() - DebutReel));
		return UHotPointForces::Get(MS) && UHotPointCommissariat::Get(MS) && UHotPointPolice::Get(MS);
	}

	FHotPointS10Essai Essai;
	TFunction<void(FHotPointS10Essai&, TArray<FHotPointS10Etape>&)> Construire;
	TArray<FHotPointS10Etape> Etapes;
	int32 Index = 0;
	int32 Images = 0;
	bool bPrepare = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointS10LancerSolo(FAutomationTestBase* Test, TFunction<void(FHotPointS10Essai&, TArray<FHotPointS10Etape>&)> Construire)
{
	if (!CreerMonde(Test))
	{
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS10TempsFixe());
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS10Commande(Test, false, false, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS10TempsLibre());
	return true;
}

static bool HotPointS10LancerReseau(FAutomationTestBase* Test, bool bDedie, TFunction<void(FHotPointS10Essai&, TArray<FHotPointS10Etape>&)> Construire)
{
	if (!Test->TestTrue(TEXT("Ouverture de la carte du quartier"), FEditorFileUtils::LoadMap(CarteQuartier, false, false)))
	{
		return false;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!Test->TestNotNull(TEXT("Réglages de la carte"), ReglagesCarte))
	{
		return false;
	}
	const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
	ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
	// hôte (ou serveur dédié) + invités dans le même programme : 50 ms par sens, 1 % de pertes chez l'invité (comme T07a, T04c)
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(bDedie ? PIE_Client : PIE_ListenServer);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(2);
	Reglages->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
	Emulation.bIsNetworkEmulationEnabled = true;
	Emulation.EmulationTarget = NetworkEmulationTarget::Client;
	Emulation.CurrentProfile = TEXT("Custom");
	Emulation.OutPackets.MinLatency = 50;
	Emulation.OutPackets.MaxLatency = 50;
	Emulation.OutPackets.PacketLossPercentage = 1;
	Emulation.InPackets.MinLatency = 50;
	Emulation.InPackets.MaxLatency = 50;
	Emulation.InPackets.PacketLossPercentage = 1;
	Reglages->AddToRoot();
	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS10TempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS10Commande(Test, true, bDedie, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS10TempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS10RemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ============================================================================================================
// T07s.Tables
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07sTablesTest, "HotPoint.T07s.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT07sTablesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointForcesDonnees;

	// les colonnes de chaque CSV sont exactement les champs de sa structure (une colonne de trop est refusée par l'import d'Unreal)
	for (const FTable& T : Toutes())
	{
		FString Texte;
		const bool bLu = FFileHelper::LoadFileToString(Texte, *T.Table().CheminCsv());
		if (!TestTrue(FString::Printf(TEXT("%s : le CSV se lit"), T.Nom), bLu))
		{
			continue;
		}
		FString Entete;
		Texte.Split(TEXT("\n"), &Entete, nullptr);
		Entete.TrimEndInline();
		TArray<FString> Colonnes;
		Entete.ParseIntoArray(Colonnes, TEXT(","), true);
		TArray<FString> Champs = { TEXT("Name") };
		for (TFieldIterator<FProperty> It(T.Structure()); It; ++It)
		{
			Champs.Add(It->GetName());
		}
		Colonnes.Sort();
		Champs.Sort();
		TestEqual(FString::Printf(TEXT("%s : colonnes du CSV = champs de la structure"), T.Nom), Colonnes, Champs);
		TestTrue(FString::Printf(TEXT("%s : des lignes"), T.Nom), T.Table().NomsLignes().Num() > 0);
	}

	// GAME_DESIGN §1 et §3 : les chiffres
	FHotPointLigneForce Police, Swat, Militaire;
	TestTrue(TEXT("Ligne POLICE"), TrouverForce(EHotPointForce::Police, Police));
	TestTrue(TEXT("Ligne SWAT"), TrouverForce(EHotPointForce::Swat, Swat));
	TestTrue(TEXT("Ligne MILITAIRE"), TrouverForce(EHotPointForce::Militaire, Militaire));
	TestEqual(TEXT("SWAT : 1 par recherché au palier 3 (GD §3)"), Swat.par_recherche_palier_3, 1);
	TestEqual(TEXT("SWAT : 2 par recherché au palier 4 (GD §3)"), Swat.par_recherche_palier_4, 2);
	TestEqual(TEXT("SWAT : 6 au plus (GD §3)"), Swat.max, 6);
	TestEqual(TEXT("SWAT : 12 au plus pendant l'assaut (GD §1)"), Swat.max_assaut, 12);
	TestEqual(TEXT("SWAT : partent 90 s après la perte de la piste (GD §3)"), Swat.retrait_s, 90.f);
	TestEqual(TEXT("Assaut à 20:00 (GD §1)"), Swat.entree_partie_s, 1200.f);
	TestEqual(TEXT("Sirène d'état d'urgence à 19:00 (GD §1)"), Swat.entree_partie_s - Swat.annonce_s, 1140.f);
	TestEqual(TEXT("Militaires à 27:00 (GD §1)"), Militaire.entree_partie_s, 1620.f);
	TestEqual(TEXT("Fin à 30:00 (GD §1)"), Militaire.fin_partie_s, 1800.f);
	TestEqual(TEXT("Militaires : arrêtent à moins de 3 m (GD §1)"), Militaire.arret_distance_m, 3.f);
	TestEqual(TEXT("Militaires : pendant 2 s (GD §1)"), Militaire.arret_duree_s, 2.f);
	TestEqual(TEXT("Militaires : n'arrêtent que les voleurs (GD §19, décision du créateur du 16/11, question 7)"), Militaire.arrete_police, 0);
	TestEqual(TEXT("Militaires : ne peuvent pas être vaincus (GD §1)"), Militaire.intouchable, 1);
	FHotPointLigneJoueur Joueur;
	if (TestTrue(TEXT("Ligne JOUEUR"), HotPointTableJoueur::Trouver(Joueur)))
	{
		// le poursuivant invincible va moins vite que le sprint (on lui échappe tant qu'on a de l'endurance) : 70 à 85 % (Mr. X, RE2)
		const float Part = Militaire.marche_cm_s / Joueur.vitesse_course_cm_s;
		TestTrue(FString::Printf(TEXT("Militaires : %.0f %% du sprint d'un joueur (70 à 85 %%)"), Part * 100.f), Part >= 0.7f && Part <= 0.85f);
	}

	// les tenues : au moins 2 par force ; chaque pièce existe ; jamais deux pièces fixes au même emplacement
	TSet<FName> EmplacementsCorps = { TEXT("Cheveux"), TEXT("Barbe") };
	for (const FHotPointLignePiece& P : HotPointPersonnages::ToutesLesPieces())
	{
		if (P.emplacement.ToString().StartsWith(TEXT("Corps_")))
		{
			EmplacementsCorps.Add(P.emplacement);
		}
	}
	const TArray<FName> Coupes = HotPointPersonnages::PiecesDeLEmplacement(HotPointPersonnages::EmplacementCheveux());
	const TArray<FName> Barbes = HotPointPersonnages::PiecesDeLEmplacement(HotPointPersonnages::EmplacementBarbe());
	for (const EHotPointForce Force : { EHotPointForce::Police, EHotPointForce::Swat, EHotPointForce::Militaire })
	{
		const TArray<FHotPointLigneTenueForce> Tenues = TenuesDe(Force);
		TestTrue(FString::Printf(TEXT("%s : au moins 2 tenues"), *NomForce(Force).ToString()), Tenues.Num() >= 2);
		FHotPointLigneForce LigneForce;
		TrouverForce(Force, LigneForce);
		for (const FName Nom : Liste(LigneForce.tenues))
		{
			FHotPointLigneTenueForce T;
			TestTrue(FString::Printf(TEXT("%s : la tenue %s existe et est de cette force"), *NomForce(Force).ToString(), *Nom.ToString()), TrouverTenue(Nom, T) && T.force == NomForce(Force));
		}
		for (const FHotPointLigneTenueForce& T : Tenues)
		{
			TSet<FName> Fixes;
			for (const FName Nom : Liste(T.pieces))
			{
				FHotPointLignePieceForce P;
				if (TestTrue(FString::Printf(TEXT("Tenue %s : la pièce %s existe"), *T.Nom.ToString(), *Nom.ToString()), TrouverPiece(Nom, P)))
				{
					TestFalse(FString::Printf(TEXT("Tenue %s : %s seule à l'emplacement %s"), *T.Nom.ToString(), *Nom.ToString(), *P.emplacement.ToString()), Fixes.Contains(P.emplacement));
					Fixes.Add(P.emplacement);
				}
			}
			for (const FString* Reserve : { &T.tetes, &T.visages, &T.yeux })
			{
				for (const FName Nom : Liste(*Reserve))
				{
					FHotPointLignePieceForce P;
					TestTrue(FString::Printf(TEXT("Tenue %s : %s existe (ou « - »)"), *T.Nom.ToString(), *Nom.ToString()), Nom.IsNone() || TrouverPiece(Nom, P));
				}
			}
			for (const FName Nom : Liste(T.coupes))
			{
				TestTrue(FString::Printf(TEXT("Tenue %s : la coupe %s est une coupe de TP1"), *T.Nom.ToString(), *Nom.ToString()), Nom.IsNone() || Coupes.Contains(Nom));
			}
			for (const FName Nom : Liste(T.barbes))
			{
				TestTrue(FString::Printf(TEXT("Tenue %s : la barbe %s est une barbe de TP1 (ou « - »)"), *T.Nom.ToString(), *Nom.ToString()), Nom.IsNone() || Barbes.Contains(Nom));
			}
		}
	}
	for (const FHotPointLignePieceForce& P : ToutesLesPieces())
	{
		TestTrue(FString::Printf(TEXT("Pièce %s : le maillage existe (%s)"), *P.Nom.ToString(), *P.maillage), AssetExiste(P.maillage));
		TestTrue(FString::Printf(TEXT("Pièce %s : la matière existe (%s)"), *P.Nom.ToString(), *P.matiere), P.matiere.IsEmpty() || AssetExiste(P.matiere));
		TestTrue(FString::Printf(TEXT("Pièce %s : teinte connue (%s)"), *P.Nom.ToString(), *P.teinte.ToString()),
			P.teinte.IsNone() || P.teinte == TEXT("NOIR") || P.teinte == TEXT("SABLE") || P.teinte == TEXT("VERT"));
		TestFalse(FString::Printf(TEXT("Pièce %s : un emplacement"), *P.Nom.ToString()), P.emplacement.IsNone());
		for (const FName Cache : Liste(P.cache))
		{
			TestTrue(FString::Printf(TEXT("Pièce %s : cache %s, un emplacement du corps de TP1"), *P.Nom.ToString(), *Cache.ToString()), EmplacementsCorps.Contains(Cache));
		}
	}

	// les armes des forces (S8, Data/Armes.csv) : la police par palier (4), les autres au sort
	for (const EHotPointForce Force : { EHotPointForce::Police, EHotPointForce::Swat, EHotPointForce::Militaire })
	{
		FHotPointLigneForce L;
		TrouverForce(Force, L);
		const TArray<FName> ParPalier = Liste(L.armes_paliers);
		const TArray<FName> Reserve = Liste(L.armes);
		TestTrue(FString::Printf(TEXT("%s : une arme (par palier ou au sort)"), *NomForce(Force).ToString()), ParPalier.Num() > 0 || Reserve.Num() > 0);
		if (Force == EHotPointForce::Police)
		{
			TestEqual(TEXT("Police : une arme par palier (1 à 4)"), ParPalier.Num(), 4);
		}
		for (const TArray<FName>* Armes : { &ParPalier, &Reserve })
		{
			for (const FName Arme : *Armes)
			{
				FHotPointLigneArme LigneArme;
				TestTrue(FString::Printf(TEXT("%s : l'arme %s existe (Data/Armes.csv)"), *NomForce(Force).ToString(), *Arme.ToString()), HotPointTablesJeu::TrouverArme(Arme, LigneArme));
			}
		}
	}

	// les matières sœurs (catalogue du pack Soldier_03)
	TestEqual(TEXT("Matière sœur : MI_Armor_Green en noir"), HotPointAllure::MatiereSoeur(TEXT("MI_Armor_Green"), TEXT("NOIR")),
		FString(TEXT("/Game/Soldier_03/Materials/Skin_01_Black/MI_Armor_Black.MI_Armor_Black")));
	TestEqual(TEXT("Matière sœur : MM_Helmet en vert"), HotPointAllure::MatiereSoeur(TEXT("MM_Helmet"), TEXT("VERT")),
		FString(TEXT("/Game/Soldier_03/Materials/Skin_03_Green/MI_Helmet_Green.MI_Helmet_Green")));
	TestTrue(TEXT("Matière sœur : MI_Armor_Black existe (le catalogue est juste)"), AssetExiste(HotPointAllure::MatiereSoeur(TEXT("MI_Armor_Green"), TEXT("NOIR"))));
	TestTrue(TEXT("Matière sœur : teinte inconnue : rien"), HotPointAllure::MatiereSoeur(TEXT("MI_Armor_Green"), TEXT("ROSE")).IsEmpty());

	// les matières à nous (Tools/police/materiaux.py)
	TestTrue(TEXT("Reflet de protection /Game/Police/Materiaux/M_ProtectionPolice"), AssetExiste(UHotPointProtectionPolice::CheminReflet()));

	// les tirages : chaque tenue sort ; 7 policiers : au moins 6 allures différentes (anti-clones)
	for (const EHotPointForce Force : { EHotPointForce::Police, EHotPointForce::Swat, EHotPointForce::Militaire })
	{
		FRandomStream Hasard(1234);
		TSet<FName> Vues;
		for (int32 I = 0; I < 300; ++I)
		{
			const FHotPointAllure A = HotPointAllure::Tirer(Force, Hasard);
			Vues.Add(A.Tenue);
			const TArray<HotPointAllure::FPiece> Pieces = HotPointAllure::PiecesDe(A);
			TSet<FName> Emplacements;
			bool bDoublon = false;
			bool bTorseNu = false;
			bool bCheveuxSousCasque = false;
			for (const HotPointAllure::FPiece& P : Pieces)
			{
				bDoublon = bDoublon || Emplacements.Contains(P.Emplacement);
				Emplacements.Add(P.Emplacement);
				bTorseNu = bTorseNu || P.Emplacement == TEXT("Corps_Torse");
			}
			bCheveuxSousCasque = Emplacements.Contains(TEXT("Cheveux")) && Emplacements.Contains(TEXT("Couvre_Chef"));
			if (bDoublon || bTorseNu || bCheveuxSousCasque || Pieces.Num() < 8 || !Emplacements.Contains(TEXT("Corps_Tete")))
			{
				AddError(FString::Printf(TEXT("Allure %s : %d pièces, doublon %d, torse nu %d, cheveux sous un couvre-chef %d"), *A.Decrire(), Pieces.Num(), bDoublon, bTorseNu, bCheveuxSousCasque));
				break;
			}
		}
		TestEqual(FString::Printf(TEXT("%s : chaque tenue sort au tirage"), *NomForce(Force).ToString()), Vues.Num(), TenuesDe(Force).Num());
	}
	FRandomStream Hasard(99);
	TArray<FHotPointAllure> Sept;
	for (int32 I = 0; I < 7; ++I)
	{
		Sept.Add(HotPointAllure::TirerDifferente(EHotPointForce::Police, Hasard, Sept));
	}
	int32 Clones = 0;
	for (int32 I = 0; I < Sept.Num(); ++I)
	{
		for (int32 J = I + 1; J < Sept.Num(); ++J)
		{
			Clones += Sept[I].Ressemble(Sept[J]) ? 1 : 0;
		}
	}
	TestEqual(TEXT("7 policiers IA : aucun clone (même tenue, couvre-chef, visage et peau)"), Clones, 0);

	// le commissariat : 10 voitures de police existantes (camp police de Data/Carrosseries.csv), 10 points, une armoire
	FHotPointLigneCommissariat C;
	if (TestTrue(TEXT("Ligne COMMISSARIAT"), TrouverCommissariat(C)))
	{
		TestEqual(TEXT("Protection de 15 s (choix 5.1 B du créateur)"), C.protection_s, 15.f);
		TestEqual(TEXT("Retour des voitures après 3 min (GD §6, l'épave)"), C.voiture_abandon_s, 180.f);
		TestTrue(TEXT("Le maillage de l'armoire existe"), AssetExiste(C.armoire_maillage));
		FString Carrosseries;
		FFileHelper::LoadFileToString(Carrosseries, *FPaths::Combine(FPaths::ProjectDir(), TEXT("Data/Carrosseries.csv")));
		const TArray<FName> Voitures = Liste(C.voitures);
		TestEqual(TEXT("10 voitures dans la cour, une par place (GD : 10 places)"), Voitures.Num(), 10);
		TSet<FName> Distinctes(Voitures);
		TestEqual(TEXT("10 modèles différents"), Distinctes.Num(), 10);
		for (const FName V : Voitures)
		{
			// une ligne « Name,maillage,camp,… » de Data/Carrosseries.csv dont le camp est police
			bool bPolice = false;
			TArray<FString> LignesCsv;
			Carrosseries.ParseIntoArrayLines(LignesCsv);
			for (const FString& L : LignesCsv)
			{
				TArray<FString> Cellules;
				L.ParseIntoArray(Cellules, TEXT(","), false);
				bPolice = bPolice || (Cellules.Num() > 2 && Cellules[0] == V.ToString() && Cellules[2] == TEXT("police"));
			}
			TestTrue(FString::Printf(TEXT("Voiture %s : une voiture de police de Carrosseries.csv"), *V.ToString()), bPolice);
		}
	}
	int32 Reapparitions = 0;
	int32 Armoires = 0;
	TArray<FVector> Points;
	for (const FHotPointLignePointCommissariat& P : TousLesPoints())
	{
		Reapparitions += P.role == TEXT("REAPPARITION") ? 1 : 0;
		Armoires += P.role == TEXT("ARMOIRE") ? 1 : 0;
		if (P.role == TEXT("REAPPARITION"))
		{
			Points.Add(FVector(P.dx_m, P.dy_m, 0.f));
		}
		TestTrue(FString::Printf(TEXT("Point %s : le décor existe"), *P.Nom.ToString()), P.maillage.IsEmpty() || AssetExiste(P.maillage));
	}
	TestEqual(TEXT("10 points de réapparition (un par place de police)"), Reapparitions, 10);
	TestEqual(TEXT("Une armoire"), Armoires, 1);
	float PlusPres = 1.0e6f;
	for (int32 I = 0; I < Points.Num(); ++I)
	{
		for (int32 J = I + 1; J < Points.Num(); ++J)
		{
			PlusPres = FMath::Min(PlusPres, static_cast<float>(FVector::Dist(Points[I], Points[J])));
		}
	}
	TestTrue(FString::Printf(TEXT("Points de réapparition à 1 m au moins les uns des autres (%.2f m)"), PlusPres), PlusPres >= 1.f);

	// les vraies coordonnées de la ville neuve : le mur et les 10 places se lisent ; aucun point dans une place de voiture
	const TMap<FName, FTransform> Reperes = UHotPointCommissariat::ReperesVilleNeuve();
	const FTransform* Mur = Reperes.Find(C.repere_mur);
	if (TestNotNull(TEXT("Ville neuve : le repère du mur de la cour"), Mur))
	{
		int32 Places = 0;
		float Ecart = 1.0e6f;
		for (int32 I = 1; I <= 10; ++I)
		{
			const FTransform* Place = Reperes.Find(FName(*FString::Printf(TEXT("%s%d"), *C.prefixe_places, I)));
			if (!Place)
			{
				continue;
			}
			++Places;
			for (const FVector& P : Points)
			{
				// la place : 5,2 m le long de son axe, 2,6 m de large ; écart du point au rectangle
				const FVector Monde = Mur->TransformPosition(P * 100.f);
				const FVector Local = Place->InverseTransformPosition(Monde);
				const float Dx = FMath::Max(0.f, static_cast<float>(FMath::Abs(Local.X)) - 260.f);
				const float Dy = FMath::Max(0.f, static_cast<float>(FMath::Abs(Local.Y)) - 130.f);
				Ecart = FMath::Min(Ecart, FMath::Sqrt(Dx * Dx + Dy * Dy));
			}
		}
		TestEqual(TEXT("Ville neuve : 10 places de la cour"), Places, 10);
		TestTrue(FString::Printf(TEXT("Ville neuve : les points de réapparition sont hors des places (%.0f cm au plus près)"), Ecart), Ecart >= 40.f);
		Ecrire(FString::Printf(TEXT("Tables : ville neuve, %d places, point le plus près d'une place à %.0f cm"), Places, Ecart));
	}

	// les tables livrées (le jeu livré lit les tables, pas les CSV) : mêmes lignes que les CSV
	for (const FTable& T : Toutes())
	{
		const UDataTable* Livree = LoadObject<UDataTable>(nullptr, T.Table().CheminTable());
		if (!TestNotNull(FString::Printf(TEXT("%s livrée (Atelier.CreerTablesPolice)"), T.Nom), Livree))
		{
			continue;
		}
		const UDataTable* Source = T.Table().Charger();
		TestEqual(FString::Printf(TEXT("%s : mêmes lignes que le CSV"), T.Nom), Livree->GetRowNames(), Source ? Source->GetRowNames() : TArray<FName>());
	}
	Ecrire(TEXT("Tables : fini"));
	return true;
}

// ============================================================================================================
// T07s.Allure : un agent de chaque force, habillé ; 7 policiers variés
// ============================================================================================================

static void ConstruireAllure(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Allure : un agent de chaque force"), [](FHotPointS10Essai& E)
	{
		E.Police()->DefinirGraine(7);
		const FVector Base = E.P()->GetActorLocation() + FVector(800.f, 0.f, -90.f);
		E.Acteurs.Reset();
		int32 I = 0;
		for (const EHotPointForce Force : { EHotPointForce::Police, EHotPointForce::Swat, EHotPointForce::Militaire })
		{
			if (AHotPointPolicierIA* Agent = E.Police()->CreerAgent(Base + FVector(0.f, 250.f * I++, 0.f), 180.f, Force))
			{
				E.Acteurs.Add(Agent->GetPawn());
			}
		}
	}, [](FHotPointS10Essai& E)
	{
		if (E.Depuis < 0.5)
		{
			return false;
		}
		const TCHAR* Noms[] = { TEXT("Police"), TEXT("SWAT"), TEXT("Militaire") };
		const EHotPointForce Forces[] = { EHotPointForce::Police, EHotPointForce::Swat, EHotPointForce::Militaire };
		for (int32 I = 0; I < 3; ++I)
		{
			const AActor* Pion = E.Acteurs.IsValidIndex(I) ? E.Acteurs[I].Get() : nullptr;
			const UHotPointAllureForce* Allure = UHotPointAllureForce::De(Pion);
			if (!E.Verifier(Allure != nullptr, FString::Printf(TEXT("%s : composant d'allure posé"), Noms[I])))
			{
				continue;
			}
			const int32 Attendues = HotPointAllure::PiecesDe(Allure->GetAllure()).Num();
			E.Verifier(Allure->GetForce() == Forces[I], FString::Printf(TEXT("%s : la bonne force"), Noms[I]));
			E.Verifier(Allure->GetNbPieces() == Attendues && Attendues >= 8, FString::Printf(TEXT("%s : %d pièces construites sur %d (%s)"), Noms[I], Allure->GetNbPieces(), Attendues, *Allure->GetAllure().Decrire()));
			const ACharacter* Perso = Cast<ACharacter>(Pion);
			E.Verifier(Perso && !Perso->GetMesh()->IsVisible(), FString::Printf(TEXT("%s : le mannequin n'est plus dessiné"), Noms[I]));
			Ecrire(FString::Printf(TEXT("Allure : %s → %d pièces"), *Allure->GetAllure().Decrire(), Allure->GetNbPieces()));
		}
		// les armes de S8 : pistolet pour la police (personne de recherché : palier 1), fusil d'assaut pour le SWAT, fusil d'assaut ou
		// mitrailleuse pour les militaires (qui ne tirent pas)
		const TCHAR* Attendues[] = { TEXT("PISTOLET"), TEXT("FUSIL_ASSAUT"), TEXT("FUSIL_ASSAUT|MITRAILLEUSE") };
		for (int32 I = 0; I < 3; ++I)
		{
			const UHotPointArmes* Armes = UHotPointArmes::De(E.Acteurs.IsValidIndex(I) ? E.Acteurs[I].Get() : nullptr);
			const FString Arme = Armes ? Armes->GetArme().ToString() : FString();
			TArray<FString> Permises;
			FString(Attendues[I]).ParseIntoArray(Permises, TEXT("|"));
			E.Verifier(Armes && Permises.Contains(Arme), FString::Printf(TEXT("%s : arme en main %s (attendue : %s)"), Noms[I], *Arme, Attendues[I]));
		}
		// les teintes du pack soldat : le porte-plaques militaire en vert
		if (const AActor* Militaire = E.Acteurs.IsValidIndex(2) ? E.Acteurs[2].Get() : nullptr)
		{
			const USkeletalMeshComponent* Gilet = PieceA(Militaire, TEXT("Gilet"));
			const UHotPointAllureForce* Allure = UHotPointAllureForce::De(Militaire);
			const bool bVert = Allure && Allure->GetAllure().Tenue == TEXT("MILITAIRE_COMBAT");
			E.Verifier(Gilet && MatieresFinissentPar(Gilet, bVert ? TEXT("_Green") : TEXT("_Yellow")), TEXT("Militaire : le porte-plaques a la teinte de sa ligne (vert ou sable)"));
		}
		return true;
	}});

	Etapes.Add({ TEXT("Allure : 7 policiers IA, aucun clone"), [](FHotPointS10Essai& E)
	{
		const FVector Base = E.P()->GetActorLocation() + FVector(1500.f, -1000.f, -90.f);
		for (int32 I = 0; I < 7; ++I)
		{
			E.Police()->CreerAgent(Base + FVector(0.f, 220.f * I, 0.f), 180.f, EHotPointForce::Police);
		}
	}, [](FHotPointS10Essai& E)
	{
		const TArray<FHotPointAllure> Allures = E.Police()->AlluresEnJeu(EHotPointForce::Police);
		int32 Clones = 0;
		for (int32 I = 0; I < Allures.Num(); ++I)
		{
			for (int32 J = I + 1; J < Allures.Num(); ++J)
			{
				Clones += Allures[I].Ressemble(Allures[J]) ? 1 : 0;
			}
		}
		E.Verifier(Allures.Num() == 8, FString::Printf(TEXT("8 policiers IA en jeu (%d)"), Allures.Num()));
		E.Verifier(Clones == 0, FString::Printf(TEXT("Aucun clone parmi les policiers IA (%d paires)"), Clones));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07sAllureTest, "HotPoint.T07s.Allure", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT07sAllureTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerSolo(this, ConstruireAllure);
}

// ============================================================================================================
// T07s.Swat : renforts selon le palier ; départ après la perte de la piste
// ============================================================================================================

static void ConstruireSwat(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	auto Attendre = [](int32 Attendus, float DelaiS)
	{
		return [Attendus, DelaiS](FHotPointS10Essai& E)
		{
			const int32 Nb = E.Forces()->NbSwat();
			if (Nb < Attendus && E.Depuis < DelaiS)
			{
				return false;
			}
			E.Verifier(Nb == Attendus, FString::Printf(TEXT("SWAT : %d attendus, %d en place après %.1f s (voulus %d)"), Attendus, Nb, E.Depuis, E.Forces()->SwatVoulus()));
			for (AHotPointPolicierIA* Agent : E.Forces()->GetSwat())
			{
				const UHotPointAllureForce* Allure = UHotPointAllureForce::De(Agent->GetPawn());
				E.Verifier(Agent->GetForce() == EHotPointForce::Swat && Agent->EstHorsQuota() && Allure && Allure->GetForce() == EHotPointForce::Swat,
					TEXT("Un SWAT : force SWAT, hors des places de police, habillé en SWAT"));
				break;
			}
			return true;
		};
	};

	Etapes.Add({ TEXT("Swat : un voleur recherché au palier 3"), [](FHotPointS10Essai& E)
	{
		E.Police()->DefinirPlacesPourTest(0); // aucun policier IA ordinaire : on ne compte que les SWAT
		AHotPointPersonnage* Bandit = Poser(E.S(), E.P()->GetActorLocation() + FVector(30000.f, 0.f, -90.f), EHotPointEquipe::Bandit);
		E.A1 = Bandit;
		Tirs(E.S(), Bandit, 27); // 54 de chaleur : palier 3
	}, Attendre(1, 20.f) });

	Etapes.Add({ TEXT("Swat : palier 4"), [](FHotPointS10Essai& E)
	{
		Tirs(E.S(), E.A1.Get(), 12); // 78 : palier 4
	}, Attendre(2, 20.f) });

	Etapes.Add({ TEXT("Swat : deux, puis quatre recherchés au palier 4 : 6 au plus"), [](FHotPointS10Essai& E)
	{
		for (int32 I = 0; I < 3; ++I)
		{
			AHotPointPersonnage* Autre = Poser(E.S(), E.P()->GetActorLocation() + FVector(30000.f + 5000.f * (I + 1), 8000.f, -90.f), EHotPointEquipe::Bandit);
			E.Acteurs.Add(Autre);
			Tirs(E.S(), Autre, 39);
		}
	}, Attendre(6, 40.f) });

	Etapes.Add({ TEXT("Swat : plus personne de recherché : ils repartent après le délai de retrait"), [](FHotPointS10Essai& E)
	{
		E.Forces()->DefinirRetraitSwatPourTest(3.f);
		Oublier(E.S(), E.A1.Get());
		for (const TWeakObjectPtr<AActor>& A : E.Acteurs)
		{
			Oublier(E.S(), A.Get());
		}
	}, [](FHotPointS10Essai& E)
	{
		if (E.Forces()->NbSwat() > 0 && E.Depuis < 15.0)
		{
			E.Verifier(E.Depuis > 2.0 || E.Forces()->NbSwat() == 6, TEXT("Avant le délai de retrait, les SWAT restent"));
			return false;
		}
		E.Verifier(E.Forces()->NbSwat() == 0, FString::Printf(TEXT("Les SWAT sont repartis (%d restent)"), E.Forces()->NbSwat()));
		E.Forces()->DefinirRetraitSwatPourTest(-1.f);
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07sSwatTest, "HotPoint.T07s.Swat", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT07sSwatTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerSolo(this, ConstruireSwat);
}

// ============================================================================================================
// T07s.Postes : les policiers IA postés (banque, S13) prennent les places qui restent après la poursuite
// ============================================================================================================

static void ConstruirePostes(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Postes : 3 places, 2 postes ouverts à la banque : 2 policiers postés à leur poste"), [](FHotPointS10Essai& E)
	{
		E.Police()->DefinirPlacesPourTest(3);
		const FVector Banque = E.P()->GetActorLocation() + FVector(5000.f, 3000.f, -90.f);
		E.Police()->DefinirPoste(TEXT("BANQUE_1"), TEXT("GARDE_1"), FTransform(FRotator(0.f, 180.f, 0.f), Banque), true);
		E.Police()->DefinirPoste(TEXT("BANQUE_1"), TEXT("GARDE_2"), FTransform(FRotator(0.f, 180.f, 0.f), Banque + FVector(0.f, 400.f, 0.f)), true);
		// un autre lieu déclaré ensuite : un seul lieu à la fois
		E.Police()->DefinirPoste(TEXT("BIJOUTERIE_1"), TEXT("GARDE_1"), FTransform(Banque + FVector(3000.f, 0.f, 0.f)), true);
	}, [](FHotPointS10Essai& E)
	{
		if (E.Depuis < 0.5)
		{
			return false;
		}
		const TArray<AHotPointPolicierIA*> Postes = E.Police()->GetPostes();
		E.Verifier(Postes.Num() == 2, FString::Printf(TEXT("2 policiers postés, à la banque seulement (un seul lieu à la fois) : %d"), Postes.Num()));
		bool bAuPoste = true;
		for (const AHotPointPolicierIA* Agent : Postes)
		{
			const UHotPointAllureForce* Allure = UHotPointAllureForce::De(Agent->GetPawn());
			bAuPoste = bAuPoste && Agent->EstHorsQuota() && Allure && Allure->GetForce() == EHotPointForce::Police
				&& FVector::Dist2D(Agent->GetPawn()->GetActorLocation(), E.P()->GetActorLocation() + FVector(5000.f, 3000.f, 0.f)) < 700.f;
		}
		E.Verifier(bAuPoste, TEXT("Postés à leur poste, habillés en police, hors des quotas de la poursuite"));
		E.Verifier(E.Police()->NbPoliciers() == 0, TEXT("Aucun policier de poursuite (personne n'est recherché)"));
		return true;
	}});

	Etapes.Add({ TEXT("Postes : la poursuite a besoin des places : les postés partent"), [](FHotPointS10Essai& E)
	{
		AHotPointPersonnage* Bandit = Poser(E.S(), E.P()->GetActorLocation() + FVector(-20000.f, 0.f, -90.f), EHotPointEquipe::Bandit);
		E.A1 = Bandit;
		Tirs(E.S(), Bandit, 14); // 28 de chaleur : palier 2, 4 policiers voulus pour 3 places
	}, [](FHotPointS10Essai& E)
	{
		if ((E.Police()->GetPostes().Num() > 0 || E.Police()->NbPoliciers() < 3) && E.Depuis < 30.0)
		{
			return false;
		}
		E.Verifier(E.Police()->GetPostes().Num() == 0, TEXT("La poursuite passe d'abord : plus aucun policier posté"));
		E.Verifier(E.Police()->NbPoliciers() == 3, FString::Printf(TEXT("3 policiers de poursuite sur 3 places (%d)"), E.Police()->NbPoliciers()));
		return true;
	}, 40.f });

	Etapes.Add({ TEXT("Postes : la poursuite finie, les postés reviennent ; poste fermé : retiré"), [](FHotPointS10Essai& E)
	{
		Oublier(E.S(), E.A1.Get());
	}, [](FHotPointS10Essai& E)
	{
		if (E.Police()->GetPostes().Num() < 2 && E.Depuis < 60.0)
		{
			return false;
		}
		E.Verifier(E.Police()->GetPostes().Num() == 2, TEXT("Après la retraite de la poursuite, 2 postés reviennent"));
		const FVector Banque = E.P()->GetActorLocation() + FVector(5000.f, 3000.f, -90.f);
		E.Police()->DefinirPoste(TEXT("BANQUE_1"), TEXT("GARDE_2"), FTransform(FRotator(0.f, 180.f, 0.f), Banque + FVector(0.f, 400.f, 0.f)), false);
		E.Police()->Avancer(0.f);
		E.Verifier(E.Police()->GetPostes().Num() == 1, TEXT("Le poste fermé (horaires de la banque) : son policier est retiré"));
		return true;
	}, 70.f });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07sPostesTest, "HotPoint.T07s.Postes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT07sPostesTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerSolo(this, ConstruirePostes);
}

// ============================================================================================================
// T07s.Assaut : 19:00, 20:00, 27:00, 30:00
// ============================================================================================================

static void ConstruireAssaut(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Assaut : 19:00 alerte"), [](FHotPointS10Essai& E)
	{
		E.Police()->DefinirPlacesPourTest(0);
		E.Compteur = 0;
		E.Forces()->OnPhase.AddLambda([Compteur = &E.Compteur](EHotPointPhaseForces) { ++*Compteur; });
		E.Forces()->ServeurCaler(1140.f);
	}, [](FHotPointS10Essai& E)
	{
		E.Verifier(E.Forces()->GetPhase() == EHotPointPhaseForces::Alerte, TEXT("19:00 : l'assaut est annoncé (phase Alerte)"));
		E.Verifier(E.Compteur == 1, TEXT("La phase est diffusée une fois"));
		E.Verifier(E.Forces()->NbSwat() == 0, TEXT("Pas encore de SWAT à 19:00"));
		return true;
	}});

	Etapes.Add({ TEXT("Assaut : 20:00, 2 SWAT par voleur (le joueur)"), [](FHotPointS10Essai& E)
	{
		E.Forces()->ServeurCaler(1200.f);
	}, [](FHotPointS10Essai& E)
	{
		const int32 Attendus = FMath::Min(E.Forces()->GetLigne(EHotPointForce::Swat).par_joueur, E.Forces()->GetLigne(EHotPointForce::Swat).max_assaut);
		if (E.Forces()->NbSwat() < Attendus && E.Depuis < 15.0)
		{
			return false;
		}
		E.Verifier(E.Forces()->GetPhase() == EHotPointPhaseForces::Assaut, TEXT("20:00 : assaut"));
		E.Verifier(E.Forces()->NbSwat() == Attendus, FString::Printf(TEXT("Assaut : %d SWAT pour un voleur (%d)"), Attendus, E.Forces()->NbSwat()));
		Ecrire(FString::Printf(TEXT("Assaut : %d SWAT après %.1f s"), E.Forces()->NbSwat(), E.Depuis));
		return true;
	}});

	Etapes.Add({ TEXT("Bouclage : 27:00, les militaires arrivent et marchent sur le joueur"), [](FHotPointS10Essai& E)
	{
		E.Forces()->ServeurCaler(1620.f);
	}, [](FHotPointS10Essai& E)
	{
		const int32 Attendus = E.Forces()->GetLigne(EHotPointForce::Militaire).par_joueur;
		if (E.Forces()->NbMilitaires() < Attendus && E.Depuis < 15.0)
		{
			return false;
		}
		E.Verifier(E.Forces()->GetPhase() == EHotPointPhaseForces::Bouclage, TEXT("27:00 : bouclage"));
		E.Verifier(E.Forces()->NbMilitaires() == Attendus, FString::Printf(TEXT("%d militaires pour un joueur libre (%d)"), Attendus, E.Forces()->NbMilitaires()));
		for (AHotPointMilitaireIA* M : E.Forces()->GetMilitaires())
		{
			const float Distance = FVector::Dist2D(M->GetPawn()->GetActorLocation(), E.P()->GetActorLocation()) / 100.f;
			const FHotPointLigneForce& L = E.Forces()->GetLigne(EHotPointForce::Militaire);
			E.Verifier(Distance >= L.apparition_loin_m - 1.f && Distance <= L.apparition_max_m + 10.f, FString::Printf(TEXT("Militaire apparu hors de portée du joueur (%.0f m)"), Distance));
			E.Verifier(M->GetCible() == E.P(), TEXT("Il vise le joueur libre"));
			const UHotPointAllureForce* Allure = UHotPointAllureForce::De(M->GetPawn());
			E.Verifier(Allure && Allure->GetForce() == EHotPointForce::Militaire && Allure->GetNbPieces() >= 8, TEXT("Habillé en militaire"));
		}
		return true;
	}});

	Etapes.Add({ TEXT("Bouclage : un militaire ne peut pas être vaincu"), nullptr, [](FHotPointS10Essai& E)
	{
		AHotPointMilitaireIA* M = E.Forces()->GetMilitaires().Num() > 0 ? E.Forces()->GetMilitaires()[0] : nullptr;
		AHotPointPersonnage* Corps = M ? Cast<AHotPointPersonnage>(M->GetPawn()) : nullptr;
		UHotPointSante* Sante = Corps ? Corps->GetComposantSante() : nullptr;
		if (E.Verifier(Sante != nullptr, TEXT("Le militaire a une santé")))
		{
			Sante->RecevoirDegats(500.f, E.P());
			E.Verifier(!Sante->EstATerre() && Sante->GetSante() == Sante->GetSanteMax(), TEXT("500 de dégâts : rien (intouchable)"));
		}
		return true;
	}});

	Etapes.Add({ TEXT("Bouclage : au contact, arrêté après 2 s, pas avant"), [](FHotPointS10Essai& E)
	{
		// un militaire posé à 2 m du joueur (la marche est vérifiée en réseau) ; les autres sont mis de côté
		TArray<AHotPointMilitaireIA*> Ms = E.Forces()->GetMilitaires();
		for (int32 I = 0; I < Ms.Num(); ++I)
		{
			const FVector Ou = I == 0 ? E.P()->GetActorLocation() + FVector(200.f, 0.f, 0.f) : E.P()->GetActorLocation() + FVector(20000.f, 5000.f * I, 0.f);
			Ms[I]->GetPawn()->SetActorLocation(Ou, false, nullptr, ETeleportType::TeleportPhysics);
		}
		E.Mesures.Add(TEXT("debut"), E.Maintenant);
	}, [](FHotPointS10Essai& E)
	{
		// l'état du joueur, lu sur son contrôleur : arrêté, il lâche son personnage
		const bool bArrete = E.PCServeur.IsValid() && E.Forces()->EstArreteParMilitaires(E.PCServeur->PlayerState);
		const FHotPointLigneForce& L = E.Forces()->GetLigne(EHotPointForce::Militaire);
		if (!bArrete)
		{
			if (E.Depuis > L.arret_duree_s + 3.0)
			{
				E.Verifier(false, TEXT("Le joueur n'est pas arrêté au contact d'un militaire"));
				return true;
			}
			return false;
		}
		E.Verifier(E.Depuis >= L.arret_duree_s - 0.05, FString::Printf(TEXT("Arrêté après %.2f s de contact (pas avant %.1f s)"), E.Depuis, L.arret_duree_s));
		E.Verifier(E.Depuis <= L.arret_duree_s + 0.6, FString::Printf(TEXT("Arrêté vite après %.1f s (%.2f s)"), L.arret_duree_s, E.Depuis));
		E.Verifier(E.P()->GetCharacterMovement()->MovementMode == MOVE_None, TEXT("Arrêté : il ne bouge plus"));
		E.Verifier(E.P()->GetComposantSante()->EstIntouchable(), TEXT("Arrêté : hors de la partie, plus aucun dégât"));
		const APlayerController* PC = E.PCServeur.Get();
		E.Verifier(PC && PC->IsInState(NAME_Spectating) && PC->GetPawn() != E.P(), TEXT("Arrêté : le joueur est spectateur (il ne marche, ne tire ni n'agit plus)"));
		Ecrire(FString::Printf(TEXT("Bouclage : arrêté après %.2f s de contact"), E.Depuis));
		return true;
	}});

	Etapes.Add({ TEXT("Fin : 30:00"), [](FHotPointS10Essai& E)
	{
		E.Forces()->ServeurCaler(1800.f);
	}, [](FHotPointS10Essai& E)
	{
		E.Verifier(E.Forces()->GetPhase() == EHotPointPhaseForces::Fin, TEXT("30:00 : fin de la partie"));
		E.Verifier(E.Forces()->SwatVoulus() == 0 && E.Forces()->MilitairesVoulus() == 0, TEXT("Plus d'arrivée après la fin"));
		E.Forces()->OnPhase.Clear();
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07sAssautTest, "HotPoint.T07s.Assaut", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT07sAssautTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerSolo(this, ConstruireAssaut);
}

// ============================================================================================================
// T07s.Charge : 35 agents habillés
// ============================================================================================================

static void ConstruireCharge(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Charge : les pièces préchargées au départ"), nullptr, [](FHotPointS10Essai& E)
	{
		if (!E.Forces()->PrechargementFini() && E.Depuis < 30.0)
		{
			return false;
		}
		E.Verifier(E.Forces()->PrechargementFini(), FString::Printf(TEXT("Préchargement des pièces fini (%.1f s)"), E.Depuis));
		Ecrire(FString::Printf(TEXT("Charge : préchargement des pièces fini en %.1f s de jeu"), E.Depuis));
		return true;
	}, 40.f });

	Etapes.Add({ TEXT("Charge : 7 policiers, 12 SWAT, 16 militaires"), [](FHotPointS10Essai& E)
	{
		E.Police()->DefinirPlacesPourTest(0);
		const double Debut = FPlatformTime::Seconds();
		const FVector Base = E.P()->GetActorLocation() + FVector(3000.f, -4000.f, -90.f);
		int32 I = 0;
		for (int32 N = 0; N < 7; ++N)
		{
			E.Police()->CreerAgent(Base + FVector(300.f * (I % 7), 300.f * (I / 7), 0.f), 0.f, EHotPointForce::Police);
			++I;
		}
		for (int32 N = 0; N < 12; ++N)
		{
			E.Police()->CreerAgent(Base + FVector(300.f * (I % 7), 300.f * (I / 7), 0.f), 0.f, EHotPointForce::Swat);
			++I;
		}
		E.Mesures.Add(TEXT("habillage_ms"), (FPlatformTime::Seconds() - Debut) * 1000.0 / 19.0);
		// 16 vrais militaires (le plafond), tous sur le joueur ; la phase reste normale : l'état-major n'en fait venir aucun autre
		for (int32 N = 0; N < 16; ++N)
		{
			E.Forces()->ServeurFaireVenirMilitaire(E.P());
		}
	}, [](FHotPointS10Essai& E)
	{
		if (E.Depuis < 0.5)
		{
			return false;
		}
		E.Verifier(E.Forces()->NbMilitaires() == 16, FString::Printf(TEXT("16 militaires en jeu (%d)"), E.Forces()->NbMilitaires()));
		// l'état-major mesuré seul : 120 appels
		const double Debut = FPlatformTime::Seconds();
		for (int32 N = 0; N < 120; ++N)
		{
			E.Forces()->Avancer(1.f / 60.f);
		}
		const double EtatMajorMs = (FPlatformTime::Seconds() - Debut) * 1000.0 / 120.0;
		// les militaires pilotés : leur image (choix de la cible, marche, contact)
		double MilitairesMs = 0.0;
		const TArray<AHotPointMilitaireIA*> Ms = E.Forces()->GetMilitaires();
		const double Debut2 = FPlatformTime::Seconds();
		for (int32 N = 0; N < 60; ++N)
		{
			for (AHotPointMilitaireIA* M : Ms)
			{
				M->Tick(1.f / 60.f);
			}
		}
		MilitairesMs = (FPlatformTime::Seconds() - Debut2) * 1000.0 / 60.0;
		const double Creation = E.Mesures.FindRef(TEXT("habillage_ms"));
		// l'habillage seul (les pièces, sans l'apparition du personnage) : refait sur 5 agents déjà là
		double Habillage = 0.0;
		int32 Refaits = 0;
		for (TActorIterator<AHotPointPersonnage> It(E.S()); It && Refaits < 5; ++It)
		{
			const UHotPointAllureForce* Allure = UHotPointAllureForce::De(*It);
			if (Allure && !Allure->GetAllure().EstVide())
			{
				const double Debut3 = FPlatformTime::Seconds();
				HotPointAllure::Habiller(It->GetMesh(), Allure->GetAllure());
				Habillage += (FPlatformTime::Seconds() - Debut3) * 1000.0;
				++Refaits;
			}
		}
		Habillage /= FMath::Max(1, Refaits);
		Ecrire(FString::Printf(TEXT("Charge : apparition complète %.2f ms par agent (personnage, contrôleur, allure) dont habillage %.2f ms ; état-major %.3f ms par image ; 16 militaires %.3f ms par image"),
			Creation, Habillage, EtatMajorMs, MilitairesMs));
		E.Verifier(Creation < 12.0, FString::Printf(TEXT("Apparition complète d'un agent : moins de 12 ms, une seule fois (%.2f)"), Creation));
		E.Verifier(EtatMajorMs < 0.5, FString::Printf(TEXT("État-major : moins de 0,5 ms par image (%.3f)"), EtatMajorMs));
		E.Verifier(MilitairesMs < 1.0, FString::Printf(TEXT("16 militaires : moins de 1 ms par image (%.3f)"), MilitairesMs));
		E.Verifier(Habillage < 4.0, FString::Printf(TEXT("Habillage seul (pièces préchargées) : moins de 4 ms par agent, une seule fois à l'apparition (%.2f)"), Habillage));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07sChargeTest, "HotPoint.T07s.Charge", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT07sChargeTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerSolo(this, ConstruireCharge);
}

// ============================================================================================================
// T07s.Reseau et ServeurDedie
// ============================================================================================================

static void ConstruireReseauForces(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Réseau : agents habillés chez l'invité"), [](FHotPointS10Essai& E)
	{
		E.Police()->DefinirPlacesPourTest(0);
		const FVector Pieds = E.PionServeur->GetActorLocation() + FVector(600.f, 0.f, -90.f);
		AHotPointPolicierIA* Swat = E.Police()->CreerAgent(Pieds, 180.f, EHotPointForce::Swat);
		AHotPointPolicierIA* Agent = E.Police()->CreerAgent(Pieds + FVector(0.f, 300.f, 0.f), 180.f, EHotPointForce::Militaire);
		E.A1 = Swat ? Swat->GetPawn() : nullptr;
		E.A2 = Agent ? Agent->GetPawn() : nullptr;
	}, [](FHotPointS10Essai& E)
	{
		int32 Habilles = 0;
		int32 Controleurs = 0;
		for (TActorIterator<AHotPointPersonnage> It(E.C()); It; ++It)
		{
			const UHotPointAllureForce* Allure = UHotPointAllureForce::De(*It);
			if (Allure && Allure->GetNbPieces() >= 8 && !Allure->GetAllure().EstVide())
			{
				++Habilles;
			}
		}
		for (TActorIterator<AHotPointPolicierIA> It(E.C()); It; ++It)
		{
			++Controleurs;
		}
		if (Habilles < 2 && E.Depuis < 10.0)
		{
			return false;
		}
		E.Verifier(Habilles >= 2, FString::Printf(TEXT("L'invité voit les 2 agents habillés (%d)"), Habilles));
		E.Verifier(Controleurs == 0, TEXT("Aucun contrôleur IA chez l'invité : le serveur seul les pilote"));
		// même allure de part et d'autre
		const UHotPointAllureForce* SurServeur = UHotPointAllureForce::De(E.A1.Get());
		bool bMeme = false;
		for (TActorIterator<AHotPointPersonnage> It(E.C()); It; ++It)
		{
			const UHotPointAllureForce* Allure = UHotPointAllureForce::De(*It);
			bMeme = bMeme || (Allure && SurServeur && Allure->GetAllure() == SurServeur->GetAllure());
		}
		E.Verifier(bMeme, TEXT("Le SWAT a la même allure chez l'invité que sur le serveur"));
		if (E.bDedie)
		{
			E.Verifier(SurServeur && SurServeur->GetNbPieces() == 0, TEXT("Serveur dédié : aucune pièce construite (pas d'écran)"));
		}
		Ecrire(FString::Printf(TEXT("réseau : %d agents habillés chez l'invité après %.1f s"), Habilles, E.Depuis));
		return true;
	}});

	Etapes.Add({ TEXT("Réseau : un agent qui devient pertinent arrive habillé (rattrapage)"), [](FHotPointS10Essai& E)
	{
		const FVector Loin = E.PionServeur->GetActorLocation() + FVector(0.f, 40000.f, -90.f);
		AHotPointPolicierIA* Agent = E.Police()->CreerAgent(Loin, 0.f, EHotPointForce::Police);
		E.Acteurs.Reset();
		E.Acteurs.Add(Agent ? Agent->GetPawn() : nullptr);
		E.Mesures.Add(TEXT("rapproche"), 0.0);
	}, [](FHotPointS10Essai& E)
	{
		AActor* Agent = E.Acteurs.Num() > 0 ? E.Acteurs[0].Get() : nullptr;
		if (!Agent)
		{
			E.Verifier(false, TEXT("Agent loin posé"));
			return true;
		}
		if (E.Depuis > 2.0 && E.Mesures[TEXT("rapproche")] == 0.0)
		{
			Agent->SetActorLocation(E.PionServeur->GetActorLocation() + FVector(900.f, -300.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			E.Mesures[TEXT("rapproche")] = E.Depuis;
		}
		const UHotPointAllureForce* Serveur = UHotPointAllureForce::De(Agent);
		for (TActorIterator<AHotPointPersonnage> It(E.C()); It; ++It)
		{
			const UHotPointAllureForce* Allure = UHotPointAllureForce::De(*It);
			if (Allure && Serveur && Allure->GetAllure() == Serveur->GetAllure() && Allure->GetNbPieces() >= 8)
			{
				// les personnages sont encore pertinents à 400 m : l'agent arrive habillé dès sa première réplication (comme pour un joueur qui arrive)
				Ecrire(FString::Printf(TEXT("réseau : agent apparu à 400 m, habillé chez l'invité dès sa première réplication (%.1f s après l'apparition%s)"),
					E.Depuis, E.Mesures[TEXT("rapproche")] > 0.0 ? TEXT(", après le rapprochement") : TEXT(", avant tout rapprochement")));
				return true;
			}
		}
		if (E.Depuis > 15.0)
		{
			E.Verifier(false, TEXT("L'agent devenu pertinent arrive habillé chez l'invité"));
			return true;
		}
		return false;
	}});

	Etapes.Add({ TEXT("Réseau : la phase et l'heure de partie chez l'invité"), [](FHotPointS10Essai& E)
	{
		E.Forces()->ServeurCaler(1200.f);
	}, [](FHotPointS10Essai& E)
	{
		UHotPointForces* ForcesClient = UHotPointForces::Get(E.C());
		if ((!ForcesClient || ForcesClient->GetPhase() != EHotPointPhaseForces::Assaut) && E.Depuis < 6.0)
		{
			return false;
		}
		E.Verifier(ForcesClient && ForcesClient->GetPhase() == EHotPointPhaseForces::Assaut, TEXT("L'invité sait que l'assaut a commencé"));
		const float Ecart = ForcesClient ? FMath::Abs(ForcesClient->GetHeurePartieS() - E.Forces()->GetHeurePartieS()) : 999.f;
		E.Verifier(Ecart < 1.f, FString::Printf(TEXT("Même heure de partie chez l'invité (écart %.2f s)"), Ecart));
		return true;
	}});

	Etapes.Add({ TEXT("Réseau : le client tricheur ne change rien"), [](FHotPointS10Essai& E)
	{
		UHotPointForces* ForcesClient = UHotPointForces::Get(E.C());
		bool bRefuse = true;
		if (ForcesClient)
		{
			ForcesClient->ServeurCaler(100.f);
			bRefuse = !ForcesClient->ServeurArreterParMilitaires(E.PionClient.Get(), nullptr);
		}
		for (TActorIterator<AHotPointPersonnage> It(E.C()); It; ++It)
		{
			if (UHotPointAllureForce* Allure = UHotPointAllureForce::De(*It))
			{
				FHotPointAllure Faux = Allure->GetAllure();
				Faux.Tenue = TEXT("MILITAIRE_COMBAT");
				bRefuse = bRefuse && !Allure->ServeurDefinir(Faux);
			}
		}
		E.Verifier(bRefuse, TEXT("Le client ne peut ni arrêter, ni changer une allure (refusé chez lui)"));
	}, [](FHotPointS10Essai& E)
	{
		if (E.Depuis < 1.5)
		{
			return false;
		}
		E.Verifier(E.Forces()->GetPhase() == EHotPointPhaseForces::Assaut, TEXT("Le serveur reste à l'assaut"));
		E.Verifier(!E.Forces()->EstArreteParMilitaires(E.PCServeur.IsValid() ? E.PCServeur->PlayerState : nullptr), TEXT("Personne n'est arrêté sur le serveur"));
		return true;
	}});

	Etapes.Add({ TEXT("Réseau : un militaire arrête l'invité (décidé par le serveur)"), [](FHotPointS10Essai& E)
	{
		E.Forces()->ServeurCaler(1620.f);
	}, [](FHotPointS10Essai& E)
	{
		TArray<AHotPointMilitaireIA*> Ms = E.Forces()->GetMilitaires();
		if (Ms.Num() == 0)
		{
			if (E.Depuis > 10.0)
			{
				E.Verifier(false, TEXT("Des militaires sont venus"));
				return true;
			}
			return false;
		}
		if (!E.Mesures.Contains(TEXT("contact")))
		{
			// le premier militaire part de 8 m : on vérifie qu'il marche jusqu'à l'invité puis l'arrête (sans maillage : tout droit)
			for (int32 I = 0; I < Ms.Num(); ++I)
			{
				const FVector Ou = E.PionServeur->GetActorLocation() + (I == 0 ? FVector(800.f, 0.f, 0.f) : FVector(-30000.f, 5000.f * I, 0.f));
				Ms[I]->GetPawn()->SetActorLocation(Ou, false, nullptr, ETeleportType::TeleportPhysics);
				Ms[I]->DefinirCible(Cast<APawn>(E.PionServeur.Get()));
			}
			E.Mesures.Add(TEXT("contact"), E.Depuis);
			return false;
		}
		UHotPointForces* ForcesClient = UHotPointForces::Get(E.C());
		// l'état du joueur, lu sur son contrôleur (arrêté, il lâche son personnage), de part et d'autre
		const APlayerController* PCInvite = E.C()->GetFirstPlayerController();
		const bool bServeur = E.PCServeur.IsValid() && E.Forces()->EstArreteParMilitaires(E.PCServeur->PlayerState);
		const bool bClient = ForcesClient && PCInvite && ForcesClient->EstArreteParMilitaires(PCInvite->PlayerState);
		if (!(bServeur && bClient) && E.Depuis < 25.0)
		{
			return false;
		}
		E.Verifier(bServeur, TEXT("Le serveur a arrêté l'invité"));
		E.Verifier(bClient, TEXT("L'invité sait qu'il est arrêté (état répliqué)"));
		const APlayerController* PCClient = E.C()->GetFirstPlayerController();
		E.Verifier(PCClient && PCClient->IsInState(NAME_Spectating), TEXT("Chez l'invité : il est spectateur (il ne marche, ne tire ni n'agit plus)"));
		E.Verifier(E.PCServeur.IsValid() && E.PCServeur->IsInState(NAME_Spectating), TEXT("Sur le serveur : son contrôleur est spectateur, son personnage lâché"));
		Ecrire(FString::Printf(TEXT("réseau : le militaire a marché 8 m puis arrêté l'invité en %.1f s"), E.Depuis - E.Mesures[TEXT("contact")]));
		return true;
	}, 40.f });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07sReseauTest, "HotPoint.T07s.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT07sReseauTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerReseau(this, false, ConstruireReseauForces);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07sServeurDedieTest, "HotPoint.T07s.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT07sServeurDedieTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerReseau(this, true, ConstruireReseauForces);
}

// ============================================================================================================
// T08c.Borne : le mode normal sur un client de serveur dédié.
static void ConstruireBorne(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Borne : cour vide et accès réservé"), [](FHotPointS10Essai& E)
	{
		FTransform Mur;
		TArray<FTransform> Places;
		CommissariatEssai(FVector(2500,0,0),Mur,Places);
		auto* C = E.Commissariat();
		if (!E.Verifier(C->ServeurPoser(Mur,Places) && C->GetBorne(),TEXT("Borne posée"))) return;
		C->Avancer(240.f);
		E.Verifier(C->GetVoitures().IsEmpty(),TEXT("Aucune voiture sans demande, même après 4 minutes"));
		auto* Partie = UHotPointPartie::Get(E.S());
		auto* Salons = UHotPointSalons::Get(E.S());
		if (!E.Verifier(Partie && Salons && E.P(),TEXT("Partie et invité prêts"))) return;
		Partie->ServeurInscrire(E.PCServeur.Get());
		Partie->ServeurDemarrer();
		Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
		Salons->Assurer(E.P()->GetPlayerState());
		const FVector Devant = C->GetBorne()->GetActorLocation() + C->GetBorne()->GetActorForwardVector()*155.;
		E.P()->SetActorLocation(Devant,false,nullptr,ETeleportType::TeleportPhysics);
		C->GetBorne()->Interagir(E.P());
		E.Verifier(C->GetVoitures().IsEmpty(),TEXT("Aucune livraison au bandit"));
		Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Police);
		Partie->ServeurDefinirCamp(E.P()->GetPlayerState(),EHotPointEquipe::Police);
		E.P()->SetActorLocation(Places[0].GetLocation()+FVector(0,0,94),false,nullptr,ETeleportType::TeleportPhysics);
		C->GetBorne()->Interagir(E.P());
		E.Verifier(C->GetVoitures().IsEmpty(),TEXT("Demande distante refusée"));
		E.P()->SetActorLocation(Devant,false,nullptr,ETeleportType::TeleportPhysics);
		E.A1 = E.S()->SpawnActor<AHotPointPersonnage>(Places[0].GetLocation()+FVector(0,0,94),FRotator::ZeroRotator);
		E.Verifier(E.A1.IsValid(),TEXT("Piéton sur la place 01"));
		C->GetBorne()->Interagir(E.P());
		C->GetBorne()->Interagir(E.P());
		const auto Parc = C->GetVoitures();
		if (!E.Verifier(Parc.Num()==1,TEXT("Une seule voiture après deux demandes"))) return;
		E.Verifier(Parc[0]->EstPolice() && C->NumeroPlace(Parc[0])==2,TEXT("Place 01 bloquée, livraison sur 02"));
		E.A2 = Parc[0];
	}, [](FHotPointS10Essai& E)
	{
		if (E.Depuis<2.) return false;
		bool bBorne = false, bVoiture = false;
		for (TActorIterator<AHotPointBorneParc> It(E.C());It;++It) bBorne = true;
		for (TActorIterator<AHotPointVoiture> It(E.C());It;++It)
		{
			if (auto* S = Cast<AHotPointVoiture>(E.A2.Get()))
				bVoiture |= It->EstPolice() && It->GetNomVoiture()==S->GetNomVoiture() &&
					FVector::Dist2D(It->GetActorLocation(),S->GetActorLocation())<100.;
		}
		if ((!bBorne || !bVoiture) && E.Depuis<6.) return false;
		E.Verifier(bBorne && bVoiture,TEXT("Le client reçoit la borne et le même modèle à la même place"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08cBorneTest, "HotPoint.T08c.Borne", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT08cBorneTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerReseau(this, true, ConstruireBorne);
}

// T08c.Pose
// ============================================================================================================

static void ConstruirePose(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Pose : un commissariat loin du joueur"), [](FHotPointS10Essai& E)
	{
		FTransform Mur;
		TArray<FTransform> Places;
		CommissariatEssai(FVector(60000.f, 0.f, 0.f), Mur, Places);
		E.Verifier(!E.Commissariat()->ServeurPoserDepuisCarte(), TEXT("Un sol plat n'a pas de commissariat (pas la ville neuve)"));
		E.Verifier(E.Commissariat()->ServeurPoser(Mur, Places, true), TEXT("Le parc permanent de référence se pose"));
		E.Verifier(!E.Commissariat()->ServeurPoser(Mur, Places), TEXT("Un seul commissariat (le second est refusé)"));
	}, [](FHotPointS10Essai& E)
	{
		if (E.Depuis < 1.0)
		{
			return false;
		}
		UHotPointCommissariat* C = E.Commissariat();
		E.Verifier(C->GetPointsReapparition().Num() == 10, TEXT("10 points de réapparition"));
		E.Verifier(C->GetArmoire() != nullptr, TEXT("L'armoire est posée"));
		const TArray<AHotPointVoiture*> Voitures = C->GetVoitures();
		E.Verifier(Voitures.Num() == 10, FString::Printf(TEXT("10 voitures de police dans la cour (%d)"), Voitures.Num()));
		TSet<FString> Modeles;
		bool bToutesPolice = true;
		for (const AHotPointVoiture* V : Voitures)
		{
			Modeles.Add(V->GetNomVoiture());
			bToutesPolice = bToutesPolice && V->EstPolice() && V->bGaree;
		}
		E.Verifier(bToutesPolice, TEXT("Ce sont des voitures de police garées (volables par un voleur)"));
		E.Verifier(Modeles.Num() == 10, FString::Printf(TEXT("10 modèles différents (%d)"), Modeles.Num()));
		int32 DecorPose = 0;
		for (TActorIterator<AHotPointDecorCommissariat> It(E.S()); It; ++It)
		{
			++DecorPose;
		}
		E.Verifier(DecorPose >= 3, FString::Printf(TEXT("Le décor du poste (QAPoliceStation) : %d éléments"), DecorPose));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08cPoseTest, "HotPoint.T08c.Pose", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT08cPoseTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerSolo(this, ConstruirePose);
}

// ============================================================================================================
// T08c.Reapparition : réapparition, protection, IA
// ============================================================================================================

static void ConstruireReapparition(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Réapparition : un policier humain réapparaît au commissariat, protégé"), [](FHotPointS10Essai& E)
	{
		FTransform Mur;
		TArray<FTransform> Places;
		CommissariatEssai(FVector(20000.f, 0.f, 0.f), Mur, Places);
		E.Commissariat()->ServeurPoser(Mur, Places, false);
		Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Police);
		APlayerController* PC = E.PCServeur.Get();
		APawn* Ancien = PC->GetPawn();
		PC->UnPossess();
		Ancien->Destroy();
		E.S()->GetAuthGameMode()->RestartPlayer(PC);
		E.PionServeur = PC->GetPawn();
	}, [](FHotPointS10Essai& E)
	{
		AHotPointPersonnage* P = E.P();
		float PlusPres = 1.0e6f;
		for (const FTransform& Point : E.Commissariat()->GetPointsReapparition())
		{
			PlusPres = FMath::Min(PlusPres, static_cast<float>(FVector::Dist2D(Point.GetLocation(), P ? P->GetActorLocation() : FVector::ZeroVector)));
		}
		E.Verifier(P && PlusPres < 100.f, FString::Printf(TEXT("Il réapparaît sur un point du commissariat (%.0f cm)"), PlusPres));
		const UHotPointProtectionPolice* Protection = UHotPointProtectionPolice::De(P);
		E.Verifier(Protection && Protection->EstProtege() && P->GetComposantSante()->EstIntouchable(), TEXT("Protégé à la réapparition"));
		P->GetComposantSante()->RecevoirDegats(60.f, nullptr);
		E.Verifier(P->GetComposantSante()->GetSante() == P->GetComposantSante()->GetSanteMax(), TEXT("Protégé : 60 de dégâts ne font rien"));
		return true;
	}});

	Etapes.Add({ TEXT("Protection : perdue au premier coup"), [](FHotPointS10Essai& E)
	{
		E.P()->GetArmes()->ServeurFrapper();
	}, [](FHotPointS10Essai& E)
	{
		if (E.Depuis < 0.3)
		{
			return false;
		}
		const UHotPointProtectionPolice* Protection = UHotPointProtectionPolice::De(E.P());
		E.Verifier(Protection && !Protection->EstProtege() && !E.P()->GetComposantSante()->EstIntouchable(), TEXT("Après un coup : plus protégé, les dégâts comptent"));
		return true;
	}});

	Etapes.Add({ TEXT("Protection : perdue au bout du délai"), [](FHotPointS10Essai& E)
	{
		UHotPointProtectionPolice::De(E.P())->ServeurProteger(1.f);
	}, [](FHotPointS10Essai& E)
	{
		const bool bProtege = UHotPointProtectionPolice::De(E.P())->EstProtege();
		if (E.Depuis < 0.8)
		{
			E.Verifier(bProtege, TEXT("Encore protégé avant le délai"));
			return false;
		}
		if (bProtege && E.Depuis < 1.5)
		{
			return false;
		}
		E.Verifier(!bProtege, FString::Printf(TEXT("Plus protégé après le délai (%.2f s)"), E.Depuis));
		return true;
	}});

	Etapes.Add({ TEXT("Réapparition : un voleur jamais au commissariat"), [](FHotPointS10Essai& E)
	{
		Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
		APlayerController* PC = E.PCServeur.Get();
		APawn* Ancien = PC->GetPawn();
		PC->UnPossess();
		Ancien->Destroy();
		E.S()->GetAuthGameMode()->RestartPlayer(PC);
		E.PionServeur = PC->GetPawn();
	}, [](FHotPointS10Essai& E)
	{
		const float Distance = FVector::Dist2D(E.P()->GetActorLocation(), E.Commissariat()->GetMur().GetLocation());
		E.Verifier(Distance > 5000.f, FString::Printf(TEXT("Le voleur réapparaît ailleurs (%.0f m du commissariat)"), Distance / 100.f));
		E.Verifier(UHotPointProtectionPolice::De(E.P()) == nullptr, TEXT("Le voleur n'a pas de protection"));
		return true;
	}});

	Etapes.Add({ TEXT("Réapparition : un policier IA à terre n'est jamais refait au point de départ"), [](FHotPointS10Essai& E)
	{
		AHotPointPolicierIA* Agent = E.Police()->PoserPolicier(E.P()->GetActorLocation() + FVector(2000.f, 0.f, -90.f), 0.f);
		E.A1 = Agent;
		int32 Avant = 0;
		for (TActorIterator<AHotPointPersonnage> It(E.S()); It; ++It)
		{
			++Avant;
		}
		E.Mesures.Add(TEXT("avant"), Avant);
		if (Agent)
		{
			APawn* Pion = Agent->GetPawn();
			Agent->UnPossess();
			Pion->Destroy();
			E.S()->GetAuthGameMode()->RestartPlayer(Agent);
		}
	}, [](FHotPointS10Essai& E)
	{
		if (E.Depuis < 0.3)
		{
			return false;
		}
		int32 Apres = 0;
		for (TActorIterator<AHotPointPersonnage> It(E.S()); It; ++It)
		{
			Apres += It->IsActorBeingDestroyed() ? 0 : 1;
		}
		E.Verifier(!E.A1.IsValid() || E.A1->IsActorBeingDestroyed(), TEXT("Le contrôleur du policier IA est retiré"));
		E.Verifier(Apres == static_cast<int32>(E.Mesures[TEXT("avant")]) - 1, TEXT("Aucun personnage refait au point de départ de la carte"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08cReapparitionTest, "HotPoint.T08c.Reapparition", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT08cReapparitionTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerSolo(this, ConstruireReapparition);
}

// ============================================================================================================
// T08c.Armoire
// ============================================================================================================

static void ConstruireArmoire(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Armoire : un policier se réarme, au plein rien ne se passe"), [](FHotPointS10Essai& E)
	{
		FTransform Mur;
		TArray<FTransform> Places;
		CommissariatEssai(E.P()->GetActorLocation() + FVector(300.f, 0.f, -90.f), Mur, Places);
		E.Commissariat()->ServeurPoser(Mur, Places, false);
		Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Police);
	}, [](FHotPointS10Essai& E)
	{
		AHotPointArmoirePolice* Armoire = E.Commissariat()->GetArmoire();
		UHotPointArmes* Armes = E.P()->GetArmes();
		if (!E.Verifier(Armoire && Armes, TEXT("Armoire et armes")))
		{
			return true;
		}
		FHotPointLigneMunitions M;
		HotPointTablesJeu::TrouverMunitions(TEXT("LEGER"), M);
		const FHotPointInfoInteraction Info = Armoire->DonnerInfoInteraction(E.P());
		E.Verifier(Info.bDisponible && Info.DureeMaintienS == 0.f && Info.Message.ToString().Contains(TEXT("réarmer")), FString::Printf(TEXT("Policier : « %s », instantané"), *Info.Message.ToString()));
		Armoire->Interagir(E.P());
		E.Verifier(Armes->GetReserve() == M.plafond, FString::Printf(TEXT("Réserve au plafond (%d / %d)"), Armes->GetReserve(), M.plafond));
		const int32 Avant = Armoire->GetNbReArmements();
		Armoire->Interagir(E.P());
		E.Verifier(Armoire->GetNbReArmements() == Avant, TEXT("Au plein : rien ne se passe"));
		E.Verifier(Armoire->DonnerInfoInteraction(E.P()).Message.ToString().Contains(TEXT("plein")), TEXT("Au plein : « Munitions au plein »"));
		return true;
	}});

	Etapes.Add({ TEXT("Armoire : un voleur s'y sert en forçant, et devient recherché"), [](FHotPointS10Essai& E)
	{
		Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
	}, [](FHotPointS10Essai& E)
	{
		AHotPointArmoirePolice* Armoire = E.Commissariat()->GetArmoire();
		// un voleur neuf (réserve de départ, sous le plafond), tout près de l'armoire
		AHotPointPersonnage* Voleur = Poser(E.S(), Armoire->GetActorLocation() + FVector(150.f, 0.f, 0.f), EHotPointEquipe::Bandit);
		const FHotPointInfoInteraction Info = Armoire->DonnerInfoInteraction(Voleur);
		E.Verifier(Info.bDisponible && Info.DureeMaintienS >= 2.f, FString::Printf(TEXT("Voleur : « %s », à maintenir 2 s"), *Info.Message.ToString()));
		Armoire->Interagir(Voleur);
		const AHotPointEtatJoueur* EtatVoleur = Etat(Voleur);
		E.Verifier(EtatVoleur && EtatVoleur->EstRecherche(), TEXT("Le voleur qui force l'armoire devient recherché (alarme, cambriolage)"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08cArmoireTest, "HotPoint.T08c.Armoire", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT08cArmoireTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerSolo(this, ConstruireArmoire);
}

// ============================================================================================================
// T08c.Voitures : retour des voitures abandonnées
// ============================================================================================================

static void ConstruireVoitures(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Voitures : une voiture abandonnée revient à sa place"), [](FHotPointS10Essai& E)
	{
		FTransform Mur;
		TArray<FTransform> Places;
		CommissariatEssai(FVector(60000.f, 0.f, 0.f), Mur, Places);
		E.Commissariat()->ServeurPoser(Mur, Places, true);
		E.Commissariat()->DefinirAbandonPourTest(2.f);
	}, [](FHotPointS10Essai& E)
	{
		UHotPointCommissariat* C = E.Commissariat();
		if (E.Depuis < 1.0)
		{
			return false;
		}
		if (!E.A1.IsValid() && !E.Mesures.Contains(TEXT("deplacee")))
		{
			AHotPointVoiture* V = C->GetVoitures().IsValidIndex(2) ? C->GetVoitures()[2] : nullptr;
			if (!E.Verifier(V != nullptr, TEXT("La voiture de la place 3")))
			{
				return true;
			}
			V->Teleporter(FTransform(C->GetPlaces()[2].GetLocation() + FVector(-3000.f, 0.f, 80.f)));
			E.A1 = V;
			E.Mesures.Add(TEXT("deplacee"), E.Depuis);
			return false;
		}
		if (C->GetNbRetours() == 0 && E.Depuis < 12.0)
		{
			return false;
		}
		E.Verifier(C->GetNbRetours() == 1, FString::Printf(TEXT("Un retour (%d)"), C->GetNbRetours()));
		const AHotPointVoiture* Nouvelle = C->GetVoitures().IsValidIndex(2) ? C->GetVoitures()[2] : nullptr;
		E.Verifier(Nouvelle && FVector::Dist2D(Nouvelle->GetActorLocation(), C->GetPlaces()[2].GetLocation()) < 300.f, TEXT("Revenue intacte à sa place"));
		E.Verifier(!E.A1.IsValid() || E.A1->IsActorBeingDestroyed(), TEXT("L'ancienne a disparu (hors de vue : aucun joueur à 150 m)"));
		E.Verifier(Nouvelle && Nouvelle->bGaree && !Nouvelle->EstMoteurCasse(), TEXT("Garée et en état"));
		return true;
	}});

	Etapes.Add({ TEXT("Voitures : une place occupée fait attendre"), [](FHotPointS10Essai& E)
	{
		UHotPointCommissariat* C = E.Commissariat();
		AHotPointVoiture* V = C->GetVoitures().IsValidIndex(5) ? C->GetVoitures()[5] : nullptr;
		if (V)
		{
			V->Teleporter(FTransform(C->GetPlaces()[5].GetLocation() + FVector(-3000.f, 2000.f, 80.f)));
		}
		E.A2 = Poser(E.S(), C->GetPlaces()[5].GetLocation(), EHotPointEquipe::Bandit);
		E.Mesures.Add(TEXT("retours"), C->GetNbRetours());
	}, [](FHotPointS10Essai& E)
	{
		UHotPointCommissariat* C = E.Commissariat();
		if (E.Depuis < 5.0)
		{
			E.Verifier(C->GetNbRetours() == static_cast<int32>(E.Mesures[TEXT("retours")]), TEXT("Place occupée : la voiture attend"));
			return false;
		}
		if (E.A2.IsValid())
		{
			E.A2->Destroy();
			E.A2.Reset();
			E.Mesures.Add(TEXT("libre"), E.Depuis);
		}
		if (C->GetNbRetours() == static_cast<int32>(E.Mesures[TEXT("retours")]) && E.Depuis < 12.0)
		{
			return false;
		}
		E.Verifier(C->GetNbRetours() == static_cast<int32>(E.Mesures[TEXT("retours")]) + 1, TEXT("Place libérée : la voiture revient"));
		C->DefinirAbandonPourTest(-1.f);
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08cVoituresTest, "HotPoint.T08c.Voitures", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT08cVoituresTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerSolo(this, ConstruireVoitures);
}

// ============================================================================================================
// T08c.Reseau et ServeurDedie
// ============================================================================================================

static void ConstruireReseauCommissariat(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Réseau : l'invité policier réapparaît au commissariat, protégé, vu de lui"), [](FHotPointS10Essai& E)
	{
		FTransform Mur;
		TArray<FTransform> Places;
		CommissariatEssai(E.PionServeur->GetActorLocation() + FVector(1500.f, 0.f, -90.f), Mur, Places);
		E.Commissariat()->ServeurPoser(Mur, Places, false);
		Etat(E.PionServeur.Get())->ServeurDefinirEquipe(EHotPointEquipe::Police);
		APlayerController* PC = E.PCServeur.Get();
		APawn* Ancien = PC->GetPawn();
		PC->UnPossess();
		Ancien->Destroy();
		E.S()->GetAuthGameMode()->RestartPlayer(PC);
		E.PionServeur = PC->GetPawn();
	}, [](FHotPointS10Essai& E)
	{
		APlayerController* PCClient = E.C()->GetFirstPlayerController();
		APawn* PionClient = PCClient ? PCClient->GetPawn() : nullptr;
		const UHotPointProtectionPolice* Protection = UHotPointProtectionPolice::De(PionClient);
		if ((!Protection || !Protection->EstProtege() || PionClient == E.PionClient.Get()) && E.Depuis < 8.0)
		{
			return false;
		}
		E.PionClient = PionClient;
		E.Verifier(Protection && Protection->EstProtege(), TEXT("L'invité voit sa protection (répliquée)"));
		{
			// le reflet, posé chez l'invité sur toutes les pièces de son personnage (arrivées avant ou après la protection)
			int32 AvecReflet = 0;
			int32 Maillages = 0;
			TArray<USkeletalMeshComponent*> Liste;
			if (PionClient)
			{
				PionClient->GetComponents<USkeletalMeshComponent>(Liste);
			}
			for (const USkeletalMeshComponent* M : Liste)
			{
				++Maillages;
				AvecReflet += M->GetOverlayMaterial() ? 1 : 0;
			}
			if (AvecReflet < Maillages && E.Depuis < 8.0)
			{
				return false;
			}
			E.Verifier(Maillages > 0 && AvecReflet == Maillages, FString::Printf(TEXT("Chez l'invité, le reflet est sur toutes ses pièces (%d / %d)"), AvecReflet, Maillages));
		}
		float PlusPres = 1.0e6f;
		for (const FTransform& Point : E.Commissariat()->GetPointsReapparition())
		{
			PlusPres = FMath::Min(PlusPres, static_cast<float>(FVector::Dist2D(Point.GetLocation(), PionClient ? PionClient->GetActorLocation() : FVector::ZeroVector)));
		}
		E.Verifier(PlusPres < 150.f, FString::Printf(TEXT("Chez l'invité, il est au commissariat (%.0f cm d'un point)"), PlusPres));
		int32 Armoires = 0;
		for (TActorIterator<AHotPointArmoirePolice> It(E.C()); It; ++It)
		{
			Armoires += (It->GetCorps() && It->GetCorps()->GetStaticMesh()) ? 1 : 0;
		}
		E.Verifier(Armoires == 1, TEXT("L'invité voit l'armoire (avec son maillage)"));
		return true;
	}});

	Etapes.Add({ TEXT("Réseau : le client tricheur ne se protège pas et ne pose rien"), [](FHotPointS10Essai& E)
	{
		UHotPointCommissariat* CC = UHotPointCommissariat::Get(E.C());
		FTransform Mur;
		TArray<FTransform> Places;
		CommissariatEssai(FVector::ZeroVector, Mur, Places);
		E.Verifier(CC && !CC->ServeurPoser(Mur, Places), TEXT("Le client ne pose pas de commissariat"));
		if (UHotPointProtectionPolice* P = UHotPointProtectionPolice::De(E.PionClient.Get()))
		{
			P->ServeurProteger(999.f);
		}
		for (TActorIterator<AHotPointArmoirePolice> It(E.C()); It; ++It)
		{
			It->Interagir(Cast<AHotPointPersonnage>(E.PionClient.Get()));
		}
		E.Mesures.Add(TEXT("rearmements"), E.Commissariat()->GetArmoire() ? E.Commissariat()->GetArmoire()->GetNbReArmements() : -1);
	}, [](FHotPointS10Essai& E)
	{
		if (E.Depuis < 17.0)
		{
			return false; // la protection du serveur (15 s) doit finir malgré la demande du client
		}
		const UHotPointProtectionPolice* Serveur = UHotPointProtectionPolice::De(E.PionServeur.Get());
		E.Verifier(Serveur && !Serveur->EstProtege(), TEXT("Sur le serveur, la protection a fini (le client n'a rien prolongé)"));
		E.Verifier(E.Commissariat()->GetArmoire() && E.Commissariat()->GetArmoire()->GetNbReArmements() == static_cast<int32>(E.Mesures[TEXT("rearmements")]),
			TEXT("Une armoire touchée chez le client ne réarme rien sur le serveur"));
		return true;
	}, 30.f });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08cReseauTest, "HotPoint.T08c.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT08cReseauTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerReseau(this, false, ConstruireReseauCommissariat);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08cServeurDedieTest, "HotPoint.T08c.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT08cServeurDedieTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerReseau(this, true, ConstruireReseauCommissariat);
}

// ============================================================================================================
// Atelier : les tables livrées
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilTablesPolice, "Atelier.CreerTablesPolice", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointOutilTablesPolice::RunTest(const FString& Parameters)
{
	for (const HotPointForcesDonnees::FTable& T : HotPointForcesDonnees::Toutes())
	{
		const FString Chemin = T.Table().CheminTable();
		const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
		const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));
		UDataTable* Table = LoadObject<UDataTable>(nullptr, *Chemin, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Table)
		{
			IAssetTools& Outils = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
			UDataTableFactory* Fabrique = NewObject<UDataTableFactory>();
			Fabrique->Struct = T.Structure();
			Table = Cast<UDataTable>(Outils.CreateAsset(NomAsset, Dossier, UDataTable::StaticClass(), Fabrique));
		}
		if (!TestNotNull(FString::Printf(TEXT("%s existe"), *NomAsset), Table))
		{
			return false;
		}
		FString Erreur;
		if (!TestTrue(FString::Printf(TEXT("%s remplie d'après %s et enregistrée"), *NomAsset, *T.Table().CheminCsv()), T.Table().MettreAJourTableLivree(Erreur)))
		{
			AddError(Erreur);
			return false;
		}
		Ecrire(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	}
	return true;
}


// ============================================================================================================
// T07b (lot A, 13/11) : les policiers IA interpellent et tirent (GAME_DESIGN §5 « Posture » ; IA de combat de Narrative Pro)
// Sur la carte du quartier (maillage de navigation, comme T07a) : le joueur au milieu de la rue, des agents à 15 m.
// ============================================================================================================

	static const FVector RueQuartier(25000.f, 0.f, 0.f);

	static void ActiverCombat(bool bOui)
	{
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Police.Combat")))
		{
			V->Set(bOui ? 2 : 1);
		}
	}

	/** Un point de la rue sur le maillage (Z du sol) ; le point donné si le maillage ne répond pas */
	static FVector SolDeRue(UWorld* Monde, const FVector& Point)
	{
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Monde);
		FNavLocation Loc;
		if (Nav && Nav->ProjectPointToNavigation(Point, Loc, FVector(300.f, 300.f, 1000.f)))
		{
			return Loc.Location;
		}
		return Point;
	}

	/** Crée un agent de cette force, hors des places du central, qui a déjà sa zone (le joueur) et le voit tout de suite */
	static AHotPointPolicierIA* AgentFace(FHotPointS10Essai& E, const FVector& Pieds, EHotPointForce Force)
	{
		const FVector Vers = E.P()->GetActorLocation() - Pieds;
		AHotPointPolicierIA* Agent = E.Police()->CreerAgent(Pieds, Vers.Rotation().Yaw, Force);
		if (Agent)
		{
			E.Police()->InscrireHorsQuota(Agent);
			Agent->DefinirZone(E.P()->GetActorLocation(), 3000.f);
			E.Acteurs.Add(Agent);
		}
		return Agent;
	}

	static TArray<AHotPointPolicierIA*> AgentsEssai(const FHotPointS10Essai& E)
	{
		TArray<AHotPointPolicierIA*> Liste;
		for (const TWeakObjectPtr<AActor>& A : E.Acteurs)
		{
			if (AHotPointPolicierIA* Agent = Cast<AHotPointPolicierIA>(A.Get()))
			{
				Liste.Add(Agent);
			}
		}
		return Liste;
	}

	static void Crime(UWorld* Monde, AActor* Qui, const TCHAR* Acte, EHotPointTypeCrime Type)
	{
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(Monde))
		{
			FHotPointCrime C;
			C.Type = Type;
			C.Auteur = Qui;
			C.Lieu = Qui->GetActorLocation();
			C.Acte = Acte;
			Canal->DiffuserCrime(C);
		}
	}

	/** Le joueur (solo) ou l'invité (réseau) posé au milieu de la rue du quartier, la navigation prête ; vrai quand c'est fait */
	static bool PreparerRue(FHotPointS10Essai& E)
	{
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(E.S());
		ANavigationData* Donnees = Nav ? Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;
		FNavLocation Loc;
		if (!Donnees || Nav->IsNavigationBuildInProgress() || !Nav->ProjectPointToNavigation(RueQuartier, Loc, FVector(300.f, 300.f, 1000.f)))
		{
			if (E.Compteur++ == 0 && Nav)
			{
				Nav->Build();
			}
			return false;
		}
		E.P()->TeleportTo(Loc.Location + FVector(0.f, 0.f, 95.f), FRotator::ZeroRotator);
		return true;
	}

static bool HotPointS10LancerQuartier(FAutomationTestBase* Test, TFunction<void(FHotPointS10Essai&, TArray<FHotPointS10Etape>&)> Construire)
{
	if (!Test->TestTrue(TEXT("Ouverture de la carte du quartier"), FEditorFileUtils::LoadMap(CarteQuartier, false, false)))
	{
		return false;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!Test->TestNotNull(TEXT("Réglages de la carte"), ReglagesCarte))
	{
		return false;
	}
	const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
	ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS10TempsFixe());
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS10Commande(Test, false, false, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS10TempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS10RemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
// T07b.Interpeller : la posture, puis un « à interpeller » plaqué et menotté, sans un tir
// ------------------------------------------------------------------------------------------------------------

static void ConstruireInterpeller(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Interpeller : la rue du quartier, navigation prête"), [](FHotPointS10Essai& E)
	{
		ActiverCombat(true);
		E.Police()->DefinirPlacesPourTest(0); // aucun policier du central : seulement ceux de l'essai
	}, [](FHotPointS10Essai& E) { return PreparerRue(E); }, 100.f });

	Etapes.Add({ TEXT("Posture : un délit ne rend pas « armé », une violence oui ; elle retombe avec un palier perdu"), [](FHotPointS10Essai& E)
	{
		Crime(E.S(), E.P(), TEXT("CAMBRIOLAGE"), EHotPointTypeCrime::Alarme);
	}, [](FHotPointS10Essai& E)
	{
		E.Verifier(Etat(E.P()) && Etat(E.P())->EstRecherche(), TEXT("Un cambriolage rend recherché"));
		E.Verifier(!E.Police()->EstArme(E.P()), TEXT("Un délit : « à interpeller », pas « armé »"));
		Tirs(E.S(), E.P(), 10); // 20 points de plus : palier 2 au dernier tir
		E.Verifier(E.Police()->EstArme(E.P()), FString::Printf(TEXT("Des tirs (violence) : « armé » (palier %d)"), Etat(E.P())->GetPalier()));
		// la chaleur retombe sous le palier de la violence : la posture tombe
		AHotPointEtatJoueur* EJ = Etat(E.P());
		const float Avant = EJ->GetChaleur();
		EJ->ServeurDefinirChaleur(0.5f);
		UHotPointEvenements::Get(E.S())->DiffuserChaleurChangee(E.P(), Avant, 0.5f);
		E.Verifier(!E.Police()->EstArme(E.P()), TEXT("Un palier perdu sans nouvelle violence : plus « armé »"));
		// de nouveau recherché pour un délit seulement
		Crime(E.S(), E.P(), TEXT("CAMBRIOLAGE"), EHotPointTypeCrime::Alarme);
		E.Verifier(Etat(E.P())->EstRecherche() && !E.Police()->EstArme(E.P()), TEXT("Recherché pour un cambriolage : « à interpeller »"));
		return true;
	} });

	Etapes.Add({ TEXT("Interpeller : un policier IA à 8 m court, plaque et menotte, sans tirer"), [](FHotPointS10Essai& E)
	{
		const FVector Pieds = SolDeRue(E.S(), E.P()->GetActorLocation() + FVector(800.f, 0.f, 0.f));
		E.Verifier(AgentFace(E, Pieds, EHotPointForce::Police) != nullptr, TEXT("Un policier IA posé"));
	}, [](FHotPointS10Essai& E)
	{
		const UHotPointArrestation* Arrestation = E.P()->FindComponentByClass<UHotPointArrestation>();
		const TArray<AHotPointPolicierIA*> Agents = AgentsEssai(E);
		if ((!Arrestation || !Arrestation->EstMenotte()) && E.Depuis < 30.0)
		{
			return false;
		}
		const AHotPointPolicierIA* Agent = Agents.Num() > 0 ? Agents[0] : nullptr;
		E.Verifier(Arrestation && Arrestation->EstMenotte(), FString::Printf(TEXT("Menotté par le policier IA (%.1f s)"), E.Depuis));
		E.Verifier(Agent && Agent->GetNbPlaquages() >= 1, TEXT("Plaqué d'abord"));
		E.Verifier(Agent && Agent->GetNbMenottes() == 1, TEXT("Puis menotté (une fois)"));
		E.Verifier(Agent && Agent->GetNbTirs() == 0, TEXT("Aucun tir sur un « à interpeller »"));
		Ecrire(FString::Printf(TEXT("T07b Interpeller : menotté après %.1f s"), E.Depuis));
		return true;
	}, 40.f });

	Etapes.Add({ TEXT("Interpeller : fin"), [](FHotPointS10Essai& E) { ActiverCombat(false); }, nullptr });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07bInterpellerTest, "HotPoint.T07b.Interpeller", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT07bInterpellerTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerQuartier(this, ConstruireInterpeller);
}

// ------------------------------------------------------------------------------------------------------------
// T07b.Tirer : un « armé », 4 policiers : 2 tirent au plus à la fois (jetons), les autres se couvrent ; à terre, il est menotté
// ------------------------------------------------------------------------------------------------------------

static void ConstruireTirer(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Tirer : la rue du quartier, navigation prête"), [](FHotPointS10Essai& E)
	{
		ActiverCombat(true);
		E.Police()->DefinirPlacesPourTest(0);
	}, [](FHotPointS10Essai& E) { return PreparerRue(E); }, 100.f });

	Etapes.Add({ TEXT("Tirer : un « armé », 4 policiers à 15 m, un muret entre eux et lui"), [](FHotPointS10Essai& E)
	{
		Tirs(E.S(), E.P(), 14); // 28 points : palier 2, violence : « armé »
		const FVector Joueur = E.P()->GetActorLocation();
		// le muret (1 m de haut, 4 m de large) à 11 m du joueur : une couverture basse pour qui se met derrière
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector PiedMuret = SolDeRue(E.S(), Joueur + FVector(1100.f, 300.f, 0.f));
		if (AStaticMeshActor* Muret = E.S()->SpawnActor<AStaticMeshActor>(PiedMuret + FVector(0.f, 0.f, 50.f), FRotator::ZeroRotator, Param))
		{
			Muret->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Muret->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Muret->SetActorScale3D(FVector(0.3f, 4.f, 1.f));
			Muret->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			E.A2 = Muret;
		}
		for (int32 I = 0; I < 4; ++I)
		{
			AgentFace(E, SolDeRue(E.S(), Joueur + FVector(1500.f, -450.f + I * 300.f, 0.f)), EHotPointForce::Police);
		}
		const UHotPointSante* Sante = E.P()->FindComponentByClass<UHotPointSante>();
		E.Mesures.Add(TEXT("SanteDebut"), Sante ? Sante->GetSante() : 0.0);
		E.Mesures.Add(TEXT("JetonsMax"), 0.0);
		E.Mesures.Add(TEXT("Couverts"), 0.0);
	}, [](FHotPointS10Essai& E)
	{
		const TArray<AHotPointPolicierIA*> Agents = AgentsEssai(E);
		double& JetonsMax = E.Mesures.FindOrAdd(TEXT("JetonsMax"));
		JetonsMax = FMath::Max(JetonsMax, static_cast<double>(E.Police()->NbJetons(E.P())));
		int32 Tireurs = 0;
		for (const AHotPointPolicierIA* Agent : Agents)
		{
			FVector Point;
			if (Agent->ACouverture(Point))
			{
				E.Mesures.FindOrAdd(TEXT("Couverts")) += 1.0;
			}
			Tireurs += (Agent->GetAction() == EHotPointActionPolicier::Tirer && E.Police()->AJeton(Agent)) ? 1 : 0;
		}
		E.Verifier(Tireurs <= 2, FString::Printf(TEXT("Jamais plus de 2 tireurs à la fois (jetons d'attaque) : %d"), Tireurs));
		const UHotPointSante* Sante = E.P()->FindComponentByClass<UHotPointSante>();
		if ((!Sante || !Sante->EstATerre()) && E.Depuis < 40.0)
		{
			return false;
		}
		int32 NbTirs = 0;
		for (const AHotPointPolicierIA* Agent : Agents)
		{
			NbTirs += Agent->GetNbTirs();
		}
		E.Verifier(Sante && Sante->EstATerre(), FString::Printf(TEXT("Le joueur « armé » est mis à terre par les tirs (%.1f s, %d tirs)"), E.Depuis, NbTirs));
		E.Verifier(JetonsMax >= 1.0 && JetonsMax <= 2.0, FString::Printf(TEXT("1 ou 2 jetons sur lui au plus (%.0f)"), JetonsMax));
		E.Verifier(E.Mesures.FindRef(TEXT("Couverts")) > 0.0, TEXT("Un policier sans jeton s'est mis à couvert"));
		Ecrire(FString::Printf(TEXT("T07b Tirer : à terre après %.1f s et %d tirs ; jetons au plus %.0f"), E.Depuis, NbTirs, JetonsMax));
		return true;
	}, 50.f });

	Etapes.Add({ TEXT("Tirer : à terre, il est menotté (plus aucun tir)"), [](FHotPointS10Essai& E)
	{
		int32 NbTirs = 0;
		for (const AHotPointPolicierIA* Agent : AgentsEssai(E))
		{
			NbTirs += Agent->GetNbTirs();
		}
		E.Mesures.Add(TEXT("TirsATerre"), NbTirs);
	}, [](FHotPointS10Essai& E)
	{
		const UHotPointArrestation* Arrestation = E.P()->FindComponentByClass<UHotPointArrestation>();
		if ((!Arrestation || !Arrestation->EstMenotte()) && E.Depuis < 30.0)
		{
			return false;
		}
		int32 NbTirs = 0;
		for (const AHotPointPolicierIA* Agent : AgentsEssai(E))
		{
			NbTirs += Agent->GetNbTirs();
		}
		E.Verifier(Arrestation && Arrestation->EstMenotte(), FString::Printf(TEXT("Menotté à terre par un policier IA (%.1f s)"), E.Depuis));
		E.Verifier(NbTirs == static_cast<int32>(E.Mesures.FindRef(TEXT("TirsATerre"))), TEXT("Aucun tir sur un homme à terre"));
		return true;
	}, 40.f });

	Etapes.Add({ TEXT("Tirer : fin"), [](FHotPointS10Essai& E) { ActiverCombat(false); }, nullptr });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07bTirerTest, "HotPoint.T07b.Tirer", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT07bTirerTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerQuartier(this, ConstruireTirer);
}

// ------------------------------------------------------------------------------------------------------------
// T07b.Reseau / ServeurDedie : l'invité « armé » : les policiers IA tirent (serveur), il voit les tirs et perd de la santé chez lui
// ------------------------------------------------------------------------------------------------------------

static void ConstruireReseauCombat(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("Réseau combat : la rue, navigation prête"), [](FHotPointS10Essai& E)
	{
		ActiverCombat(true);
		E.Police()->DefinirPlacesPourTest(0);
	}, [](FHotPointS10Essai& E) { return PreparerRue(E); }, 100.f });

	Etapes.Add({ TEXT("Réseau combat : 2 policiers IA tirent sur l'invité « armé »"), [](FHotPointS10Essai& E)
	{
		Tirs(E.S(), E.P(), 14);
		const FVector Joueur = E.P()->GetActorLocation();
		AgentFace(E, SolDeRue(E.S(), Joueur + FVector(1200.f, -200.f, 0.f)), EHotPointForce::Police);
		AgentFace(E, SolDeRue(E.S(), Joueur + FVector(1200.f, 200.f, 0.f)), EHotPointForce::Police);
		const UHotPointSante* Sante = E.P()->FindComponentByClass<UHotPointSante>();
		E.Mesures.Add(TEXT("SanteDebut"), Sante ? Sante->GetSante() : 0.0);
	}, [](FHotPointS10Essai& E)
	{
		int32 NbTirs = 0;
		for (const AHotPointPolicierIA* Agent : AgentsEssai(E))
		{
			NbTirs += Agent->GetNbTirs();
		}
		// chez l'invité : sa santé baisse, et il voit les tirs des agents (effets de S8)
		const APawn* PionClient = E.PionClient.Get();
		const UHotPointSante* SanteClient = PionClient ? PionClient->FindComponentByClass<UHotPointSante>() : nullptr;
		int32 EffetsChezLui = 0;
		for (TActorIterator<APawn> It(E.C()); It; ++It)
		{
			const UHotPointArmes* Armes = UHotPointArmes::De(*It);
			if (*It != PionClient && Armes && Armes->GetVisuel())
			{
				EffetsChezLui += Armes->GetVisuel()->GetNbEffetsTir();
			}
		}
		const double SanteDebut = E.Mesures.FindRef(TEXT("SanteDebut"));
		const bool bTouche = SanteClient && (SanteClient->GetSante() < SanteDebut - 1.0 || SanteClient->EstATerre());
		if ((!bTouche || EffetsChezLui == 0) && E.Depuis < 30.0)
		{
			return false;
		}
		E.Verifier(NbTirs > 0, FString::Printf(TEXT("Les policiers IA tirent (serveur) : %d tirs"), NbTirs));
		E.Verifier(bTouche, FString::Printf(TEXT("Chez l'invité, sa santé baisse (%.0f → %.0f)"), SanteDebut, SanteClient ? SanteClient->GetSante() : -1.f));
		E.Verifier(EffetsChezLui > 0, FString::Printf(TEXT("L'invité voit les tirs des policiers IA (%d effets)"), EffetsChezLui));
		Ecrire(FString::Printf(TEXT("T07b réseau (%s) : %d tirs, %d effets vus par l'invité, santé chez lui %.0f après %.1f s"), E.bDedie ? TEXT("dédié") : TEXT("écoute"),
			NbTirs, EffetsChezLui, SanteClient ? SanteClient->GetSante() : -1.f, E.Depuis));
		return true;
	}, 40.f });

	Etapes.Add({ TEXT("Réseau combat : fin"), [](FHotPointS10Essai& E) { ActiverCombat(false); }, nullptr });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07bReseauTest, "HotPoint.T07b.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT07bReseauTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerReseau(this, false, ConstruireReseauCombat);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07bServeurDedieTest, "HotPoint.T07b.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT07bServeurDedieTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerReseau(this, true, ConstruireReseauCombat);
}

// ============================================================================================================
// T37 (24/12) : la police IA logique (fiche TASKS/T37-police-ia.md)
// ============================================================================================================

static AHotPointPolicierIA* AgentLoin(FHotPointS10Essai& E, float X, float Y, float Lacet)
{
	AHotPointPolicierIA* Agent = E.Police()->CreerAgent(SolDeRue(E.S(), E.P()->GetActorLocation() + FVector(X, Y, 0.f)), Lacet, EHotPointForce::Police);
	if (Agent)
	{
		E.Police()->InscrireHorsQuota(Agent);
		E.Acteurs.Add(Agent);
	}
	return Agent;
}

/** Les agents de l'étape précédente s'en vont */
static void Renvoyer(FHotPointS10Essai& E)
{
	for (AHotPointPolicierIA* A : AgentsEssai(E)) { E.Police()->RetirerPolicier(A); }
	E.Acteurs.Reset();
}

#if WITH_EDITOR
// Caméra locale pour contrôler la réplication en -game, sans commande de triche réseau.
static FAutoConsoleCommandWithWorld CameraTemoinPolice(TEXT("HotPoint.Police.CameraTemoin"), TEXT("Contrôle local du secours avec -TemoinSecours"),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
	{
		if (!Monde || !FParse::Param(FCommandLine::Get(), TEXT("TemoinSecours")) || Monde->GetNetMode() == NM_DedicatedServer) { return; }
		APlayerController* PC = Monde->GetFirstPlayerController();
		if (!PC || !PC->IsLocalController() || Cast<ACameraActor>(PC->GetViewTarget())) { return; }
		FActorSpawnParameters Options;
		Options.ObjectFlags |= RF_Transient;
		if (ACameraActor* Camera = Monde->SpawnActor<ACameraActor>(Options))
		{
			Camera->SetReplicates(false);
			PC->SetViewTarget(Camera);
		}
	}));
#endif

static void ConstruireLogique(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("T37 : la rue, navigation prête"), [](FHotPointS10Essai& E)
	{
		ActiverCombat(true);
		E.Police()->DefinirPlacesPourTest(0);
	}, [](FHotPointS10Essai& E) { return PreparerRue(E); }, 100.f });

	Etapes.Add({ TEXT("T37 écoute : une vitre brisée, les deux plus proches y vont, le troisième garde sa zone"), [](FHotPointS10Essai& E)
	{
		Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
		// dos tourné : ils n'ont que leurs oreilles
		for (float X : { 2500.f, 3500.f, 4500.f }) { AgentLoin(E, X, 0.f, 0.f); }
		int32 I = 0;
		for (AHotPointPolicierIA* A : AgentsEssai(E)) { E.Mesures.Add(FString::Printf(TEXT("d%d"), I++), FVector::Dist2D(A->GetPawn()->GetActorLocation(), E.P()->GetActorLocation())); }
		UHotPointOuie::Get(E.S())->ServeurBruit(TEXT("VITRE"), E.P()->GetActorLocation(), E.P());
		const TArray<AHotPointPolicierIA*> L = AgentsEssai(E);
		E.Verifier(L.Num() == 3 && L[0]->VaVoir() && L[1]->VaVoir() && !L[2]->VaVoir(), TEXT("Deux agents sur trois vont voir"));
	}, [](FHotPointS10Essai& E)
	{
		if (E.Depuis < 4.0) { return false; }
		const TArray<AHotPointPolicierIA*> L = AgentsEssai(E);
		for (int32 I = 0; I < 2 && I < L.Num(); ++I)
		{
			const double D = FVector::Dist2D(L[I]->GetPawn()->GetActorLocation(), E.P()->GetActorLocation());
			E.Verifier(D < E.Mesures[FString::Printf(TEXT("d%d"), I)] - 700.0, FString::Printf(TEXT("Agent %d s'approche du bruit (%.0f m)"), I + 1, D / 100.0));
		}
		E.Verifier(L.Num() > 0 && !L[0]->GetCible(), TEXT("Le voleur n'est pas recherché : entendu, jamais pris pour cible"));
		return true;
	} });

	Etapes.Add({ TEXT("T37 écoute : rien trouvé, ils arrêtent de chercher ; un pas ne les attire pas"), [](FHotPointS10Essai& E)
	{
		UHotPointOuie::Get(E.S())->ServeurBruit(TEXT("PAS"), E.P()->GetActorLocation(), E.P());
	}, [](FHotPointS10Essai& E)
	{
		bool bUn = false;
		for (const AHotPointPolicierIA* A : AgentsEssai(E)) { bUn = bUn || A->VaVoir(); }
		if (bUn && E.Depuis < 25.0) { return false; }
		E.Verifier(!bUn, FString::Printf(TEXT("Plus personne ne cherche (%.0f s)"), E.Depuis));
		Renvoyer(E);
		return true;
	}, 30.f });

	Etapes.Add({ TEXT("T37 renfort : un agent touché par un voleur, puis par deux"), [](FHotPointS10Essai& E)
	{
		AHotPointPolicierIA* Victime = AgentLoin(E, 1500.f, 0.f, 0.f);
		AHotPointPolicierIA* Ami = AgentLoin(E, 5500.f, 0.f, 0.f);
		AHotPointPersonnage* Complice = Poser(E.S(), SolDeRue(E.S(), E.P()->GetActorLocation() + FVector(-300.f, 0.f, 0.f)), EHotPointEquipe::Bandit);
		E.A2 = Complice;
		UHotPointSante* S = Victime->GetPawn()->FindComponentByClass<UHotPointSante>();
		S->RecevoirDegats(1.f, E.P());
		S->RecevoirDegats(1.f, E.P());
		E.Verifier(E.Police()->GetNbRenforts() == 0 && !Ami->VaVoir(), TEXT("Un seul voleur, deux coups : pas de renfort"));
		S->RecevoirDegats(1.f, Complice);
		E.Verifier(E.Police()->GetNbRenforts() == 1 && Ami->VaVoir(), TEXT("Deux voleurs : l'agent libre à 40 m vient"));
		S->RecevoirDegats(1.f, Complice);
		E.Verifier(E.Police()->GetNbRenforts() == 1, TEXT("Une seule demande par 30 s"));
		E.Mesures.Add(TEXT("ami"), Ami->GetPawn()->GetActorLocation().X);
	}, [](FHotPointS10Essai& E)
	{
		if (E.Depuis < 3.0) { return false; }
		const TArray<AHotPointPolicierIA*> L = AgentsEssai(E);
		E.Verifier(L.Num() == 2 && L[1]->GetPawn()->GetActorLocation().X < E.Mesures[TEXT("ami")] - 600.0, TEXT("Il court vers son collègue"));
		Renvoyer(E);
		if (E.A2.IsValid()) { E.A2->Destroy(); }
		return true;
	} });

	Etapes.Add({ TEXT("T37 secours : un civil blessé d'abord, le « à interpeller » ensuite, sans un tir"), [](FHotPointS10Essai& E)
	{
		Crime(E.S(), E.P(), TEXT("CAMBRIOLAGE"), EHotPointTypeCrime::Alarme);
		AHotPointPolicierIA* Agent = AgentFace(E, SolDeRue(E.S(), E.P()->GetActorLocation() + FVector(1300.f, 0.f, 0.f)), EHotPointForce::Police);
		AHotPointCivil* C = UHotPointFoule::Get(E.S())->FaireApparaitre(TEXT("CIVIL_01"), EHotPointRoleCivil::Passant, SolDeRue(E.S(), E.P()->GetActorLocation() + FVector(1300.f, 700.f, 0.f)), 0.f);
		E.A2 = C;
		if (E.Verifier(Agent && C, TEXT("Un agent et un civil posés"))) { C->TakeDamage(20.f, FPointDamageEvent(20.f, FHitResult(), FVector::ForwardVector, nullptr), nullptr, nullptr); }
	}, [](FHotPointS10Essai& E)
	{
		const AHotPointCivil* C = Cast<AHotPointCivil>(E.A2.Get());
		const bool bATerre = C && C->GetBlessure() && C->GetBlessure()->EstATerre();
		const TArray<AHotPointPolicierIA*> L = AgentsEssai(E);
		if (L.Num() == 1 && L[0]->GetVictime() == C) { E.Mesures.Add(TEXT("secouru"), 1.0); }
		if (bATerre && L.Num() == 1 && L[0]->GetPawn())
		{
			const APawn* P = L[0]->GetPawn();
			const UHotPointBlessure* B = P->FindComponentByClass<UHotPointBlessure>();
			if (B && B->GetCivilSecouru() == C && FVector::Dist(P->GetActorLocation(), C->GetActorLocation()) <= 96.)
			{
				E.Mesures.Add(TEXT("contact"), 1.0);
			}
		}
		const UHotPointArrestation* A = E.P()->FindComponentByClass<UHotPointArrestation>();
		if (bATerre) { E.Verifier(!A->EstPlaque() && !A->EstMenotte(), TEXT("Tant que le civil est à terre, il ne plaque personne")); }
		else if (!E.Mesures.Contains(TEXT("debout"))) { E.Mesures.Add(TEXT("debout"), E.Depuis); }
		if (!A->EstMenotte() && E.Depuis < 40.0) { return false; }
		E.Verifier(E.Mesures.Contains(TEXT("contact")), TEXT("Le geste de secours cible la victime à portée de bras"));
		E.Verifier(E.Mesures.Contains(TEXT("secouru")) && E.Mesures.FindRef(TEXT("debout")) < 15.0, FString::Printf(TEXT("Civil relevé par l'agent en %.1f s (seul : 20 s)"), E.Mesures.FindRef(TEXT("debout"))));
		E.Verifier(A->EstMenotte(), TEXT("Puis il interpelle le voleur"));
		E.Verifier(L.Num() == 1 && L[0]->GetNbTirs() == 0, TEXT("Aucun tir"));
		E.Verifier(E.Police()->GetNbSommations() == 1, TEXT("Il a crié une fois"));
		return true;
	}, 50.f });

	Etapes.Add({ TEXT("T37 : fin"), [](FHotPointS10Essai& E) { ActiverCombat(false); }, nullptr });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT37LogiqueTest, "HotPoint.T37.Logique", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT37LogiqueTest::RunTest(const FString& Parameters)
{
	const HotPointSens::FSon* Vitre = HotPointSens::Son(TEXT("VITRE"));
	const HotPointSens::FSon* Pas = HotPointSens::Son(TEXT("PAS"));
	if (TestTrue(TEXT("Sons lus"), Vitre && Pas))
	{
		TestTrue(TEXT("Vitre à 70 m : l'IA entend un voleur confirmé"), HotPointSens::EntendIA(*Vitre, 7000.f, false));
		TestFalse(TEXT("... pas un novice (56 m)"), HotPointSens::EntendIA(*Vitre, 7000.f, true));
		TestTrue(TEXT("... novice à 50 m : si"), HotPointSens::EntendIA(*Vitre, 5000.f, true));
		TestFalse(TEXT("Un pas n'attire jamais l'IA"), HotPointSens::EntendIA(*Pas, 100.f, false));
	}
	return HotPointS10LancerQuartier(this, ConstruireLogique);
}

/** « Armé » sans avoir tiré à l'instant : deux agents, un seul cri, aucune balle avant 1,5 s ; en réseau, l'invité est touché ensuite */
static void ConstruireSommation(FHotPointS10Essai& E, TArray<FHotPointS10Etape>& Etapes)
{
	Etapes.Add({ TEXT("T37 sommation : la rue, navigation prête"), [](FHotPointS10Essai& E)
	{
		ActiverCombat(true);
		E.Police()->DefinirPlacesPourTest(0);
	}, [](FHotPointS10Essai& E) { return PreparerRue(E); }, 100.f });

	Etapes.Add({ TEXT("T37 sommation : ils crient, attendent, puis tirent"), [](FHotPointS10Essai& E)
	{
		// une violence signalée, sans coup de feu à l'instant
		Crime(E.S(), E.P(), TEXT("TIR_PISTOLET"), EHotPointTypeCrime::Alarme);
		E.Verifier(E.Police()->EstArme(E.P()) && !E.Police()->VientDAttaquer(E.P()), TEXT("« Armé », mais il ne tire pas"));
		for (float Y : { -200.f, 200.f }) { AgentFace(E, SolDeRue(E.S(), E.P()->GetActorLocation() + FVector(1200.f, Y, 0.f)), EHotPointForce::Police); }
		const UHotPointSante* Sante = E.P()->FindComponentByClass<UHotPointSante>();
		E.Mesures.Add(TEXT("sante"), Sante ? Sante->GetSante() : 0.0);
	}, [](FHotPointS10Essai& E)
	{
		int32 Tirs = 0;
		for (const AHotPointPolicierIA* A : AgentsEssai(E)) { Tirs += A->GetNbTirs(); }
		if (E.Police()->GetNbSommations() > 0 && !E.Mesures.Contains(TEXT("cri"))) { E.Mesures.Add(TEXT("cri"), E.S()->GetTimeSeconds()); }
		if (Tirs > 0 && !E.Mesures.Contains(TEXT("tir"))) { E.Mesures.Add(TEXT("tir"), E.S()->GetTimeSeconds()); }
		const APawn* Vu = E.bReseau ? E.PionClient.Get() : E.PionServeur.Get();
		const UHotPointSante* Sante = Vu ? Vu->FindComponentByClass<UHotPointSante>() : nullptr;
		const bool bTouche = Sante && (Sante->GetSante() < E.Mesures[TEXT("sante")] - 1.0 || Sante->EstATerre());
		if (!bTouche && E.Depuis < 30.0) { return false; }
		const double Delai = E.Mesures.FindRef(TEXT("tir")) - E.Mesures.FindRef(TEXT("cri"));
		E.Verifier(E.Police()->GetNbSommations() == 1, FString::Printf(TEXT("Un seul cri pour deux agents (%d)"), E.Police()->GetNbSommations()));
		E.Verifier(E.Mesures.Contains(TEXT("tir")) && Delai >= 1.4, FString::Printf(TEXT("Première balle %.2f s après le cri"), Delai));
		E.Verifier(bTouche, E.bReseau ? TEXT("L'invité voit sa santé baisser chez lui") : TEXT("Il est touché"));
		Ecrire(FString::Printf(TEXT("T37 sommation : première balle %.2f s après le cri"), Delai));
		return true;
	}, 40.f });

	Etapes.Add({ TEXT("T37 sommation : fin"), [](FHotPointS10Essai& E) { ActiverCombat(false); }, nullptr });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT37SommationTest, "HotPoint.T37.Sommation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT37SommationTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerQuartier(this, ConstruireSommation);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT37ReseauTest, "HotPoint.T37.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT37ReseauTest::RunTest(const FString& Parameters)
{
	return HotPointS10LancerReseau(this, true, ConstruireSommation);
}

} // namespace HotPointS10

#endif
