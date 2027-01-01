// Tests automatiques de la tâche T07a : policier IA : arrive, cherche, repère (fiche, plan 5).
//   HotPoint.T07a.Tables     : Data/Police.csv se lit ; les chiffres de GAME_DESIGN.md §3 (4 places en V1) et §5 (jauge 1 à 3 s) y sont
//   HotPoint.T07a.Apparition : nombre de policiers IA par palier, un par un ; jamais plus que les places libres (un humain qui rejoint
//                              la police en fait partir un) ; camp Police et « bot » ; lieu d'apparition ; retrait quand plus personne n'est recherché
//   HotPoint.T07a.Reperage   : la jauge : ≈ 1 s de près, ≈ 3 s de loin, « vu » diffusé une fois, redescend hors de vue puis « plus vu »,
//                              rien hors du cône, rien pour un non-recherché, jauge dans l'état du bandit, deux policiers = un seul « vu »
//   HotPoint.T07a.Mur        : un mur entre les deux : rien ; le mur retiré : la jauge monte
//   HotPoint.T07a.Arrivee    : sur L_Quartier_Proto (navigation de T07n) : les policiers partent de 60 à 150 m, entrent dans la zone, la parcourent
//   HotPoint.T07a.Reseau     : hôte + invité dans un seul programme (retard 50 ms par sens, 1 % de pertes) : le serveur décide, le client ne triche pas
//   Atelier.CreerTablePolice : fabrique /Game/Donnees/DT_Police d'après Data/Police.csv (Unreal fermé)
// Apparition, Reperage et Mur se jouent dans un monde plat créé par le test (comme T05a), à 60 images par seconde fixes, sans navigation ;
// Arrivee sur la vraie carte du quartier ; Reseau en temps réel (comme T02 et T05a).
// Les CIBLES viennent des CSV (Police.csv, Chaleur.csv, Joueur.csv) et de GAME_DESIGN.md ; seules les tolérances sont des constantes.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "Factories/DataTableFactory.h"
#include "NavigationSystem.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointTypes.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Heat/HotPointChaleur.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"

namespace HotPointT07a
{
	static constexpr double PasDeTemps = 1.0 / 60.0;
	static constexpr float DureeMaxEtapeS = 90.f;
	static constexpr int32 ImagesParSeconde = 60;

	// La vraie carte du quartier (T07n : volume de navigation, 520 x 140 m) : la rue va de X = 0 à 500 m, le milieu est à Y = 0
	static const TCHAR* CarteQuartier = TEXT("/Game/Maps/L_Quartier_Proto");
	static const FVector MilieuRue(25000.f, 0.f, 0.f);
	static constexpr float XReseau = 9000.f;
	static constexpr float YReseau = 250.f;

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T07a %s"), *Texte);
	}

	/** Le banc d'essai : un sol plat de 1 km sur 1 km (les policiers apparaissent jusqu'à 150 m du bandit), un point de départ et le mode de jeu du prototype (le joueur apparaît à pied) */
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
		Sol->SetActorScale3D(FVector(1000.f, 1000.f, 1.f));
		Sol->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));

		Monde->SpawnActor<APlayerStart>(FVector(-4000.f, 0.f, 120.f), FRotator::ZeroRotator);
		return true;
	}

	/** Un personnage de police IA (serveur ou client) : son état de joueur est Police et « bot » */
	static bool EstUnPolicierIA(const APawn* Pion)
	{
		const AHotPointEtatJoueur* Etat = Pion ? Cast<AHotPointEtatJoueur>(Pion->GetPlayerState()) : nullptr;
		return Etat && Etat->IsABot() && Etat->GetEquipe() == EHotPointEquipe::Police;
	}

	static int32 NbPersonnagesPolice(UWorld* Monde)
	{
		int32 Nb = 0;
		for (TActorIterator<AHotPointPersonnage> It(Monde); It; ++It)
		{
			Nb += EstUnPolicierIA(*It) ? 1 : 0;
		}
		return Nb;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT07aTempsFixe);
bool FHotPointT07aTempsFixe::Update()
{
	FApp::SetUseFixedTimeStep(true);
	FApp::SetFixedDeltaTime(HotPointT07a::PasDeTemps);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT07aTempsReel);
bool FHotPointT07aTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(HotPointT07a::ImagesParSeconde);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT07aTempsLibre);
bool FHotPointT07aTempsLibre::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

/** Remet le mode de jeu de la carte comme il était avant le banc (la carte n'a pas été enregistrée) */
DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointT07aRemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointT07aRemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

// ============================================================================================================
// Le banc solo : des étapes jouées l'une après l'autre dans la partie d'essai (comme T05a)
// ============================================================================================================

/** Un essai en cours */
class FHotPointT07aEssai
{
public:
	FAutomationTestBase* Test = nullptr;
	UWorld* Monde = nullptr;
	TWeakObjectPtr<APlayerController> Controleur;
	TWeakObjectPtr<AHotPointPersonnage> Perso;
	FHotPointLigneJoueur Ligne;
	FHotPointLignePolice Police;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	TMap<FString, double> Mesures;
	TMap<FString, FVector> Positions;
	TWeakObjectPtr<AHotPointPersonnage> Bandit;
	TWeakObjectPtr<AActor> Mur;
	TWeakObjectPtr<AHotPointPolicierIA> C1;
	TWeakObjectPtr<AHotPointPolicierIA> C2;
	bool bNavPrete = false;

	// événements du canal Core reçus pendant l'essai (serveur)
	int32 EvVu = 0;
	int32 EvVuVrai = 0;
	TWeakObjectPtr<AActor> DernierVu;
	bool bDernierVu = false;

	AHotPointPersonnage* P() const { return Perso.Get(); }
	AHotPointPersonnage* B() const { return Bandit.Get(); }
	APlayerController* C() const { return Controleur.Get(); }
	UHotPointPolice* Central() const { return UHotPointPolice::Get(Monde); }
	UHotPointEvenements* Canal() const { return UHotPointEvenements::Get(Monde); }

	static AHotPointEtatJoueur* Etat(const AActor* Acteur) { return AHotPointEtatJoueur::De(Acteur); }

	/** Pose un autre personnage, sans joueur mais avec un état (un camp) : le bandit des essais */
	AHotPointPersonnage* Poser(float X, float Y, float LacetDeg, EHotPointEquipe Equipe)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FTransform Ou(FRotator(0.f, LacetDeg, 0.f), FVector(X, Y, Ligne.demi_hauteur_capsule_cm + 3.f));
		AHotPointPersonnage* Nouveau = Monde->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), Ou, Param);
		if (Nouveau)
		{
			AHotPointEtatJoueur* NouvelEtat = Monde->SpawnActor<AHotPointEtatJoueur>();
			Nouveau->SetPlayerState(NouvelEtat);
			NouvelEtat->ServeurDefinirEquipe(Equipe);
		}
		return Nouveau;
	}

	void DefinirEquipe(const AActor* Acteur, EHotPointEquipe Equipe) const
	{
		if (AHotPointEtatJoueur* E = Etat(Acteur))
		{
			E->ServeurDefinirEquipe(Equipe);
		}
	}

	/** Place un personnage : pieds en (X, Y), tourné vers LacetDeg, immobile ; le joueur local tourne aussi sa vue */
	void Placer(AHotPointPersonnage* Qui, float X, float Y, float LacetDeg) const
	{
		if (!Qui)
		{
			return;
		}
		Qui->SetActorLocationAndRotation(FVector(X, Y, Ligne.demi_hauteur_capsule_cm + 3.f), FRotator(0.f, LacetDeg, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		Qui->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		if (Qui == P() && C())
		{
			C()->SetControlRotation(FRotator(0.f, LacetDeg, 0.f));
		}
	}

	/** Un mur de 10 cm d'épaisseur, 4 m de large, 2,5 m de haut, planté en (X, Y) en travers de l'axe X */
	AActor* PoserMur(float X, float Y)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		AStaticMeshActor* Nouveau = Monde->SpawnActor<AStaticMeshActor>(FVector(X, Y, 125.f), FRotator::ZeroRotator);
		if (Nouveau && Cube)
		{
			Nouveau->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Nouveau->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Nouveau->SetActorScale3D(FVector(0.1f, 4.f, 2.5f));
			Nouveau->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		}
		return Nouveau;
	}

	/** `Nb` tirs de pistolet (2 points de chaleur chacun) commis par ce personnage, là où il est */
	void Tirs(AActor* Qui, int32 Nb) const
	{
		UHotPointEvenements* Evenements = Canal();
		if (!Evenements || !Qui)
		{
			return;
		}
		for (int32 I = 0; I < Nb; ++I)
		{
			FHotPointCrime Crime;
			Crime.Type = EHotPointTypeCrime::Tir;
			Crime.Auteur = Qui;
			Crime.Lieu = Qui->GetActorLocation();
			Crime.Acte = TEXT("TIR_PISTOLET");
			Evenements->DiffuserCrime(Crime);
		}
	}

	/** Un coup de couteau (1 point) : juste de quoi être recherché */
	void Couteau(AActor* Qui) const
	{
		UHotPointEvenements* Evenements = Canal();
		if (!Evenements || !Qui)
		{
			return;
		}
		FHotPointCrime Crime;
		Crime.Type = EHotPointTypeCrime::Coup;
		Crime.Auteur = Qui;
		Crime.Lieu = Qui->GetActorLocation();
		Crime.Acte = TEXT("COUP_COUTEAU");
		Evenements->DiffuserCrime(Crime);
	}

	/** La chaleur retombe à zéro : plus recherché (Crime enlève le statut à « chaleur changée », comme à la fin de l'oubli) */
	void Oublier(AActor* Qui) const
	{
		AHotPointEtatJoueur* E = Etat(Qui);
		UHotPointEvenements* Evenements = Canal();
		if (E && Evenements)
		{
			const float Avant = E->GetChaleur();
			E->ServeurDefinirChaleur(0.f);
			Evenements->DiffuserChaleurChangee(Qui, Avant, 0.f);
		}
	}

	int32 NbPoliciers() const { return Central() ? Central()->NbPoliciers() : -1; }
	TArray<AHotPointPolicierIA*> Policiers() const { return Central() ? Central()->GetPoliciers() : TArray<AHotPointPolicierIA*>(); }
	float Reperage(const AActor* Acteur) const { const AHotPointEtatJoueur* E = Etat(Acteur); return E ? E->GetReperage() : -1.f; }

	void Ecrire(const FString& Texte) const { HotPointT07a::Ecrire(Texte); }

	bool Verifier(bool bCondition, const FString& Message) const
	{
		Test->TestTrue(Message, bCondition);
		return bCondition;
	}
};

struct FHotPointT07aEtape
{
	FString Nom;
	TFunction<void(FHotPointT07aEssai&)> Debut;
	TFunction<bool(FHotPointT07aEssai&)> Boucle;
};

class FHotPointT07aCommande : public IAutomationLatentCommand
{
public:
	FHotPointT07aCommande(FAutomationTestBase* InTest, TFunction<void(FHotPointT07aEssai&, TArray<FHotPointT07aEtape>&)> InConstruire, bool bInNavigation = false)
		: Construire(MoveTemp(InConstruire)), bNavigation(bInNavigation)
	{
		Essai.Test = InTest;
	}

	virtual ~FHotPointT07aCommande() override
	{
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnVuParPolice.Remove(HVu);
		}
	}

	virtual bool Update() override
	{
		UWorld* Monde = AutomationCommon::GetAnyGameWorld();
		if (!Monde)
		{
			if (FPlatformTime::Seconds() - DebutReel > 120.0)
			{
				Essai.Test->AddError(TEXT("Aucune partie lancée"));
				return true;
			}
			return false;
		}

		Essai.Monde = Monde;
		Essai.Maintenant = Monde->GetTimeSeconds();

		APlayerController* Controleur = Monde->GetFirstPlayerController();
		AHotPointPersonnage* Perso = Controleur ? Cast<AHotPointPersonnage>(Controleur->GetPawn()) : nullptr;
		Essai.Controleur = Controleur;
		Essai.Perso = Perso;

		if (!bPrepare)
		{
			if (!Perso)
			{
				if (FPlatformTime::Seconds() - DebutReel > 120.0)
				{
					Essai.Test->AddError(TEXT("Le joueur n'est pas apparu à pied (mode de jeu, contrôleur ?)"));
					return true;
				}
				return false;
			}
			if (++ImagesAttente < 30)
			{
				return false;
			}
			if (bNavigation && !PreparerNavigation(Monde))
			{
				return false;
			}
			bPrepare = true;
			if (!HotPointTableJoueur::Trouver(Essai.Ligne) || !HotPointTablesJeu::TrouverPolice(Essai.Police))
			{
				Essai.Test->AddError(TEXT("Lignes JOUEUR ou POLICE introuvables"));
				return true;
			}
			if (!Essai.Central())
			{
				Essai.Test->AddError(TEXT("Le central de police n'existe pas dans la partie"));
				return true;
			}
			Construire(Essai, Etapes);
			AbonnerAuCanal(Monde);
			DebutReel = FPlatformTime::Seconds();
		}

		if (Index >= Etapes.Num())
		{
			return true;
		}

		FHotPointT07aEtape& Etape = Etapes[Index];
		if (!bDebute)
		{
			bDebute = true;
			Essai.DebutEtape = Essai.Maintenant;
			Essai.Depuis = 0.0;
			if (Etape.Debut)
			{
				Etape.Debut(Essai);
			}
		}

		Essai.Depuis = Essai.Maintenant - Essai.DebutEtape;
		if (Essai.Depuis > HotPointT07a::DureeMaxEtapeS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("Étape '%s' trop longue (> %.0f s)"), *Etape.Nom, HotPointT07a::DureeMaxEtapeS));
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
	/** Construit le maillage de navigation de la carte (comme T07n) et attend qu'il réponde au milieu de la rue ; 90 s au plus */
	bool PreparerNavigation(UWorld* Monde)
	{
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Monde);
		ANavigationData* Donnees = Nav ? Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;
		if (Donnees && !bNavDemandee)
		{
			bNavDemandee = true;
			Nav->Build();
		}
		FNavLocation Loc;
		const bool bPrete = Donnees && !Nav->IsNavigationBuildInProgress() && Nav->ProjectPointToNavigation(HotPointT07a::MilieuRue, Loc, FVector(200.f, 200.f, 300.f));
		if (bPrete)
		{
			Essai.bNavPrete = true;
			HotPointT07a::Ecrire(FString::Printf(TEXT("navigation prête après %.1f s"), FPlatformTime::Seconds() - DebutReel));
			return true;
		}
		if (FPlatformTime::Seconds() - DebutReel > 90.0)
		{
			Essai.Test->AddError(TEXT("La navigation de L_Quartier_Proto n'est pas prête après 90 s"));
			Essai.bNavPrete = false;
			return true;
		}
		return false;
	}

	void AbonnerAuCanal(UWorld* Monde)
	{
		UHotPointEvenements* Canal = UHotPointEvenements::Get(Monde);
		if (!Canal)
		{
			Essai.Test->AddError(TEXT("Le canal d'événements Core n'existe pas dans la partie"));
			return;
		}
		Canal_ = Canal;
		FHotPointT07aEssai* Cible = &Essai;
		HVu = Canal->OnVuParPolice.AddLambda([Cible](AActor* Joueur, bool bVu) { ++Cible->EvVu; Cible->EvVuVrai += bVu ? 1 : 0; Cible->DernierVu = Joueur; Cible->bDernierVu = bVu; });
	}

	TWeakObjectPtr<UHotPointEvenements> Canal_;
	FDelegateHandle HVu;
	FHotPointT07aEssai Essai;
	TFunction<void(FHotPointT07aEssai&, TArray<FHotPointT07aEtape>&)> Construire;
	TArray<FHotPointT07aEtape> Etapes;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPrepare = false;
	bool bDebute = false;
	bool bNavigation = false;
	bool bNavDemandee = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointT07aLancer(FAutomationTestBase* Test, TFunction<void(FHotPointT07aEssai&, TArray<FHotPointT07aEtape>&)> Construire)
{
	if (!HotPointT07a::CreerMonde(Test))
	{
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT07aTempsFixe());
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT07aCommande(Test, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT07aTempsLibre());
	return true;
}

#define HOTPOINT_T07A_TEST(NomTest, ChaineTest, Constructeur) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(NomTest, ChaineTest, EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter) \
	bool NomTest::RunTest(const FString& Parameters) \
	{ \
		return HotPointT07aLancer(this, Constructeur); \
	}

// ============================================================================================================
// 1. Les tables : Police.csv
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07aTablesTest, "HotPoint.T07a.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT07aTablesTest::RunTest(const FString& Parameters)
{
	FHotPointLignePolice L;
	if (!TestTrue(TEXT("Data/Police.csv : ligne POLICE"), HotPointTablesJeu::TrouverPolice(L)))
	{
		return false;
	}
	TestEqual(TEXT("GDD maître V1 : quatre places de police, humains compris"), L.places_police, 4);
	TestTrue(TEXT("Policiers IA par palier : croissants, de 1 au moins au palier 1, jamais plus que les places"),
		L.ia_palier_1 >= 1 && L.ia_palier_1 <= L.ia_palier_2 && L.ia_palier_2 <= L.ia_palier_3 && L.ia_palier_3 <= L.ia_palier_4 && L.ia_palier_4 <= L.places_police);
	TestTrue(TEXT("Aucun policier IA sans chaleur"), L.PoliciersPourPalier(0) == 0);
	TestTrue(TEXT("Jauge de repérage : 1 s de près, 3 s de loin (GAME_DESIGN §5 : « 1 à 3 s, plus vite de près »)"), FMath::IsNearlyEqual(L.reperage_pres_s, 1.f) && FMath::IsNearlyEqual(L.reperage_loin_s, 3.f));
	TestTrue(TEXT("Temps de repérage : 1 s à moins de `reperage_pres_m`, 3 s à la limite de la vue, entre les deux au milieu"),
		FMath::IsNearlyEqual(L.TempsReperageS(L.reperage_pres_m * 0.5f), L.reperage_pres_s) && FMath::IsNearlyEqual(L.TempsReperageS(L.vue_distance_m), L.reperage_loin_s)
		&& FMath::IsNearlyEqual(L.TempsReperageS((L.reperage_pres_m + L.vue_distance_m) * 0.5f), (L.reperage_pres_s + L.reperage_loin_s) * 0.5f, 0.01f));
	TestTrue(TEXT("Vue : moins loin que l'étiquette rouge d'un humain (50 m, §8), cône entre 30 et 180°"), L.vue_distance_m > 0.f && L.vue_distance_m <= 50.f && L.vue_angle_deg >= 30.f && L.vue_angle_deg <= 180.f);
	TestTrue(TEXT("Apparition : un par un, entre 2 distances, loin des bandits ; retrait après un délai"), L.apparition_intervalle_s > 0.f && L.apparition_distance_min_m > 0.f && L.apparition_distance_min_m < L.apparition_distance_max_m && L.apparition_loin_des_bandits_m > 0.f && L.retrait_s > 0.f);
	TestTrue(TEXT("Hors de vue, la jauge redescend"), L.reperage_baisse_par_s > 0.f);

	FHotPointLignePalierChaleur Palier;
	TestTrue(TEXT("Chaleur.csv : 4 paliers, chacun avec un nombre de policiers IA"), HotPointTablesJeu::Paliers().Num() == 4 && HotPointTablesJeu::TrouverPalier(100.f, Palier) && L.PoliciersPourPalier(Palier.palier) > 0);
	return true;
}

// ============================================================================================================
// 2. Apparition : par palier, par places libres, retrait
// ============================================================================================================

static void HotPointT07aConstruireApparition(FHotPointT07aEssai& Essai, TArray<FHotPointT07aEtape>& Etapes)
{
	Etapes.Add({ TEXT("poser"),
		[](FHotPointT07aEssai& E)
		{
			E.Bandit = E.Poser(-3000.f, 0.f, 180.f, EHotPointEquipe::Bandit);
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.Central()->DefinirPlacesPourTest(-1);
		},
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			E.Verifier(E.B() != nullptr, TEXT("Le bandit est posé"));
			E.Verifier(E.NbPoliciers() == 0 && E.Central()->PalierMax() == 0, TEXT("Personne n'est recherché : aucun policier IA"));
			E.Verifier(E.Central()->NbPoliciersHumains() == 0 && E.Central()->PlacesLibres() == E.Police.places_police, TEXT("Aucun policier humain : toutes les places sont libres"));
			return true;
		} });

	Etapes.Add({ TEXT("palier 1"),
		[](FHotPointT07aEssai& E) { E.Tirs(E.B(), 5); },
		[](FHotPointT07aEssai& E)
		{
			const int32 Attendu = E.Police.ia_palier_1;
			if (E.Depuis > 0.3 && E.Depuis < E.Police.apparition_intervalle_s - 0.3 && !E.Mesures.Contains(TEXT("premier")))
			{
				E.Mesures.Add(TEXT("premier"), E.Depuis);
				E.Verifier(E.Etat(E.B()) && E.Etat(E.B())->GetPalier() == 1 && E.Etat(E.B())->EstRecherche(), TEXT("5 tirs : palier 1, recherché"));
				E.Verifier(E.NbPoliciers() == 1, FString::Printf(TEXT("Le premier policier arrive tout de suite, les autres un par un (%d après %.1f s)"), E.NbPoliciers(), E.Depuis));
			}
			if (E.Depuis < Attendu * E.Police.apparition_intervalle_s + 1.0)
			{
				return false;
			}
			const TArray<AHotPointPolicierIA*> Policiers = E.Policiers();
			E.Ecrire(FString::Printf(TEXT("palier 1 : %d policiers IA après %.1f s (voulus %d)"), Policiers.Num(), E.Depuis, Attendu));
			E.Verifier(E.Central()->NbAgentsDebout() == Attendu, TEXT("deux policiers annoncés, deux agents présents"));
			E.Verifier(Policiers.Num() == Attendu, FString::Printf(TEXT("Palier 1 : %d policiers IA (CSV ia_palier_1 = %d)"), Policiers.Num(), Attendu));

			FVector Centre;
			float Rayon = 0.f;
			E.Verifier(E.Central()->DerniereZone(E.B(), Centre, Rayon), TEXT("Le central connaît la zone du recherché"));
			UHotPointChaleur::FZone ZoneHeat;
			E.Verifier(UHotPointChaleur::Get(E.Monde) && UHotPointChaleur::Get(E.Monde)->DerniereZone(E.Etat(E.B()), ZoneHeat) && ZoneHeat.Centre.Equals(Centre, 1.f) && FMath::IsNearlyEqual(ZoneHeat.RayonCm, Rayon), TEXT("...et c'est celle que Heat a donnée"));
			for (AHotPointPolicierIA* Policier : Policiers)
			{
				const APawn* Pion = Policier->GetPawn();
				if (!E.Verifier(Pion != nullptr, TEXT("Le policier a un personnage")))
				{
					continue;
				}
				const float DistanceCentre = FVector::Dist2D(Pion->GetActorLocation(), Centre) / 100.f;
				const float DistanceBandit = FVector::Dist2D(Pion->GetActorLocation(), E.B()->GetActorLocation()) / 100.f;
				E.Ecrire(FString::Printf(TEXT("  %s : à %.0f m du centre de la zone, %.0f m du bandit, état %s, z %.0f"), *Policier->GetName(), DistanceCentre, DistanceBandit, AHotPointPolicierIA::NomEtat(Policier->GetEtat()), Pion->GetActorLocation().Z));
				E.Verifier(HotPointT07a::EstUnPolicierIA(Pion), TEXT("Son état de joueur est Police et « bot »"));
				E.Verifier(Pion->IsA<AHotPointPersonnage>() && Pion->GetController() == Policier, TEXT("Un personnage du jeu, piloté par le contrôleur IA"));
				E.Verifier(DistanceCentre >= E.Police.apparition_distance_min_m - 3.f && DistanceCentre <= E.Police.apparition_distance_max_m + 3.f, FString::Printf(TEXT("Apparu entre %.0f et %.0f m du centre (%.0f)"), E.Police.apparition_distance_min_m, E.Police.apparition_distance_max_m, DistanceCentre));
				E.Verifier(DistanceBandit >= E.Police.apparition_loin_des_bandits_m - 1.f, FString::Printf(TEXT("...et à plus de %.0f m du bandit (%.0f)"), E.Police.apparition_loin_des_bandits_m, DistanceBandit));
				E.Verifier(Policier->ZoneConnue() && Policier->GetZoneCentre().Equals(Centre, 1.f), TEXT("Il a reçu la zone"));
				E.Verifier(FMath::Abs(Pion->GetActorLocation().Z - (E.Ligne.demi_hauteur_capsule_cm + 5.f)) < 60.f, TEXT("Posé au sol (sans maillage de navigation, par une trace vers le bas)"));
			}
			return true;
		} });

	Etapes.Add({ TEXT("palier 3"),
		[](FHotPointT07aEssai& E) { E.Tirs(E.B(), 25); },
		[](FHotPointT07aEssai& E)
		{
			const int32 Attendu = E.Police.ia_palier_3;
			if (E.Depuis < (Attendu - E.Police.ia_palier_1) * E.Police.apparition_intervalle_s + 1.0)
			{
				return false;
			}
			E.Ecrire(FString::Printf(TEXT("palier 3 : %d policiers IA après %.1f s (voulus %d)"), E.NbPoliciers(), E.Depuis, Attendu));
			E.Verifier(E.Etat(E.B())->GetPalier() == 3, TEXT("30 tirs : palier 3"));
			E.Verifier(E.Central()->NbAgentsDebout() == Attendu && Attendu == 4, TEXT("quatre places réellement tenues"));
			E.Verifier(E.NbPoliciers() == Attendu, FString::Printf(TEXT("Palier 3 : %d policiers IA (CSV ia_palier_3 = %d)"), E.NbPoliciers(), Attendu));
			E.Verifier(HotPointT07a::NbPersonnagesPolice(E.Monde) == Attendu, TEXT("Autant de personnages de police dans le monde"));
			return true;
		} });

	Etapes.Add({ TEXT("places libres"),
		[](FHotPointT07aEssai& E)
		{
			// 3 places, le joueur local rejoint la police : 2 places libres, les policiers IA en trop partent tout de suite
			E.Central()->DefinirPlacesPourTest(3);
			E.DefinirEquipe(E.P(), EHotPointEquipe::Police);
		},
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			E.Ecrire(FString::Printf(TEXT("places : %d humains, %d libres, %d policiers IA"), E.Central()->NbPoliciersHumains(), E.Central()->PlacesLibres(), E.NbPoliciers()));
			E.Verifier(E.Central()->NbPoliciersHumains() == 1 && E.Central()->PlacesLibres() == 2, TEXT("Un policier humain sur 3 places : 2 places libres"));
			E.Verifier(E.Central()->NbAgentsDebout() == 2, TEXT("le joueur remplace une IA au compteur"));
			E.Verifier(E.NbPoliciers() == 2, FString::Printf(TEXT("Jamais plus de policiers IA que de places libres : %d (2)"), E.NbPoliciers()));
			E.Verifier(HotPointT07a::NbPersonnagesPolice(E.Monde) == 2, TEXT("Les personnages des policiers partis ont disparu"));
			return true;
		} });

	Etapes.Add({ TEXT("places rendues"),
		[](FHotPointT07aEssai& E)
		{
			E.DefinirEquipe(E.P(), EHotPointEquipe::Bandit);
			E.Central()->DefinirPlacesPourTest(-1);
		},
		[](FHotPointT07aEssai& E)
		{
			const int32 Attendu = E.Police.ia_palier_3;
			if (E.Depuis < (Attendu - 2) * E.Police.apparition_intervalle_s + 1.0)
			{
				return false;
			}
			E.Verifier(E.NbPoliciers() == Attendu, FString::Printf(TEXT("Le policier humain parti : de nouveau %d policiers IA (%d)"), Attendu, E.NbPoliciers()));
			return true;
		} });

	Etapes.Add({ TEXT("retrait"),
		[](FHotPointT07aEssai& E) { E.Oublier(E.B()); },
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis > E.Police.retrait_s - 1.0 && E.Depuis < E.Police.retrait_s - 0.9)
			{
				E.Verifier(!E.Etat(E.B())->EstRecherche() && E.Central()->PalierMax() == 0, TEXT("Chaleur 0 : plus recherché, le central n'a plus de zone"));
				E.Verifier(E.NbPoliciers() == E.Police.ia_palier_3, TEXT("Une seconde avant le délai de retrait : les policiers sont encore là"));
			}
			if (E.Depuis < E.Police.retrait_s + 1.0)
			{
				return false;
			}
			E.Ecrire(FString::Printf(TEXT("retrait : %d policiers IA %.0f s après la fin de la chaleur"), E.NbPoliciers(), E.Depuis));
			E.Verifier(E.Central()->NbAgentsDebout() == 0, TEXT("aucun policier fantôme après retrait"));
			E.Verifier(E.NbPoliciers() == 0 && HotPointT07a::NbPersonnagesPolice(E.Monde) == 0, TEXT("Plus personne de recherché : les policiers IA sont partis après `retrait_s`"));
			E.Verifier(E.EvVu == 0, TEXT("Personne n'a été vu pendant les apparitions (ils arrivent hors de vue)"));
			return true;
		} });
}

HOTPOINT_T07A_TEST(FHotPointT07aApparitionTest, "HotPoint.T07a.Apparition", HotPointT07aConstruireApparition)

// ============================================================================================================
// 3. Repérage : la jauge, « vu », hors de vue, de loin, hors du cône, non recherché, deux policiers
// ============================================================================================================

static void HotPointT07aConstruireReperage(FHotPointT07aEssai& Essai, TArray<FHotPointT07aEtape>& Etapes)
{
	// aucune place : le central ne fait venir personne ; les policiers des essais sont posés à la main, hors quota
	Etapes.Add({ TEXT("poser"),
		[](FHotPointT07aEssai& E)
		{
			E.Central()->DefinirPlacesPourTest(0);
			E.Placer(E.P(), -4000.f, 2000.f, 0.f); // le joueur local à l'écart
			E.Bandit = E.Poser(-3000.f, 0.f, 180.f, EHotPointEquipe::Bandit);
			E.C1 = E.Central()->PoserPolicier(FVector(-3800.f, 0.f, 0.f), 0.f); // regarde vers +X : le bandit est à 8 m devant lui
		},
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis < 1.5)
			{
				return false;
			}
			if (!E.Verifier(E.B() != nullptr && E.C1.IsValid() && E.C1->GetPawn() != nullptr, TEXT("Le bandit et le policier sont posés")))
			{
				return true;
			}
			E.Verifier(E.C1->GetJauge() <= 0.f && E.C1->GetEtat() == EHotPointEtatPolicier::Arrivee && E.EvVu == 0, TEXT("Un bandit NON recherché à 8 m devant lui : rien (il n'est pas une cible)"));
			E.Verifier(E.NbPoliciers() == 0 && E.Central()->NbPoliciers(false) == 1, TEXT("Le policier posé est hors quota : non compté, pas retiré"));
			return true;
		} });

	Etapes.Add({ TEXT("de près"),
		[](FHotPointT07aEssai& E) { E.Couteau(E.B()); },
		[](FHotPointT07aEssai& E)
		{
			const float T = E.Police.TempsReperageS(8.f);
			if (E.Depuis > T * 0.5 && E.Depuis < T * 0.5 + 0.05 && !E.Mesures.Contains(TEXT("moitie")))
			{
				E.Mesures.Add(TEXT("moitie"), E.C1->GetJauge());
				E.Verifier(E.Etat(E.B())->EstRecherche(), TEXT("Un coup de couteau : recherché"));
				E.Verifier(E.C1->GetEtat() == EHotPointEtatPolicier::Reperage && E.C1->GetCible() == E.B(), TEXT("À mi-chemin : le policier repère le bandit (arrêté, le fixe)"));
				E.Verifier(FMath::Abs(E.C1->GetJauge() - 0.5f) < 0.15f, FString::Printf(TEXT("À mi-chemin, la jauge est à moitié (%.2f)"), E.C1->GetJauge()));
				E.Verifier(FMath::Abs(E.Reperage(E.B()) - E.C1->GetJauge()) < 0.05f, TEXT("La jauge est écrite dans l'état du bandit (il la voit à l'écran)"));
				E.Verifier(E.EvVu == 0, TEXT("Pas encore « vu »"));
			}
			if (E.C1->GetEtat() == EHotPointEtatPolicier::Vu && !E.Mesures.Contains(TEXT("vu")))
			{
				E.Mesures.Add(TEXT("vu"), E.Depuis);
			}
			if (E.Depuis < T + 0.5)
			{
				return false;
			}
			const double TempsVu = E.Mesures.Contains(TEXT("vu")) ? E.Mesures[TEXT("vu")] : -1.0;
			E.Ecrire(FString::Printf(TEXT("de près (8 m) : « vu » après %.2f s (CSV %.2f s), jauge %.2f, événements %d"), TempsVu, T, E.C1->GetJauge(), E.EvVu));
			E.Verifier(E.C1->GetEtat() == EHotPointEtatPolicier::Vu && E.C1->GetJauge() >= 1.f, TEXT("Jauge pleine : « vu »"));
			E.Verifier(TempsVu > 0.0 && FMath::Abs(TempsVu - T) < 0.3, FString::Printf(TEXT("De près, « vu » en environ %.0f s (%.2f)"), T, TempsVu));
			E.Verifier(E.EvVu == 1 && E.bDernierVu && E.DernierVu == E.B(), TEXT("« Vu par la police » diffusé une fois, pour le bandit, vrai"));
			E.Verifier(FMath::IsNearlyEqual(E.Reperage(E.B()), 1.f), TEXT("La jauge du bandit est à 1"));
			E.Verifier(E.Central()->NbQuiVoient(E.B()) == 1, TEXT("Le central compte un policier qui le voit"));
			return true;
		} });

	// un policier qui repère quelqu'un le suit du regard : pour sortir de sa vue, il faut s'éloigner (ou un mur, test suivant)
	Etapes.Add({ TEXT("hors de vue"),
		[](FHotPointT07aEssai& E) { E.Placer(E.B(), 8000.f, 0.f, 180.f); }, // 118 m devant : hors de portée (vue 40 m)
		[](FHotPointT07aEssai& E)
		{
			const float Baisse = E.Police.reperage_baisse_par_s;
			if (E.Depuis > 1.0 && E.Depuis < 1.05 && !E.Mesures.Contains(TEXT("baisse")))
			{
				E.Mesures.Add(TEXT("baisse"), E.C1->GetJauge());
				E.Verifier(FMath::Abs(E.C1->GetJauge() - (1.f - Baisse * 1.f)) < 0.15f, FString::Printf(TEXT("Hors de vue depuis 1 s : la jauge redescend (%.2f)"), E.C1->GetJauge()));
				E.Verifier(E.C1->GetEtat() == EHotPointEtatPolicier::Vu && E.EvVu == 1, TEXT("...mais il est encore « vu » tant qu'elle n'est pas à zéro"));
			}
			if (E.Depuis < 1.f / Baisse + 0.4)
			{
				return false;
			}
			E.Ecrire(FString::Printf(TEXT("hors de vue : jauge %.2f, état %s, événements %d"), E.C1->GetJauge(), AHotPointPolicierIA::NomEtat(E.C1->GetEtat()), E.EvVu));
			E.Verifier(E.C1->GetJauge() <= 0.f && E.C1->GetEtat() != EHotPointEtatPolicier::Vu && E.C1->GetCible() == nullptr, TEXT("Jauge à zéro : plus vu, plus de cible"));
			E.Verifier(E.EvVu == 2 && !E.bDernierVu && E.DernierVu == E.B(), TEXT("« Plus vu » diffusé"));
			E.Verifier(FMath::IsNearlyEqual(E.Reperage(E.B()), 0.f), TEXT("La jauge du bandit est retombée à 0"));
			return true;
		} });

	Etapes.Add({ TEXT("de loin"),
		[](FHotPointT07aEssai& E) { E.Placer(E.B(), -300.f, 0.f, 180.f); E.Mesures.Remove(TEXT("vu")); }, // 35 m devant
		[](FHotPointT07aEssai& E)
		{
			const float T = E.Police.TempsReperageS(35.f);
			if (E.C1->GetEtat() == EHotPointEtatPolicier::Vu && !E.Mesures.Contains(TEXT("vu")))
			{
				E.Mesures.Add(TEXT("vu"), E.Depuis);
			}
			if (E.Depuis < T + 0.6)
			{
				return false;
			}
			const double TempsVu = E.Mesures.Contains(TEXT("vu")) ? E.Mesures[TEXT("vu")] : -1.0;
			E.Ecrire(FString::Printf(TEXT("de loin (35 m) : « vu » après %.2f s (CSV %.2f s)"), TempsVu, T));
			E.Verifier(TempsVu > 0.0 && FMath::Abs(TempsVu - T) < 0.4, FString::Printf(TEXT("De loin, « vu » en environ %.1f s (%.2f) : plus lent que de près"), T, TempsVu));
			E.Verifier(E.EvVu == 3 && E.bDernierVu, TEXT("« Vu » diffusé de nouveau"));
			return true;
		} });

	Etapes.Add({ TEXT("trop loin"),
		[](FHotPointT07aEssai& E) { E.Placer(E.B(), 8000.f, 0.f, 180.f); }, // 118 m devant : hors de portée
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis < 1.f / E.Police.reperage_baisse_par_s + 0.5)
			{
				return false;
			}
			E.Verifier(E.C1->GetJauge() <= 0.f && E.EvVu == 4 && !E.bDernierVu, TEXT("Trop loin (118 m, vue 40 m) : perdu de vue"));
			return true;
		} });

	Etapes.Add({ TEXT("hors du cône"),
		[](FHotPointT07aEssai& E) { E.Placer(E.B(), -3800.f, 800.f, 180.f); }, // 8 m sur le côté (90°), puis derrière
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis > 2.0 && E.Depuis < 2.05 && !E.Mesures.Contains(TEXT("cote")))
			{
				E.Mesures.Add(TEXT("cote"), E.C1->GetJauge());
				E.Verifier(E.C1->GetJauge() <= 0.f && E.EvVu == 4, FString::Printf(TEXT("À 8 m sur le côté (90°, cône de %.0f°) : rien"), E.Police.vue_angle_deg));
				E.Placer(E.B(), -4500.f, 0.f, 0.f);
			}
			if (E.Depuis < 4.0)
			{
				return false;
			}
			E.Verifier(E.C1->GetJauge() <= 0.f && E.EvVu == 4, TEXT("À 7 m derrière : rien"));
			return true;
		} });

	Etapes.Add({ TEXT("non recherché"),
		[](FHotPointT07aEssai& E) { E.Oublier(E.B()); E.Placer(E.B(), -3000.f, 0.f, 180.f); }, // de nouveau 8 m devant, mais plus recherché
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis < 2.0)
			{
				return false;
			}
			E.Verifier(!E.Etat(E.B())->EstRecherche() && E.C1->GetJauge() <= 0.f && E.EvVu == 4, TEXT("Plus recherché, à 8 m devant : il n'est plus une cible"));
			return true;
		} });

	Etapes.Add({ TEXT("deux policiers"),
		[](FHotPointT07aEssai& E)
		{
			E.C2 = E.Central()->PoserPolicier(FVector(-3800.f, 300.f, 0.f), 0.f); // 3 m à côté du premier, regarde aussi vers +X
			E.Couteau(E.B());
		},
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis < E.Police.TempsReperageS(8.f) + 0.6)
			{
				return false;
			}
			if (!E.Verifier(E.C2.IsValid(), TEXT("Le deuxième policier est posé")))
			{
				return true;
			}
			E.Ecrire(FString::Printf(TEXT("deux policiers : états %s et %s, %d voient le bandit, événements %d (vrais %d)"), AHotPointPolicierIA::NomEtat(E.C1->GetEtat()), AHotPointPolicierIA::NomEtat(E.C2->GetEtat()), E.Central()->NbQuiVoient(E.B()), E.EvVu, E.EvVuVrai));
			E.Verifier(E.C1->GetEtat() == EHotPointEtatPolicier::Vu && E.C2->GetEtat() == EHotPointEtatPolicier::Vu, TEXT("Les deux le voient"));
			E.Verifier(E.Central()->NbQuiVoient(E.B()) == 2, TEXT("Le central compte 2"));
			E.Verifier(E.EvVu == 5 && E.EvVuVrai == 3 && E.bDernierVu, TEXT("Un seul « vu » diffusé pour les deux policiers (au premier)"));
			E.Central()->RetirerPolicier(E.C1.Get());
			return true;
		} });

	Etapes.Add({ TEXT("un des deux part"),
		nullptr,
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			E.Verifier(!E.C1.IsValid() && E.Central()->NbPoliciers(false) == 1, TEXT("Le premier policier est retiré"));
			E.Verifier(E.EvVu == 5 && E.Central()->NbQuiVoient(E.B()) == 1 && FMath::IsNearlyEqual(E.Reperage(E.B()), 1.f), TEXT("L'autre le voit toujours : pas de « plus vu », jauge à 1"));
			E.Central()->RetirerPolicier(E.C2.Get());
			return true;
		} });

	Etapes.Add({ TEXT("le dernier part"),
		nullptr,
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			E.Verifier(E.Central()->NbPoliciers(false) == 0 && HotPointT07a::NbPersonnagesPolice(E.Monde) == 0, TEXT("Plus aucun policier"));
			E.Verifier(E.EvVu == 6 && !E.bDernierVu && E.Central()->NbQuiVoient(E.B()) == 0, TEXT("Le dernier parti : « plus vu » diffusé"));
			E.Verifier(FMath::IsNearlyEqual(E.Reperage(E.B()), 0.f), TEXT("La jauge du bandit est à 0"));
			return true;
		} });
}

HOTPOINT_T07A_TEST(FHotPointT07aReperageTest, "HotPoint.T07a.Reperage", HotPointT07aConstruireReperage)

// ============================================================================================================
// 4. Un mur bloque la vue
// ============================================================================================================

static void HotPointT07aConstruireMur(FHotPointT07aEssai& Essai, TArray<FHotPointT07aEtape>& Etapes)
{
	Etapes.Add({ TEXT("poser"),
		[](FHotPointT07aEssai& E)
		{
			E.Central()->DefinirPlacesPourTest(0);
			E.Placer(E.P(), -4000.f, 2000.f, 0.f);
			E.Bandit = E.Poser(-3000.f, 0.f, 180.f, EHotPointEquipe::Bandit);
			E.Mur = E.PoserMur(-3400.f, 0.f); // entre les deux, 4 m de large, 2,5 m de haut
			E.C1 = E.Central()->PoserPolicier(FVector(-3800.f, 0.f, 0.f), 0.f);
		},
		[](FHotPointT07aEssai& E) { return E.Depuis > 1.0 && E.Verifier(E.B() && E.Mur.IsValid() && E.C1.IsValid(), TEXT("Bandit, mur et policier posés")); } });

	Etapes.Add({ TEXT("mur"),
		[](FHotPointT07aEssai& E) { E.Couteau(E.B()); },
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis < E.Police.reperage_loin_s + 0.5)
			{
				return false;
			}
			E.Ecrire(FString::Printf(TEXT("mur : jauge %.2f, état %s, événements %d"), E.C1->GetJauge(), AHotPointPolicierIA::NomEtat(E.C1->GetEtat()), E.EvVu));
			E.Verifier(E.Etat(E.B())->EstRecherche(), TEXT("Le bandit est recherché"));
			E.Verifier(E.C1->GetJauge() <= 0.f && E.C1->GetEtat() == EHotPointEtatPolicier::Arrivee && E.EvVu == 0, TEXT("Un mur entre les deux : la jauge reste à zéro, pas de « vu »"));
			E.Verifier(FMath::IsNearlyEqual(E.Reperage(E.B()), 0.f), TEXT("La jauge du bandit est à 0"));
			return true;
		} });

	Etapes.Add({ TEXT("mur retiré"),
		[](FHotPointT07aEssai& E) { if (E.Mur.IsValid()) { E.Mur->Destroy(); } },
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis < E.Police.TempsReperageS(8.f) + 0.5)
			{
				return false;
			}
			E.Ecrire(FString::Printf(TEXT("mur retiré : jauge %.2f, état %s, événements %d"), E.C1->GetJauge(), AHotPointPolicierIA::NomEtat(E.C1->GetEtat()), E.EvVu));
			E.Verifier(E.C1->GetEtat() == EHotPointEtatPolicier::Vu && E.EvVu == 1 && E.bDernierVu, TEXT("Le mur retiré : « vu » en une seconde"));
			E.Central()->RetirerPolicier(E.C1.Get());
			return true;
		} });
}

HOTPOINT_T07A_TEST(FHotPointT07aMurTest, "HotPoint.T07a.Mur", HotPointT07aConstruireMur)

// ============================================================================================================
// 5. Arrivée dans la zone, sur la vraie carte du quartier (navigation de T07n)
// ============================================================================================================

static void HotPointT07aConstruireArrivee(FHotPointT07aEssai& Essai, TArray<FHotPointT07aEtape>& Etapes)
{
	Etapes.Add({ TEXT("poser"),
		[](FHotPointT07aEssai& E)
		{
			E.Central()->DefinirPlacesPourTest(-1);
			E.Placer(E.P(), HotPointT07a::MilieuRue.X, HotPointT07a::MilieuRue.Y, 0.f);
		},
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			E.Verifier(E.bNavPrete, TEXT("La navigation de L_Quartier_Proto est prête (T07n)"));
			E.Verifier(FVector::Dist2D(E.P()->GetActorLocation(), HotPointT07a::MilieuRue) < 100.f, TEXT("Le joueur est au milieu de la rue (X = 250 m)"));
			return true;
		} });

	Etapes.Add({ TEXT("apparition"),
		[](FHotPointT07aEssai& E) { E.Tirs(E.P(), 30); }, // palier 3 : zone de 50 m autour du joueur, toutes les 10 s
		[](FHotPointT07aEssai& E)
		{
			UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(E.Monde);
			for (AHotPointPolicierIA* Policier : E.Policiers())
			{
				const APawn* Pion = Policier->GetPawn();
				if (Pion && !E.Positions.Contains(Policier->GetName()))
				{
					const FVector Ou = Pion->GetActorLocation();
					E.Positions.Add(Policier->GetName(), Ou);
					FNavLocation Loc;
					const bool bSurMaillage = Nav && Nav->ProjectPointToNavigation(Ou, Loc, FVector(100.f, 100.f, 200.f));
					const float DistanceCentre = FVector::Dist2D(Ou, Policier->GetZoneCentre()) / 100.f;
					E.Ecrire(FString::Printf(TEXT("  %s apparu à (%.0f, %.0f, z %.0f), %.0f m du centre de sa zone, sur le maillage %d"), *Policier->GetName(), Ou.X, Ou.Y, Ou.Z, DistanceCentre, bSurMaillage));
					E.Verifier(bSurMaillage, TEXT("Apparu sur le maillage de navigation"));
					E.Verifier(DistanceCentre >= E.Police.apparition_distance_min_m - 3.f && DistanceCentre <= E.Police.apparition_distance_max_m + 3.f, TEXT("...entre 60 et 150 m du centre de la zone"));
				}
			}
			const int32 Attendu = E.Police.ia_palier_3;
			if (E.NbPoliciers() < Attendu && E.Depuis < Attendu * E.Police.apparition_intervalle_s + 2.0)
			{
				return false;
			}
			E.Verifier(E.Etat(E.P())->GetPalier() == 3, TEXT("30 tirs : palier 3"));
			E.Verifier(E.NbPoliciers() == Attendu, FString::Printf(TEXT("%d policiers IA sur la carte (%d)"), Attendu, E.NbPoliciers()));
			return true;
		} });

	Etapes.Add({ TEXT("arrivée"),
		nullptr,
		[](FHotPointT07aEssai& E)
		{
			int32 Arrives = 0;
			const TArray<AHotPointPolicierIA*> Policiers = E.Policiers();
			for (AHotPointPolicierIA* Policier : Policiers)
			{
				const APawn* Pion = Policier->GetPawn();
				// arrivé : dans la zone, ou déjà en train de repérer le joueur (il l'a trouvé en chemin : c'est le but)
				const bool bRepere = Policier->GetEtat() == EHotPointEtatPolicier::Reperage || Policier->GetEtat() == EHotPointEtatPolicier::Vu;
				const bool bDedans = bRepere || (Pion && FVector::Dist2D(Pion->GetActorLocation(), Policier->GetZoneCentre()) <= Policier->GetZoneRayonCm() + E.Police.arrivee_rayon_cm);
				Arrives += bDedans ? 1 : 0;
				if (bDedans && !E.Mesures.Contains(Policier->GetName()))
				{
					E.Mesures.Add(Policier->GetName(), E.Depuis);
				}
			}
			if (Arrives < Policiers.Num() && E.Depuis < 60.0)
			{
				return false;
			}
			// une seconde de marge : le dernier arrivé change d'état à sa prochaine image, pas à celle où il franchit la limite
			if (!E.Mesures.Contains(TEXT("tous")))
			{
				E.Mesures.Add(TEXT("tous"), E.Depuis);
			}
			if (E.Depuis < E.Mesures[TEXT("tous")] + 1.0)
			{
				return false;
			}
			E.Ecrire(FString::Printf(TEXT("arrivée : %d / %d policiers dans la zone après %.0f s ; « vu » diffusé %d fois"), Arrives, Policiers.Num(), E.Depuis, E.EvVu));
			E.Verifier(Arrives == Policiers.Num() && Policiers.Num() > 0, TEXT("Tous les policiers sont entrés dans la zone de recherche (ou ont trouvé le joueur en chemin) en moins de 60 s"));
			int32 OntMarche = 0;
			for (AHotPointPolicierIA* Policier : Policiers)
			{
				const APawn* Pion = Policier->GetPawn();
				const FVector* Depart = E.Positions.Find(Policier->GetName());
				const float Parcouru = (Pion && Depart) ? FVector::Dist2D(Pion->GetActorLocation(), *Depart) / 100.f : 0.f;
				const double Quand = E.Mesures.Contains(Policier->GetName()) ? E.Mesures[Policier->GetName()] : -1.0;
				E.Ecrire(FString::Printf(TEXT("  %s : %.0f m parcourus, dans la zone après %.1f s, état %s, jauge %.2f"), *Policier->GetName(), Parcouru, Quand, AHotPointPolicierIA::NomEtat(Policier->GetEtat()), Policier->GetJauge()));
				OntMarche += Parcouru >= 10.f ? 1 : 0;
				E.Verifier(Policier->ADejaMarche() && Policier->GetEtat() != EHotPointEtatPolicier::Arrivee, FString::Printf(TEXT("%s a trouvé un chemin sur le maillage et n'est plus en « Arrivée »"), *Policier->GetName()));
				E.Positions.Add(Policier->GetName(), Pion ? Pion->GetActorLocation() : FVector::ZeroVector);
			}
			E.Verifier(OntMarche * 2 >= Policiers.Num(), FString::Printf(TEXT("La plupart ont marché 10 m ou plus (%d / %d ; les autres ont pu repérer le joueur dès le départ)"), OntMarche, Policiers.Num()));
			return true;
		} });

	Etapes.Add({ TEXT("parcourt la zone"),
		nullptr,
		[](FHotPointT07aEssai& E)
		{
			if (E.Depuis < 12.0)
			{
				return false;
			}
			int32 EnRecherche = 0;
			int32 Bouges = 0;
			for (AHotPointPolicierIA* Policier : E.Policiers())
			{
				const APawn* Pion = Policier->GetPawn();
				const FVector* Avant = E.Positions.Find(Policier->GetName());
				const bool bRecherche = Policier->GetEtat() == EHotPointEtatPolicier::Recherche;
				const float Bouge = (Pion && Avant) ? FVector::Dist2D(Pion->GetActorLocation(), *Avant) / 100.f : 0.f;
				EnRecherche += bRecherche ? 1 : 0;
				Bouges += (bRecherche && Bouge >= 3.f) ? 1 : 0;
				E.Ecrire(FString::Printf(TEXT("  %s : état %s, a bougé de %.0f m en 12 s"), *Policier->GetName(), AHotPointPolicierIA::NomEtat(Policier->GetEtat()), Bouge));
			}
			E.Ecrire(FString::Printf(TEXT("parcours : %d en recherche, %d ont bougé dans la zone, « vu » diffusé %d fois"), EnRecherche, Bouges, E.EvVu));
			E.Verifier(EnRecherche == 0 || Bouges > 0, TEXT("Les policiers en recherche parcourent la zone (ceux qui repèrent le joueur restent face à lui)"));
			E.Central()->RetirerTous();
			return true;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07aArriveeTest, "HotPoint.T07a.Arrivee", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT07aArriveeTest::RunTest(const FString& Parameters)
{
	// la vraie carte du quartier, avec le mode de jeu du prototype ; remis après, sans enregistrer
	if (!TestTrue(FString::Printf(TEXT("Ouverture de la carte %s dans l'éditeur"), HotPointT07a::CarteQuartier), FEditorFileUtils::LoadMap(HotPointT07a::CarteQuartier, false, false)))
	{
		return false;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!TestNotNull(TEXT("Réglages de la carte ouverte"), ReglagesCarte))
	{
		return false;
	}
	const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
	ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT07aTempsFixe());
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT07aCommande(this, HotPointT07aConstruireArrivee, true));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT07aTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT07aRemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ============================================================================================================
// 6. Réseau : hôte + invité dans un seul programme ; le serveur décide, le client ne triche pas
// ============================================================================================================

class FHotPointT07aReseau : public IAutomationLatentCommand
{
public:
	explicit FHotPointT07aReseau(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual ~FHotPointT07aReseau() override
	{
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnVuParPolice.Remove(HVu);
		}
	}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		switch (Phase)
		{
		case EPhase::Attente: return Preparer(Maintenant);
		case EPhase::Chaleur: return Chaleur(Maintenant);
		case EPhase::Reperage: return Reperage(Maintenant);
		case EPhase::Triche: return Triche(Maintenant);
		case EPhase::Fin:
		default: return true;
		}
	}

private:
	enum class EPhase : uint8 { Attente, Chaleur, Reperage, Triche, Fin };

	bool Echouer(const FString& Message)
	{
		Test->AddError(Message);
		Phase = EPhase::Fin;
		return true;
	}

	bool Verifier(bool bCondition, const FString& Message) const
	{
		Test->TestTrue(Message, bCondition);
		return bCondition;
	}

	void Passer(EPhase Nouvelle, double Maintenant)
	{
		Phase = Nouvelle;
		DebutPhase = Maintenant;
		SousEtape = 0;
	}

	bool Tous() const { return Hs.IsValid() && Cs.IsValid() && Cc.IsValid() && Hc.IsValid() && MondeH.IsValid() && MondeI.IsValid(); }

	bool Preparer(double Maintenant)
	{
		if (Maintenant - DebutReel > 120.0)
		{
			return Echouer(TEXT("La partie à 2 joueurs n'est pas prête après 120 s"));
		}
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType != EWorldType::PIE || !W)
			{
				continue;
			}
			if (W->GetNetMode() == NM_ListenServer)
			{
				MondeH = W;
			}
			else if (W->GetNetMode() == NM_Client)
			{
				MondeI = W;
			}
		}
		UWorld* MH = MondeH.Get();
		UWorld* MI = MondeI.Get();
		if (!MH || !MI)
		{
			return false;
		}
		for (FConstPlayerControllerIterator It = MH->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			AHotPointPersonnage* Pion = PC ? Cast<AHotPointPersonnage>(PC->GetPawn()) : nullptr;
			if (!Pion)
			{
				continue;
			}
			if (PC->IsLocalController())
			{
				Hs = Pion;
			}
			else
			{
				Cs = Pion;
			}
		}
		APlayerController* PCInvite = MI->GetFirstPlayerController();
		AHotPointPersonnage* PionInvite = PCInvite ? Cast<AHotPointPersonnage>(PCInvite->GetPawn()) : nullptr;
		if (PionInvite)
		{
			Cc = PionInvite;
			for (TActorIterator<AHotPointPersonnage> It(MI); It; ++It)
			{
				if (*It != PionInvite && It->GetPlayerState() != nullptr)
				{
					Hc = *It;
				}
			}
		}
		if (!Tous() || !Cc->GetPlayerState() || !UHotPointPolice::Get(MH) || !UHotPointPolice::Get(MI))
		{
			return false;
		}
		if (!HotPointTableJoueur::Trouver(Ligne) || !HotPointTablesJeu::TrouverPolice(Police))
		{
			return Echouer(TEXT("Lignes JOUEUR ou POLICE introuvables"));
		}
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(MH))
		{
			Canal_ = Canal;
			HVu = Canal->OnVuParPolice.AddLambda([this](AActor* Joueur, bool bVu) { ++NbVu; bVuInvite = Joueur == Cs.Get(); bDernierVu = bVu; });
		}
		// les deux face à face sur la rue, immobiles (comme T05a) ; l'invité regarde vers -X
		const float Z = Ligne.demi_hauteur_capsule_cm + 3.f;
		Hs->SetActorLocationAndRotation(FVector(HotPointT07a::XReseau, HotPointT07a::YReseau, Z), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
		Cs->SetActorLocationAndRotation(FVector(HotPointT07a::XReseau + 300.f, HotPointT07a::YReseau, Z), FRotator(0.f, 180.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		HotPointT07a::Ecrire(FString::Printf(TEXT("réseau : partie prête après %.1f s (hôte %s, invité %s)"), Maintenant - DebutReel, *Hs->GetName(), *Cs->GetName()));
		Passer(EPhase::Chaleur, Maintenant);
		return false;
	}

	/** L'invité devient recherché au palier 2 (sur le serveur) : les policiers IA apparaissent sur le serveur, puis chez l'invité ; aucun contrôleur chez lui */
	bool Chaleur(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant la chaleur"));
		}
		UWorld* MH = MondeH.Get();
		UWorld* MI = MondeI.Get();
		UHotPointPolice* PoliceH = UHotPointPolice::Get(MH);
		const int32 Attendu = Police.ia_palier_2;
		switch (SousEtape)
		{
		case 0:
		{
			UHotPointEvenements* Canal = UHotPointEvenements::Get(MH);
			for (int32 I = 0; I < 13; ++I) // 26 de chaleur : palier 2
			{
				FHotPointCrime Crime;
				Crime.Type = EHotPointTypeCrime::Tir;
				Crime.Auteur = Cs.Get();
				Crime.Lieu = Cs->GetActorLocation();
				Crime.Acte = TEXT("TIR_PISTOLET");
				Canal->DiffuserCrime(Crime);
			}
			const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Cs.Get());
			Verifier(Etat && Etat->GetPalier() == 2 && Etat->EstRecherche(), TEXT("L'invité est recherché au palier 2 sur le serveur"));
			SousEtape = 1;
			return false;
		}
		case 1: // les policiers arrivent sur le serveur
			if (PoliceH->NbPoliciers() < Attendu)
			{
				if (Maintenant - DebutPhase > Attendu * Police.apparition_intervalle_s + 4.0)
				{
					return Echouer(FString::Printf(TEXT("Seulement %d policiers IA sur le serveur après %.0f s (attendus %d)"), PoliceH->NbPoliciers(), Maintenant - DebutPhase, Attendu));
				}
				return false;
			}
			HotPointT07a::Ecrire(FString::Printf(TEXT("réseau : %d policiers IA sur le serveur après %.1f s"), PoliceH->NbPoliciers(), Maintenant - DebutPhase));
			Verifier(PoliceH->NbPoliciers() == Attendu && HotPointT07a::NbPersonnagesPolice(MH) == Attendu, FString::Printf(TEXT("Palier 2 : %d policiers IA sur le serveur"), Attendu));
			{
				// Unreal ne réplique un personnage qu'à moins de 150 m du joueur : on les rapproche (derrière l'invité, tournés ailleurs) avant de compter chez lui
				int32 I = 0;
				for (AHotPointPolicierIA* Agent : PoliceH->GetPoliciers())
				{
					if (APawn* Pion = Agent->GetPawn())
					{
						Agent->StopMovement();
						Pion->SetActorLocationAndRotation(Cs->GetActorLocation() + FVector(1500.f + 300.f * I, 0.f, 0.f), FRotator(0.f, 0.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
						++I;
					}
				}
			}
			Arrivee = Maintenant;
			VuServeur = Maintenant;
			SousEtape = 2;
			return false;
		case 2: // ...et chez l'invité, sans contrôleur
		{
			const int32 ChezInvite = HotPointT07a::NbPersonnagesPolice(MI);
			if (ChezInvite < Attendu)
			{
				if (Maintenant - Arrivee > 8.0)
				{
					return Echouer(FString::Printf(TEXT("L'invité ne voit que %d personnages de police après 8 s (attendus %d)"), ChezInvite, Attendu));
				}
				return false;
			}
			int32 ControleursChezInvite = 0;
			for (TActorIterator<AHotPointPolicierIA> It(MI); It; ++It)
			{
				++ControleursChezInvite;
			}
			HotPointT07a::Ecrire(FString::Printf(TEXT("réseau : l'invité voit %d personnages de police (%d contrôleurs IA chez lui) après %.1f s"), ChezInvite, ControleursChezInvite, Maintenant - Arrivee));
			Verifier(ChezInvite == Attendu, TEXT("L'invité voit les policiers IA (personnages répliqués, état Police et « bot »)"));
			Verifier(ControleursChezInvite == 0 && UHotPointPolice::Get(MI)->NbPoliciers(false) == 0, TEXT("Aucun contrôleur IA ni policier compté chez l'invité : le serveur seul les pilote"));
			Passer(EPhase::Reperage, Maintenant);
			return false;
		}
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/** Un policier est placé devant l'invité (serveur) : « vu » sur le serveur, jauge de l'invité reçue chez lui */
	bool Reperage(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant le repérage"));
		}
		UHotPointPolice* PoliceH = UHotPointPolice::Get(MondeH.Get());
		const TArray<AHotPointPolicierIA*> Policiers = PoliceH->GetPoliciers();
		switch (SousEtape)
		{
		case 0:
		{
			if (Policiers.Num() == 0 || !Policiers[0]->GetPawn())
			{
				return Echouer(TEXT("Aucun policier à placer"));
			}
			Policier = Policiers[0];
			APawn* Pion = Policier->GetPawn();
			// 6 m devant l'invité (qui regarde vers -X), tourné vers lui
			const FVector Ou = Cs->GetActorLocation() + FVector(-600.f, 0.f, 0.f);
			Pion->SetActorLocationAndRotation(Ou, FRotator(0.f, 0.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			Policier->StopMovement();
			SousEtape = 1;
			return false;
		}
		case 1: // vu sur le serveur
			if (!Policier.IsValid() || Policier->GetEtat() != EHotPointEtatPolicier::Vu)
			{
				if (Maintenant - DebutPhase > Police.reperage_pres_s + 4.0)
				{
					return Echouer(FString::Printf(TEXT("Le policier placé à 6 m n'a pas vu l'invité après %.0f s (état %s, jauge %.2f)"), Maintenant - DebutPhase, Policier.IsValid() ? AHotPointPolicierIA::NomEtat(Policier->GetEtat()) : TEXT("?"), Policier.IsValid() ? Policier->GetJauge() : -1.f));
				}
				return false;
			}
			HotPointT07a::Ecrire(FString::Printf(TEXT("réseau : l'invité est vu sur le serveur après %.1f s (%d événements « vu »)"), Maintenant - DebutPhase, NbVu));
			Verifier(NbVu >= 1 && bVuInvite && bDernierVu && PoliceH->NbQuiVoient(Cs.Get()) >= 1, TEXT("« Vu par la police » diffusé sur le serveur, pour l'invité"));
			Verifier(FMath::IsNearlyEqual(AHotPointEtatJoueur::De(Cs.Get())->GetReperage(), 1.f), TEXT("La jauge de l'invité est à 1 sur le serveur"));
			Verifier(FMath::IsNearlyEqual(AHotPointEtatJoueur::De(Hs.Get())->GetReperage(), 0.f), TEXT("Celle de l'hôte (non recherché) reste à 0"));
			VuServeur = Maintenant;
			SousEtape = 2;
			return false;
		case 2: // ...et chez l'invité
		{
			const AHotPointEtatJoueur* EtatInvite = Cc->GetPlayerState<AHotPointEtatJoueur>();
			if (!EtatInvite || EtatInvite->GetReperage() < 0.99f)
			{
				if (Maintenant - DebutPhase > Police.reperage_pres_s + 8.0)
				{
					return Echouer(FString::Printf(TEXT("La jauge de repérage n'arrive pas chez l'invité (%.2f)"), EtatInvite ? EtatInvite->GetReperage() : -1.f));
				}
				return false;
			}
			// Après le déplacement du policier, la jauge peut déjà être pleine
			// alors que la nouvelle direction est encore en transit (100 ms, 1 %).
			const AHotPointEtatJoueur* Source = AHotPointEtatJoueur::De(Cs.Get());
			if (Source && FVector::Dist(Source->GetSourceReperage(), EtatInvite->GetSourceReperage()) >= 400.f
				&& Maintenant - VuServeur < 1.0) return false;
			HotPointT07a::Ecrire(FString::Printf(TEXT("réseau : la jauge de repérage est à %.2f chez l'invité après %.1f s"), EtatInvite->GetReperage(), Maintenant - DebutPhase));
			Verifier(true, TEXT("L'invité reçoit sa jauge de repérage (1 : vu)"));
			// 03.5 : il sait aussi d'où on le repère : sur le serveur, la place d'un policier IA (celui qui le repère le plus ; ils bougent,
			// d'où 3 m de marge) ; chez lui, la même place que sur le serveur (envoyée dès que le policier a bougé de plus de 3 m)
			const AHotPointEtatJoueur* EtatServeur = AHotPointEtatJoueur::De(Cs.Get());
			float PlusPres = TNumericLimits<float>::Max();
			for (const AHotPointPolicierIA* Agent : PoliceH->GetPoliciers())
			{
				if (Agent && Agent->GetPawn() && EtatServeur)
				{
					PlusPres = FMath::Min(PlusPres, static_cast<float>(FVector::Dist(EtatServeur->GetSourceReperage(), Agent->GetPawn()->GetActorLocation())));
				}
			}
			Verifier(PlusPres < 300.f, FString::Printf(TEXT("Le serveur repère l'invité depuis la place d'un policier IA (%.0f cm)"), PlusPres));
			const float Ecart = EtatServeur ? static_cast<float>(FVector::Dist(EtatServeur->GetSourceReperage(), EtatInvite->GetSourceReperage())) : -1.f;
			Verifier(Ecart >= 0.f && Ecart < 400.f, FString::Printf(TEXT("L'invité reçoit d'où il est repéré (%.0f cm de la place sur le serveur)"), Ecart));
			// il a tiré (TIR_PISTOLET, plus haut) : « armé » sur le serveur, et donc chez lui
			Verifier(PoliceH->EstArme(Cs.Get()) && EtatInvite->EstArme(), TEXT("L'invité qui a tiré est « armé » sur le serveur et chez lui"));
			PoliceH->DefinirArmePourTest(Cs.Get(), false);
			SousEtape = 3;
			return false;
		}
		case 3: // 03.5 : la posture décidée par le serveur (ici : retombée à « à interpeller ») arrive chez l'invité
		{
			const AHotPointEtatJoueur* EtatInvite = Cc->GetPlayerState<AHotPointEtatJoueur>();
			if (!EtatInvite || EtatInvite->EstArme())
			{
				if (Maintenant - DebutPhase > Police.reperage_pres_s + 14.0)
				{
					return Echouer(TEXT("La posture « à interpeller » n'arrive pas chez l'invité"));
				}
				return false;
			}
			HotPointT07a::Ecrire(FString::Printf(TEXT("réseau : posture « à interpeller » reçue chez l'invité après %.1f s"), Maintenant - DebutPhase));
			Verifier(true, TEXT("L'invité reçoit le changement de sa posture"));
			PoliceH->DefinirArmePourTest(Cs.Get(), true); // remis comme avant pour la suite de l'essai
			Passer(EPhase::Triche, Maintenant);
			return false;
		}
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/** Chez l'invité : poser un policier, changer les places, faire avancer le central, écrire sa jauge : rien n'a d'effet */
	bool Triche(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant la triche"));
		}
		UHotPointPolice* PoliceH = UHotPointPolice::Get(MondeH.Get());
		UHotPointPolice* PoliceI = UHotPointPolice::Get(MondeI.Get());
		switch (SousEtape)
		{
		case 0:
		{
			AHotPointPolicierIA* Pose = PoliceI->PoserPolicier(Cc->GetActorLocation() + FVector(0.f, 500.f, 0.f), 0.f);
			PoliceI->DefinirPlacesPourTest(0);
			PoliceI->Avancer(5.f);
			if (AHotPointEtatJoueur* EtatInvite = Cc->GetPlayerState<AHotPointEtatJoueur>())
			{
				EtatInvite->ServeurDefinirReperage(0.f);
				EtatInvite->ServeurDefinirRecherche(false);
			}
			Verifier(Pose == nullptr, TEXT("Chez l'invité, poser un policier ne fait rien"));
			TricheA = Maintenant;
			SousEtape = 1;
			return false;
		}
		case 1:
			if (Maintenant - TricheA < 1.0)
			{
				return false;
			}
			HotPointT07a::Ecrire(FString::Printf(TEXT("réseau : après la triche, %d policiers IA sur le serveur, %d personnages de police chez l'invité, jauge de l'invité %.2f"), PoliceH->NbPoliciers(), HotPointT07a::NbPersonnagesPolice(MondeI.Get()), Cc->GetPlayerState<AHotPointEtatJoueur>()->GetReperage()));
			Verifier(PoliceH->NbPoliciers() == Police.ia_palier_2, TEXT("Le serveur a toujours ses policiers IA"));
			Verifier(HotPointT07a::NbPersonnagesPolice(MondeI.Get()) == Police.ia_palier_2, TEXT("L'invité voit toujours les mêmes policiers, pas un de plus"));
			Verifier(FMath::IsNearlyEqual(Cc->GetPlayerState<AHotPointEtatJoueur>()->GetReperage(), 1.f) && Cc->GetPlayerState<AHotPointEtatJoueur>()->EstRecherche(), TEXT("La jauge et le statut écrits chez l'invité n'ont pas bougé (seul le serveur écrit)"));
			Verifier(AHotPointEtatJoueur::De(Cs.Get())->EstRecherche() && FMath::IsNearlyEqual(AHotPointEtatJoueur::De(Cs.Get())->GetReperage(), 1.f), TEXT("...ni sur le serveur"));
			PoliceH->RetirerTous();
			Phase = EPhase::Fin;
			return true;
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	FAutomationTestBase* Test;
	EPhase Phase = EPhase::Attente;
	int32 SousEtape = 0;
	double DebutReel = FPlatformTime::Seconds();
	double DebutPhase = 0.0;
	double Arrivee = 0.0;
	double VuServeur = 0.0;
	double TricheA = 0.0;
	int32 NbVu = 0;
	bool bVuInvite = false;
	bool bDernierVu = false;
	FHotPointLigneJoueur Ligne;
	FHotPointLignePolice Police;
	TWeakObjectPtr<UWorld> MondeH;
	TWeakObjectPtr<UWorld> MondeI;
	TWeakObjectPtr<AHotPointPersonnage> Hs; // l'hôte, sur le serveur
	TWeakObjectPtr<AHotPointPersonnage> Cs; // l'invité, copie serveur
	TWeakObjectPtr<AHotPointPersonnage> Cc; // l'invité, chez lui
	TWeakObjectPtr<AHotPointPersonnage> Hc; // l'hôte, vu par l'invité
	TWeakObjectPtr<AHotPointPolicierIA> Policier;
	TWeakObjectPtr<UHotPointEvenements> Canal_;
	FDelegateHandle HVu;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT07aReseauTest, "HotPoint.T07a.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT07aReseauTest::RunTest(const FString& Parameters)
{
	if (!TestTrue(FString::Printf(TEXT("Ouverture de la carte %s dans l'éditeur"), HotPointT07a::CarteQuartier), FEditorFileUtils::LoadMap(HotPointT07a::CarteQuartier, false, false)))
	{
		return false;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!TestNotNull(TEXT("Réglages de la carte ouverte"), ReglagesCarte))
	{
		return false;
	}
	const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
	ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();

	// hôte (serveur d'écoute) + 1 invité dans le même éditeur, émulation réseau chez l'invité : 50 ms par sens, 1 % de pertes (comme T02 et T05a)
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(PIE_ListenServer);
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
	Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT07aTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT07aReseau(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT07aTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT07aRemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ============================================================================================================
// Outil d'atelier : la table livrée de Police.csv (/Game/Donnees/DT_Police), créée si elle manque, puis remplie
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilTablePolice, "Atelier.CreerTablePolice", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointOutilTablePolice::RunTest(const FString& Parameters)
{
	FHotPointTableCsv& Csv = HotPointTablesJeu::Police();
	const FString Chemin = Csv.CheminTable();
	const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
	const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));

	UDataTable* Table = LoadObject<UDataTable>(nullptr, *Chemin);
	if (!Table)
	{
		IAssetTools& Outils = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
		UDataTableFactory* Fabrique = NewObject<UDataTableFactory>();
		Fabrique->Struct = FHotPointLignePolice::StaticStruct();
		Table = Cast<UDataTable>(Outils.CreateAsset(NomAsset, Dossier, UDataTable::StaticClass(), Fabrique));
	}
	if (!TestNotNull(FString::Printf(TEXT("%s existe"), *NomAsset), Table))
	{
		return false;
	}
	FString Erreur;
	if (!TestTrue(FString::Printf(TEXT("%s remplie d'après %s et enregistrée (%s)"), *NomAsset, *Csv.CheminCsv(), *Erreur), Csv.MettreAJourTableLivree(Erreur)))
	{
		AddError(Erreur);
		return false;
	}
	HotPointT07a::Ecrire(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	return true;
}

#endif
