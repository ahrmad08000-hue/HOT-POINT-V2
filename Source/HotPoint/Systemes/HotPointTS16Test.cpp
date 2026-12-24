// Essais de S16 systemes-complets (fiche TASKS/TS16-systemes-complets.md, étape 9 du cycle complet) : notre code seulement (les sons
// des packs ne sont ni écoutés ni jugés, règle du 11/11, 16 h ; on vérifie qu'ils se chargent et qu'ils partent au bon moment).
//   HotPoint.TS16.Donnees      : Pas.csv, Pas_Allures.csv, Chute.csv se lisent ; chaque ligne « SOL.ALLURE » est connue ; chaque son se
//                                charge ; chaque allure du béton a des sons ; les tables livrées existent et ont les mêmes lignes
//   HotPoint.TS16.Calcul       : sol d'après les noms, allure, hauteur équivalente, dégâts de chute, longueur du pas, motifs « ## »
//   HotPoint.TS16.Solo         : chutes de 3, 10 et 20 m (0, la moitié, à terre) ; un coureur et un marcheur font leurs pas au bon
//                                rythme, sur le métal et sur le béton ; accroupi plus discret ; saut et atterrissage ; ses propres pas
//   HotPoint.TS16.Reseau       : hôte + invité (50 ms par sens, 1 % de pertes) : la chute de l'invité est décidée par le serveur et la
//                                santé arrive chez lui ; l'invité qui annonce un faux atterrissage ne perd rien (tricheur refusé) ;
//                                l'invité entend les pas d'un coureur du serveur ; rien n'est répliqué pour les pas
//   HotPoint.TS16.ServeurDedie : le serveur dédié n'écoute aucun pas et décide les chutes ; l'invité entend
//   HotPoint.TS16.Charge14     : 14 joueurs qui courent et 60 passants qui marchent autour de l'auditeur : coût par image, voix
//   Atelier.CreerTablesS16     : crée ou remplit /Game/Donnees/DT_Pas, DT_Pas_Allures, DT_Chute d'après les CSV

#include "CoreMinimal.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "AssetToolsModule.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Factories/DataTableFactory.h"
#include "FileHelpers.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "Prison/HotPointMouvement.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "IAssetTools.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Sound/SoundBase.h"
#include "Data/HotPointTableCsv.h"
#include "Player/HotPointPersonnage.h"
#include "Systemes/HotPointChute.h"
#include "Systemes/HotPointPas.h"
#include "Systemes/HotPointSystemesDonnees.h"
#include "Weapons/HotPointSante.h"

namespace HotPointTS16
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");
	/** La dalle du quartier gris (comme T05c et S6) */
	static const FVector Base(22000.f, -1000.f, 2.f);
	enum class EMode : uint8 { Solo, Reseau, Dedie };

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("TS16 %s"), *Texte);
	}

	struct FEtape
	{
		FString Nom;
		float AttenteS = 0.f;
		TFunction<void()> Faire;
		/** Appelée à chaque image pendant l'attente (piloter un coureur) */
		TFunction<void(double)> Pendant;
		TFunction<void(FAutomationTestBase*)> Verifier;
	};

	struct FBanc
	{
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<UWorld> Client;
		bool bDedie = false;
		UWorld* S() const { return Serveur.Get(); }
		UWorld* C() const { return Client.Get(); }
		/** Le pion du joueur local (hôte ou solo) sur le serveur, et celui de l'invité vu du serveur et chez lui */
		AHotPointPersonnage* Hote() const
		{
			if (!S()) return nullptr;
			for (FConstPlayerControllerIterator It = S()->GetPlayerControllerIterator(); It; ++It)
			{
				if (It->Get() && It->Get()->IsLocalController()) return Cast<AHotPointPersonnage>(It->Get()->GetPawn());
			}
			return nullptr;
		}
		AHotPointPersonnage* InviteS() const
		{
			if (!S()) return nullptr;
			for (FConstPlayerControllerIterator It = S()->GetPlayerControllerIterator(); It; ++It)
			{
				if (It->Get() && !It->Get()->IsLocalController()) return Cast<AHotPointPersonnage>(It->Get()->GetPawn());
			}
			return nullptr;
		}
		AHotPointPersonnage* InviteC() const
		{
			APlayerController* PC = C() ? C()->GetFirstPlayerController() : nullptr;
			return PC ? Cast<AHotPointPersonnage>(PC->GetPawn()) : nullptr;
		}
	};

	/** Un personnage d'essai sans contrôleur qui marche ou court tout seul (classe du moteur : rien de nos personnages) */
	static ACharacter* PoserCoureur(UWorld* Monde, const FVector& Ou, float Vitesse, const TCHAR* Nom = nullptr)
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (Nom) { P.Name = MakeUniqueObjectName(Monde->GetCurrentLevel(), ACharacter::StaticClass(), FName(Nom)); }
		ACharacter* C = Monde->SpawnActor<ACharacter>(ACharacter::StaticClass(), Ou, FRotator::ZeroRotator, P);
		if (C)
		{
			C->GetCharacterMovement()->bRunPhysicsWithNoController = true;
			C->GetCharacterMovement()->MaxWalkSpeed = Vitesse;
			C->GetCharacterMovement()->MaxWalkSpeedCrouched = 200.f;
			C->GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
			// sans contrôleur, un personnage du moteur reste en MOVE_None : un contrôleur d'IA lui donne son mode et consomme ses entrées
			C->SpawnDefaultController();
			C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
		return C;
	}

	/** Fait aller et venir un coureur sur une ligne (changement de sens toutes les `DemiTourS`) */
	static void Piloter(ACharacter* C, double T, double DemiTourS, const FVector& Axe)
	{
		if (!C) return;
		const double Sens = FMath::Fmod(T, 2.0 * DemiTourS) < DemiTourS ? 1.0 : -1.0;
		C->AddMovementInput(Axe * Sens, 1.f, true);
	}

	/** Une dalle de métal sous un point : le nom de l'acteur dit METAL (lecture du sol par les noms, comme les impacts de T05c) */
	static AStaticMeshActor* PoserDalle(UWorld* Monde, const FVector& Centre, const TCHAR* Nom)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		FActorSpawnParameters P;
		P.Name = MakeUniqueObjectName(Monde->GetCurrentLevel(), AStaticMeshActor::StaticClass(), FName(Nom));
		AStaticMeshActor* A = Monde->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Centre, FRotator::ZeroRotator, P);
		if (A && Cube)
		{
			A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			A->GetStaticMeshComponent()->SetStaticMesh(Cube);
			A->SetActorScale3D(FVector(20.f, 6.f, 0.2f));   // 20 m x 6 m, 20 cm d'épaisseur
			A->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		}
		return A;
	}

	static UHotPointPas* Pas(UWorld* W) { return W ? W->GetSubsystem<UHotPointPas>() : nullptr; }
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTS16TempsReel);
bool FHotPointTS16TempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) { MaxFps->Set(60); }
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTS16TempsLibre);
bool FHotPointTS16TempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) { MaxFps->Set(0); }
	return true;
}

class FHotPointTS16Commande : public IAutomationLatentCommand
{
public:
	FHotPointTS16Commande(FAutomationTestBase* InTest, HotPointTS16::EMode InMode, TFunction<void(HotPointTS16::FBanc&, TArray<HotPointTS16::FEtape>&)> InConstruire)
		: Test(InTest), Mode(InMode), Construire(MoveTemp(InConstruire)) {}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		if (!bPret)
		{
			if (Maintenant - Debut > 90.0)
			{
				Test->AddError(TEXT("La partie n'a pas démarré en 90 s"));
				return true;
			}
			if (!Trouver())
			{
				return false;
			}
			bPret = true;
			Banc.bDedie = Mode == HotPointTS16::EMode::Dedie;
			Construire(Banc, Etapes);
			FinAttente = 0.0;
			return false;
		}
		while (Index < Etapes.Num())
		{
			HotPointTS16::FEtape& E = Etapes[Index];
			if (FinAttente == 0.0)
			{
				if (E.Faire) { E.Faire(); }
				DebutEtape = Maintenant;
				FinAttente = Maintenant + E.AttenteS;
			}
			if (Maintenant < FinAttente)
			{
				if (E.Pendant) { E.Pendant(Maintenant - DebutEtape); }
				return false;
			}
			if (E.Verifier)
			{
				FAutomationTestExecutionInfo Info;
				Test->GetExecutionInfo(Info);
				const int32 Avant = Info.GetErrorTotal();
				E.Verifier(Test);
				Test->GetExecutionInfo(Info);
				HotPointTS16::Ecrire(FString::Printf(TEXT("étape « %s » : %s"), *E.Nom, Info.GetErrorTotal() == Avant ? TEXT("verte") : TEXT("ROUGE")));
			}
			FinAttente = 0.0;
			++Index;
		}
		return true;
	}

private:
	bool Trouver()
	{
		Banc.Serveur.Reset();
		Banc.Client.Reset();
		for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
		{
			UWorld* W = Ctx.World();
			if (Ctx.WorldType != EWorldType::PIE || !W || !W->HasBegunPlay()) continue;
			if (W->GetNetMode() == NM_Client) { Banc.Client = W; }
			else { Banc.Serveur = W; }
		}
		if (!Banc.S()) return false;
		if (Mode == HotPointTS16::EMode::Solo)
		{
			UHotPointPas* P = HotPointTS16::Pas(Banc.S());
			return Banc.Hote() && P && P->EstPret();
		}
		if (!Banc.C() || !Banc.InviteS() || !Banc.InviteC()) return false;
		UHotPointPas* PC = HotPointTS16::Pas(Banc.C());
		return PC && PC->EstPret() && (Mode == HotPointTS16::EMode::Dedie || Banc.Hote());
	}

	FAutomationTestBase* Test;
	HotPointTS16::EMode Mode;
	TFunction<void(HotPointTS16::FBanc&, TArray<HotPointTS16::FEtape>&)> Construire;
	HotPointTS16::FBanc Banc;
	TArray<HotPointTS16::FEtape> Etapes;
	int32 Index = 0;
	bool bPret = false;
	double Debut = FPlatformTime::Seconds();
	double DebutEtape = 0.0;
	double FinAttente = 0.0;
};

static bool HotPointTS16Lancer(FAutomationTestBase* Test, HotPointTS16::EMode Mode, TFunction<void(HotPointTS16::FBanc&, TArray<HotPointTS16::FEtape>&)> Construire,
	const TCHAR* ModeDeJeu = nullptr)
{
	if (!Test->TestTrue(TEXT("Ouverture de la carte d'essai"), FEditorFileUtils::LoadMap(HotPointTS16::Carte, false, false)))
	{
		return false;
	}
	Test->AddExpectedErrorPlain(TEXT("LogModelContextProtocol: Call to unknown method"), EAutomationExpectedErrorFlags::Contains, -1);
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetRunUnderOneProcess(true);
	Reglages->bLaunchSeparateServer = false;
	if (Mode == HotPointTS16::EMode::Solo)
	{
		Reglages->SetPlayNetMode(PIE_Standalone);
		Reglages->SetPlayNumberOfClients(1);
	}
	else
	{
		Reglages->SetPlayNetMode(Mode == HotPointTS16::EMode::Dedie ? PIE_Client : PIE_ListenServer);
		Reglages->SetPlayNumberOfClients(Mode == HotPointTS16::EMode::Dedie ? 1 : 2);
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
	}
	Reglages->AddToRoot();
	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;
	if (ModeDeJeu)
	{
		// PlayInEditorDataTypes.h l.191 : le mode de jeu de cette partie seulement (le pion du pack)
		Parametres.GameModeOverride = LoadClass<AGameModeBase>(nullptr, ModeDeJeu);
		Test->TestNotNull(FString::Printf(TEXT("mode de jeu %s"), ModeDeJeu), Parametres.GameModeOverride.Get());
	}
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTS16TempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTS16Commande(Test, Mode, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTS16TempsLibre());
	return true;
}

// ---------------------------------------------------------------------------------------------------------------- les étapes communes

namespace HotPointTS16
{
	/** Une chute de `HauteurM` mètres du pion `Qui` (posé par le serveur au-dessus de la dalle), puis la vérification des dégâts */
	static void AjouterChute(TArray<FEtape>& Etapes, const FBanc& B, TFunction<AHotPointPersonnage*()> Qui, float HauteurM, float AttendusMin,
		float AttendusMax, bool bATerre)
	{
		TSharedRef<float> SanteAvant = MakeShared<float>(0.f);
		TSharedRef<int32> ChutesAvant = MakeShared<int32>(0);
		Etapes.Add({ FString::Printf(TEXT("chute de %.0f m"), HauteurM), FMath::Max(2.5f, HauteurM * 0.12f + 1.8f),
			[Qui, HauteurM, SanteAvant, ChutesAvant]()
			{
				AHotPointPersonnage* P = Qui();
				if (!P) return;
				*SanteAvant = P->GetComposantSante()->GetSante();
				UHotPointChute* Chute = UHotPointChuteMonde::De(P);
				*ChutesAvant = Chute ? Chute->GetNombreChutes() : 0;
				P->GetCharacterMovement()->StopMovementImmediately();
				P->SetActorLocation(Base + FVector(0.f, 0.f, P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + HauteurM * 100.f), false, nullptr, ETeleportType::TeleportPhysics);
				P->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
			}, nullptr,
			[Qui, HauteurM, AttendusMin, AttendusMax, bATerre, SanteAvant, ChutesAvant](FAutomationTestBase* T)
			{
				AHotPointPersonnage* P = Qui();
				UHotPointChute* Chute = UHotPointChuteMonde::De(P);
				if (!T->TestNotNull(TEXT("le serveur a posé le composant de chute sur le pion"), Chute)) return;
				const float Perte = *SanteAvant - (P->GetComposantSante()->EstATerre() ? 0.f : P->GetComposantSante()->GetSante());
				Ecrire(FString::Printf(TEXT("chute de %.0f m : hauteur mesurée %.2f m, dégâts %.1f, perte %.1f, à terre %d"), HauteurM,
					Chute->GetDerniereHauteurM(), Chute->GetDerniersDegats(), Perte, P->GetComposantSante()->EstATerre() ? 1 : 0));
				T->TestTrue(FString::Printf(TEXT("chute de %.0f m : un atterrissage compté"), HauteurM), Chute->GetNombreChutes() > *ChutesAvant);
				T->TestTrue(FString::Printf(TEXT("chute de %.0f m : hauteur mesurée %.2f m (±0,6 m)"), HauteurM, Chute->GetDerniereHauteurM()),
					FMath::Abs(Chute->GetDerniereHauteurM() - HauteurM) < 0.6f);
				T->TestTrue(FString::Printf(TEXT("chute de %.0f m : dégâts %.1f entre %.0f et %.0f"), HauteurM, Chute->GetDerniersDegats(), AttendusMin, AttendusMax),
					Chute->GetDerniersDegats() >= AttendusMin && Chute->GetDerniersDegats() <= AttendusMax);
				T->TestTrue(FString::Printf(TEXT("chute de %.0f m : mis à terre = %d"), HauteurM, bATerre ? 1 : 0), P->GetComposantSante()->EstATerre() == bATerre);
			} });
	}
}

// ---------------------------------------------------------------------------------------------------------------- données

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTS16Donnees, "HotPoint.TS16.Donnees", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTS16Donnees::RunTest(const FString& Parameters)
{
	using namespace HotPointSystemes;
	const TArray<FName> Allures = TablePasAllures().NomsLignes();
	TSet<FString> NomsAllures;
	for (const FName& A : Allures) { NomsAllures.Add(A.ToString()); }
	for (const TCHAR* A : { TEXT("MARCHE"), TEXT("COURSE"), TEXT("ACCROUPI"), TEXT("RAMPE"), TEXT("SAUT"), TEXT("ATTERRISSAGE"), TEXT("MAINS") })
	{
		TestTrue(FString::Printf(TEXT("Pas_Allures.csv : %s"), A), NomsAllures.Contains(A));
	}
	FHotPointLignePasAllure Marche, Course, Accroupi;
	TablePasAllures().TrouverLigne(TEXT("MARCHE"), &Marche);
	TablePasAllures().TrouverLigne(TEXT("COURSE"), &Course);
	TablePasAllures().TrouverLigne(TEXT("ACCROUPI"), &Accroupi);
	TestTrue(TEXT("la course commence où la marche s'arrête, et s'entend plus loin"), Course.vitesse_min_cm_s > Marche.vitesse_min_cm_s && Course.portee_m > Marche.portee_m);
	TestTrue(TEXT("accroupi plus discret que la marche (portée et volume)"), Accroupi.portee_m < Marche.portee_m && Accroupi.volume_db < Marche.volume_db);
	TestTrue(TEXT("un PNJ s'entend moins loin qu'un joueur"), Marche.portee_pnj_m < Marche.portee_m && Course.portee_pnj_m < Course.portee_m);

	const TSet<FString> Sols = { TEXT("BETON"), TEXT("TERRE"), TEXT("METAL"), TEXT("BOIS") };
	int32 Sons = 0;
	for (const FName& Nom : TablePas().NomsLignes())
	{
		FString Sol, Allure;
		const bool bForme = Nom.ToString().Split(TEXT("."), &Sol, &Allure);
		TestTrue(FString::Printf(TEXT("Pas.csv %s : SOL.ALLURE connus"), *Nom.ToString()), bForme && Sols.Contains(Sol) && NomsAllures.Contains(Allure));
		FHotPointLignePas L;
		TablePas().TrouverLigne(Nom, &L);
		TestTrue(FString::Printf(TEXT("Pas.csv %s : hauteurs 0,5-2, min ≤ max"), *Nom.ToString()), L.hauteur_min >= 0.5f && L.hauteur_max <= 2.f && L.hauteur_min <= L.hauteur_max);
		const TArray<FString> Chemins = CheminsSons(L);
		if (Sol == TEXT("BETON"))
		{
			TestTrue(FString::Printf(TEXT("Pas.csv %s : le béton a toujours des sons (repli des autres sols)"), *Nom.ToString()), Chemins.Num() > 0);
		}
		for (const FString& C : Chemins)
		{
			const bool bCharge = LoadObject<USoundBase>(nullptr, *C) != nullptr;
			TestTrue(FString::Printf(TEXT("Pas.csv %s : %s se charge"), *Nom.ToString(), *C), bCharge);
			Sons += bCharge ? 1 : 0;
		}
	}
	HotPointTS16::Ecrire(FString::Printf(TEXT("données : %d sons de pas chargés"), Sons));
	TestTrue(TEXT("au moins 250 sons de pas"), Sons >= 250);

	const FHotPointLigneChute Chute = LireChute();
	TestTrue(TEXT("Chute.csv : 0 < sans dégâts < à terre"), Chute.hauteur_sans_degats_m > 0.f && Chute.hauteur_sans_degats_m < Chute.hauteur_a_terre_m);

	// les tables livrées (jeu cuit) ont les mêmes lignes que les CSV
	for (FHotPointTableCsv* T : { &TablePas(), &TablePasAllures(), &TableChute() })
	{
		const UDataTable* Livree = LoadObject<UDataTable>(nullptr, T->CheminTable());
		if (TestNotNull(FString::Printf(TEXT("%s existe (Atelier.CreerTablesS16)"), T->CheminTable()), Livree))
		{
			TestEqual(FString::Printf(TEXT("%s : mêmes lignes que %s"), T->CheminTable(), *T->CheminCsv()), Livree->GetRowNames().Num(), T->NomsLignes().Num());
		}
	}
	return true;
}

// ---------------------------------------------------------------------------------------------------------------- calculs

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTS16Calcul, "HotPoint.TS16.Calcul", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTS16Calcul::RunTest(const FString& Parameters)
{
	using namespace HotPointSystemes;
	TestTrue(TEXT("sol : bitume → béton"), SolDepuisNoms(TEXT("PM_Asphalt SM_Route_01 MI_Bitume")) == EHotPointSolPas::Beton);
	TestTrue(TEXT("sol : herbe → terre"), SolDepuisNoms(TEXT("SM_Parc_Pelouse MI_Grass")) == EHotPointSolPas::Terre);
	TestTrue(TEXT("sol : gravier → terre"), SolDepuisNoms(TEXT("MI_Gravier_Allee")) == EHotPointSolPas::Terre);
	TestTrue(TEXT("sol : conteneur → métal"), SolDepuisNoms(TEXT("SM_Container_Red")) == EHotPointSolPas::Metal);
	TestTrue(TEXT("sol : toit de voiture → métal"), SolDepuisNoms(TEXT("AHotPointVoitureCirculation Voiture_12")) == EHotPointSolPas::Metal);
	TestTrue(TEXT("sol : grille posée sur l'herbe → métal"), SolDepuisNoms(TEXT("SM_Grille_Herbe")) == EHotPointSolPas::Metal);
	TestTrue(TEXT("sol : ponton → bois"), SolDepuisNoms(TEXT("SM_Ponton_Port")) == EHotPointSolPas::Bois);
	TestTrue(TEXT("sol : « Ferme » n'est pas du fer"), SolDepuisNoms(TEXT("SM_Ferme_Mur")) == EHotPointSolPas::Beton);
	TestTrue(TEXT("sol : inconnu → béton"), SolDepuisNoms(TEXT("")) == EHotPointSolPas::Beton);
	TestTrue(TEXT("sol : « Environment » n'est pas du fer"), SolDepuisNoms(TEXT("SM_Environment_Sol")) == EHotPointSolPas::Beton);
	TestTrue(TEXT("sol : « Pistolet » n'est pas de la tôle"), SolDepuisNoms(TEXT("BP_Pistolet_Sol")) == EHotPointSolPas::Beton);

	TestTrue(TEXT("allure : immobile"), AllureDepuis(30.f, false, false, 60.f, 450.f) == EHotPointAllurePas::Aucune);
	TestTrue(TEXT("allure : marche"), AllureDepuis(350.f, false, false, 60.f, 450.f) == EHotPointAllurePas::Marche);
	TestTrue(TEXT("allure : course"), AllureDepuis(600.f, false, false, 60.f, 450.f) == EHotPointAllurePas::Course);
	TestTrue(TEXT("allure : accroupi même vite"), AllureDepuis(500.f, true, false, 60.f, 450.f) == EHotPointAllurePas::Accroupi);
	TestTrue(TEXT("allure : rampe passe avant accroupi"), AllureDepuis(90.f, true, true, 60.f, 450.f) == EHotPointAllurePas::Rampe);

	const float V4 = FMath::Sqrt(2.f * 980.f * 400.f);
	TestEqual(TEXT("hauteur équivalente : v = √(2 g 4 m) → 4 m"), HauteurEquivalenteM(-V4, -980.f), 4.f, 0.01f);
	TestEqual(TEXT("hauteur équivalente : gravité nulle → 0"), HauteurEquivalenteM(-1000.f, 0.f), 0.f);
	FHotPointLigneChute L;
	L.hauteur_sans_degats_m = 4.f;
	L.hauteur_a_terre_m = 16.f;
	TestEqual(TEXT("chute 3 m : 0"), DegatsDeChute(3.f, 100.f, L), 0.f);
	TestEqual(TEXT("chute 4 m : 0"), DegatsDeChute(4.f, 100.f, L), 0.f);
	TestEqual(TEXT("chute 10 m : 50"), DegatsDeChute(10.f, 100.f, L), 50.f, 0.01f);
	TestEqual(TEXT("chute 16 m : 100 (à terre)"), DegatsDeChute(16.f, 100.f, L), 100.f, 0.01f);
	TestEqual(TEXT("chute 40 m : plafonnée à la santé"), DegatsDeChute(40.f, 100.f, L), 100.f, 0.01f);

	FHotPointLignePasAllure Marche;
	Marche.vitesse_min_cm_s = 60.f; Marche.vitesse_max_cm_s = 350.f; Marche.cadence_min_pas_s = 1.5f; Marche.cadence_max_pas_s = 2.6f;
	FHotPointLignePasAllure Course;
	Course.vitesse_min_cm_s = 450.f; Course.vitesse_max_cm_s = 750.f; Course.cadence_min_pas_s = 2.7f; Course.cadence_max_pas_s = 3.4f;
	const float PasCivil = FouleeCm(Marche, 130.f), PasJoueur = FouleeCm(Marche, 350.f), PasSprint = FouleeCm(Course, 600.f);
	HotPointTS16::Ecrire(FString::Printf(TEXT("foulées : civil 1,3 m/s %.0f cm, marche 3,5 m/s %.0f cm, course 6 m/s %.0f cm"), PasCivil, PasJoueur, PasSprint));
	TestTrue(TEXT("foulée d'un civil qui flâne : 60-90 cm (marche humaine)"), PasCivil >= 60.f && PasCivil <= 90.f);
	TestTrue(TEXT("foulée de la marche rapide du joueur : 115-150 cm"), PasJoueur >= 115.f && PasJoueur <= 150.f);
	TestTrue(TEXT("foulée du sprint : 170-220 cm"), PasSprint >= 170.f && PasSprint <= 220.f);
	FHotPointLignePasAllure Saut;
	TestEqual(TEXT("une allure sans cadence n'a pas de pas"), FouleeCm(Saut, 400.f), 0.f);

	FHotPointLignePas P;
	P.sons = TEXT("/Game/A/Son_## | /Game/B/Autre.Autre");
	P.nombre = 3;
	const TArray<FString> C = CheminsSons(P);
	TestEqual(TEXT("motif : 3 variantes + 1 chemin"), C.Num(), 4);
	TestTrue(TEXT("motif : /Game/A/Son_01.Son_01"), C.Num() > 0 && C[0] == TEXT("/Game/A/Son_01.Son_01"));
	TestTrue(TEXT("chemin complet gardé"), C.Num() > 3 && C[3] == TEXT("/Game/B/Autre.Autre"));
	return true;
}

// ---------------------------------------------------------------------------------------------------------------- solo

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTS16Solo, "HotPoint.TS16.Solo", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTS16Solo::RunTest(const FString& Parameters)
{
	using namespace HotPointTS16;
	return HotPointTS16Lancer(this, EMode::Solo, [](FBanc& B, TArray<FEtape>& E)
	{
		TSharedRef<TWeakObjectPtr<ACharacter>> Coureur = MakeShared<TWeakObjectPtr<ACharacter>>();
		TSharedRef<TWeakObjectPtr<ACharacter>> Marcheur = MakeShared<TWeakObjectPtr<ACharacter>>();
		const FBanc* Bp = &B;
		auto Moi = [Bp]() { return Bp->Hote(); };
		E.Add({ TEXT("attente après l'apparition"), 3.f, [Bp]() { if (AHotPointPersonnage* P = Bp->Hote()) { P->SetActorLocation(Base + FVector(0.f, 0.f, 100.f)); } }, nullptr, nullptr });
		AjouterChute(E, B, Moi, 3.f, 0.f, 0.f, false);
		AjouterChute(E, B, Moi, 10.f, 45.f, 55.f, false);
		AjouterChute(E, B, Moi, 20.f, 99.f, 100.f, true);

		// pas : un coureur sur une dalle de métal, un marcheur sur le béton, à 6-10 m du joueur (immobile, qui écoute)
		E.Add({ TEXT("coureur sur le métal, marcheur sur le béton"), 4.f,
			[Bp, Coureur, Marcheur]()
			{
				UWorld* W = Bp->S();
				PoserDalle(W, Base + FVector(600.f, 800.f, 5.f), TEXT("S16_Dalle_Metal"));
				PoserDalle(W, Base + FVector(600.f, -800.f, 5.f), TEXT("S16_Dalle_Beton"));   // le sol de la carte d'essai n'est pas garanti
				*Coureur = PoserCoureur(W, Base + FVector(600.f, 800.f, 120.f), 600.f, TEXT("S16_Coureur"));
				*Marcheur = PoserCoureur(W, Base + FVector(600.f, -800.f, 100.f), 130.f, TEXT("S16_Marcheur"));
				Pas(W)->ViderHistorique();
			},
			[Coureur, Marcheur](double T)
			{
				Piloter(Coureur->Get(), T, 1.5, FVector::ForwardVector);
				Piloter(Marcheur->Get(), T, 2.0, FVector::ForwardVector);
			},
			[Bp, Coureur, Marcheur](FAutomationTestBase* T)
			{
				UHotPointPas* P = Pas(Bp->S());
				const int32 NC = P->NombreJoues(Coureur->Get(), EHotPointAllurePas::Course);
				const int32 NM = P->NombreJoues(Marcheur->Get(), EHotPointAllurePas::Marche);
				Ecrire(FString::Printf(TEXT("pas en 4 s (moins le premier départ) : coureur %d (course), marcheur %d (marche) ; sol du coureur %s"), NC, NM,
					HotPointSystemes::NomSol(P->DernierSol(Coureur->Get()))));
				// 6 m/s : ~3 pas/s ; 1,3 m/s : ~1,8 pas/s (demi-tours et départs compris)
				T->TestTrue(FString::Printf(TEXT("coureur : %d pas de course en 4 s (8-14)"), NC), NC >= 8 && NC <= 14);
				T->TestTrue(FString::Printf(TEXT("marcheur : %d pas de marche en 4 s (4-9)"), NM), NM >= 4 && NM <= 9);
				T->TestTrue(TEXT("le coureur est sur le métal"), P->DernierSol(Coureur->Get()) == EHotPointSolPas::Metal);
				T->TestTrue(TEXT("le marcheur est sur le béton"), P->DernierSol(Marcheur->Get()) == EHotPointSolPas::Beton);
				// (un pas de marche au demi-tour, quand il ralentit, est juste : il dépend de l'image où il tombe)
				int32 Soi = 0;
				for (const FHotPointPasJoue& J : P->Historique())
				{
					Soi += J.bSoi && (J.Qui.Get() == Coureur->Get() || J.Qui.Get() == Marcheur->Get()) ? 1 : 0;
					if (J.Qui.Get() == Coureur->Get() && J.Allure != EHotPointAllurePas::Course)
					{
						Ecrire(FString::Printf(TEXT("pas du coureur qui n'est pas une course : allure %d, à %.2f s, il est à %.2f s"), static_cast<int32>(J.Allure), J.TempsS, Bp->S()->GetTimeSeconds()));
					}
				}
				T->TestEqual(TEXT("aucun pas « soi » pour les autres"), Soi, 0);
			} });
		E.Add({ TEXT("le coureur s'accroupit à 10 m : on ne l'entend plus (portée 5 m)"), 3.f,
			[Bp, Coureur]() { if (ACharacter* C = Coureur->Get()) { C->Crouch(); } Pas(Bp->S())->ViderHistorique(); },
			[Coureur](double T) { Piloter(Coureur->Get(), T, 1.5, FVector::ForwardVector); },
			[Bp, Coureur](FAutomationTestBase* T)
			{
				ACharacter* C = Coureur->Get();
				T->TestTrue(TEXT("le coureur est bien accroupi"), C && C->bIsCrouched);
				T->TestEqual(TEXT("accroupi à 10 m de l'auditeur : aucun pas joué (course comprise)"), Pas(Bp->S())->NombreJoues(C), 0);
			} });
		E.Add({ TEXT("le coureur se relève"), 0.6f, [Coureur]() { if (ACharacter* C = Coureur->Get()) { C->UnCrouch(); } }, nullptr, nullptr });
		E.Add({ TEXT("saut et atterrissage"), 2.f,
			[Bp, Coureur]() { if (ACharacter* C = Coureur->Get()) { C->Jump(); } Pas(Bp->S())->ViderHistorique(); }, nullptr,
			[Bp, Coureur](FAutomationTestBase* T)
			{
				UHotPointPas* P = Pas(Bp->S());
				T->TestEqual(TEXT("un son de saut"), P->NombreJoues(Coureur->Get(), EHotPointAllurePas::Saut), 1);
				T->TestEqual(TEXT("un son d'atterrissage"), P->NombreJoues(Coureur->Get(), EHotPointAllurePas::Atterrissage), 1);
			} });
		E.Add({ TEXT("le joueur entend ses propres pas"), 2.5f,
			[Bp]() { Pas(Bp->S())->ViderHistorique(); if (AHotPointPersonnage* P = Bp->Hote()) { P->GetComposantSante()->ServeurRemettreDebout(100.f, nullptr, false); } },
			[Bp](double T) { if (AHotPointPersonnage* P = Bp->Hote()) { P->AddMovementInput(FVector::RightVector, 1.f, true); } },
			[Bp](FAutomationTestBase* T)
			{
				UHotPointPas* P = Pas(Bp->S());
				int32 Soi = 0;
				for (const FHotPointPasJoue& J : P->Historique()) { Soi += (J.bSoi && J.Qui.Get() == Bp->Hote()) ? 1 : 0; }
				T->TestTrue(FString::Printf(TEXT("%d pas « soi » (sans distance) en 2,5 s"), Soi), Soi >= 3);
			} });
		E.Add({ TEXT("hors de portée : rien n'est joué"), 3.f,
			[Bp, Coureur, Marcheur]()
			{
				if (ACharacter* C = Coureur->Get()) { C->SetActorLocation(Base + FVector(9000.f, 0.f, 120.f)); }   // 90 m : au-delà des 40 m
				if (ACharacter* C = Marcheur->Get()) { C->Destroy(); }
				Pas(Bp->S())->ViderHistorique();
			},
			[Coureur](double T) { Piloter(Coureur->Get(), T, 1.5, FVector::ForwardVector); },
			[Bp, Coureur](FAutomationTestBase* T)
			{
				T->TestEqual(TEXT("coureur à 90 m : aucun pas joué"), Pas(Bp->S())->NombreJoues(Coureur->Get()), 0);
			} });
	});
}

// ---------------------------------------------------------------------------------------------------------------- réseau

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTS16Reseau, "HotPoint.TS16.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTS16Reseau::RunTest(const FString& Parameters)
{
	using namespace HotPointTS16;
	return HotPointTS16Lancer(this, EMode::Reseau, [](FBanc& B, TArray<FEtape>& E)
	{
		const FBanc* Bp = &B;
		TSharedRef<TWeakObjectPtr<ACharacter>> Coureur = MakeShared<TWeakObjectPtr<ACharacter>>();
		E.Add({ TEXT("attente après l'apparition"), 3.f, [Bp]()
			{
				if (AHotPointPersonnage* P = Bp->InviteS()) { P->SetActorLocation(Base + FVector(0.f, 0.f, 100.f)); }
				if (AHotPointPersonnage* P = Bp->Hote()) { P->SetActorLocation(Base + FVector(-1500.f, 0.f, 100.f)); }
			}, nullptr, nullptr });
		E.Add({ TEXT("l'invité n'a pas de composant de chute (le serveur seul décide)"), 0.f, nullptr, nullptr, [Bp](FAutomationTestBase* T)
			{
				T->TestNull(TEXT("aucun composant de chute chez l'invité"), UHotPointChuteMonde::De(Bp->InviteC()));
				T->TestNotNull(TEXT("le composant de chute de l'invité existe sur le serveur"), UHotPointChuteMonde::De(Bp->InviteS()));
			} });
		AjouterChute(E, B, [Bp]() { return Bp->InviteS(); }, 10.f, 45.f, 55.f, false);
		E.Add({ TEXT("la santé de l'invité arrive chez lui"), 1.f, nullptr, nullptr, [Bp](FAutomationTestBase* T)
			{
				const float SS = Bp->InviteS()->GetComposantSante()->GetSante(), SC = Bp->InviteC()->GetComposantSante()->GetSante();
				T->TestEqual(FString::Printf(TEXT("santé de l'invité : serveur %.0f, chez lui %.0f"), SS, SC), SC, SS, 0.5f);
				T->TestTrue(TEXT("il a perdu de la santé"), SC < 99.f);
			} });
		TSharedRef<float> Avant = MakeShared<float>(0.f);
		E.Add({ TEXT("tricheur : faux atterrissage annoncé par l'invité"), 1.5f, [Bp, Avant]()
			{
				*Avant = Bp->InviteS()->GetComposantSante()->GetSante();
				AHotPointPersonnage* C = Bp->InviteC();
				// l'invité diffuse chez lui un atterrissage à 40 m/s et essaie d'appeler le composant : rien ne part vers le serveur
				C->GetCharacterMovement()->Velocity = FVector(0.f, 0.f, -4000.f);
				FHitResult Faux;
				C->LandedDelegate.Broadcast(Faux);
				if (UHotPointChute* Chute = UHotPointChuteMonde::De(C)) { Chute->ServeurAtterrir(-4000.f); }
			}, nullptr, [Bp, Avant](FAutomationTestBase* T)
			{
				T->TestEqual(TEXT("tricheur refusé : la santé du serveur ne bouge pas"), Bp->InviteS()->GetComposantSante()->GetSante(), *Avant, 0.01f);
			} });
		E.Add({ TEXT("l'invité entend un coureur du serveur"), 4.f, [Bp, Coureur]()
			{
				*Coureur = PoserCoureur(Bp->S(), Base + FVector(600.f, 500.f, 120.f), 600.f);
				Pas(Bp->C())->ViderHistorique();
				Pas(Bp->S())->ViderHistorique();
			},
			[Coureur](double T) { Piloter(Coureur->Get(), T, 1.5, FVector::ForwardVector); },
			[Bp](FAutomationTestBase* T)
			{
				// le coureur vu de l'invité : le seul personnage de la classe du moteur
				ACharacter* Vu = nullptr;
				for (TActorIterator<ACharacter> It(Bp->C()); It; ++It) { if (It->GetClass() == ACharacter::StaticClass()) Vu = *It; }
				if (!T->TestNotNull(TEXT("le coureur est arrivé chez l'invité"), Vu)) return;
				const int32 NC = Pas(Bp->C())->NombreJoues(Vu, EHotPointAllurePas::Course);
				Ecrire(FString::Printf(TEXT("réseau : l'invité a entendu %d pas de course du coureur du serveur"), NC));
				T->TestTrue(FString::Printf(TEXT("l'invité entend %d pas de course (7-15)"), NC), NC >= 7 && NC <= 15);
				T->TestTrue(TEXT("l'hôte les entend aussi"), Pas(Bp->S())->NombreJoues(nullptr, EHotPointAllurePas::Course) >= 7);
			} });
		E.Add({ TEXT("rien n'est répliqué pour les pas"), 0.f, nullptr, nullptr, [](FAutomationTestBase* T)
			{
				int32 Repliques = 0;
				for (TFieldIterator<FProperty> It(UHotPointPas::StaticClass(), EFieldIteratorFlags::ExcludeSuper); It; ++It) { Repliques += It->HasAnyPropertyFlags(CPF_Net) ? 1 : 0; }
				for (TFieldIterator<FProperty> It(UHotPointChute::StaticClass(), EFieldIteratorFlags::ExcludeSuper); It; ++It) { Repliques += It->HasAnyPropertyFlags(CPF_Net) ? 1 : 0; }
				T->TestEqual(TEXT("aucune propriété répliquée (pas, chute)"), Repliques, 0);
			} });
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTS16ServeurDedie, "HotPoint.TS16.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTS16ServeurDedie::RunTest(const FString& Parameters)
{
	using namespace HotPointTS16;
	return HotPointTS16Lancer(this, EMode::Dedie, [](FBanc& B, TArray<FEtape>& E)
	{
		const FBanc* Bp = &B;
		E.Add({ TEXT("attente après l'apparition"), 3.f, [Bp]() { if (AHotPointPersonnage* P = Bp->InviteS()) { P->SetActorLocation(Base + FVector(0.f, 0.f, 100.f)); } }, nullptr,
			[Bp](FAutomationTestBase* T)
			{
				T->TestTrue(TEXT("serveur dédié : réseau"), Bp->S()->GetNetMode() == NM_DedicatedServer);
				UHotPointPas* P = Pas(Bp->S());
				T->TestTrue(TEXT("serveur dédié : aucun pas suivi ni joué"), !P || (!P->EstPret() && P->NombreSuivis() == 0));
			} });
		AjouterChute(E, B, [Bp]() { return Bp->InviteS(); }, 10.f, 45.f, 55.f, false);
		E.Add({ TEXT("l'invité entend ses propres pas"), 2.5f, [Bp]() { Pas(Bp->C())->ViderHistorique(); },
			[Bp](double T) { if (AHotPointPersonnage* P = Bp->InviteC()) { P->AddMovementInput(FVector::RightVector, 1.f, false); } },
			[Bp](FAutomationTestBase* T)
			{
				int32 Soi = 0;
				for (const FHotPointPasJoue& J : Pas(Bp->C())->Historique()) { Soi += J.bSoi ? 1 : 0; }
				T->TestTrue(FString::Printf(TEXT("l'invité : %d pas « soi » en 2,5 s"), Soi), Soi >= 3);
			} });
	});
}

// ---------------------------------------------------------------------------------------------------------------- charge

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTS16Charge14, "HotPoint.TS16.Charge14", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTS16Charge14::RunTest(const FString& Parameters)
{
	using namespace HotPointTS16;
	return HotPointTS16Lancer(this, EMode::Solo, [](FBanc& B, TArray<FEtape>& E)
	{
		const FBanc* Bp = &B;
		TSharedRef<TArray<TWeakObjectPtr<ACharacter>>> Foule = MakeShared<TArray<TWeakObjectPtr<ACharacter>>>();
		E.Add({ TEXT("14 coureurs et 60 passants autour de l'auditeur"), 6.f,
			[Bp, Foule]()
			{
				if (AHotPointPersonnage* P = Bp->Hote()) { P->SetActorLocation(Base + FVector(0.f, 0.f, 100.f)); }
				for (int32 I = 0; I < 74; ++I)
				{
					const float Angle = I * 2.f * PI / 74.f;
					const float Rayon = I < 14 ? 1600.f : 1000.f;
					Foule->Add(PoserCoureur(Bp->S(), Base + FVector(FMath::Cos(Angle) * Rayon, FMath::Sin(Angle) * Rayon, 120.f), I < 14 ? 600.f : 130.f));
				}
				Pas(Bp->S())->ViderHistorique();
				Pas(Bp->S())->RemettreMesures();   // le coût se mesure avec la foule seulement
			},
			[Foule](double T)
			{
				for (int32 I = 0; I < Foule->Num(); ++I)
				{
					const float Angle = I * 2.f * PI / Foule->Num() + PI * 0.5f;
					Piloter((*Foule)[I].Get(), T + I * 0.1, 2.0, FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f));
				}
			},
			[Bp](FAutomationTestBase* T)
			{
				UHotPointPas* P = Pas(Bp->S());
				const int32 N = P->NombreJoues();
				Ecrire(FString::Printf(TEXT("charge : %d personnages suivis, %d pas joués en 6 s, %.4f ms par image en moyenne"), P->NombreSuivis(), N, P->CoutMoyenMs()));
				T->TestTrue(FString::Printf(TEXT("75 personnages suivis (%d)"), P->NombreSuivis()), P->NombreSuivis() >= 75);
				T->TestTrue(FString::Printf(TEXT("des pas joués (%d)"), N), N > 150);
				// budget : 0,15 ms par image pour 75 personnages (le son de la ville, S12, coûte ~0,1 ms)
				T->TestTrue(FString::Printf(TEXT("coût moyen %.4f ms ≤ 0,15 ms par image"), P->CoutMoyenMs()), P->CoutMoyenMs() <= 0.15);
			} });
	});
}

// ---------------------------------------------------------------------------------------------------------------- atelier

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilTablesS16, "Atelier.CreerTablesS16", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointOutilTablesS16::RunTest(const FString& Parameters)
{
	using namespace HotPointSystemes;
	struct FT { FHotPointTableCsv* Csv; UScriptStruct* (*Structure)(); };
	for (const FT& T : { FT{ &TablePas(), &StructurePas }, FT{ &TablePasAllures(), &StructurePasAllure }, FT{ &TableChute(), &StructureChute } })
	{
		const FString Chemin = T.Csv->CheminTable();
		const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
		const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));
		UDataTable* Table = LoadObject<UDataTable>(nullptr, *Chemin);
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
		if (!TestTrue(FString::Printf(TEXT("%s remplie d'après %s"), *NomAsset, *T.Csv->CheminCsv()), T.Csv->MettreAJourTableLivree(Erreur)))
		{
			AddError(Erreur);
			return false;
		}
		HotPointTS16::Ecrire(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	}
	return true;
}

#endif
