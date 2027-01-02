// Tests automatiques de la tâche T08a (fiche TASKS/T08a-arrestation.md). Lot 1 : l'endurance et la course décidée par le serveur.
//   HotPoint.T08a.Tables             : Data/Arrestation.csv se lit ; ses 3 versions ont les chiffres de la fiche (A1 à A16)
//   HotPoint.T08a.EnduranceCalcul    : le calcul seul (HotPointEndurance), sans partie : 25 s de course, reprise au-dessus de 4,
//                                      pause d'1 s puis 3 par seconde, saut à 2, réserve réduite (35 = 17,5 s)
//   HotPoint.T08a.Endurance          : dans une partie solo (60 images par seconde fixes) : le personnage court 25 s puis marche, reprend
//                                      au-dessus de 4, recharge après 1 s, Maj tenue sans bouger ne coûte rien, un saut retire 2, la réserve
//                                      remonte à terre, objet lourd (ni course ni saut, marche × 0,75), mitrailleuse (× 0,70)
//   HotPoint.T08a.EnduranceReseau    : hôte + invité (50 ms par sens, 1 % de pertes) : l'invité court, et le SERVEUR le fait courir (le défaut
//                                      d'avant T08a : le serveur le faisait marcher) ; à vide, il marche ; réserves d'accord ; corrections comptées
//   HotPoint.T08a.EnduranceTricheur  : le serveur vide la réserve de l'invité qui croit la sienne pleine et court : le serveur le fait marcher,
//                                      lui renvoie sa réserve, et l'écrit au journal
//   Lot 2 (partie solo ; le policier est le joueur local, le bandit un personnage posé) :
//   HotPoint.T08a.Plaquage           : 1,4 m plaqué 5 s, immobile, le policier reste debout ; puis protégé 5 s ; 1,6 m, non recherché,
//                                      policier, deux policiers : refusés ; un client qui demande quand même : refusé et compté
//   HotPoint.T08a.Menottes           : E maintenu 4 s : arrestation ; relâcher, coup reçu, s'éloigner, bandit relevé : annulé ; à terre :
//                                      menotté, et l'on peut recommencer tout de suite ; non recherché : impossible
//   HotPoint.T08a.Arrestation        : l'arrestation diffusée une seule fois, le bandit menotté sur place 2 min 30 (intouchable), il succombe, puis à une planque
//   HotPoint.T08a.Reapparition       : planque sans policier à 50 m, la plus éloignée sinon ; le joueur réapparaît (nouveau personnage)
//   HotPoint.T08a.Deconnexion        : plaqué ou à terre près d'un policier qui part : arrêté ; à terre sans policier, ou en fuite : non
//   HotPoint.T08a.ArrestationReseau  : hôte = bandit qui fuit en marchant, invité = policier qui le rattrape en courant : il voit « Plaquer », le
//                                      serveur l'accepte grâce à la position rejouée ; puis l'invité menotte (10 demandes = une seule
//                                      action, 4 s comptées par le serveur) ; l'arrestation une fois ; l'hôte réapparaît à la planque ;
//                                      un client ne change pas la version
//   HotPoint.T08a.Versions           : DUR : plaquage à 2 m, réserve du bandit 35 ; refus d'une version inconnue
//   A20 (07/11) :
//   HotPoint.T08a.Deplacements       : accroupi 1,8 m/s et couché 0,9 m/s (Maj sans effet), capsule de 60 cm ; une boîte de 1,5 m : grimpée en
//                                      1,2 s, 2 d'endurance, pas de plaquage pendant l'escalade ; une boîte de 3 m : un saut ; accroupi : plaqué
//   HotPoint.T08a.DeplacementsReseau : l'invité s'accroupit, rampe et grimpe une boîte de 1,5 m : le serveur fait pareil (vitesses, mode,
//                                      hauteur atteinte) ; corrections comptées
//   Atelier.CreerTableArrestation    : fabrique /Game/Donnees/DT_Arrestation d'après Data/Arrestation.csv (Unreal fermé)
//   S5 blessés-menottes (11/11 ; fiche T08a, partie « S5 ») :
//   HotPoint.T08a.Blesses             : chute sur le dos (touché de face) ou le ventre (de dos), à terre, ramper à terre (vitesses, directions
//                                       interdites, cadence du geste), pas de saut, vue basse, tenu = immobile, se relever (2 s, immobile),
//                                       relever un allié (5 s, Revive_Normal), dose (2 s, Revive_Injection), coup reçu = annulé, soins couchés
//                                       (SelfHeal2 au repos, jamais de relève seul), policier IA qui ne rampe pas, civil touché,
//                                       relevé, tué (poupée de chiffon) ; les 21 gestes se chargent
//   HotPoint.T08a.Liberation          : « E — Libérer (5 s) » pour un voleur à 2 m (pas un policier, pas de loin), lâcher ou être touché :
//                                       rien, libéré (50, protégé 10 s, toujours recherché), arrêté par les militaires : pas de libération
//   HotPoint.T08a.Succombe            : le joueur menotté (vue à la troisième personne, compte à rebours), succombe (confirmation, poupée),
//                                       suit un allié (Espace), retourne au QG (E) : nouveau personnage à la planque, le corps reste 60 s
//   HotPoint.T08a.BlessesReseau       : invité touché de face : sur le dos des deux côtés, ramper prédit et refait par le serveur, relevé par
//                                       l'hôte (tenu : il ne rampe plus ; mains occupées vues chez l'invité), se relever, marcher ; corrections
//   HotPoint.T08a.BlessesServeurDedie : la même chose sur un serveur dédié (aucun geste joué sur le serveur, ramper sur le ventre)
//   HotPoint.T133.CelluleReseau       : l'hôte menotté part en cellule ; l'invité (complice) voit la cage et le détenu, force la grille (8 s
//                                       comptées par le serveur ; demande de loin refusée) ; chez lui, grille ouverte et hôte libre (T133)
//   HotPoint.T08a.LiberationReseau    : l'invité libère l'hôte menotté (5 s comptées par le serveur) ; une libération demandée à 5 m : refusée
//   HotPoint.T08a.Rattrapage          : l'invité loin (hors de portée du réseau) quand l'hôte est menotté ; il revient : même compte à rebours,
//                                       à genoux
//   HotPoint.T08a.BlessesCharge14     : 14 personnages (à terre, menottés, morts, qui relèvent) : coût par image
//   HotPoint.T08a.Photos              : photos des gestes en jeu (éditeur avec écran, HOTPOINT_CAPTURES)
// Les CIBLES viennent du CSV et de la fiche ; seules les tolérances sont des constantes ici.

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
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "Factories/DataTableFactory.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Weapons/HotPointSante.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointCellule.h"
#include "Prison/HotPointBlessure.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Prison/HotPointEndurance.h"
#include "Prison/HotPointMouvement.h"
#include "Prison/HotPointPrison.h"
#include "Prison/HotPointTableArrestation.h"
#include "Prison/HotPointSoins.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacs.h"
#include "Sac/HotPointSacContenu.h"
#include "Police/HotPointForces.h"

namespace HotPointT08a
{
	static constexpr double PasDeTemps = 1.0 / 60.0;
	static constexpr float DureeMaxEtapeS = 45.f;
	static constexpr int32 ImagesParSeconde = 60;

	/** Tolérance sur une vitesse mesurée (part de la cible) */
	static constexpr float ToleranceVitesse = 0.05f;

	/** Le banc solo : un sol de 400 m sur 400 m ; on part de X = -180 m vers +X (25 s de course = 150 m) */
	static constexpr float XDepart = -18000.f;

	// Le banc réseau se joue sur la vraie carte du quartier, comme T05a (une carte non enregistrée ne sait pas nommer le sol en réseau)
	static const TCHAR* CarteQuartier = TEXT("/Game/Maps/L_Quartier_Proto");
	/** Ce que l'essai a vu de la saisie et du transfert au QG (branchements de la session sacs, remplacés le temps de l'essai) */
	struct FSaisieVue
	{
		int32 Appels = 0;
		float Part = 0.f;
		TWeakObjectPtr<AActor> Bandit;
		int32 Transferts = 0;
		TWeakObjectPtr<AActor> Ancien;
		TWeakObjectPtr<AActor> Nouveau;
		int32 ValeurDiffusee = -1;
	};
	static FSaisieVue Saisie;

	static constexpr float XReseau = 9000.f;
	static constexpr float YReseau = 250.f;

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T08a %s"), *Texte);
	}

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
		Sol->SetActorScale3D(FVector(400.f, 400.f, 1.f)); // le cube fait 1 m : 400 m de côté
		Sol->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));

		Monde->SpawnActor<APlayerStart>(FVector(XDepart, 0.f, 120.f), FRotator::ZeroRotator);
		return true;
	}

	/** La ligne de la version par défaut (MOYEN) */
	static bool LigneMoyenne(FHotPointLigneArrestation& Ligne)
	{
		return HotPointTableArrestation::Trouver(HotPointTableArrestation::VersionParDefaut(), Ligne);
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT08aTempsFixe);
bool FHotPointT08aTempsFixe::Update()
{
	FApp::SetUseFixedTimeStep(true);
	FApp::SetFixedDeltaTime(HotPointT08a::PasDeTemps);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT08aTempsReel);
bool FHotPointT08aTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(HotPointT08a::ImagesParSeconde);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT08aTempsLibre);
bool FHotPointT08aTempsLibre::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

// ============================================================================================================
// 1. La table : Data/Arrestation.csv
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aTablesTest, "HotPoint.T08a.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aTablesTest::RunTest(const FString& Parameters)
{
	FHotPointLigneArrestation F, M, D;
	const bool bF = TestTrue(TEXT("Arrestation.csv : ligne FACILE"), HotPointTableArrestation::Trouver(TEXT("FACILE"), F));
	const bool bM = TestTrue(TEXT("Arrestation.csv : ligne MOYEN"), HotPointTableArrestation::Trouver(TEXT("MOYEN"), M));
	const bool bD = TestTrue(TEXT("Arrestation.csv : ligne DUR"), HotPointTableArrestation::Trouver(TEXT("DUR"), D));
	if (!bF || !bM || !bD)
	{
		return false;
	}
	TestTrue(TEXT("Version par défaut : MOYEN"), HotPointTableArrestation::VersionParDefaut() == FName(TEXT("MOYEN")));

	// A1, A16 : les réserves (Payday 2 : 50 ; réduite × 0,70 = 35)
	TestTrue(TEXT("MOYEN : 50 pour le bandit et le policier"), FMath::IsNearlyEqual(M.endurance_reserve_bandit, 50.f) && FMath::IsNearlyEqual(M.endurance_reserve_police, 50.f));
	TestTrue(TEXT("FACILE : bandit 50, policier 35"), FMath::IsNearlyEqual(F.endurance_reserve_bandit, 50.f) && FMath::IsNearlyEqual(F.endurance_reserve_police, 35.f));
	TestTrue(TEXT("DUR : bandit 35, policier 50"), FMath::IsNearlyEqual(D.endurance_reserve_bandit, 35.f) && FMath::IsNearlyEqual(D.endurance_reserve_police, 50.f));

	// A1, A2 : les mêmes vitesses de baisse et de recharge dans les 3 versions
	for (const FHotPointLigneArrestation* L : { &F, &M, &D })
	{
		TestTrue(TEXT("Endurance : −2/s, +3/s après 1 s, reprise 4, saut 2, écart toléré 1"),
			FMath::IsNearlyEqual(L->endurance_baisse_par_s, 2.f) && FMath::IsNearlyEqual(L->endurance_recharge_par_s, 3.f) && FMath::IsNearlyEqual(L->endurance_pause_s, 1.f)
			&& FMath::IsNearlyEqual(L->endurance_reprise, 4.f) && FMath::IsNearlyEqual(L->endurance_saut, 2.f) && FMath::IsNearlyEqual(L->endurance_ecart, 1.f));
		TestTrue(TEXT("Communs : 10 s d'abri, 50 m sans policier, rencontre après 90 s, résumé toutes les 600 s"),
			FMath::IsNearlyEqual(L->abri_s, 10.f) && FMath::IsNearlyEqual(L->reapparition_sans_police_m, 50.f)
			&& FMath::IsNearlyEqual(L->rencontre_apres_s, 90.f) && FMath::IsNearlyEqual(L->resume_toutes_s, 600.f));
		// L1 à L6 (GAME_DESIGN §9) : libérer à 2 m, relevé à 50, 10 s sans plaquage ; corps 60 s ; dose 2 s (§6)
		TestTrue(TEXT("Libération à 2 m, santé 50, 10 s sans plaquage ; corps 60 s ; dose de relevage 2 s"),
			FMath::IsNearlyEqual(L->liberation_portee_m, 2.f) && FMath::IsNearlyEqual(L->liberation_sante, 50.f) && FMath::IsNearlyEqual(L->liberation_protection_s, 10.f)
			&& FMath::IsNearlyEqual(L->corps_s, 60.f) && FMath::IsNearlyEqual(L->releve_dose_s, 2.f));
		// B1 à B9 : ramper à terre plus lent que ramper exprès (0,9 m/s), chute 0,8 s, se relever 2 s, yeux à 30 cm
		TestTrue(TEXT("À terre : ventre 0,3 m/s, dos 0,45 m/s, côté 0,25 m/s, yeux 30 cm, chute 0,8 s, se relever 2 s"),
			FMath::IsNearlyEqual(L->blesse_ventre_cm_s, 30.f) && FMath::IsNearlyEqual(L->blesse_dos_cm_s, 45.f) && FMath::IsNearlyEqual(L->blesse_cote_cm_s, 25.f)
			&& FMath::IsNearlyEqual(L->blesse_yeux_cm, 30.f) && FMath::IsNearlyEqual(L->blesse_chute_s, 0.8f) && FMath::IsNearlyEqual(L->blesse_relever_s, 2.f)
			&& L->blesse_dos_cm_s < L->rampe_vitesse_cm_s);
	}
	// GAME_DESIGN §8 et §9 : 2 min 30 menotté sur place (MOYEN) ; plus de temps pour les sauveteurs en FACILE, moins en DUR ; libérer en 5 s
	TestTrue(TEXT("Menotté sur place : 30 s dans les 3 versions (GDD maître §5)"), FMath::IsNearlyEqual(F.arrete_sur_place_s, 30.f) && FMath::IsNearlyEqual(M.arrete_sur_place_s, 30.f) && FMath::IsNearlyEqual(D.arrete_sur_place_s, 30.f));
	TestTrue(TEXT("Cellule : 180 s, grille forcée en 8 s dans les 3 versions (T133)"), FMath::IsNearlyEqual(F.cellule_s, 180.f) && FMath::IsNearlyEqual(M.cellule_s, 180.f) && FMath::IsNearlyEqual(D.cellule_s, 180.f)
		&& FMath::IsNearlyEqual(F.forcer_cellule_s, 8.f) && FMath::IsNearlyEqual(M.forcer_cellule_s, 8.f) && FMath::IsNearlyEqual(D.forcer_cellule_s, 8.f));
	TestTrue(TEXT("Arrestation confirmée : 100 % saisi dans les 3 versions (créateur, 15/11)"), FMath::IsNearlyEqual(F.saisie_arrestation_pct, 100.f) && FMath::IsNearlyEqual(M.saisie_arrestation_pct, 100.f) && FMath::IsNearlyEqual(D.saisie_arrestation_pct, 100.f));
	TestTrue(TEXT("Libérer : FACILE 4 s, MOYEN 5 s (GAME_DESIGN §9), DUR 6 s"), FMath::IsNearlyEqual(F.liberation_s, 4.f) && FMath::IsNearlyEqual(M.liberation_s, 5.f) && FMath::IsNearlyEqual(D.liberation_s, 6.f));

	// A20 : s'accroupir, ramper, grimper (GAME_DESIGN §3, 07/11)
	for (const FHotPointLigneArrestation* L : { &F, &M, &D })
	{
		TestTrue(TEXT("Accroupi 1,8 m/s, couché 0,9 m/s, capsule 60 cm, yeux couché 45 cm"), FMath::IsNearlyEqual(L->accroupi_vitesse_cm_s, 180.f) && FMath::IsNearlyEqual(L->rampe_vitesse_cm_s, 90.f) && FMath::IsNearlyEqual(L->accroupi_demi_hauteur_cm, 60.f) && FMath::IsNearlyEqual(L->rampe_hauteur_yeux_cm, 45.f));
		TestTrue(TEXT("Grimper de 0,6 à 2,5 m, en 1,2 s, à 90 cm au plus, pour 2 d'endurance"), FMath::IsNearlyEqual(L->grimper_hauteur_min_cm, 60.f) && FMath::IsNearlyEqual(L->grimper_hauteur_max_cm, 250.f) && FMath::IsNearlyEqual(L->grimper_duree_s, 1.2f) && FMath::IsNearlyEqual(L->grimper_portee_cm, 90.f) && FMath::IsNearlyEqual(L->endurance_grimper, 2.f));
	}

	// A3 à A6, A16 : plaquage, au sol, protection, menottes
	TestTrue(TEXT("FACILE : 1,5 m, 5 s au sol, 10 s de protection, 4 s de menottes"), FMath::IsNearlyEqual(F.plaquage_portee_m, 1.5f) && FMath::IsNearlyEqual(F.plaquage_au_sol_s, 5.f) && FMath::IsNearlyEqual(F.protection_plaquage_s, 10.f) && FMath::IsNearlyEqual(F.menottes_s, 4.f));
	TestTrue(TEXT("MOYEN : 1,5 m, 5 s au sol, 5 s de protection, 4 s de menottes (GAME_DESIGN §8)"), FMath::IsNearlyEqual(M.plaquage_portee_m, 1.5f) && FMath::IsNearlyEqual(M.plaquage_au_sol_s, 5.f) && FMath::IsNearlyEqual(M.protection_plaquage_s, 5.f) && FMath::IsNearlyEqual(M.menottes_s, 4.f));
	TestTrue(TEXT("DUR : 2 m, 6 s au sol, 5 s de protection, 3,5 s de menottes"), FMath::IsNearlyEqual(D.plaquage_portee_m, 2.f) && FMath::IsNearlyEqual(D.plaquage_au_sol_s, 6.f) && FMath::IsNearlyEqual(D.protection_plaquage_s, 5.f) && FMath::IsNearlyEqual(D.menottes_s, 3.5f));

	// Vérifier aussi les valeurs chargées dans la livraison Win64.
	FHotPointLigneJoueur Joueur;
	if (TestTrue(TEXT("Joueur.csv : ligne JOUEUR"), HotPointTableJoueur::Trouver(Joueur)))
	{
		TestTrue(TEXT("Joueur.csv : marche 3,25 m/s, course 6,60 m/s hors modificateurs (TC3)"), FMath::IsNearlyEqual(Joueur.vitesse_marche_cm_s, 325.f) && FMath::IsNearlyEqual(Joueur.vitesse_course_cm_s, 660.f));
		const UDataTable* Table = LoadObject<UDataTable>(nullptr, HotPointTableJoueur::CheminTable());
		const auto* Livree = Table ? Table->FindRow<FHotPointLigneJoueur>(HotPointTableJoueur::NomLigne(), TEXT("T08a")) : nullptr;
		TestTrue(TEXT("DT_Joueur du jeu installé identique au CSV de l'éditeur"),
			Livree && FHotPointLigneJoueur::StaticStruct()->CompareScriptStruct(&Joueur, Livree, 0));
		const FHotPointLigneJoueur Defaut;
		TestTrue(TEXT("Joueur.csv : capsule égale aux valeurs par défaut de la ligne (A20 : Unreal reprend celle du personnage par défaut en se relevant)"), FMath::IsNearlyEqual(Joueur.rayon_capsule_cm, Defaut.rayon_capsule_cm) && FMath::IsNearlyEqual(Joueur.demi_hauteur_capsule_cm, Defaut.demi_hauteur_capsule_cm));
	}
	return true;
}

// ============================================================================================================
// 2. Le calcul seul (HotPointEndurance), sans partie
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aEnduranceCalculTest, "HotPoint.T08a.EnduranceCalcul", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aEnduranceCalculTest::RunTest(const FString& Parameters)
{
	FHotPointLigneArrestation L;
	if (!TestTrue(TEXT("Arrestation.csv : ligne MOYEN"), HotPointT08a::LigneMoyenne(L)))
	{
		return false;
	}
	const float Dt = static_cast<float>(HotPointT08a::PasDeTemps);
	const float Reserve = L.endurance_reserve_bandit;

	// une réserve pas encore connue : pleine au premier calcul, et on peut courir
	FHotPointEtatEndurance E;
	TestTrue(TEXT("Réserve inconnue : on peut courir"), HotPointEndurance::PeutCourir(E));
	HotPointEndurance::Borner(E, Reserve);
	TestTrue(TEXT("Réserve inconnue : pleine au premier calcul"), FMath::IsNearlyEqual(E.Endurance, Reserve));

	// courir jusqu'au bout : 50 / 2 = 25 s
	float Temps = 0.f;
	while (!E.bEpuise && Temps < 60.f)
	{
		HotPointEndurance::Avancer(E, L, Reserve, Dt, true);
		Temps += Dt;
	}
	const float Attendu = Reserve / L.endurance_baisse_par_s;
	TestTrue(FString::Printf(TEXT("Course jusqu'au bout : %.2f s (attendu %.2f)"), Temps, Attendu), FMath::Abs(Temps - Attendu) <= 2.f * Dt);
	TestTrue(TEXT("À vide : épuisé, on ne peut plus courir"), E.bEpuise && !HotPointEndurance::PeutCourir(E) && FMath::IsNearlyZero(E.Endurance));

	// épuisé, Maj tenue : rien pendant la pause d'1 s, puis +3/s ; la course reprend au-dessus de 4 : 1 + 4 / 3 = 2,33 s
	Temps = 0.f;
	float ApresPause = -1.f;
	while (E.bEpuise && Temps < 10.f)
	{
		HotPointEndurance::Avancer(E, L, Reserve, Dt, true);
		Temps += Dt;
		if (ApresPause < 0.f && Temps >= L.endurance_pause_s - 0.5f * Dt)
		{
			ApresPause = E.Endurance;
		}
	}
	TestTrue(FString::Printf(TEXT("Rien ne remonte pendant la pause d'1 s (%.3f)"), ApresPause), ApresPause >= 0.f && ApresPause <= L.endurance_recharge_par_s * Dt + KINDA_SMALL_NUMBER);
	const float Reprise = L.endurance_pause_s + L.endurance_reprise / L.endurance_recharge_par_s;
	TestTrue(FString::Printf(TEXT("La course reprend après %.2f s (attendu %.2f : au-dessus de %.0f)"), Temps, Reprise, L.endurance_reprise), FMath::Abs(Temps - Reprise) <= 2.f * Dt && E.Endurance > L.endurance_reprise);

	// une recharge complète depuis zéro : 1 s + 50 / 3 = 17,7 s
	E = FHotPointEtatEndurance();
	E.Endurance = 0.f;
	E.bEpuise = true;
	Temps = 0.f;
	while (E.Endurance < Reserve && Temps < 60.f)
	{
		HotPointEndurance::Avancer(E, L, Reserve, Dt, false);
		Temps += Dt;
	}
	const float Pleine = L.endurance_pause_s + Reserve / L.endurance_recharge_par_s;
	TestTrue(FString::Printf(TEXT("Recharge complète en %.2f s (attendu %.2f), jamais au-dessus de la réserve"), Temps, Pleine), FMath::Abs(Temps - Pleine) <= 2.f * Dt && E.Endurance <= Reserve);

	// un saut retire 2 et remet la pause à zéro
	E.Endurance = 30.f;
	E.SansCourirS = 5.f;
	E.bEpuise = false;
	HotPointEndurance::Sauter(E, L, Reserve);
	TestTrue(TEXT("Un saut retire 2 et relance la pause"), FMath::IsNearlyEqual(E.Endurance, 28.f) && FMath::IsNearlyZero(E.SansCourirS));
	E.Endurance = 1.f;
	HotPointEndurance::Sauter(E, L, Reserve);
	TestTrue(TEXT("Un saut à 1 vide la réserve (jamais négative) et épuise"), FMath::IsNearlyZero(E.Endurance) && E.bEpuise);

	// la réserve réduite (35) : 17,5 s de course
	FHotPointEtatEndurance R;
	const float Reduite = 35.f;
	Temps = 0.f;
	while (!R.bEpuise && Temps < 60.f)
	{
		HotPointEndurance::Avancer(R, L, Reduite, Dt, true);
		Temps += Dt;
	}
	TestTrue(FString::Printf(TEXT("Réserve réduite : %.2f s de course (attendu 17,5)"), Temps), FMath::Abs(Temps - 17.5f) <= 2.f * Dt);

	// changer de camp ou de version ramène la réserve sous le nouveau plafond
	R.Endurance = 50.f;
	HotPointEndurance::Borner(R, Reduite);
	TestTrue(TEXT("Une réserve au-dessus du plafond y est ramenée"), FMath::IsNearlyEqual(R.Endurance, Reduite));
	return true;
}

// ============================================================================================================
// 3. Le banc solo : des étapes jouées l'une après l'autre dans la partie d'essai (comme T05a)
// ============================================================================================================

class FHotPointT08aEssai
{
public:
	FAutomationTestBase* Test = nullptr;
	UWorld* Monde = nullptr;
	TWeakObjectPtr<APlayerController> Controleur;
	TWeakObjectPtr<AHotPointPersonnage> Perso;
	TWeakObjectPtr<AHotPointPersonnage> Allie;
	TWeakObjectPtr<AHotPointPersonnage> Bandit;
	TWeakObjectPtr<AHotPointPersonnage> Second;
	TWeakObjectPtr<AActor> Mur;

	// événements reçus pendant l'essai (serveur)
	int32 EvPlaque = 0;
	int32 EvSansArrestation = 0;
	int32 EvAnnulees = 0;
	FName DerniereRaison;
	int32 EvArrestations = 0;
	TWeakObjectPtr<AActor> DernierPolicier;
	int32 EvReapparitions = 0;
	FName DernierePlanque;
	FHotPointLigneJoueur Ligne;
	FHotPointLigneArrestation Arr;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;

	// mesures d'une étape
	float VitesseMin = 0.f;
	float VitesseMax = 0.f;
	float EnduranceDebut = 0.f;
	float EnduranceMesuree = -1.f;
	double TempsMesure = -1.0;
	int32 Compteur = 0;
	int32 Repere = 0;
	FVector PositionNotee = FVector::ZeroVector;
	int32 EvAvant = 0;

	AHotPointPersonnage* P() const { return Perso.Get(); }
	UHotPointMouvement* M() const { return P() ? P()->GetMouvement() : nullptr; }
	UHotPointArrestation* A() const { return P() ? P()->GetArrestation() : nullptr; }

	float Vitesse() const { return P() ? static_cast<float>(P()->GetCharacterMovement()->Velocity.Size2D()) : 0.f; }
	float Endurance() const { return M() ? M()->GetEndurance() : -1.f; }
	float Reserve() const { return M() ? M()->GetReserve() : -1.f; }

	/** Pose le joueur au départ, tourné vers +X, immobile, réserve pleine, sans charge */
	void Repartir(float X = HotPointT08a::XDepart)
	{
		if (!P())
		{
			return;
		}
		P()->CesserEntreesTest();
		P()->SetActorLocationAndRotation(FVector(X, 0.f, Ligne.demi_hauteur_capsule_cm + 3.f), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
		P()->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		if (APlayerController* C = Controleur.Get())
		{
			C->SetControlRotation(FRotator::ZeroRotator);
		}
		if (M())
		{
			M()->DefinirEtatEndurance(FHotPointEtatEndurance());
		}
		if (A())
		{
			A()->ServeurDefinirObjetLourd(false, 1.f);
			A()->ServeurDefinirFacteurArme(1.f);
		}
	}

	void DebutMesure()
	{
		VitesseMin = TNumericLimits<float>::Max();
		VitesseMax = 0.f;
		EnduranceDebut = Endurance();
		EnduranceMesuree = -1.f;
		TempsMesure = -1.0;
		Compteur = 0;
	}

	void NoterVitesse()
	{
		VitesseMin = FMath::Min(VitesseMin, Vitesse());
		VitesseMax = FMath::Max(VitesseMax, Vitesse());
	}

	bool Proche(float Valeur, float Cible, float Tolerance) const { return FMath::Abs(Valeur - Cible) <= Tolerance; }

	void Ecrire(const FString& Texte) const { HotPointT08a::Ecrire(Texte); }

	bool Verifier(bool bCondition, const FString& Message) const
	{
		Test->TestTrue(Message, bCondition);
		return bCondition;
	}

	AHotPointPersonnage* B() const { return Bandit.Get(); }
	UHotPointArrestation* AB() const { return B() ? B()->GetArrestation() : nullptr; }
	UHotPointPrison* Prison() const { return UHotPointPrison::Get(Monde); }
	static AHotPointEtatJoueur* Etat(const AActor* Acteur) { return AHotPointEtatJoueur::De(Acteur); }

	/** Pose un personnage sans joueur, avec un état (camp, recherché) */
	AHotPointPersonnage* Poser(float X, float Y, float LacetDeg, EHotPointEquipe Equipe, bool bRecherche)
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
			NouvelEtat->ServeurDefinirRecherche(bRecherche);
		}
		return Nouveau;
	}

	/** Le joueur local devient policier (ou bandit), à pied, en X, tourné vers +X ; le bandit posé face à lui à `Ecart` cm */
	void Scene(float Ecart, EHotPointEquipe CampJoueur = EHotPointEquipe::Police)
	{
		Repartir(-5000.f);
		if (AHotPointEtatJoueur* E = Etat(P()))
		{
			E->ServeurDefinirEquipe(CampJoueur);
			E->ServeurDefinirRecherche(false);
		}
		if (!B())
		{
			Bandit = Poser(-5000.f + Ecart, 0.f, 180.f, EHotPointEquipe::Bandit, true);
		}
		PlacerBandit(Ecart);
	}

	void PlacerBandit(float Ecart)
	{
		if (!B())
		{
			return;
		}
		B()->CesserEntreesTest();
		B()->SetActorLocationAndRotation(FVector(-5000.f + Ecart, 0.f, Ligne.demi_hauteur_capsule_cm + 3.f), FRotator(0.f, 180.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		B()->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	}

	/** Remet le bandit libre, debout, recherché, santé pleine (entre deux étapes) */
	void RemettreBandit(float Ecart)
	{
		if (!B())
		{
			return;
		}
		if (AB())
		{
			AB()->ServeurLiberer();
		}
		if (B()->EstATerre() && P())
		{
			// un allié du bandit le relève : un bandit posé à côté, le temps du relevé
			AHotPointPersonnage* Copain = Poser(-5000.f + Ecart + 120.f, 0.f, 180.f, EHotPointEquipe::Bandit, false);
			if (Copain)
			{
				B()->GetComposantSante()->ServeurRelever(Copain);
				Copain->Destroy();
			}
		}
		if (AHotPointEtatJoueur* E = Etat(B()))
		{
			E->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			E->ServeurDefinirRecherche(true);
		}
		PlacerBandit(Ecart);
	}

	FString InfoJoueur() const { return P() ? P()->GetInfoCible().Message.ToString() : FString(); }
	bool InfoDisponible() const { return P() && P()->GetInfoCible().bDisponible; }
};

struct FHotPointT08aEtape
{
	FString Nom;
	TFunction<void(FHotPointT08aEssai&)> Debut;
	TFunction<bool(FHotPointT08aEssai&)> Boucle;
};

class FHotPointT08aCommande : public IAutomationLatentCommand
{
public:
	FHotPointT08aCommande(FAutomationTestBase* InTest, TFunction<void(FHotPointT08aEssai&, TArray<FHotPointT08aEtape>&)> InConstruire)
		: Construire(MoveTemp(InConstruire))
	{
		Essai.Test = InTest;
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
		Essai.Controleur = Controleur;
		Essai.Perso = Controleur ? Cast<AHotPointPersonnage>(Controleur->GetPawn()) : nullptr;

		if (!bPrepare)
		{
			if (!Essai.P())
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
			bPrepare = true;
			if (!HotPointTableJoueur::Trouver(Essai.Ligne) || !HotPointT08a::LigneMoyenne(Essai.Arr))
			{
				Essai.Test->AddError(TEXT("Lignes JOUEUR ou MOYEN (Arrestation.csv) introuvables"));
				return true;
			}
			if (!Essai.M() || !Essai.A())
			{
				Essai.Test->AddError(TEXT("Le personnage n'a pas le composant de mouvement de T08a ou son composant d'arrestation"));
				return true;
			}
			Construire(Essai, Etapes);
			Abonner(Monde);
			DebutReel = FPlatformTime::Seconds();
		}

		if (Index >= Etapes.Num())
		{
			return true;
		}

		FHotPointT08aEtape& Etape = Etapes[Index];
		if (!bDebute)
		{
			bDebute = true;
			Essai.DebutEtape = Essai.Maintenant;
			Essai.Depuis = 0.0;
			Essai.DebutMesure();
			if (Etape.Debut)
			{
				Etape.Debut(Essai);
			}
		}

		Essai.Depuis = Essai.Maintenant - Essai.DebutEtape;
		if (Essai.Depuis > HotPointT08a::DureeMaxEtapeS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("Étape '%s' trop longue (> %.0f s)"), *Etape.Nom, HotPointT08a::DureeMaxEtapeS));
			return true;
		}

		if (!Etape.Boucle || Etape.Boucle(Essai))
		{
			Essai.Ecrire(FString::Printf(TEXT("étape « %s » finie en %.1f s"), *Etape.Nom, Essai.Depuis));
			++Index;
			bDebute = false;
		}
		return false;
	}

	virtual ~FHotPointT08aCommande() override
	{
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnArrestation.Remove(HArrestation);
		}
		if (UHotPointPrison* Prison = Prison_.Get())
		{
			Prison->OnPlaque.Remove(HPlaque);
			Prison->OnPlaquageSansArrestation.Remove(HSans);
			Prison->OnMenottesAnnulees.Remove(HAnnulees);
			Prison->OnReapparition.Remove(HReapparition);
		}
	}

private:
	void Abonner(UWorld* Monde)
	{
		FHotPointT08aEssai* Cible = &Essai;
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(Monde))
		{
			Canal_ = Canal;
			HArrestation = Canal->OnArrestation.AddLambda([Cible](AActor* Policier, AActor*) { ++Cible->EvArrestations; Cible->DernierPolicier = Policier; });
		}
		if (UHotPointPrison* Prison = UHotPointPrison::Get(Monde))
		{
			Prison_ = Prison;
			HPlaque = Prison->OnPlaque.AddLambda([Cible](AActor*, AActor*) { ++Cible->EvPlaque; });
			HSans = Prison->OnPlaquageSansArrestation.AddLambda([Cible](AActor*, AActor*) { ++Cible->EvSansArrestation; });
			HAnnulees = Prison->OnMenottesAnnulees.AddLambda([Cible](AActor*, AActor*, FName Raison) { ++Cible->EvAnnulees; Cible->DerniereRaison = Raison; });
			HReapparition = Prison->OnReapparition.AddLambda([Cible](AActor*, FName Planque) { ++Cible->EvReapparitions; Cible->DernierePlanque = Planque; });
		}
	}

	TWeakObjectPtr<UHotPointEvenements> Canal_;
	TWeakObjectPtr<UHotPointPrison> Prison_;
	FDelegateHandle HArrestation;
	FDelegateHandle HPlaque;
	FDelegateHandle HSans;
	FDelegateHandle HAnnulees;
	FDelegateHandle HReapparition;
	FHotPointT08aEssai Essai;
	TFunction<void(FHotPointT08aEssai&, TArray<FHotPointT08aEtape>&)> Construire;
	TArray<FHotPointT08aEtape> Etapes;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPrepare = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointT08aLancer(FAutomationTestBase* Test, TFunction<void(FHotPointT08aEssai&, TArray<FHotPointT08aEtape>&)> Construire)
{
	if (!HotPointT08a::CreerMonde(Test))
	{
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT08aTempsFixe());
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT08aCommande(Test, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT08aTempsLibre());
	return true;
}

// ============================================================================================================
// 4. L'endurance dans une partie solo
// ============================================================================================================

static void HotPointT08aConstruireEndurance(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	Etapes.Add({ TEXT("prêt"),
		[](FHotPointT08aEssai& E) { E.Repartir(); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(E.P());
			const bool bPolicier = Etat && Etat->GetEquipe() == EHotPointEquipe::Police;
			E.Verifier(FMath::IsNearlyEqual(E.Reserve(), E.Arr.Reserve(bPolicier)), FString::Printf(TEXT("Réserve du camp : %.0f (Arrestation.csv, MOYEN : %.0f)"), E.Reserve(), E.Arr.Reserve(bPolicier)));
			E.Verifier(FMath::IsNearlyEqual(E.Endurance(), E.Reserve()), TEXT("Réserve pleine au départ"));
			return true;
		} });

	// A1 : 25 s de course vident la réserve ; à vide, on marche
	Etapes.Add({ TEXT("courir jusqu'au bout"),
		[](FHotPointT08aEssai& E) { E.P()->DefinirEntreesTest(1.f, 0.f, true); },
		[](FHotPointT08aEssai& E)
		{
			const float Course = E.Ligne.vitesse_course_cm_s;
			const float Marche = E.Ligne.vitesse_marche_cm_s;
			if (E.Depuis >= 2.0 && E.Depuis <= 20.0)
			{
				E.NoterVitesse();
			}
			if (E.TempsMesure < 0.0 && E.M()->EstEpuise())
			{
				E.TempsMesure = E.Depuis;
				E.Verifier(E.VitesseMin >= Course * (1.f - HotPointT08a::ToleranceVitesse), FString::Printf(TEXT("Course pleine de 2 à 20 s : %.0f à %.0f cm/s (cible %.0f)"), E.VitesseMin, E.VitesseMax, Course));
				const float Attendu = E.Reserve() / E.Arr.endurance_baisse_par_s;
				E.Verifier(E.Proche(static_cast<float>(E.TempsMesure), Attendu, 0.3f), FString::Printf(TEXT("Réserve vide après %.2f s de course (attendu %.2f)"), E.TempsMesure, Attendu));
			}
			if (E.TempsMesure >= 0.0 && E.Depuis >= E.TempsMesure + 1.5)
			{
				// la course est encore demandée (Maj tenue), mais à vide on marche
				E.Verifier(E.Proche(E.Vitesse(), Marche, Marche * HotPointT08a::ToleranceVitesse), FString::Printf(TEXT("À vide, Maj tenue : on marche à %.0f cm/s (cible %.0f)"), E.Vitesse(), Marche));
				return true;
			}
			return E.Depuis > 30.0 && E.Verifier(false, TEXT("La réserve ne s'est pas vidée en 30 s de course"));
		} });

	// A1 : épuisé, Maj tenue : la réserve remonte après 1 s, la course reprend au-dessus de 4 (1 + 4 / 3 = 2,33 s après le vide)
	Etapes.Add({ TEXT("reprise au-dessus de 4"),
		nullptr,
		[](FHotPointT08aEssai& E)
		{
			if (E.M()->EstEpuise())
			{
				return E.Depuis > 10.0 && E.Verifier(false, TEXT("Toujours épuisé après 10 s"));
			}
			E.Verifier(E.Endurance() > E.Arr.endurance_reprise, FString::Printf(TEXT("La course reprend à %.2f (au-dessus de %.0f)"), E.Endurance(), E.Arr.endurance_reprise));
			// au plus 2,33 s depuis le vide (une partie s'est passée à l'étape précédente, 1,5 s de marche)
			E.Verifier(E.Depuis <= 1.2, FString::Printf(TEXT("Reprise %.2f s après le début de cette étape (le vide date de 1,5 s : attendu 0,8 s)"), E.Depuis));
			return true;
		} });

	// A1 : arrêt : rien pendant 1 s, puis +3/s
	Etapes.Add({ TEXT("pause puis recharge"),
		[](FHotPointT08aEssai& E)
		{
			E.Repartir();
			FHotPointEtatEndurance Etat;
			Etat.Endurance = 10.f;
			E.M()->DefinirEtatEndurance(Etat);
			E.EnduranceDebut = 10.f;
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.9)
			{
				++E.Compteur;
				E.Verifier(E.Proche(E.Endurance(), E.EnduranceDebut, 0.1f), FString::Printf(TEXT("Pendant la pause d'1 s : %.2f (début %.2f)"), E.Endurance(), E.EnduranceDebut));
			}
			if (E.Depuis >= 3.0)
			{
				const float Attendu = E.EnduranceDebut + E.Arr.endurance_recharge_par_s * 2.f;
				E.Verifier(E.Proche(E.Endurance(), Attendu, 0.3f), FString::Printf(TEXT("3 s après l'arrêt : %.2f (attendu %.2f)"), E.Endurance(), Attendu));
				return true;
			}
			return false;
		} });

	// A1 : Maj tenue sans bouger (forcer une serrure, Maj + E) ne coûte rien
	Etapes.Add({ TEXT("Maj tenue sans bouger"),
		[](FHotPointT08aEssai& E)
		{
			E.Repartir();
			FHotPointEtatEndurance Etat;
			Etat.Endurance = 20.f;
			E.M()->DefinirEtatEndurance(Etat);
			E.EnduranceDebut = 20.f;
			E.P()->DefinirEntreesTest(0.f, 0.f, true);
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 3.0)
			{
				E.NoterVitesse();
				return false;
			}
			E.Verifier(E.Endurance() >= E.EnduranceDebut + 5.5f, FString::Printf(TEXT("Maj tenue 3 s sans bouger : %.2f (début %.2f) : rien ne baisse, la réserve remonte"), E.Endurance(), E.EnduranceDebut));
			E.Verifier(E.VitesseMax < 1.f, TEXT("Le personnage ne bouge pas"));
			E.P()->CesserEntreesTest();
			return true;
		} });

	// A1 : un saut retire 2 (et relance la pause : rien ne remonte pendant 1 s)
	Etapes.Add({ TEXT("saut"),
		[](FHotPointT08aEssai& E)
		{
			E.Repartir();
			FHotPointEtatEndurance Etat;
			Etat.Endurance = 30.f;
			Etat.SansCourirS = 5.f;
			E.M()->DefinirEtatEndurance(Etat);
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.3)
			{
				++E.Compteur;
				E.EnduranceDebut = E.Endurance();
				E.P()->Jump();
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 0.4)
			{
				++E.Compteur;
				E.P()->StopJumping();
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= 1.0)
			{
				E.Verifier(E.Proche(E.Endurance(), E.EnduranceDebut - E.Arr.endurance_saut, 0.12f), FString::Printf(TEXT("Après un saut : %.2f (avant %.2f, un saut coûte %.0f)"), E.Endurance(), E.EnduranceDebut, E.Arr.endurance_saut));
				return true;
			}
			return false;
		} });

	// A1 : la réserve remonte au sol (à terre : déplacement coupé ; en voiture, c'est le même chemin dans le composant)
	Etapes.Add({ TEXT("recharge à terre"),
		[](FHotPointT08aEssai& E)
		{
			E.Repartir();
			FHotPointEtatEndurance Etat;
			Etat.Endurance = 10.f;
			Etat.SansCourirS = 5.f;
			E.M()->DefinirEtatEndurance(Etat);
			E.EnduranceDebut = 10.f;
		},
		[](FHotPointT08aEssai& E)
		{
			// d'abord au sol (le saut de l'étape d'avant peut durer encore) : mis à terre en l'air, la santé de T05a ne coupe pas
			// le déplacement à l'atterrissage (défaut signalé à Weapons, fiche T08a)
			if (E.Compteur == 0)
			{
				if (E.P()->GetCharacterMovement()->IsFalling() || E.Depuis < 0.5)
				{
					return false;
				}
				++E.Compteur;
				E.TempsMesure = E.Depuis;
				FHotPointEtatEndurance Etat;
				Etat.Endurance = 10.f;
				Etat.SansCourirS = 5.f;
				E.M()->DefinirEtatEndurance(Etat);
				E.P()->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
				return false;
			}
			if (E.Depuis < E.TempsMesure + 2.0)
			{
				return false;
			}
			// S5 : à terre, il ne marche plus : il rampe au plus à la vitesse du blessé (Arrestation.csv)
			E.Verifier(E.P()->GetCharacterMovement()->GetMaxSpeed() <= E.Arr.blesse_dos_cm_s + 1.f, FString::Printf(TEXT("À terre : il ne marche plus (%.0f cm/s au plus)"), E.P()->GetCharacterMovement()->GetMaxSpeed()));
			const float Attendu = E.EnduranceDebut + E.Arr.endurance_recharge_par_s * 2.f;
			E.Verifier(E.Proche(E.Endurance(), Attendu, 0.3f), FString::Printf(TEXT("À terre, 2 s : %.2f (attendu %.2f)"), E.Endurance(), Attendu));
			// un allié le relève, pour la suite
			const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(E.P());
			FActorSpawnParameters Param;
			Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AHotPointPersonnage* Sauveur = E.Monde->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), FTransform(FVector(HotPointT08a::XDepart + 150.f, 0.f, E.Ligne.demi_hauteur_capsule_cm + 3.f)), Param);
			if (Sauveur && Etat)
			{
				AHotPointEtatJoueur* EtatSauveur = E.Monde->SpawnActor<AHotPointEtatJoueur>();
				Sauveur->SetPlayerState(EtatSauveur);
				EtatSauveur->ServeurDefinirEquipe(Etat->GetEquipe());
				E.Allie = Sauveur;
			}
			E.Verifier(Sauveur && E.P()->GetComposantSante()->ServeurRelever(Sauveur), TEXT("Relevé par un allié"));
			// l'allié ne reste pas sur le chemin des étapes suivantes
			if (Sauveur)
			{
				Sauveur->Destroy();
			}
			return true;
		} });

	// A1 : objet lourd à deux mains : ni course ni saut, marche × 0,75 ; la réserve ne baisse pas
	Etapes.Add({ TEXT("objet lourd"),
		[](FHotPointT08aEssai& E)
		{
			E.Repartir();
			E.A()->ServeurDefinirObjetLourd(true, 0.75f);
			E.P()->DefinirEntreesTest(1.f, 0.f, true);
			E.EnduranceDebut = E.Endurance();
		},
		[](FHotPointT08aEssai& E)
		{
			// S5 : relevé à l'étape d'avant, il fait d'abord le geste de se relever (2 s, immobile) : l'étape commence après
			if (E.Compteur == 0 && E.P()->GetBlessure()->EstEnRelevement())
			{
				E.DebutEtape = E.Maintenant;
				E.EnduranceDebut = E.Endurance();
				return false;
			}
			if (E.Depuis >= 1.0 && E.Depuis < 3.0)
			{
				E.NoterVitesse();
			}
			if (E.Compteur == 0 && E.Depuis >= 3.0)
			{
				++E.Compteur;
				const float Cible = E.Ligne.vitesse_marche_cm_s * 0.75f;
				E.Verifier(E.Proche(E.VitesseMax, Cible, Cible * HotPointT08a::ToleranceVitesse) && E.Proche(E.VitesseMin, Cible, Cible * HotPointT08a::ToleranceVitesse),
					FString::Printf(TEXT("Objet lourd, Maj tenue : %.0f à %.0f cm/s (marche × 0,75 = %.0f)"), E.VitesseMin, E.VitesseMax, Cible));
				E.Verifier(E.Endurance() >= E.EnduranceDebut - 0.01f, FString::Printf(TEXT("Objet lourd : la réserve ne baisse pas (%.2f, début %.2f)"), E.Endurance(), E.EnduranceDebut));
				E.P()->Jump();
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 3.5)
			{
				E.P()->StopJumping();
				E.Verifier(!E.P()->GetCharacterMovement()->IsFalling(), TEXT("Objet lourd : pas de saut"));
				E.A()->ServeurDefinirObjetLourd(false, 1.f);
				E.P()->CesserEntreesTest();
				return true;
			}
			return false;
		} });

	// A1 : la mitrailleuse en main : × 0,70 (aussi en courant)
	Etapes.Add({ TEXT("mitrailleuse"),
		[](FHotPointT08aEssai& E)
		{
			E.Repartir();
			E.A()->ServeurDefinirFacteurArme(0.7f);
			E.P()->DefinirEntreesTest(1.f, 0.f, true);
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis >= 1.0 && E.Depuis < 3.0)
			{
				E.NoterVitesse();
				return false;
			}
			if (E.Depuis < 3.0)
			{
				return false;
			}
			const float Cible = E.Ligne.vitesse_course_cm_s * 0.7f;
			E.Verifier(E.Proche(E.VitesseMin, Cible, Cible * HotPointT08a::ToleranceVitesse) && E.Proche(E.VitesseMax, Cible, Cible * HotPointT08a::ToleranceVitesse),
				FString::Printf(TEXT("Mitrailleuse, en courant : %.0f à %.0f cm/s (course × 0,70 = %.0f)"), E.VitesseMin, E.VitesseMax, Cible));
			E.A()->ServeurDefinirFacteurArme(1.f);
			E.P()->CesserEntreesTest();
			return true;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aEnduranceTest, "HotPoint.T08a.Endurance", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aEnduranceTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireEndurance);
}

// ============================================================================================================
// 5. Le banc réseau : hôte + invité dans un seul programme (50 ms par sens, 1 % de pertes chez l'invité), comme T05a
// ============================================================================================================

class FHotPointT08aReseau : public IAutomationLatentCommand
{
public:
	enum class EMode : uint8 { Course, Tricheur, Arrestation, Deplacements, Blesses, Liberation, BlessesDedie, Rattrapage, Soins, Cellule };

	/** Le serveur est-il dédié (PIE_Client, un seul invité) ? */
	bool EstDedie() const { return Mode == EMode::BlessesDedie; }

	FHotPointT08aReseau(FAutomationTestBase* InTest, EMode InMode) : Test(InTest), Mode(InMode) {}

	virtual ~FHotPointT08aReseau() override
	{
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnArrestation.Remove(HArrestation);
		}
	}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		switch (Phase)
		{
		case EPhase::Attente: return Preparer(Maintenant);
		case EPhase::Placement: return Placer(Maintenant);
		case EPhase::Course: return Courir(Maintenant);
		case EPhase::Tricheur: return Tricher(Maintenant);
		case EPhase::Poursuite: return Poursuivre(Maintenant);
		case EPhase::Deplacements: return SeDeplacer(Maintenant);
		case EPhase::Blesses: return Blesser(Maintenant);
		case EPhase::Liberation: return Liberer(Maintenant);
		case EPhase::Rattrapage: return Rattraper(Maintenant);
		case EPhase::Soins: return Soigner(Maintenant);
		case EPhase::Cellule: return Enfermer(Maintenant);
		case EPhase::Fin:
		default: return true;
		}
	}

private:
	enum class EPhase : uint8 { Attente, Placement, Course, Tricheur, Poursuite, Deplacements, Blesses, Liberation, Rattrapage, Soins, Cellule, Fin };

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

	bool Tous() const { return (EstDedie() || Hs.IsValid()) && Cs.IsValid() && Cc.IsValid(); }

	UHotPointMouvement* MCs() const { return Cs.IsValid() ? Cs->GetMouvement() : nullptr; }
	UHotPointMouvement* MCc() const { return Cc.IsValid() ? Cc->GetMouvement() : nullptr; }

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
			if (W->GetNetMode() == NM_ListenServer || W->GetNetMode() == NM_DedicatedServer)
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
				PCH = PC;
				Hs = Pion;
			}
			else
			{
				PCCs = PC;
				Cs = Pion;
			}
		}
		APlayerController* PCInvite = MI->GetFirstPlayerController();
		AHotPointPersonnage* PionInvite = PCInvite ? Cast<AHotPointPersonnage>(PCInvite->GetPawn()) : nullptr;
		if (PionInvite)
		{
			PCC = PCInvite;
			Cc = PionInvite;
			// 06/12 (essai instable 1 sur 2, mesuré) : l'hôte, chez l'invité, est le personnage dont la fiche joueur porte le numéro de
			// celle de l'hôte chez le serveur ; tant que cette fiche n'est pas arrivée chez l'invité, on attend (avant : choisi une fois, trop
			// tôt, « hôte pris par l'essai : aucun » alors qu'il était bien plaqué)
			const int32 NumeroHote = (Hs.IsValid() && Hs->GetPlayerState()) ? Hs->GetPlayerState()->GetPlayerId() : INDEX_NONE;
			for (TActorIterator<AHotPointPersonnage> It(MI); It; ++It)
			{
				if (*It != PionInvite && It->GetPlayerState() != nullptr && It->GetPlayerState()->GetPlayerId() == NumeroHote)
				{
					Hc = *It;
				}
			}
		}
		if (!Tous() || (!EstDedie() && !Hc.IsValid()) || !Cc->GetPlayerState() || !MCs() || !MCc())   // serveur dédié : aucun hôte à attendre
		{
			return false;
		}
		if (!HotPointTableJoueur::Trouver(Ligne) || !HotPointT08a::LigneMoyenne(Arr))
		{
			return Echouer(TEXT("Lignes JOUEUR ou MOYEN (Arrestation.csv) introuvables"));
		}
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(MH))
		{
			Canal_ = Canal;
			HArrestation = Canal->OnArrestation.AddLambda([this](AActor*, AActor*) { ++NbArrestations; });
		}
		HotPointT08a::Ecrire(FString::Printf(TEXT("réseau : partie prête après %.1f s (hôte %s, invité %s)"), Maintenant - DebutReel, Hs.IsValid() ? *Hs->GetName() : TEXT("aucun : serveur dédié"), *Cs->GetName()));
		Passer(EPhase::Placement, Maintenant);
		return false;
	}

	/** L'invité sur la rue du quartier, tourné vers +X ; l'hôte 8 m à côté, hors de son chemin */
	bool Placer(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant le placement"));
		}
		using namespace HotPointT08a;
		const float Z = Ligne.demi_hauteur_capsule_cm + 3.f;
		const FVector PlaceInvite(XReseau, YReseau, Z);
		if (SousEtape == 0 && Mode == EMode::Arrestation)
		{
			// l'hôte est un bandit recherché, l'invité un policier 4 m derrière lui ; une planque 30 m plus loin, hors de la rue
			SousEtape = 1;
			AHotPointEtatJoueur* EtatHote = AHotPointEtatJoueur::De(Hs.Get());
			AHotPointEtatJoueur* EtatInvite = AHotPointEtatJoueur::De(Cs.Get());
			if (!EtatHote || !EtatInvite)
			{
				return Echouer(TEXT("États des joueurs introuvables sur le serveur"));
			}
			EtatHote->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			EtatHote->ServeurDefinirRecherche(true);
			EtatInvite->ServeurDefinirEquipe(EHotPointEquipe::Police);
			EtatInvite->ServeurDefinirRecherche(false);
			if (UHotPointPrison* Prison = UHotPointPrison::Get(MondeH.Get()))
			{
				Prison->ViderPlanques();
				Prison->AjouterPlanque(TEXT("PLANQUE_RESEAU"), FTransform(FVector(XReseau + 3000.f, YReseau - 800.f, Z)));
			}
			if (UHotPointPrison* PrisonInvite = UHotPointPrison::Get(MondeI.Get()))
			{
				Verifier(!PrisonInvite->DefinirVersion(TEXT("DUR")), TEXT("Un client ne change pas la version (refusé, écrit au journal)"));
			}
			Hs->SetActorLocationAndRotation(PlaceInvite, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
			Hs->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			if (PCH.IsValid()) PCH->SetControlRotation(FRotator::ZeroRotator);
			Cs->SetActorLocationAndRotation(PlaceInvite - FVector(400.f, 0.f, 0.f), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
			Cs->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			if (PCCs.IsValid()) PCCs->SetControlRotation(FRotator::ZeroRotator);
			if (PCC.IsValid()) PCC->SetControlRotation(FRotator::ZeroRotator);
			return false;
		}
		if (SousEtape == 0 && Mode == EMode::BlessesDedie)
		{
			SousEtape = 1;
			if (AHotPointEtatJoueur* EtatInvite = AHotPointEtatJoueur::De(Cs.Get()))
			{
				EtatInvite->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			}
			Cs->SetActorLocationAndRotation(PlaceInvite, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
			Cs->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			if (PCCs.IsValid()) PCCs->SetControlRotation(FRotator::ZeroRotator);
			if (PCC.IsValid()) PCC->SetControlRotation(FRotator::ZeroRotator);
			return false;
		}
		if (SousEtape == 0 && (Mode == EMode::Blesses || Mode == EMode::Liberation || Mode == EMode::Rattrapage || Mode == EMode::Cellule))
		{
			// S5 : deux voleurs ; Blessés : l'hôte 2 m devant l'invité, tourné vers lui (l'invité, touché de face, tombe sur le dos) ;
			// Libération : l'hôte recherché 2 m devant, un policier posé par le serveur 1 m derrière l'hôte
			SousEtape = 1;
			AHotPointEtatJoueur* EtatHote = AHotPointEtatJoueur::De(Hs.Get());
			AHotPointEtatJoueur* EtatInvite = AHotPointEtatJoueur::De(Cs.Get());
			if (!EtatHote || !EtatInvite)
			{
				return Echouer(TEXT("États des joueurs introuvables sur le serveur"));
			}
			EtatHote->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			EtatHote->ServeurDefinirRecherche(Mode == EMode::Liberation || Mode == EMode::Rattrapage || Mode == EMode::Cellule);
			EtatInvite->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			EtatInvite->ServeurDefinirRecherche(false);
			Hs->SetActorLocationAndRotation(PlaceInvite + FVector(200.f, 0.f, 0.f), FRotator(0.f, 180.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			Hs->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			if (PCH.IsValid()) PCH->SetControlRotation(FRotator(0.f, 180.f, 0.f));
			Cs->SetActorLocationAndRotation(PlaceInvite, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
			Cs->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			if (PCCs.IsValid()) PCCs->SetControlRotation(FRotator::ZeroRotator);
			if (PCC.IsValid()) PCC->SetControlRotation(FRotator::ZeroRotator);
			if (Mode == EMode::Liberation || Mode == EMode::Rattrapage || Mode == EMode::Cellule)
			{
				FActorSpawnParameters Param;
				Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				AHotPointPersonnage* Policier = MondeH->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), FTransform(FRotator(0.f, 180.f, 0.f), PlaceInvite + FVector(300.f, 0.f, 0.f)), Param);
				AHotPointEtatJoueur* EtatPolicier = Policier ? MondeH->SpawnActor<AHotPointEtatJoueur>() : nullptr;
				if (!Policier || !EtatPolicier)
				{
					return Echouer(TEXT("Policier posé impossible"));
				}
				Policier->SetPlayerState(EtatPolicier);
				EtatPolicier->ServeurDefinirEquipe(EHotPointEquipe::Police);
				PolicierPose = Policier;
			}
			return false;
		}
		if (SousEtape == 0)
		{
			SousEtape = 1;
			Hs->SetActorLocationAndRotation(FVector(XReseau, YReseau + 800.f, Z), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
			Hs->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			Cs->SetActorLocationAndRotation(PlaceInvite, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
			Cs->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			if (PCCs.IsValid()) PCCs->SetControlRotation(FRotator::ZeroRotator);
			if (PCC.IsValid()) PCC->SetControlRotation(FRotator::ZeroRotator);
			MCs()->DefinirEtatEndurance(FHotPointEtatEndurance());
			MCc()->DefinirEtatEndurance(FHotPointEtatEndurance());
			return false;
		}
		if (Maintenant - DebutPhase < 1.5)
		{
			return false;
		}
		const FVector PlaceAttendue = Mode == EMode::Arrestation ? PlaceInvite - FVector(400.f, 0.f, 0.f) : PlaceInvite;
		if (FVector::Dist2D(Cs->GetActorLocation(), PlaceAttendue) > 60.f || FVector::Dist2D(Cc->GetActorLocation(), PlaceAttendue) > 60.f)
		{
			if (Maintenant - DebutPhase > 8.0)
			{
				return Echouer(TEXT("Placement de l'invité non répliqué après 8 s"));
			}
			return false;
		}
		CorrectionsAuDebut = MCc()->GetCorrectionsRecues();
		EcartsAuDebut = MCs()->GetEcartsEnduranceServeur();
		Passer(Mode == EMode::Soins ? EPhase::Soins : Mode == EMode::Course ? EPhase::Course : (Mode == EMode::Tricheur ? EPhase::Tricheur : (Mode == EMode::Deplacements ? EPhase::Deplacements
			: ((Mode == EMode::Blesses || Mode == EMode::BlessesDedie) ? EPhase::Blesses : (Mode == EMode::Liberation ? EPhase::Liberation
			: (Mode == EMode::Rattrapage ? EPhase::Rattrapage : Mode == EMode::Cellule ? EPhase::Cellule : EPhase::Poursuite))))), Maintenant);
		return false;
	}

	/** L'invité court en avant puis en arrière (4 s chaque fois, pour rester sur la rue), Maj tenue, jusqu'à 3 s après le vide sur le serveur */
	bool Courir(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant la course"));
		}
		const double T = Maintenant - DebutPhase;
		const int32 Tranche = static_cast<int32>(T / 4.0);
		const float Sens = (Tranche % 2 == 0) ? 1.f : -1.f;
		Cc->DefinirEntreesTest(Sens, 0.f, true);

		const float Course = Ligne.vitesse_course_cm_s;
		const float Marche = Ligne.vitesse_marche_cm_s;
		const double DansTranche = T - Tranche * 4.0;
		// le serveur fait-il courir l'invité ? (hors des 0,8 s qui suivent un demi-tour)
		if (T >= 1.0 && T <= 20.0 && DansTranche >= 0.8)
		{
			const float V = static_cast<float>(Cs->GetVelocity().Size2D());
			VitesseServeurMin = FMath::Min(VitesseServeurMin, V);
		}
		// les deux réserves suivent la même pente (le serveur a ~50 ms de retard)
		if (T >= 10.0 && Comparaisons < 3 && T >= 10.0 + 5.0 * Comparaisons)
		{
			++Comparaisons;
			const float Ecart = FMath::Abs(MCc()->GetEndurance() - MCs()->GetEndurance());
			EcartMax = FMath::Max(EcartMax, Ecart);
		}
		if (TempsVideServeur < 0.0 && MCs()->EstEpuise())
		{
			TempsVideServeur = T;
		}
		// à vide, Maj tenue : la marche, avant la reprise (pause d'1 s, puis +3/s : au-dessus de 4 après 2,33 s)
		if (TempsVideServeur >= 0.0 && T >= TempsVideServeur + 0.5 && T <= TempsVideServeur + 2.1 && FMath::Fmod(T, 4.0) >= 0.8)
		{
			VitesseServeurVideMax = FMath::Max(VitesseServeurVideMax, static_cast<float>(Cs->GetVelocity().Size2D()));
		}
		if (TempsVideServeur >= 0.0 && T >= TempsVideServeur + 3.0)
		{
			Cc->CesserEntreesTest();
			const float Attendu = MCs()->GetReserve() / Arr.endurance_baisse_par_s;
			Verifier(VitesseServeurMin >= Course * 0.9f, FString::Printf(TEXT("Le SERVEUR fait courir l'invité : %.0f cm/s au moins (course %.0f) — le défaut d'avant T08a est corrigé"), VitesseServeurMin, Course));
			Verifier(FMath::Abs(TempsVideServeur - Attendu) <= 1.5, FString::Printf(TEXT("Réserve de l'invité vide sur le serveur après %.1f s (attendu %.1f, demi-tours compris)"), TempsVideServeur, Attendu));
			Verifier(VitesseServeurVideMax <= Marche * 1.1f, FString::Printf(TEXT("À vide, Maj tenue : le serveur le fait marcher (%.0f cm/s au plus, marche %.0f)"), VitesseServeurVideMax, Marche));
			Verifier(EcartMax <= 2.f, FString::Printf(TEXT("Réserves de l'invité chez lui et sur le serveur d'accord (écart max %.2f)"), EcartMax));
			const int32 Corrections = MCc()->GetCorrectionsRecues() - CorrectionsAuDebut;
			HotPointT08a::Ecrire(FString::Printf(TEXT("réseau : %d correction(s) reçue(s) par l'invité en %.0f s de course ; %d écart(s) d'endurance vus par le serveur"), Corrections, T, MCs()->GetEcartsEnduranceServeur() - EcartsAuDebut));
			Verifier(Corrections <= 15, FString::Printf(TEXT("Corrections pendant la course : %d (au plus 15 en ~30 s avec 1 %% de pertes)"), Corrections));
			Phase = EPhase::Fin;
			return true;
		}
		if (T > 45.0)
		{
			return Echouer(TEXT("La réserve de l'invité ne s'est pas vidée sur le serveur en 45 s"));
		}
		return false;
	}

	/**
	 * Le serveur vide la réserve de l'invité (« épuisé ») pendant que l'invité, qui croit la sienne pleine, demande la course :
	 * le serveur le fait marcher, lui renvoie sa réserve dans une correction, et l'écrit au journal.
	 */
	bool Tricher(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant l'essai du tricheur"));
		}
		const double T = Maintenant - DebutPhase;
		const float Marche = Ligne.vitesse_marche_cm_s;
		if (SousEtape == 0)
		{
			SousEtape = 1;
			FHotPointEtatEndurance Vide;
			Vide.Endurance = 0.f;
			Vide.bEpuise = true;
			MCs()->DefinirEtatEndurance(Vide);
			Cc->DefinirEntreesTest(1.f, 0.f, true);
			HotPointT08a::Ecrire(FString::Printf(TEXT("tricheur : réserve vidée sur le serveur ; chez l'invité %.1f"), MCc()->GetEndurance()));
			return false;
		}
		// avant la reprise du serveur (1 + 4 / 3 = 2,33 s), l'invité doit marcher sur le serveur
		if (T >= 0.6 && T <= 2.0)
		{
			VitesseServeurVideMax = FMath::Max(VitesseServeurVideMax, static_cast<float>(Cs->GetVelocity().Size2D()));
		}
		if (T >= 1.5 && SousEtape == 1)
		{
			SousEtape = 2;
			const float Ecart = FMath::Abs(MCc()->GetEndurance() - MCs()->GetEndurance());
			Verifier(Ecart <= Arr.endurance_ecart + 0.5f, FString::Printf(TEXT("Après la correction, l'invité a la réserve du serveur (chez lui %.2f, serveur %.2f)"), MCc()->GetEndurance(), MCs()->GetEndurance()));
			Verifier(MCc()->GetCorrectionsRecues() > CorrectionsAuDebut, TEXT("L'invité a reçu une correction du serveur"));
			Verifier(MCs()->GetEcartsEnduranceServeur() > EcartsAuDebut, TEXT("Le serveur a vu l'écart d'endurance (écrit au journal)"));
			const float VitesseInvite = static_cast<float>(Cc->GetVelocity().Size2D());
			Verifier(VitesseInvite <= Marche * 1.15f, FString::Printf(TEXT("Chez l'invité aussi, il marche (%.0f cm/s, marche %.0f)"), VitesseInvite, Marche));
			return false;
		}
		if (T >= 2.1)
		{
			Verifier(VitesseServeurVideMax <= Marche * 1.1f, FString::Printf(TEXT("Le serveur fait marcher le tricheur (%.0f cm/s au plus, marche %.0f)"), VitesseServeurVideMax, Marche));
			Cc->CesserEntreesTest();
			Phase = EPhase::Fin;
			return true;
		}
		return false;
	}

	/**
	 * L'hôte (bandit, à bout de souffle) fuit en marchant, l'invité (policier) arrive en courant de 4 m derrière : il plaque dès qu'il voit
	 * « Plaquer » (le serveur, en
	 * retard d'un aller, le voit plus loin : il rejoue la position de l'hôte à l'instant vu) ; puis l'invité menotte, en envoyant 10 demandes
	 * d'un coup ; le serveur compte 4 s ; l'arrestation une seule fois ; 5 s sur place ; l'hôte réapparaît à la planque.
	 */
	bool Poursuivre(double Maintenant)
	{
		const double T = Maintenant - DebutPhase;
		UHotPointPrison* Prison = UHotPointPrison::Get(MondeH.Get());
		if (!Prison)
		{
			return Echouer(TEXT("Pas de sous-système d'arrestation sur le serveur"));
		}
		switch (SousEtape)
		{
		case 0: // le bandit marche, le policier court
			if (!Tous())
			{
				return Echouer(TEXT("Un personnage a disparu avant la poursuite"));
			}
			Hs->DefinirEntreesTest(1.f, 0.f, false);
			Cc->DefinirEntreesTest(1.f, 0.f, true);
			RefusAuDebut = Prison->GetNbRefus();
			SousEtape = 1;
			return false;
		case 1: // l'invité plaque dès qu'il voit « Plaquer » (rattrapé à 2,5 m/s : vers 1 s)
			if (T < 0.2)
			{
				return false;
			}
			if (!Cc->GetInfoCible().bDisponible || !Cc->GetInfoCible().Message.ToString().Contains(TEXT("Plaquer")))
			{
				const AHotPointEtatJoueur* VuHote = Hc.IsValid() ? AHotPointEtatJoueur::De(Hc.Get()) : nullptr;
				const AHotPointEtatJoueur* VuInvite = AHotPointEtatJoueur::De(Cc.Get());
				return T > 6.0 && Echouer(FString::Printf(TEXT("L'invité ne voit jamais « Plaquer » (il voit « %s » ; chez lui : hôte à %.0f cm, recherché %d, invité policier %d)"),
					*Cc->GetInfoCible().Message.ToString(), Hc.IsValid() ? FVector::Dist(Hc->GetActorLocation(), Cc->GetActorLocation()) : -1.f,
					VuHote && VuHote->EstRecherche(), VuInvite && VuInvite->GetEquipe() == EHotPointEquipe::Police));
			}
			DistanceServeur = static_cast<float>(FVector::Dist(Hs->GetActorLocation(), Cs->GetActorLocation()));
			// T119 : le plaquage annoncé est jugé à la frappe, sans position rejouée : le voleur s'arrête, l'invité finit d'approcher
			Hs->CesserEntreesTest();
			if (DistanceServeur > Arr.plaquage_portee_m * 100.f * 0.8f)
			{
				return T > 6.0 && Echouer(FString::Printf(TEXT("L'invité n'arrive pas à portée (%.0f cm sur le serveur)"), DistanceServeur));
			}
			// E appuyé puis relâché (le plaquage part à l'appui : le relâchement ne change rien)
			Cc->DebutInteraction();
			Cc->FinInteraction();
			Cc->CesserEntreesTest();
			Instant = Maintenant;
			SousEtape = 2;
			return false;
		case 2:
			if (!Hs.IsValid() || !Hs->GetArrestation()->EstPlaque())
			{
				return Maintenant - Instant > 1.5 && Echouer(FString::Printf(TEXT("Le serveur n'a pas accepté le plaquage (%d refus ; distance sur le serveur à l'appui : %.0f cm)"), Prison->GetNbRefus() - RefusAuDebut, DistanceServeur));
			}
			Hs->CesserEntreesTest();
			HotPointT08a::Ecrire(FString::Printf(TEXT("réseau : plaquage accepté %.0f ms après l'appui ; distance sur le serveur à l'appui %.0f cm (portée %.0f)"), (Maintenant - Instant) * 1000.0, DistanceServeur, Arr.plaquage_portee_m * 100.f));
			Verifier(Prison->GetNbRefus() == RefusAuDebut, TEXT("Aucun refus : le plaquage annoncé au contact est accepté"));
			Instant = Maintenant;
			SousEtape = 3;
			return false;
		case 3: // l'invité voit l'hôte plaqué, puis « Menotter »
			if (!Hc.IsValid() || !Hc->GetArrestation()->EstPlaque() || !Cc->GetInfoCible().Message.ToString().Contains(TEXT("Menotter")))
			{
				if (Maintenant - Instant <= 2.0)
				{
					return false;
				}
				// 08 (06/12) : essai instable depuis le 30/11 (5 échecs sur 6 : « plaqué 0 » alors que l'invité voit « Menotter ») ; on note
				// qui l'essai prend pour l'hôte chez l'invité, qui l'invité vise, et tous les personnages à fiche joueur qu'il voit
				FString Vus;
				for (TActorIterator<AHotPointPersonnage> It(Cc->GetWorld()); It; ++It)
				{
					if (*It != Cc.Get() && It->GetPlayerState())
					{
						Vus += FString::Printf(TEXT("%s%s (%s, IA %d, plaqué %d)"), Vus.IsEmpty() ? TEXT("") : TEXT(", "), *It->GetName(), *It->GetPlayerState()->GetPlayerName(),
							It->GetPlayerState()->IsABot(), It->GetArrestation()->EstPlaque());
					}
				}
				const AActor* Vise = Cc->TrouverCibleInteraction();
				return Echouer(FString::Printf(TEXT("Chez l'invité : hôte plaqué %d, message « %s » ; hôte pris par l'essai : %s ; visé : %s ; personnages à fiche joueur vus : %s"),
					Hc.IsValid() && Hc->GetArrestation()->EstPlaque(), *Cc->GetInfoCible().Message.ToString(), Hc.IsValid() ? *Hc->GetName() : TEXT("aucun"),
					Vise ? *Vise->GetName() : TEXT("rien"), *Vus));
			}
			// 10 demandes d'un coup : une seule action (chaque demande relance le maintien, aucune ne l'accélère)
			for (int32 I = 0; I < 10; ++I)
			{
				Cc->DebutInteraction();
			}
			NbArrestationsAvant = NbArrestations;
			Instant = Maintenant;
			SousEtape = 4;
			return false;
		case 4: // le serveur compte les 4 s
			if (!Hs.IsValid() || !Hs->GetArrestation()->EstMenotte())
			{
				if (Hs.IsValid() && !Hs->GetArrestation()->EstPlaque())
				{
					return Echouer(TEXT("L'hôte s'est relevé avant la fin des menottes (5 s au sol, 4 s de menottes : la marge est d'1 s, réseau compris)"));
				}
				return Maintenant - Instant > Arr.menottes_s + 2.0 && Echouer(TEXT("Pas d'arrestation après les menottes"));
			}
			{
				const double Duree = Maintenant - Instant;
				Verifier(Duree >= Arr.menottes_s - 0.1 && Duree <= Arr.menottes_s + 0.6, FString::Printf(TEXT("Menotté %.2f s après les demandes de l'invité (Arrestation.csv : %.1f s, aller simple compris)"), Duree, Arr.menottes_s));
				Verifier(NbArrestations == NbArrestationsAvant + 1, FString::Printf(TEXT("Une seule arrestation diffusée (%d)"), NbArrestations - NbArrestationsAvant));
			}
			Cc->FinInteraction();
			Instant = Maintenant;
			SousEtape = 5;
			return false;
		case 5: // S5 : l'invité voit l'hôte menotté à genoux (2 min 30, raccourcies pour l'essai) ; il succombe sur les deux écrans
		{
			if (!Hs.IsValid())
			{
				return Echouer(TEXT("L'hôte a disparu pendant qu'il était menotté"));
			}
			if (SousEtape2 == 0)
			{
				SousEtape2 = 1;
				const double Reste = Hs->GetArrestation()->GetFinSurPlace() - MondeH->GetGameState()->GetServerWorldTimeSeconds();
				Verifier(FMath::Abs(Reste - Arr.arrete_sur_place_s) <= 0.6, FString::Printf(TEXT("Menotté sur place pour %.0f s (Arrestation.csv)"), Reste));
				Hs->GetArrestation()->ServeurDefinirResteSurPlace(2.5f);
			}
			if (Hc.IsValid() && Hc->GetArrestation()->EstMenotte())
			{
				bVuMenotteChezInvite = true;
				// le compte à rebours raccourci arrive chez l'invité : la même fin que sur le serveur (heure du serveur)
				if (FMath::Abs(Hc->GetArrestation()->GetFinSurPlace() - Hs->GetArrestation()->GetFinSurPlace()) <= 0.2)
				{
					bVuGesteChezInvite = true;
				}
			}
			if (!Hs->GetArrestation()->EstSuccombe())
			{
				return Maintenant - Instant > 8.0 && Echouer(TEXT("L'hôte ne succombe pas"));
			}
			if (!Hc.IsValid() || !Hc->GetBlessure() || !Hc->GetBlessure()->EstMort())
			{
				return Maintenant - Instant > 10.0 && Echouer(TEXT("Chez l'invité, l'hôte n'a pas succombé"));
			}
			Verifier(bVuMenotteChezInvite, TEXT("L'invité a vu l'hôte menotté sur place"));
			Verifier(bVuGesteChezInvite, TEXT("Chez l'invité, le même compte à rebours que sur le serveur (heure du serveur)"));
			Verifier(Hs->GetInfoCible().Message.ToString().Contains(TEXT("succombé")), FString::Printf(TEXT("L'hôte lit son choix (« %s »)"), *Hs->GetInfoCible().Message.ToString()));
			Ancien = Hs.Get();
			// il choisit le QG (touche E)
			Hs->DebutInteraction();
			Hs->FinInteraction();
			Instant = Maintenant;
			SousEtape = 6;
			return false;
		}
		case 6: // l'hôte réapparaît à la planque ; l'ancien corps reste au sol
		{
			APawn* Hote = PCH.IsValid() ? PCH->GetPawn() : nullptr;
			if (!Hote || Hote == Ancien.Get())
			{
				return Maintenant - Instant > 3.0 && Echouer(TEXT("L'hôte n'est pas retourné au QG"));
			}
			Verifier(FVector::Dist2D(Hote->GetActorLocation(), FVector(HotPointT08a::XReseau + 3000.f, HotPointT08a::YReseau - 800.f, 0.f)) < 200.f, TEXT("L'hôte réapparaît à la planque"));
			Verifier(Ancien.IsValid() && Ancien->GetLifeSpan() > 0.f, FString::Printf(TEXT("Le corps reste au sol (%.0f s, Arrestation.csv : %.0f)"), Ancien.IsValid() ? Ancien->GetLifeSpan() : -1.f, Arr.corps_s));
			const AHotPointPersonnage* Neuf = Cast<AHotPointPersonnage>(Hote);
			Verifier(Neuf && !Neuf->GetArrestation()->EstImmobilise() && FMath::IsNearlyEqual(Neuf->GetSante(), Neuf->GetSanteMax()), TEXT("Neuf, libre, santé pleine"));
			Phase = EPhase::Fin;
			return true;
		}
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/** Une boîte de 1,5 m posée dans un monde, devant le pied de l'invité (la même dans le monde du serveur et dans celui de l'invité) */
	static AActor* PoserBoite(UWorld* Monde, const FVector& Pieds)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		AStaticMeshActor* Boite = Monde ? Monde->SpawnActor<AStaticMeshActor>(Pieds + FVector(200.f, 0.f, 75.f), FRotator::ZeroRotator) : nullptr;
		if (Boite && Cube)
		{
			Boite->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Boite->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Boite->SetActorScale3D(FVector(2.f, 3.f, 1.5f));
			Boite->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			// fixe : deux boîtes posées à part n'ont pas d'identité réseau ; mobile, l'invité jetterait les corrections reçues debout dessus et un
			// seul écart en donnerait vingt (CharacterMovementComponent.cpp, ClientAdjustPosition_Implementation : base relative introuvable)
			Boite->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
		}
		return Boite;
	}

	/** L'invité s'accroupit, rampe, se relève et grimpe une boîte de 1,5 m : le serveur fait pareil */
	bool SeDeplacer(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant les déplacements"));
		}
		const double T = Maintenant - DebutPhase;
		auto Pieds = [](const AHotPointPersonnage* Qui) { return Qui->GetActorLocation() - FVector(0.0, 0.0, Qui->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()); };
		switch (SousEtape)
		{
		case 0:
			Cc->BasculerAccroupi();
			SousEtape = 1;
			return false;
		case 1: // le serveur l'a accroupi ; puis il avance, Maj tenue
			if (T < 0.6)
			{
				return false;
			}
			Verifier(Cs->GetModeDeplacement() == EHotPointModeDeplacement::Accroupi, TEXT("Sur le serveur, l'invité est accroupi"));
			Cc->DefinirEntreesTest(1.f, 0.f, true);
			VitesseServeurMin = TNumericLimits<float>::Max();
			VitesseServeurVideMax = 0.f;
			SousEtape = 2;
			return false;
		case 2:
			if (T >= 1.4 && T < 2.6)
			{
				const float V = static_cast<float>(Cs->GetVelocity().Size2D());
				VitesseServeurMin = FMath::Min(VitesseServeurMin, V);
				VitesseServeurVideMax = FMath::Max(VitesseServeurVideMax, V);
				return false;
			}
			if (T < 2.6)
			{
				return false;
			}
			Verifier(FMath::Abs(VitesseServeurMin - Arr.accroupi_vitesse_cm_s) <= Arr.accroupi_vitesse_cm_s * 0.1f && FMath::Abs(VitesseServeurVideMax - Arr.accroupi_vitesse_cm_s) <= Arr.accroupi_vitesse_cm_s * 0.1f,
				FString::Printf(TEXT("Accroupi, sur le serveur : %.0f à %.0f cm/s (attendu %.0f)"), VitesseServeurMin, VitesseServeurVideMax, Arr.accroupi_vitesse_cm_s));
			Cc->CesserEntreesTest();
			Cc->BasculerRamper();
			SousEtape = 3;
			return false;
		case 3:
			if (T < 3.2)
			{
				return false;
			}
			Verifier(Cs->GetModeDeplacement() == EHotPointModeDeplacement::Rampe, TEXT("Sur le serveur, l'invité est couché"));
			Cc->DefinirEntreesTest(1.f, 0.f, true);
			VitesseServeurMin = TNumericLimits<float>::Max();
			VitesseServeurVideMax = 0.f;
			SousEtape = 4;
			return false;
		case 4:
			if (T >= 4.0 && T < 5.2)
			{
				const float V = static_cast<float>(Cs->GetVelocity().Size2D());
				VitesseServeurMin = FMath::Min(VitesseServeurMin, V);
				VitesseServeurVideMax = FMath::Max(VitesseServeurVideMax, V);
				return false;
			}
			if (T < 5.2)
			{
				return false;
			}
			Verifier(FMath::Abs(VitesseServeurMin - Arr.rampe_vitesse_cm_s) <= Arr.rampe_vitesse_cm_s * 0.15f && FMath::Abs(VitesseServeurVideMax - Arr.rampe_vitesse_cm_s) <= Arr.rampe_vitesse_cm_s * 0.15f,
				FString::Printf(TEXT("Couché, sur le serveur : %.0f à %.0f cm/s (attendu %.0f)"), VitesseServeurMin, VitesseServeurVideMax, Arr.rampe_vitesse_cm_s));
			Cc->CesserEntreesTest();
			Cc->BasculerRamper();
			SousEtape = 5;
			return false;
		case 5: // debout ; une boîte de 1,5 m devant lui, dans les deux mondes
			if (T < 5.9)
			{
				return false;
			}
			Verifier(Cs->GetModeDeplacement() == EHotPointModeDeplacement::Debout, TEXT("Sur le serveur, l'invité est debout"));
			PiedsAvant = Pieds(Cs.Get());
			BoiteServeur = PoserBoite(MondeH.Get(), PiedsAvant);
			BoiteInvite = PoserBoite(MondeI.Get(), PiedsAvant);
			CorrectionsAuDebut = MCc()->GetCorrectionsRecues();
			SousEtape = 6;
			return false;
		case 6:
			if (T < 6.3)
			{
				return false;
			}
			Cc->Jump();
			Instant = Maintenant;
			SousEtape = 7;
			return false;
		case 7:
			Cc->StopJumping();
			if (Cs->GetModeDeplacement() == EHotPointModeDeplacement::Grimpe)
			{
				bVuMenotteChezInvite = true; // ici : « vu grimper sur le serveur »
			}
			if (Maintenant - Instant < 2.2)
			{
				return false;
			}
			{
				const FVector PiedsServeur = Pieds(Cs.Get());
				const FVector PiedsInvite = Pieds(Cc.Get());
				Verifier(bVuMenotteChezInvite, TEXT("Le serveur l'a vu grimper (décidé de son côté, par les mêmes traces)"));
				Verifier(FMath::Abs(PiedsServeur.Z - (PiedsAvant.Z + 150.0)) < 15.0, FString::Printf(TEXT("Sur le serveur, en haut de la boîte (pieds à %.0f cm au-dessus du départ, attendu 150)"), PiedsServeur.Z - PiedsAvant.Z));
				Verifier(FMath::Abs(PiedsInvite.Z - (PiedsAvant.Z + 150.0)) < 15.0, FString::Printf(TEXT("Chez l'invité aussi (%.0f cm)"), PiedsInvite.Z - PiedsAvant.Z));
				const int32 Corrections = MCc()->GetCorrectionsRecues() - CorrectionsAuDebut;
				HotPointT08a::Ecrire(FString::Printf(TEXT("réseau : escalade de l'invité, %d correction(s)"), Corrections));
				Verifier(Corrections <= 3, FString::Printf(TEXT("Escalade en réseau : %d correction(s) (au plus 3)"), Corrections));
			}
			if (BoiteServeur.IsValid()) BoiteServeur->Destroy();
			if (BoiteInvite.IsValid()) BoiteInvite->Destroy();
			Phase = EPhase::Fin;
			return true;
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/** Mesure la vitesse au sol de l'invité sur le serveur et chez lui entre `De` et `A` secondes de la sous-étape */
	void NoterVitesses(double T, double De, double A)
	{
		if (T >= De && T <= A && Cs.IsValid() && Cc.IsValid())
		{
			VitesseServeurMin = FMath::Min(VitesseServeurMin, static_cast<float>(Cs->GetVelocity().Size2D()));
			VitesseServeurMaxi = FMath::Max(VitesseServeurMaxi, static_cast<float>(Cs->GetVelocity().Size2D()));
			VitesseInviteMaxi = FMath::Max(VitesseInviteMaxi, static_cast<float>(Cc->GetVelocity().Size2D()));
		}
	}

	void RemettreVitesses()
	{
		VitesseServeurMin = TNumericLimits<float>::Max();
		VitesseServeurMaxi = 0.f;
		VitesseInviteMaxi = 0.f;
	}

	/**
	 * S5 : l'invité, touché de face par l'hôte, tombe sur le dos (les deux écrans) ; il rampe en arrière à blesse_dos_cm_s (prédit chez lui,
	 * refait par le serveur), ne peut pas avancer, rampe sur le côté ; l'hôte le relève (E 5 s) : l'invité ne rampe plus pendant ce temps,
	 * puis se relève (geste immobile), puis marche ; corrections comptées
	 */
	bool Blesser(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant l'essai des blessés"));
		}
		const double T = Maintenant - Instant;
		switch (SousEtape)
		{
		case 0:
			Cs->GetComposantSante()->RecevoirDegats(1000.f, EstDedie() ? nullptr : Hs.Get());
			Instant = Maintenant;
			SousEtape = 1;
			return false;
		case 1: // à terre sur les deux écrans, sur le dos (sur le ventre sans auteur, serveur dédié), figé pendant la chute
			if (!Cc->EstATerre() || (!EstDedie() && !Hc.IsValid()) || T < Arr.blesse_chute_s + 0.3)
			{
				return T > 4.0 && Echouer(TEXT("« À terre » n'arrive pas chez l'invité"));
			}
			if (EstDedie())
			{
				Verifier(MondeH->GetNetMode() == NM_DedicatedServer, TEXT("Serveur dédié"));
				Verifier(!Cs->GetBlessure()->EstSurLeDos() && !Cc->GetBlessure()->EstSurLeDos(), TEXT("Sans auteur : sur le ventre, sur le serveur dédié et chez l'invité"));
				Verifier(Cs->GetBlessure()->GetAnimationJouee() == nullptr, TEXT("Le serveur dédié ne joue aucun geste (il garde l'état)"));
				Verifier(Cc->GetBlessure()->GetGesteCorps() == EHotPointGesteCorps::ATerre || Cc->GetBlessure()->GetGesteCorps() == EHotPointGesteCorps::Chute, TEXT("L'invité joue le geste du blessé"));
				CorrectionsAuDebut = MCc()->GetCorrectionsRecues();
				RemettreVitesses();
				Cc->DefinirEntreesTest(1.f, 0.f, false);
				Instant = Maintenant;
				SousEtape = 20;
				return false;
			}
			Verifier(Cs->GetBlessure()->EstSurLeDos() && Cc->GetBlessure()->EstSurLeDos(), TEXT("Touché de face : sur le dos, sur le serveur et chez l'invité"));
			Verifier(Cc->GetModeDeplacement() == EHotPointModeDeplacement::Rampe && FMath::IsNearlyEqual(Cc->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), Arr.accroupi_demi_hauteur_cm, 1.f),
				TEXT("Chez l'invité : couché, capsule couchée"));
			CorrectionsAuDebut = MCc()->GetCorrectionsRecues();
			RemettreVitesses();
			Cc->DefinirEntreesTest(-1.f, 0.f, false);
			Instant = Maintenant;
			SousEtape = 2;
			return false;
		case 2: // en arrière, sur le dos : blesse_dos_cm_s
			NoterVitesses(T, 0.8, 2.8);
			if (T < 3.0)
			{
				return false;
			}
			Verifier(FMath::Abs(VitesseServeurMin - Arr.blesse_dos_cm_s) <= Arr.blesse_dos_cm_s * 0.15f && FMath::Abs(VitesseServeurMaxi - Arr.blesse_dos_cm_s) <= Arr.blesse_dos_cm_s * 0.15f,
				FString::Printf(TEXT("Sur le dos, en arrière : le SERVEUR le fait ramper à %.0f à %.0f cm/s (Arrestation.csv : %.0f)"), VitesseServeurMin, VitesseServeurMaxi, Arr.blesse_dos_cm_s));
			Verifier(VitesseInviteMaxi <= Arr.blesse_dos_cm_s * 1.15f, FString::Printf(TEXT("Chez l'invité, pareil (%.0f cm/s au plus)"), VitesseInviteMaxi));
			RemettreVitesses();
			Cc->DefinirEntreesTest(1.f, 0.f, false);
			Instant = Maintenant;
			SousEtape = 3;
			return false;
		case 3: // en avant, sur le dos : interdit
			NoterVitesses(T, 0.6, 1.8);
			if (T < 2.0)
			{
				return false;
			}
			Verifier(VitesseServeurMaxi <= 5.f, FString::Printf(TEXT("Sur le dos, en avant : il n'avance pas (%.0f cm/s sur le serveur)"), VitesseServeurMaxi));
			RemettreVitesses();
			Cc->DefinirEntreesTest(0.f, 1.f, false);
			Instant = Maintenant;
			SousEtape = 4;
			return false;
		case 4: // sur le côté
			NoterVitesses(T, 0.8, 2.3);
			if (T < 2.5)
			{
				return false;
			}
			Verifier(FMath::Abs(VitesseServeurMaxi - Arr.blesse_cote_cm_s) <= Arr.blesse_cote_cm_s * 0.15f, FString::Printf(TEXT("Sur le côté : %.0f cm/s sur le serveur (Arrestation.csv : %.0f)"), VitesseServeurMaxi, Arr.blesse_cote_cm_s));
			{
				const int32 Corrections = MCc()->GetCorrectionsRecues() - CorrectionsAuDebut;
				HotPointT08a::Ecrire(FString::Printf(TEXT("réseau : %d correction(s) en ~8 s de ramper blessé"), Corrections));
				Verifier(Corrections <= 6, FString::Printf(TEXT("Ramper à terre en réseau : %d correction(s) (au plus 6)"), Corrections));
			}
			// l'hôte vient le relever : à côté de lui, le regard sur lui
			Cc->DefinirEntreesTest(-1.f, 0.f, false);
			Hs->SetActorLocationAndRotation(Cs->GetActorLocation() + FVector(-110.f, 0.f, Ligne.demi_hauteur_capsule_cm - Arr.accroupi_demi_hauteur_cm), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
			if (PCH.IsValid()) PCH->SetControlRotation(FRotator(-35.f, 0.f, 0.f));
			Instant = Maintenant;
			SousEtape = 5;
			return false;
		case 5: // l'hôte voit « Relever » et maintient E
			if (T < 0.5)
			{
				return false;
			}
			if (!Hs->GetInfoCible().Message.ToString().Contains(TEXT("Relever")))
			{
				return T > 3.0 && Echouer(FString::Printf(TEXT("L'hôte ne voit pas « Relever » (il voit « %s »)"), *Hs->GetInfoCible().Message.ToString()));
			}
			Hs->DebutInteraction();
			RemettreVitesses();
			Instant = Maintenant;
			SousEtape = 6;
			return false;
		case 6: // pendant le relevé : tenu, il ne rampe plus ; l'hôte a les mains occupées (vu chez l'invité)
			NoterVitesses(T, 0.8, 4.0);
			if (T >= 1.0 && !bVuGesteChezInvite && Hc.IsValid() && Hc->GetBlessure()->GetGesteMains() == EHotPointGesteMains::Relever && Cc->GetBlessure()->EstTenu())
			{
				bVuGesteChezInvite = true;
			}
			if (Cs->EstATerre())
			{
				return T > Arr.blesse_relever_s + 8.0 && Echouer(TEXT("L'invité n'est pas relevé"));
			}
			{
				FHotPointLigneSante LigneSante;
				const float Attendu = HotPointTablesJeu::TrouverSante(LigneSante) ? LigneSante.releve_allie_s : 5.f;
				Verifier(FMath::Abs(T - Attendu) <= 0.6, FString::Printf(TEXT("Relevé par l'hôte en %.1f s (Sante.csv : %.0f)"), T, Attendu));
			}
			Verifier(VitesseServeurMaxi <= 5.f, FString::Printf(TEXT("Tenu par l'hôte : il ne rampe plus (%.0f cm/s sur le serveur)"), VitesseServeurMaxi));
			Verifier(bVuGesteChezInvite, TEXT("Chez l'invité : l'hôte relève (mains occupées), lui est tenu"));
			Hs->FinInteraction();
			RemettreVitesses();
			Cc->DefinirEntreesTest(1.f, 0.f, false);
			Instant = Maintenant;
			SousEtape = 7;
			return false;
		case 7: // il se relève (immobile), puis il marche
			if (T < Arr.blesse_relever_s - 0.3)
			{
				NoterVitesses(T, 0.2, Arr.blesse_relever_s - 0.4);
				return false;
			}
			if (SousEtape2 == 0)
			{
				SousEtape2 = 1;
				Verifier(VitesseServeurMaxi <= 5.f, FString::Printf(TEXT("Pendant qu'il se relève : immobile (%.0f cm/s)"), VitesseServeurMaxi));
				RemettreVitesses();
			}
			NoterVitesses(T, Arr.blesse_relever_s + 1.0, Arr.blesse_relever_s + 2.5);
			if (T < Arr.blesse_relever_s + 2.7)
			{
				return false;
			}
			Verifier(VitesseServeurMaxi >= Ligne.vitesse_marche_cm_s * 0.9f, FString::Printf(TEXT("Relevé : il marche de nouveau (%.0f cm/s ; serveur accroupi %d veut %d, invité accroupi %d veut %d, à terre %d/%d)"), VitesseServeurMaxi,
				Cs->bIsCrouched, MCs()->bWantsToCrouch, Cc->bIsCrouched, MCc()->bWantsToCrouch, Cs->EstATerre(), Cc->EstATerre()));
			Cc->CesserEntreesTest();
			Phase = EPhase::Fin;
			return true;
		case 20: // serveur dédié : sur le ventre, en avant
			NoterVitesses(T, 0.8, 2.8);
			if (T < 3.0)
			{
				return false;
			}
			Verifier(FMath::Abs(VitesseServeurMaxi - Arr.blesse_ventre_cm_s) <= Arr.blesse_ventre_cm_s * 0.15f && VitesseServeurMin >= Arr.blesse_ventre_cm_s * 0.85f,
				FString::Printf(TEXT("Serveur dédié : sur le ventre, en avant à %.0f à %.0f cm/s (Arrestation.csv : %.0f)"), VitesseServeurMin, VitesseServeurMaxi, Arr.blesse_ventre_cm_s));
			RemettreVitesses();
			Cc->DefinirEntreesTest(-1.f, 0.f, false);
			Instant = Maintenant;
			SousEtape = 21;
			return false;
		case 21: // en arrière, sur le ventre : rien
			NoterVitesses(T, 0.6, 1.8);
			if (T < 2.0)
			{
				return false;
			}
			Verifier(VitesseServeurMaxi <= 5.f, FString::Printf(TEXT("Serveur dédié : sur le ventre, en arrière, rien (%.0f cm/s)"), VitesseServeurMaxi));
			{
				const int32 Corrections = MCc()->GetCorrectionsRecues() - CorrectionsAuDebut;
				HotPointT08a::Ecrire(FString::Printf(TEXT("réseau (serveur dédié) : %d correction(s) en ~5 s de ramper blessé"), Corrections));
				Verifier(Corrections <= 5, FString::Printf(TEXT("Serveur dédié : %d correction(s) (au plus 5)"), Corrections));
			}
			Cc->CesserEntreesTest();
			Phase = EPhase::Fin;
			return true;
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/** S5 (12/11) : donne exactement ces soins au sac d'un personnage (serveur) */
	void RemplirSac(AHotPointPersonnage* Qui, int32 NbPansements, int32 NbInjecteurs, int32 NbTrousses)
	{
		UHotPointSac* Sac = UHotPointSac::De(Qui);
		if (!Sac)
		{
			if (UHotPointSacs* Sacs = UHotPointSacs::Get(MondeH.Get()))
			{
				Sac = Sacs->Equiper(Qui);
			}
		}
		if (!Sac)
		{
			return;
		}
		for (const FName& Soin : UHotPointSoins::SoinsDuSac())
		{
			Sac->ServeurRetirer(Soin, 99);
		}
		Sac->RecevoirObjet(TEXT("PANSEMENT"), NbPansements);
		Sac->RecevoirObjet(TEXT("AUTOINJECTEUR"), NbInjecteurs);
		Sac->RecevoirObjet(TEXT("TROUSSE_SOINS"), NbTrousses);
	}

	static int32 CombienSoin(const AHotPointPersonnage* Qui, const TCHAR* Objet)
	{
		const UHotPointSac* Sac = UHotPointSac::De(Qui);
		return Sac ? Sac->GetContenu().Combien(Objet) : -1;
	}

	/**
	 * S5 (12/11), les soins en réseau (50 ms, 1 % de pertes) : l'invité court, appuie sur H : le pansement ralentit sa marche tout de suite chez
	 * lui (prévu) ET sur le serveur (le soin voyage avec chaque mouvement) ; +15 à la fin, retiré du sac ; corrections comptées. Un soin prévu
	 * que le serveur refuse (la trousse retirée du sac au même instant) : oublié chez l'invité, aucune santé rendue. La trousse : immobile et à
	 * genoux sur les deux écrans ; un coup du serveur la coupe, la trousse reste dans le sac, l'invité repart
	 */
	bool Soigner(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant l'essai des soins"));
		}
		const double T = Maintenant - Instant;
		FHotPointLigneSoin Pansement;
		FHotPointLigneSoin Trousse;
		UHotPointSoins::TrouverLigne(TEXT("PANSEMENT"), Pansement);
		UHotPointSoins::TrouverLigne(TEXT("TROUSSE_SOINS"), Trousse);
		const float Marche = Cs->GetCharacterMovement()->MaxWalkSpeed * Pansement.vitesse_pct / 100.f;
		switch (SousEtape)
		{
		case 0:
			RemplirSac(Cs.Get(), 1, 0, 1);
			Cs->GetComposantSante()->ServeurRemettreDebout(50.f, nullptr, false);
			Cc->DefinirEntreesTest(1.f, 0.f, true);
			Instant = Maintenant;
			SousEtape = 1;
			return false;
		case 1: // l'invité voit sa santé et son sac, et court ; il appuie sur H
			if (T < 1.2 || !FMath::IsNearlyEqual(Cc->GetSante(), 50.f) || CombienSoin(Cc.Get(), TEXT("PANSEMENT")) != 1 || CombienSoin(Cc.Get(), TEXT("TROUSSE_SOINS")) != 1)
			{
				return T > 6.0 && Echouer(FString::Printf(TEXT("L'invité ne voit pas sa santé (%.0f) ou son sac (%d pansement, %d trousse)"), Cc->GetSante(), CombienSoin(Cc.Get(), TEXT("PANSEMENT")), CombienSoin(Cc.Get(), TEXT("TROUSSE_SOINS"))));
			}
			Verifier(Cc->GetVelocity().Size2D() > Cc->GetCharacterMovement()->MaxWalkSpeed + 50.f, FString::Printf(TEXT("Avant le soin, l'invité court (%.0f cm/s)"), Cc->GetVelocity().Size2D()));
			CorrectionsAuDebut = MCc()->GetCorrectionsRecues();
			Cc->GetSoins()->DemanderSoin();
			Verifier(Cc->GetSoins()->GetSoinEffectif() == TEXT("PANSEMENT"), TEXT("H chez l'invité : le pansement, prévu tout de suite (sans attendre le serveur)"));
			RemettreVitesses();
			Instant = Maintenant;
			SousEtape = 2;
			return false;
		case 2: // il marche pendant le soin, sur les deux machines ; +15 à la fin, le pansement quitte le sac
			NoterVitesses(T, 0.6, 1.8);
			if (T < Pansement.duree_s + 0.6)
			{
				return false;
			}
			Verifier(FMath::Abs(VitesseServeurMaxi - Marche) <= Marche * 0.1f && VitesseServeurMin >= Marche * 0.85f && FMath::Abs(VitesseInviteMaxi - Marche) <= Marche * 0.1f,
				FString::Printf(TEXT("Pendant le soin, Maj tenue : serveur %.0f à %.0f cm/s, invité %.0f au plus (marche à %.0f %% : %.0f)"), VitesseServeurMin, VitesseServeurMaxi, VitesseInviteMaxi, Pansement.vitesse_pct, Marche));
			Verifier(FMath::IsNearlyEqual(Cs->GetSante(), 50.f + Pansement.soin_pv) && FMath::IsNearlyEqual(Cc->GetSante(), 50.f + Pansement.soin_pv),
				FString::Printf(TEXT("Fin du soin : santé %.0f sur le serveur, %.0f chez l'invité (+%.0f)"), Cs->GetSante(), Cc->GetSante(), Pansement.soin_pv));
			Verifier(CombienSoin(Cs.Get(), TEXT("PANSEMENT")) == 0 && Cs->GetSoins()->GetNbReussis() >= 1, TEXT("Le pansement a quitté le sac (serveur)"));
			{
				const int32 Corrections = MCc()->GetCorrectionsRecues() - CorrectionsAuDebut;
				HotPointT08a::Ecrire(FString::Printf(TEXT("réseau : %d correction(s) pendant un pansement en courant (ralenti prévu)"), Corrections));
				Verifier(Corrections <= 1, FString::Printf(TEXT("Pansement : %d correction(s) (au plus 1)"), Corrections));
			}
			// le soin prévu que le serveur refuse : la trousse quitte le sac sur le serveur au moment où l'invité appuie sur H
			Cc->DefinirEntreesTest(-1.f, 0.f, true);
			Instant = Maintenant;
			SousEtape = 3;
			return false;
		case 3:
			if (T < 1.0)
			{
				return false;
			}
			RefusSoinsAvant = Cs->GetSoins()->GetNbRefus();
			CorrectionsAuDebut = MCc()->GetCorrectionsRecues();
			Cs->FindComponentByClass<UHotPointSac>()->ServeurRetirer(TEXT("TROUSSE_SOINS"), 1);
			Cc->GetSoins()->DemanderSoin();
			Verifier(Cc->GetSoins()->GetSoinEffectif() == TEXT("TROUSSE_SOINS"), TEXT("L'invité voit encore la trousse : il la prévoit"));
			Instant = Maintenant;
			SousEtape = 4;
			return false;
		case 4:
			if (T < 1.2)
			{
				return false;
			}
			Verifier(Cs->GetSoins()->GetNbRefus() == RefusSoinsAvant + 1 && !Cs->GetSoins()->EstEnSoin(), TEXT("Le serveur refuse (plus de trousse), écrit au journal"));
			Verifier(Cc->GetSoins()->GetSoinEffectif().IsNone() && FMath::IsNearlyEqual(Cc->GetSante(), 50.f + Pansement.soin_pv), TEXT("Chez l'invité : le soin prévu est oublié, aucune santé rendue"));
			Verifier(Cc->GetVelocity().Size2D() > Cc->GetCharacterMovement()->MaxWalkSpeed + 50.f, FString::Printf(TEXT("L'invité court de nouveau (%.0f cm/s)"), Cc->GetVelocity().Size2D()));
			{
				const int32 Corrections = MCc()->GetCorrectionsRecues() - CorrectionsAuDebut;
				HotPointT08a::Ecrire(FString::Printf(TEXT("réseau : %d correction(s) pour un soin prévu puis refusé"), Corrections));
				Verifier(Corrections <= 1, FString::Printf(TEXT("Soin refusé : %d correction(s) (au plus 1)"), Corrections));
			}
			// la trousse : santé 30, une trousse
			Cc->CesserEntreesTest();
			RemplirSac(Cs.Get(), 0, 0, 1);
			Cs->GetComposantSante()->ServeurRemettreDebout(30.f, nullptr, false);
			Instant = Maintenant;
			SousEtape = 5;
			return false;
		case 5:
			if (T < 0.8 || !FMath::IsNearlyEqual(Cc->GetSante(), 30.f) || CombienSoin(Cc.Get(), TEXT("TROUSSE_SOINS")) != 1)
			{
				return T > 5.0 && Echouer(TEXT("L'invité ne voit pas sa trousse ou sa santé"));
			}
			CorrectionsAuDebut = MCc()->GetCorrectionsRecues();
			Cc->DefinirEntreesTest(-1.f, 0.f, true);
			Cc->GetSoins()->DemanderSoin();
			RemettreVitesses();
			Instant = Maintenant;
			SousEtape = 6;
			return false;
		case 6: // à genoux, immobile, sur les deux écrans ; puis un coup du serveur coupe la trousse
			NoterVitesses(T, 0.4, 1.5);
			if (T < 1.6)
			{
				return false;
			}
			Verifier(VitesseServeurMaxi <= 5.f && VitesseInviteMaxi <= 5.f, FString::Printf(TEXT("Trousse : immobile malgré Z et Maj (serveur %.0f, invité %.0f cm/s)"), VitesseServeurMaxi, VitesseInviteMaxi));
			Verifier(Cs->GetSoins()->GetSoinEnCours() == TEXT("TROUSSE_SOINS") && Cs->GetBlessure()->GetGesteCorps() == EHotPointGesteCorps::Soin && Cc->GetBlessure()->GetGesteCorps() == EHotPointGesteCorps::Soin,
				TEXT("À genoux devant la trousse : vu par l'hôte et chez l'invité"));
			{
				const UStaticMeshComponent* Objet = Cs->GetSoins()->GetObjetTenu();
				Verifier(Objet && Objet->IsVisible() && Objet->GetStaticMesh() && Objet->GetStaticMesh()->GetName() == TEXT("SM_FirstAidKit1_01"), TEXT("L'hôte voit la trousse du pack posée au sol"));
			}
			Cs->GetComposantSante()->RecevoirDegats(10.f, Hs.Get());
			Instant = Maintenant;
			SousEtape = 7;
			return false;
		case 7:
			if (Cs->GetSoins()->EstEnSoin() || !Cc->GetSoins()->GetSoinEffectif().IsNone())
			{
				return T > 2.0 && Echouer(TEXT("Le coup ne coupe pas la trousse (serveur ou invité)"));
			}
			if (T < 1.5)
			{
				return false;
			}
			Verifier(CombienSoin(Cs.Get(), TEXT("TROUSSE_SOINS")) == 1 && FMath::IsNearlyEqual(Cs->GetSante(), 20.f), FString::Printf(TEXT("Coupée : la trousse reste dans le sac, rien rendu (santé %.0f)"), Cs->GetSante()));
			Verifier(Cc->GetVelocity().Size2D() > Cc->GetCharacterMovement()->MaxWalkSpeed + 50.f, FString::Printf(TEXT("L'invité repart (%.0f cm/s)"), Cc->GetVelocity().Size2D()));
			Verifier(!Cc->GetSoins()->ServeurCommencer() && FMath::IsNearlyEqual(Cc->GetSante(), 20.f), TEXT("Un client ne se soigne pas lui-même (seul le serveur décide)"));
			{
				const int32 Corrections = MCc()->GetCorrectionsRecues() - CorrectionsAuDebut;
				HotPointT08a::Ecrire(FString::Printf(TEXT("réseau : %d correction(s) pendant la trousse coupée par un coup"), Corrections));
				Verifier(Corrections <= 1, FString::Printf(TEXT("Trousse coupée : %d correction(s) (au plus 1)"), Corrections));
			}
			Cc->CesserEntreesTest();
			Phase = EPhase::Fin;
			return true;
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/** L'hôte vu par l'invité (cherché de nouveau : il peut disparaître et revenir avec la portée du réseau) */
	AHotPointPersonnage* HoteChezInvite() const
	{
		UWorld* MI = MondeI.Get();
		if (!MI || !Cc.IsValid())
		{
			return nullptr;
		}
		// l'hôte chez l'invité : l'autre personnage voleur (le policier posé est de la police)
		for (TActorIterator<AHotPointPersonnage> It(MI); It; ++It)
		{
			const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(*It);
			if (*It != Cc.Get() && Etat && Etat->GetEquipe() == EHotPointEquipe::Bandit)
			{
				return *It;
			}
		}
		return nullptr;
	}

	/**
	 * S5, arrivée en cours de partie (comme T06a.Rattrapage : hors de portée du réseau, puis de retour) : l'invité est à 400 m quand l'hôte est
	 * menotté ; il revient : l'hôte arrive chez lui déjà menotté, à genoux, avec le bon compte à rebours et le bon geste
	 */
	bool Rattraper(double Maintenant)
	{
		if (!Tous() || !PolicierPose.IsValid())
		{
			return Echouer(TEXT("Un personnage a disparu pendant le rattrapage"));
		}
		const double T = Maintenant - Instant;
		switch (SousEtape)
		{
		case 0: // l'invité part à 400 m
			Cs->SetActorLocation(Cs->GetActorLocation() + FVector(0.f, 40000.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			Instant = Maintenant;
			SousEtape = 1;
			return false;
		case 1: // l'hôte n'existe plus chez l'invité (hors de portée) ; il est plaqué et menotté pendant ce temps
			if (HoteChezInvite() != nullptr && T < 6.0)
			{
				return false;
			}
			Verifier(HoteChezInvite() == nullptr, TEXT("À 400 m, l'hôte n'est plus envoyé à l'invité (portée du réseau)"));
			Verifier(Hs->GetArrestation()->ServeurPlaquer(PolicierPose.Get(), MondeH->GetTimeSeconds()) && Hs->GetArrestation()->ServeurMenotter(PolicierPose.Get()), TEXT("L'hôte est menotté pendant que l'invité est loin"));
			Instant = Maintenant;
			SousEtape = 2;
			return false;
		case 2: // après 3 s, l'invité revient à 3 m
			if (T < 3.0)
			{
				return false;
			}
			Cs->SetActorLocation(Hs->GetActorLocation() - FVector(300.f, 0.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			Instant = Maintenant;
			SousEtape = 3;
			return false;
		case 3: // l'hôte arrive chez l'invité : menotté, le même compte à rebours, à genoux
		{
			AHotPointPersonnage* Vu = HoteChezInvite();
			if (!Vu || !Vu->GetArrestation()->EstMenotte() || T < 1.5)
			{
				return T > 8.0 && Echouer(TEXT("L'hôte menotté n'arrive pas chez l'invité qui revient"));
			}
			const double ResteServeur = Hs->GetArrestation()->GetFinSurPlace() - MondeH->GetGameState()->GetServerWorldTimeSeconds();
			const double ResteInvite = Vu->GetArrestation()->GetFinSurPlace() - MondeI->GetGameState()->GetServerWorldTimeSeconds();
			Verifier(FMath::Abs(ResteServeur - ResteInvite) <= 0.5, FString::Printf(TEXT("Arrivé en cours : le même compte à rebours (serveur %.1f s, invité %.1f s)"), ResteServeur, ResteInvite));
			Verifier(Vu->GetBlessure()->GetGesteCorps() == EHotPointGesteCorps::Menotte, TEXT("Arrivé en cours : il le voit à genoux, menotté (geste)"));
			Verifier(Vu->GetCharacterMovement()->MovementMode == MOVE_None || Vu->GetVelocity().Size2D() < 1.f, TEXT("Arrivé en cours : immobile"));
			Hs->GetArrestation()->ServeurLiberer();
			if (PolicierPose.IsValid())
			{
				PolicierPose->Destroy();
			}
			Phase = EPhase::Fin;
			return true;
		}
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/**
	 * S5 : l'hôte (voleur recherché) est plaqué puis menotté par un policier posé ; l'invité (un autre voleur) voit « Libérer », maintient E :
	 * le serveur compte les 5 s ; l'hôte est libéré (50 de santé, protégé, toujours recherché), vu des deux côtés
	 */
	bool Liberer(double Maintenant)
	{
		if (!Tous() || !PolicierPose.IsValid())
		{
			return Echouer(TEXT("Un personnage a disparu pendant la libération"));
		}
		UHotPointPrison* Prison = UHotPointPrison::Get(MondeH.Get());
		const double T = Maintenant - Instant;
		switch (SousEtape)
		{
		case 0:
			Verifier(Hs->GetArrestation()->ServeurPlaquer(PolicierPose.Get(), MondeH->GetTimeSeconds()) && Hs->GetArrestation()->ServeurMenotter(PolicierPose.Get()), TEXT("L'hôte est plaqué puis menotté par le policier posé"));
			LiberationsAvant = Prison ? Prison->GetNbLiberations() : 0;
			// client tricheur : une libération demandée à 2 m passés (l'invité est à 2 m 00 du policier, 2 m de l'hôte... on le pousse à 5 m)
			if (Prison)
			{
				const FVector Avant = Cs->GetActorLocation();
				Cs->SetActorLocation(Hs->GetActorLocation() - FVector(500.f, 0.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
				const int32 RefusAvant = Prison->GetNbRefus();
				Verifier(!Hs->GetArrestation()->ServeurLibererPar(Cs.Get()) && Prison->GetNbRefus() == RefusAvant + 1 && Hs->GetArrestation()->EstMenotte(), TEXT("Une libération demandée à 5 m : refusée par le serveur, écrite au journal"));
				Cs->SetActorLocation(Avant, false, nullptr, ETeleportType::TeleportPhysics);
			}
			Instant = Maintenant;
			SousEtape = 1;
			return false;
		case 1: // l'invité voit l'hôte menotté ; il s'approche (1,2 m), le regard sur lui
			if (!Hc.IsValid() || !Hc->GetArrestation()->EstMenotte())
			{
				return T > 3.0 && Echouer(TEXT("Chez l'invité, l'hôte n'est pas menotté"));
			}
			Cs->SetActorLocationAndRotation(Hs->GetActorLocation() - FVector(120.f, 0.f, 0.f), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
			if (PCCs.IsValid()) PCCs->SetControlRotation(FRotator(-20.f, 0.f, 0.f));
			if (PCC.IsValid()) PCC->SetControlRotation(FRotator(-20.f, 0.f, 0.f));
			Instant = Maintenant;
			SousEtape = 2;
			return false;
		case 2:
			if (T < 1.0)
			{
				return false;
			}
			if (!Cc->GetInfoCible().Message.ToString().Contains(TEXT("Libérer")))
			{
				return T > 4.0 && Echouer(FString::Printf(TEXT("L'invité ne voit pas « Libérer » (il voit « %s »)"), *Cc->GetInfoCible().Message.ToString()));
			}
			Cc->DebutInteraction();
			Instant = Maintenant;
			SousEtape = 3;
			return false;
		case 3: // le serveur compte les 5 s ; pendant ce temps, l'invité a les mains occupées (« Libérer »)
			if (!bVuGesteChezInvite && Cs->GetBlessure()->GetGesteMains() == EHotPointGesteMains::Liberer && Hs->GetBlessure()->EstTenu())
			{
				bVuGesteChezInvite = true;
			}
			if (Hs->GetArrestation()->EstMenotte())
			{
				return T > Arr.liberation_s + 3.0 && Echouer(TEXT("L'hôte n'est pas libéré"));
			}
			Verifier(T >= Arr.liberation_s - 0.1 && T <= Arr.liberation_s + 0.7, FString::Printf(TEXT("Libéré %.2f s après la demande (Arrestation.csv : %.0f s, aller simple compris)"), T, Arr.liberation_s));
			Verifier(bVuGesteChezInvite, TEXT("Pendant la libération : l'invité a les mains occupées, l'hôte est tenu"));
			Verifier(FMath::IsNearlyEqual(Hs->GetSante(), Arr.liberation_sante) && Hs->GetArrestation()->EstProtege(), FString::Printf(TEXT("Libéré : santé %.0f (Arrestation.csv : %.0f), protégé du plaquage"), Hs->GetSante(), Arr.liberation_sante));
			Verifier(AHotPointEtatJoueur::De(Hs.Get()) && AHotPointEtatJoueur::De(Hs.Get())->EstRecherche(), TEXT("Libéré : toujours recherché (GAME_DESIGN §9)"));
			Verifier(Prison && Prison->GetNbLiberations() == LiberationsAvant + 1, TEXT("« Libéré » diffusé une fois"));
			Cc->FinInteraction();
			Instant = Maintenant;
			SousEtape = 4;
			return false;
		case 4: // chez l'invité : l'hôte n'est plus menotté, il se relève depuis les genoux
			if (!Hc.IsValid() || Hc->GetArrestation()->EstMenotte())
			{
				return T > 2.0 && Echouer(TEXT("Chez l'invité, l'hôte est toujours menotté"));
			}
			Verifier(Hc->GetBlessure()->EstEnRelevement(), TEXT("Chez l'invité : l'hôte se relève"));
			if (PolicierPose.IsValid())
			{
				PolicierPose->Destroy();
			}
			Phase = EPhase::Fin;
			return true;
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/**
	 * T133 : l'hôte (recherché) est menotté puis envoyé en cellule ; chez l'invité (un complice) la cage, le détenu, sa peine et la grille
	 * fermée arrivent ; il va à la porte, voit « Forcer la grille », tient E : le serveur compte 8 s, ouvre, libère ; chez lui aussi.
	 */
	bool Enfermer(double Maintenant)
	{
		if (!Tous() || !PolicierPose.IsValid())
		{
			return Echouer(TEXT("Un personnage a disparu pendant la mise en cellule"));
		}
		const double T = Maintenant - Instant;
		AHotPointCellule* Cage = CelluleServeur.Get();
		AHotPointCellule* CageInvite = nullptr;
		if (MondeI.IsValid())
		{
			for (TActorIterator<AHotPointCellule> It(MondeI.Get()); It; ++It)
			{
				CageInvite = *It;
			}
		}
		if (SousEtape > 0 && !Cage)
		{
			return Echouer(TEXT("La cellule a disparu du serveur"));
		}
		switch (SousEtape)
		{
		case 0:
		{
			FActorSpawnParameters Param;
			Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Cage = MondeH->SpawnActor<AHotPointCellule>(FVector(HotPointT08a::XReseau + 700.f, HotPointT08a::YReseau, 0.f), FRotator::ZeroRotator, Param);
			if (!Cage)
			{
				return Echouer(TEXT("Cellule impossible"));
			}
			CelluleServeur = Cage;
			Verifier(Hs->GetArrestation()->ServeurPlaquer(PolicierPose.Get(), MondeH->GetTimeSeconds()) && Hs->GetArrestation()->ServeurMenotter(PolicierPose.Get()), TEXT("L'hôte est plaqué puis menotté par le policier posé"));
			Hs->GetArrestation()->ServeurConfirmerArrestation();
			Verifier(Hs->GetArrestation()->EstEnCellule() && Cage->GetNbDetenus() == 1, TEXT("Pas libéré : il est en cellule (serveur)"));
			Cage->Interagir(Cs.Get());
			Verifier(!Cage->EstPorteOuverte(), TEXT("Une demande de loin ne force pas la grille"));
			Instant = Maintenant;
			SousEtape = 1;
			return false;
		}
		case 1:
		{
			const bool bRecu = CageInvite && CageInvite->GetNbDetenus() == 1 && Hc.IsValid() && Hc->GetArrestation()->EstEnCellule()
				&& FVector::Dist2D(Hc->GetActorLocation(), Cage->GetActorLocation()) <= 150.f;
			if (!bRecu)
			{
				return T > 5.0 && Echouer(FString::Printf(TEXT("Chez l'invité : %d détenu(s) dans la cage, hôte %s, à %.0f cm d'elle"), CageInvite ? static_cast<int32>(CageInvite->GetNbDetenus()) : -1,
					Hc.IsValid() && Hc->GetArrestation()->EstEnCellule() ? TEXT("en cellule") : TEXT("pas en cellule"), Hc.IsValid() ? FVector::Dist2D(Hc->GetActorLocation(), Cage->GetActorLocation()) : -1.0));
			}
			const AGameStateBase* EtatInvite = MondeI->GetGameState();
			const double Peine = Hc->GetArrestation()->GetFinCellule() - (EtatInvite ? EtatInvite->GetServerWorldTimeSeconds() : 0.0);
			Verifier(!CageInvite->EstPorteOuverte() && Peine > 170.0 && Peine <= 181.0, FString::Printf(TEXT("Chez l'invité : grille fermée, %.0f s de peine"), Peine));
			const FVector Porte = Cage->GetActorLocation() + FVector(0.f, AHotPointCellule::DemiCoteCm + 70.f, Ligne.demi_hauteur_capsule_cm + 3.f);
			Cs->SetActorLocationAndRotation(Porte, FRotator(0.f, -90.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			Cs->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			if (PCCs.IsValid()) PCCs->SetControlRotation(FRotator(-10.f, -90.f, 0.f));
			if (PCC.IsValid()) PCC->SetControlRotation(FRotator(-10.f, -90.f, 0.f));
			Instant = Maintenant;
			SousEtape = 2;
			return false;
		}
		case 2:
			if (T < 1.0)
			{
				return false;
			}
			if (!Cc->GetInfoCible().Message.ToString().Contains(TEXT("Forcer")))
			{
				return T > 4.0 && Echouer(FString::Printf(TEXT("L'invité ne voit pas « Forcer la grille » (il voit « %s »)"), *Cc->GetInfoCible().Message.ToString()));
			}
			Cc->DebutInteraction();
			Instant = Maintenant;
			SousEtape = 3;
			return false;
		case 3:
			if (!Cage->EstPorteOuverte())
			{
				return T > Arr.forcer_cellule_s + 3.0 && Echouer(TEXT("La grille ne s'ouvre pas"));
			}
			Verifier(T >= Arr.forcer_cellule_s - 0.1 && T <= Arr.forcer_cellule_s + 0.7, FString::Printf(TEXT("Grille forcée %.2f s après la demande (Arrestation.csv : %.0f s, aller simple compris)"), T, Arr.forcer_cellule_s));
			Verifier(Hs->GetArrestation()->GetEtat() == EHotPointEtatArrestation::Libre && Cage->GetNbDetenus() == 0, TEXT("L'hôte est libre (serveur)"));
			Cc->FinInteraction();
			Instant = Maintenant;
			SousEtape = 4;
			return false;
		case 4:
			if (!CageInvite || !CageInvite->EstPorteOuverte() || CageInvite->GetNbDetenus() != 0 || !Hc.IsValid() || Hc->GetArrestation()->EstEnCellule())
			{
				return T > 3.0 && Echouer(TEXT("Chez l'invité, la grille reste fermée ou l'hôte détenu"));
			}
			// lot 2 : l'invité est arrêté à son tour et crochète depuis chez lui (100 ms de retard) ; le serveur juge
			if (AHotPointEtatJoueur* EtatCs = Cs->GetPlayerState<AHotPointEtatJoueur>())
			{
				EtatCs->ServeurDefinirRecherche(true);
			}
			PolicierPose->SetActorLocation(Cs->GetActorLocation() + FVector(0.f, 120.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			Verifier(Cs->GetArrestation()->ServeurPlaquer(PolicierPose.Get(), MondeH->GetTimeSeconds()) && Cs->GetArrestation()->ServeurMenotter(PolicierPose.Get()), TEXT("L'invité est plaqué puis menotté"));
			Cs->GetArrestation()->ServeurConfirmerArrestation();
			Cs->GetArrestation()->ServeurDefinirCrochet(0, 0.0, 0.0); // l'attente de 20 s est jugée par l'essai sans réseau
			Instant = Maintenant;
			DernierAppui = Maintenant;
			Appuis = 0;
			SousEtape = 5;
			return false;
		case 5:
		{
			if (Cs->GetArrestation()->GetEtat() == EHotPointEtatArrestation::Libre)
			{
				Verifier(!Cage->EstPorteOuverte() && Cage->GetNbDetenus() == 0, FString::Printf(TEXT("L'invité a crocheté la grille depuis chez lui en %.1f s (%d appuis), porte restée fermée"), T, Appuis));
				Cage->Destroy();
				PolicierPose->Destroy();
				Phase = EPhase::Fin;
				return true;
			}
			if (T > 90.0)
			{
				return Echouer(FString::Printf(TEXT("Crochetage : encore enfermé après %.0f s, %d goupilles, %d appuis"), T, Cs->GetArrestation()->GetCrochetCrans(), Appuis));
			}
			const AGameStateBase* EtatInvite = MondeI->GetGameState();
			const double HeureI = EtatInvite ? EtatInvite->GetServerWorldTimeSeconds() : 0.0;
			const double Clic = Cc.IsValid() ? Cc->GetArrestation()->GetCrochetClic() : 0.0;
			if (!Cc.IsValid() || !Cc->GetArrestation()->EstEnCellule() || AHotPointCellule::Ronde(HeureI) != 0 || Maintenant - DernierAppui < 0.4)
			{
				return false;
			}
			if (Clic <= 0.0 || (HeureI >= Clic + 0.25 && HeureI <= Clic + 0.3) || HeureI > Clic + 2.0)
			{
				Cc->DebutInteraction();
				Cc->FinInteraction();
				DernierAppui = Maintenant;
				++Appuis;
			}
			return false;
		}
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	FAutomationTestBase* Test;
	EMode Mode;
	EPhase Phase = EPhase::Attente;
	int32 SousEtape = 0;
	double DebutReel = FPlatformTime::Seconds();
	double DebutPhase = 0.0;
	double TempsVideServeur = -1.0;
	float VitesseServeurMin = TNumericLimits<float>::Max();
	float VitesseServeurVideMax = 0.f;
	float EcartMax = 0.f;
	int32 Comparaisons = 0;
	int32 CorrectionsAuDebut = 0;
	int32 EcartsAuDebut = 0;
	FHotPointLigneJoueur Ligne;
	FHotPointLigneArrestation Arr;
	TWeakObjectPtr<UWorld> MondeH;
	TWeakObjectPtr<UWorld> MondeI;
	TWeakObjectPtr<APlayerController> PCCs;
	TWeakObjectPtr<APlayerController> PCC;
	TWeakObjectPtr<AHotPointPersonnage> Hs; // l'hôte, sur le serveur
	TWeakObjectPtr<AHotPointPersonnage> Cs; // l'invité, copie serveur
	TWeakObjectPtr<AHotPointPersonnage> Cc; // l'invité, chez lui
	TWeakObjectPtr<AHotPointPersonnage> Hc; // l'hôte, vu par l'invité
	TWeakObjectPtr<APlayerController> PCH;
	TWeakObjectPtr<UHotPointEvenements> Canal_;
	FDelegateHandle HArrestation;
	int32 NbArrestations = 0;
	int32 NbArrestationsAvant = 0;
	int32 RefusAuDebut = 0;
	float DistanceServeur = 0.f;
	FVector PiedsAvant = FVector::ZeroVector;
	TWeakObjectPtr<AActor> BoiteServeur;
	TWeakObjectPtr<AActor> BoiteInvite;
	double Instant = 0.0;
	bool bVuMenotteChezInvite = false;
	// S5
	int32 SousEtape2 = 0;
	TWeakObjectPtr<AActor> Ancien;
	TWeakObjectPtr<AHotPointPersonnage> PolicierPose;
	TWeakObjectPtr<AHotPointCellule> CelluleServeur;
	double DernierAppui = 0.0;
	int32 Appuis = 0;
	float VitesseServeurMaxi = 0.f;
	float VitesseInviteMaxi = 0.f;
	bool bVuGesteChezInvite = false;
	int32 LiberationsAvant = 0;
	int32 RefusSoinsAvant = 0;
};

/** Remet le mode de jeu de la carte comme il était avant le banc (la carte n'a pas été enregistrée) */
DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointT08aRemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointT08aRemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

static bool HotPointT08aLancerReseau(FAutomationTestBase* Test, FHotPointT08aReseau::EMode Mode)
{
	if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de la carte %s dans l'éditeur"), HotPointT08a::CarteQuartier), FEditorFileUtils::LoadMap(HotPointT08a::CarteQuartier, false, false)))
	{
		return false;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!Test->TestNotNull(TEXT("Réglages de la carte ouverte"), ReglagesCarte))
	{
		return false;
	}
	const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
	ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();

	// hôte (serveur d'écoute) + 1 invité dans le même éditeur, émulation réseau chez l'invité : 50 ms par sens, 1 % de pertes (comme T05a)
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	// S5 : serveur dédié dans le même programme (PIE_Client, un invité), comme T06a.ServeurDedie
	const bool bDedie = Mode == FHotPointT08aReseau::EMode::BlessesDedie;
	Reglages->SetPlayNetMode(bDedie ? PIE_Client : PIE_ListenServer);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(bDedie ? 1 : 2);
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

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT08aTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT08aReseau(Test, Mode));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT08aTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT08aRemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aEnduranceReseauTest, "HotPoint.T08a.EnduranceReseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aEnduranceReseauTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancerReseau(this, FHotPointT08aReseau::EMode::Course);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aEnduranceTricheurTest, "HotPoint.T08a.EnduranceTricheur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aEnduranceTricheurTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancerReseau(this, FHotPointT08aReseau::EMode::Tricheur);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aDeplacementsReseauTest, "HotPoint.T08a.DeplacementsReseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aDeplacementsReseauTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancerReseau(this, FHotPointT08aReseau::EMode::Deplacements);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aBlessesReseauTest, "HotPoint.T08a.BlessesReseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aBlessesReseauTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancerReseau(this, FHotPointT08aReseau::EMode::Blesses);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aLiberationReseauTest, "HotPoint.T08a.LiberationReseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aLiberationReseauTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancerReseau(this, FHotPointT08aReseau::EMode::Liberation);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aBlessesDedieTest, "HotPoint.T08a.BlessesServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aBlessesDedieTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancerReseau(this, FHotPointT08aReseau::EMode::BlessesDedie);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aRattrapageTest, "HotPoint.T08a.Rattrapage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aRattrapageTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancerReseau(this, FHotPointT08aReseau::EMode::Rattrapage);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT133CelluleReseauTest, "HotPoint.T133.CelluleReseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT133CelluleReseauTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancerReseau(this, FHotPointT08aReseau::EMode::Cellule);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aArrestationReseauTest, "HotPoint.T08a.ArrestationReseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aArrestationReseauTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancerReseau(this, FHotPointT08aReseau::EMode::Arrestation);
}

// ============================================================================================================
// 6. Lot 2 : plaquer (A3, A6), menotter (A5), arrêter (A7), réapparaître (A12), partir (A15), versions (A16)
// ============================================================================================================

/** Appuie sur E (joueur local) et le relâche à l'image suivante : début du plaquage annoncé, sans maintien */
static bool HotPointT08aAppuiBref(FHotPointT08aEssai& E)
{
	if (E.Compteur == 0)
	{
		E.P()->DebutInteraction();
		++E.Compteur;
		return false;
	}
	E.P()->FinInteraction();
	return true;
}

static void HotPointT08aConstruirePlaquage(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	Etapes.Add({ TEXT("face à face à 1,4 m"),
		[](FHotPointT08aEssai& E) { E.Scene(140.f); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			E.Verifier(E.InfoDisponible() && E.InfoJoueur().Contains(TEXT("Plaquer")), FString::Printf(TEXT("Le policier voit « E — Plaquer » (%s)"), *E.InfoJoueur()));
			return true;
		} });

	Etapes.Add({ TEXT("plaquer"),
		[](FHotPointT08aEssai& E) { E.EvAvant = E.EvPlaque; },
		[](FHotPointT08aEssai& E)
		{
			if (!HotPointT08aAppuiBref(E) || E.Depuis < 0.3)
			{
				return false;
			}
			if (E.Depuis < 0.6)
			{
				E.Verifier(!E.AB()->EstPlaque() && E.EvPlaque == E.EvAvant, TEXT("T119 avant la frappe, le bandit peut esquiver"));
				return false;
			}
			if (!E.AB()->EstPlaque() && E.Depuis < 0.8) return false;
			E.Verifier(E.AB()->EstPlaque() && E.EvPlaque == E.EvAvant + 1, TEXT("Le bandit est plaqué, « plaqué » diffusé une fois"));
			E.Verifier(E.B()->GetCharacterMovement()->MovementMode == MOVE_None, TEXT("Plaqué : déplacement coupé"));
			E.Verifier(E.B()->EstNeutralise(), TEXT("Plaqué : neutralisé (actions maintenues arrêtées)"));
			E.Verifier(E.P()->GetCharacterMovement()->MovementMode != MOVE_None && !E.P()->GetArrestation()->EstImmobilise(), TEXT("Le policier reste debout"));
			const double Reste = E.AB()->GetFinPlaque() - E.Monde->GetGameState()->GetServerWorldTimeSeconds();
			E.Verifier(FMath::Abs(Reste - E.Arr.plaquage_au_sol_s) <= 0.5, FString::Printf(TEXT("Au sol pour %.1f s (Arrestation.csv : %.0f)"), Reste, E.Arr.plaquage_au_sol_s));
			E.PositionNotee = E.B()->GetActorLocation();
			E.B()->DefinirEntreesTest(1.f, 0.f, true);
			return true;
		} });

	Etapes.Add({ TEXT("au sol 5 s, puis protégé"),
		[](FHotPointT08aEssai& E) { E.EvAvant = E.EvSansArrestation; },
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 3.0)
			{
				++E.Compteur;
				E.Verifier(FVector::Dist2D(E.B()->GetActorLocation(), E.PositionNotee) < 5.f, TEXT("Plaqué, il ne bouge pas malgré ses touches"));
				E.B()->CesserEntreesTest();
			}
			if (!E.AB()->EstPlaque())
			{
				E.Verifier(E.Depuis >= E.Arr.plaquage_au_sol_s - 0.8, FString::Printf(TEXT("Relevé après %.1f s"), E.Depuis));
				E.Verifier(E.EvSansArrestation == E.EvAvant + 1, TEXT("« Plaquage sans arrestation » diffusé"));
				E.Verifier(E.AB()->EstProtege(), TEXT("Relevé sans menottes : protégé"));
				E.Verifier(E.B()->GetCharacterMovement()->MovementMode != MOVE_None, TEXT("Relevé : il bouge de nouveau"));
				return true;
			}
			return E.Depuis > E.Arr.plaquage_au_sol_s + 2.0 && E.Verifier(false, TEXT("Toujours plaqué après le temps au sol"));
		} });

	Etapes.Add({ TEXT("protégé : pas de nouveau plaquage"),
		[](FHotPointT08aEssai& E) { E.PlacerBandit(140.f); E.EvAvant = E.EvPlaque; },
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.3)
			{
				return false;
			}
			if (E.Compteur == 0)
			{
				E.Verifier(!E.InfoJoueur().Contains(TEXT("Plaquer")), TEXT("Protégé : « E — Plaquer » n'apparaît pas"));
				const int32 RefusAvant = E.Prison()->GetNbRefus();
				E.Verifier(!E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds()), TEXT("Protégé : une demande (client tricheur) est refusée"));
				E.Verifier(E.Prison()->GetNbRefus() == RefusAvant + 1, TEXT("…et comptée au journal"));
				++E.Compteur;
				return false;
			}
			if (E.AB()->EstProtege())
			{
				return E.Depuis > E.Arr.protection_plaquage_s + 2.0 && E.Verifier(false, TEXT("Toujours protégé"));
			}
			E.Verifier(E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds()), TEXT("La protection finie, il peut de nouveau être plaqué"));
			E.AB()->ServeurLiberer();
			return true;
		} });

	Etapes.Add({ TEXT("1,6 m : trop loin"),
		[](FHotPointT08aEssai& E) { E.RemettreBandit(160.f); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.3)
			{
				return false;
			}
			E.Verifier(!E.InfoJoueur().Contains(TEXT("Plaquer")), TEXT("À 1,6 m, pas de « E — Plaquer »"));
			E.Verifier(!E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds()) && !E.AB()->EstPlaque(), TEXT("À 1,6 m, la demande est refusée"));
			return true;
		} });

	Etapes.Add({ TEXT("non recherché, policier : refusés"),
		[](FHotPointT08aEssai& E) { E.RemettreBandit(140.f); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.3)
			{
				return false;
			}
			E.Etat(E.B())->ServeurDefinirRecherche(false);
			E.Verifier(!E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds()), TEXT("Un non-recherché ne se plaque pas"));
			E.Etat(E.B())->ServeurDefinirEquipe(EHotPointEquipe::Police);
			E.Verifier(!E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds()), TEXT("Un policier ne plaque pas un policier"));
			E.Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			E.RemettreBandit(140.f);
			E.Verifier(!E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds()), TEXT("Un bandit ne plaque personne"));
			E.Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Police);
			return true;
		} });

	Etapes.Add({ TEXT("deux policiers en même temps"),
		[](FHotPointT08aEssai& E)
		{
			E.RemettreBandit(140.f);
			E.Second = E.Poser(-5000.f + 140.f, 120.f, -90.f, EHotPointEquipe::Police, false);
			E.EvAvant = E.EvPlaque;
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.3)
			{
				return false;
			}
			const double Maintenant = E.Monde->GetTimeSeconds();
			const bool bUn = E.AB()->ServeurPlaquer(E.P(), Maintenant);
			const bool bDeux = E.AB()->ServeurPlaquer(E.Second.Get(), Maintenant);
			E.Verifier(bUn && !bDeux && E.EvPlaque == E.EvAvant + 1, TEXT("Deux policiers : un seul plaquage"));
			E.AB()->ServeurLiberer();
			if (E.Second.IsValid())
			{
				E.Second->Destroy();
			}
			return true;
		} });

	Etapes.Add({ TEXT("à terre : pas de plaquage"),
		[](FHotPointT08aEssai& E) { E.RemettreBandit(140.f); E.B()->GetComposantSante()->RecevoirDegats(1000.f, nullptr); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			E.Verifier(!E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds()), TEXT("À terre : pas de plaquage (on le menotte)"));
			E.RemettreBandit(140.f);
			return true;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aPlaquageTest, "HotPoint.T08a.Plaquage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aPlaquageTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruirePlaquage);
}

/** Une étape : plaquer le bandit (serveur), maintenir E à partir de `DebutS` ; `Interrompre` agit `ApresS` plus tard ; on attend une annulation pour `Raison` */
static FHotPointT08aEtape HotPointT08aMenottesAnnulees(const TCHAR* Nom, double DebutS, double ApresS, FName Raison, TFunction<void(FHotPointT08aEssai&)> Interrompre)
{
	return { Nom,
		[](FHotPointT08aEssai& E)
		{
			E.Repartir(-5000.f);
			E.RemettreBandit(140.f);
			E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds());
			E.EvAvant = E.EvAnnulees;
		},
		[DebutS, ApresS, Raison, Interrompre, Nom](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= DebutS)
			{
				++E.Compteur;
				E.P()->DebutInteraction();
				E.Repere = E.EvArrestations;
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= DebutS + ApresS)
			{
				++E.Compteur;
				Interrompre(E);
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= DebutS + ApresS + 1.0)
			{
				E.Verifier(E.EvAnnulees == E.EvAvant + 1 && E.DerniereRaison == Raison, FString::Printf(TEXT("%s : menottes annulées (%s ; attendu %s)"), Nom, *E.DerniereRaison.ToString(), *Raison.ToString()));
				E.Verifier(E.EvArrestations == E.Repere && !E.AB()->EstMenotte(), FString::Printf(TEXT("%s : pas d'arrestation"), Nom));
				E.P()->FinInteraction();
				return true;
			}
			return false;
		} };
}

static void HotPointT08aConstruireMenottes(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	Etapes.Add({ TEXT("plaqué : « E — Menotter (4 s) »"),
		[](FHotPointT08aEssai& E)
		{
			E.Scene(140.f);
			E.Prison()->ViderPlanques();
			E.Prison()->AjouterPlanque(TEXT("PLANQUE_ESSAI"), FTransform(FVector(15000.f, 0.f, E.Ligne.demi_hauteur_capsule_cm + 3.f)));
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.3)
			{
				return false;
			}
			if (E.Compteur == 0)
			{
				++E.Compteur;
				E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds());
				return false;
			}
			if (E.Depuis < 0.6)
			{
				return false;
			}
			E.Verifier(E.InfoJoueur().Contains(TEXT("Menotter")) && FMath::IsNearlyEqual(E.P()->GetInfoCible().DureeMaintienS, E.Arr.menottes_s), FString::Printf(TEXT("Le policier voit « %s », %.1f s à maintenir"), *E.InfoJoueur(), E.P()->GetInfoCible().DureeMaintienS));
			E.AB()->ServeurLiberer();
			return true;
		} });

	Etapes.Add(HotPointT08aMenottesAnnulees(TEXT("relâcher à 3 s"), 0.2, 3.0, TEXT("RELACHE"), [](FHotPointT08aEssai& E) { E.P()->FinInteraction(); }));
	Etapes.Add(HotPointT08aMenottesAnnulees(TEXT("policier frappé à 2 s"), 0.2, 2.0, TEXT("TOUCHE"), [](FHotPointT08aEssai& E) { E.P()->GetComposantSante()->RecevoirDegats(10.f, E.B()); }));
	Etapes.Add(HotPointT08aMenottesAnnulees(TEXT("policier qui s'éloigne à 2 s"), 0.2, 2.0, TEXT("ELOIGNE"),
		[](FHotPointT08aEssai& E) { E.P()->SetActorLocation(E.P()->GetActorLocation() - FVector(400.f, 0.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics); }));
	// commencées 2 s après un plaquage de 5 s : le bandit se relève (protégé) avant la fin des 4 s
	Etapes.Add(HotPointT08aMenottesAnnulees(TEXT("bandit relevé"), 2.0, 3.5, TEXT("RELEVE"), [](FHotPointT08aEssai&) {}));

	Etapes.Add({ TEXT("à terre : menotté ; non recherché : impossible"),
		[](FHotPointT08aEssai& E)
		{
			E.Repartir(-5000.f);
			E.RemettreBandit(140.f);
			E.B()->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
			E.EvAvant = E.EvArrestations;
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.5)
			{
				++E.Compteur;
				E.Etat(E.B())->ServeurDefinirRecherche(false);
				E.Verifier(!E.AB()->PeutEtreMenottePar(E.P()), TEXT("Un non-recherché à terre ne se menotte pas"));
				E.Etat(E.B())->ServeurDefinirRecherche(true);
				// un essai raté (relâché à 1 s), puis tout de suite un nouveau : pas de protection pour un bandit à terre
				E.P()->DebutInteraction();
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 1.5)
			{
				++E.Compteur;
				E.P()->FinInteraction();
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= 1.7)
			{
				++E.Compteur;
				E.Verifier(E.AB()->PeutEtreMenottePar(E.P()), TEXT("Après un échec, on peut recommencer tout de suite (bandit à terre)"));
				E.P()->DebutInteraction();
				return false;
			}
			if (E.Compteur == 3 && E.Depuis >= 1.7 + E.Arr.menottes_s + 0.5)
			{
				E.P()->FinInteraction();
				E.Verifier(E.EvArrestations == E.EvAvant + 1 && E.AB()->EstMenotte(), TEXT("À terre : menotté, arrêté"));
				return true;
			}
			return false;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aMenottesTest, "HotPoint.T08a.Menottes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aMenottesTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireMenottes);
}

static void HotPointT08aConstruireArrestation(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	Etapes.Add({ TEXT("plaquer puis menotter"),
		[](FHotPointT08aEssai& E)
		{
			E.Scene(140.f);
			E.Prison()->ViderPlanques();
			E.Prison()->AjouterPlanque(TEXT("PLANQUE_ESSAI"), FTransform(FVector(15000.f, 0.f, E.Ligne.demi_hauteur_capsule_cm + 3.f)));
			E.EvAvant = E.EvArrestations;
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.3)
			{
				++E.Compteur;
				E.P()->DebutInteraction(); // « E — Plaquer » : instantané
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 0.4)
			{
				++E.Compteur;
				E.P()->FinInteraction();
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= 1.3) // T119 : le plaquage annoncé touche 0,7 s après l'appui
			{
				++E.Compteur;
				E.Verifier(E.AB()->EstPlaque(), TEXT("Plaqué par E"));
				E.P()->DebutInteraction(); // « E — Menotter » : maintenu
				E.TempsMesure = E.Depuis;
				return false;
			}
			if (E.Compteur == 3 && E.AB()->EstMenotte())
			{
				++E.Compteur;
				const double Duree = E.Depuis - E.TempsMesure;
				E.Verifier(FMath::Abs(Duree - E.Arr.menottes_s) <= 0.3, FString::Printf(TEXT("Menotté après %.2f s de E (Arrestation.csv : %.1f)"), Duree, E.Arr.menottes_s));
				E.Verifier(E.EvArrestations == E.EvAvant + 1 && E.DernierPolicier.Get() == E.P(), TEXT("« Arrestation » diffusée une fois, policier crédité"));
				E.P()->FinInteraction();
				E.PositionNotee = E.B()->GetActorLocation();
				E.TempsMesure = E.Depuis;
				E.EvAvant = E.EvReapparitions;
				return false;
			}
			if (E.Compteur == 4)
			{
				// S5 (GAME_DESIGN §8 et §9) : menotté sur place 2 min 30, à genoux, intouchable ; on avance le minuteur pour l'essai
				++E.Compteur;
				const double Reste = E.AB()->GetFinSurPlace() - E.Monde->GetGameState()->GetServerWorldTimeSeconds();
				E.Verifier(FMath::Abs(Reste - E.Arr.arrete_sur_place_s) <= 0.5, FString::Printf(TEXT("Menotté sur place pour %.0f s (Arrestation.csv : %.0f)"), Reste, E.Arr.arrete_sur_place_s));
				const float SanteAvant = E.B()->GetSante();
				E.B()->GetComposantSante()->RecevoirDegats(30.f, E.P());
				E.Verifier(FMath::IsNearlyEqual(E.B()->GetSante(), SanteAvant) && !E.B()->EstATerre(), TEXT("Menotté : il ne peut plus être frappé (intouchable)"));
				E.Verifier(E.AB()->EstMenotteDepuisLeSol() && E.AB()->EstLiberable(), TEXT("Menotté depuis le sol, libérable"));
				// la saisie de 90 % (décision du créateur, 11/11) : le branchement de la session sacs est remplacé par un compteur
				HotPointT08a::Saisie = HotPointT08a::FSaisieVue();
				E.Prison()->SaisirButin = [](AActor* Bandit, float Part) { ++HotPointT08a::Saisie.Appels; HotPointT08a::Saisie.Part = Part; HotPointT08a::Saisie.Bandit = Bandit; return 900; };
				E.Prison()->OnArrestationConfirmee.AddLambda([](AActor*, const TArray<AActor*>&, int32 Valeur) { HotPointT08a::Saisie.ValeurDiffusee = Valeur; });
				E.AB()->ServeurDefinirResteSurPlace(1.0f);
				E.Repere = E.Prison()->GetNbConfirmations();
				return false;
			}
			if (E.Compteur == 5)
			{
				if (!E.AB()->EstSuccombe())
				{
					E.Verifier(FVector::Dist2D(E.B()->GetActorLocation(), E.PositionNotee) < 5.f && E.AB()->EstMenotte(), TEXT("Menotté sur place, immobile"));
					return E.Depuis - E.TempsMesure > 6.0 && E.Verifier(false, TEXT("Il ne succombe pas à la fin du temps sur place"));
				}
				++E.Compteur;
				E.Verifier(E.Prison()->GetNbConfirmations() == E.Repere + 1, TEXT("Pas libéré : il succombe, l'arrestation est confirmée une fois"));
				E.Verifier(HotPointT08a::Saisie.Appels == 1 && HotPointT08a::Saisie.Bandit.Get() == E.B() && FMath::IsNearlyEqual(HotPointT08a::Saisie.Part, E.Arr.saisie_arrestation_pct / 100.f),
					FString::Printf(TEXT("Confirmée : le sac saisit %.0f %% de son butin, une fois (Arrestation.csv : %.0f %%)"), HotPointT08a::Saisie.Part * 100.f, E.Arr.saisie_arrestation_pct));
				E.Verifier(HotPointT08a::Saisie.ValeurDiffusee == 900, TEXT("La valeur saisie part avec « arrestation confirmée » (prime, mesures)"));
				E.Prison()->SaisirButin = nullptr;
				E.Verifier(E.B()->GetBlessure() && E.B()->GetBlessure()->EstMort(), TEXT("Succombé : le corps tombe (poupée de chiffon)"));
				E.Verifier(E.B()->GetCapsuleComponent()->GetCollisionEnabled() == ECollisionEnabled::NoCollision, TEXT("Le corps ne bloque plus le passage"));
				E.Verifier(!E.P()->GetArrestation()->EstImmobilise() && !E.B()->GetArrestation()->PeutEtreLiberePar(E.P(), false), TEXT("Plus de libération possible"));
				E.EvAvant = E.EvReapparitions;
				// il choisit le QG (personnage sans joueur : déplacé à la planque)
				E.Prison()->ReapparaitreApresArrestation(E.B());
				return false;
			}
			if (E.Compteur == 6)
			{
				E.Verifier(E.EvReapparitions == E.EvAvant + 1 && E.DernierePlanque == FName(TEXT("PLANQUE_ESSAI")), TEXT("Retour au QG : à la planque"));
				return true;
			}
			return E.Depuis > 20.0 && E.Verifier(false, TEXT("Arrestation trop longue"));
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aArrestationTest, "HotPoint.T08a.Arrestation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aArrestationTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireArrestation);
}

static void HotPointT08aConstruireReapparition(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	Etapes.Add({ TEXT("le choix de la planque"),
		[](FHotPointT08aEssai& E)
		{
			E.Repartir(-5000.f);
			E.Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			E.Prison()->ViderPlanques();
			E.Prison()->AjouterPlanque(TEXT("PRES"), FTransform(FVector(10000.f, 0.f, E.Ligne.demi_hauteur_capsule_cm + 3.f)));
			E.Prison()->AjouterPlanque(TEXT("LOIN"), FTransform(FVector(10000.f, 15000.f, E.Ligne.demi_hauteur_capsule_cm + 3.f)));
			E.Second = E.Poser(10000.f + 2000.f, 0.f, 0.f, EHotPointEquipe::Police, false); // 20 m de PRES
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.3)
			{
				return false;
			}
			FHotPointPlanque Choix;
			int32 Loin = 0;
			for (int32 I = 0; I < 20; ++I)
			{
				Loin += (E.Prison()->ChoisirPlanque(Choix) && Choix.Nom == FName(TEXT("LOIN"))) ? 1 : 0;
			}
			E.Verifier(Loin == 20, FString::Printf(TEXT("Un policier à 20 m de PRES : 20 tirages sur 20 à LOIN (%d)"), Loin));
			// des policiers près des deux : la plus éloignée de tout policier
			AHotPointPersonnage* Troisieme = E.Poser(10000.f + 1000.f, 15000.f, 0.f, EHotPointEquipe::Police, false); // 10 m de LOIN
			E.Verifier(E.Prison()->ChoisirPlanque(Choix) && Choix.Nom == FName(TEXT("PRES")), FString::Printf(TEXT("Policiers près des deux : la plus éloignée (%s)"), *Choix.Nom.ToString()));
			if (Troisieme)
			{
				Troisieme->Destroy();
			}
			return true;
		} });

	Etapes.Add({ TEXT("le joueur réapparaît à la planque"),
		[](FHotPointT08aEssai& E)
		{
			E.Compteur = 0;
			E.EvAvant = E.EvReapparitions;
			E.PositionNotee = FVector::ZeroVector;
			E.Prison()->ReapparaitreApresArrestation(E.P());
		},
		[](FHotPointT08aEssai& E)
		{
			// le contrôleur a un nouveau personnage (la commande relit le personnage à chaque image)
			if (!E.P() || E.Depuis < 0.5)
			{
				return E.Depuis > 5.0 && E.Verifier(false, TEXT("Pas de nouveau personnage"));
			}
			E.Verifier(E.EvReapparitions == E.EvAvant + 1 && E.DernierePlanque == FName(TEXT("LOIN")), FString::Printf(TEXT("Réapparition diffusée, à %s"), *E.DernierePlanque.ToString()));
			E.Verifier(FVector::Dist2D(E.P()->GetActorLocation(), FVector(10000.f, 15000.f, 0.f)) < 150.f, TEXT("Le nouveau personnage est à la planque LOIN"));
			E.Verifier(FMath::IsNearlyEqual(E.P()->GetSante(), E.P()->GetSanteMax()), TEXT("Santé pleine"));
			E.Verifier(FMath::IsNearlyEqual(E.Endurance(), E.Reserve()), TEXT("Endurance pleine"));
			E.Verifier(!E.A()->EstImmobilise(), TEXT("Libre"));
			if (E.Second.IsValid())
			{
				E.Second->Destroy();
			}
			return true;
		} });

	Etapes.Add({ TEXT("sans planque : le point de départ"),
		[](FHotPointT08aEssai& E)
		{
			E.Prison()->ViderPlanques();
			FHotPointPlanque Choix;
			E.Verifier(!E.Prison()->ChoisirPlanque(Choix), TEXT("Aucune planque sur la carte d'essai : aucun choix"));
			E.EvAvant = E.EvReapparitions;
			E.Prison()->ReapparaitreApresArrestation(E.P());
		},
		[](FHotPointT08aEssai& E)
		{
			if (!E.P() || E.Depuis < 0.5)
			{
				return E.Depuis > 5.0 && E.Verifier(false, TEXT("Pas de nouveau personnage"));
			}
			E.Verifier(E.EvReapparitions == E.EvAvant + 1 && E.DernierePlanque.IsNone(), TEXT("Réapparition sans planque : au point de départ (écrit au journal)"));
			E.Verifier(FVector::Dist2D(E.P()->GetActorLocation(), FVector(HotPointT08a::XDepart, 0.f, 0.f)) < 300.f, TEXT("Au point de départ de la carte"));
			return true;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aReapparitionTest, "HotPoint.T08a.Reapparition", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aReapparitionTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireReapparition);
}

static void HotPointT08aConstruireDeconnexion(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	Etapes.Add({ TEXT("départs"),
		[](FHotPointT08aEssai& E) { E.Scene(140.f); E.EvAvant = E.EvArrestations; },
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.3)
			{
				return false;
			}
			UHotPointPrison* Prison = E.Prison();
			// plaqué : arrêté, le policier le plus proche crédité
			E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds());
			E.Verifier(Prison->TraiterDepart(E.B()) && E.EvArrestations == E.EvAvant + 1 && E.DernierPolicier.Get() == E.P(), TEXT("Plaqué qui part : arrêté, policier crédité"));
			// à terre, policier à 1,4 m : arrêté
			E.RemettreBandit(140.f);
			E.B()->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
			E.Verifier(Prison->TraiterDepart(E.B()) && E.EvArrestations == E.EvAvant + 2, TEXT("À terre près d'un policier qui part : arrêté"));
			// à terre (un PNJ), aucun policier à moins de 50 m : pas d'arrestation (réponse 6 : le butin tombe, argent-sac)
			E.RemettreBandit(6000.f);
			E.B()->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
			E.Verifier(!Prison->TraiterDepart(E.B()) && E.EvArrestations == E.EvAvant + 2, TEXT("À terre sans policier à 50 m : pas d'arrestation"));
			// en fuite : pas d'arrestation (règle d'argent-sac)
			E.RemettreBandit(140.f);
			E.Verifier(!Prison->TraiterDepart(E.B()) && E.EvArrestations == E.EvAvant + 2, TEXT("En fuite : pas d'arrestation"));
			// déjà menotté : déjà compté
			E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds());
			E.AB()->ServeurMenotter(E.P());
			E.Verifier(!Prison->TraiterDepart(E.B()) && E.EvArrestations == E.EvAvant + 3, TEXT("Déjà menotté : une seule arrestation"));
			E.Verifier(E.AB()->EstSuccombe(), TEXT("Menotté qui part : l'arrestation est confirmée tout de suite (S5)"));
			E.AB()->ServeurLiberer();
			return true;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aDeconnexionTest, "HotPoint.T08a.Deconnexion", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aDeconnexionTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireDeconnexion);
}

static void HotPointT08aConstruireVersions(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	Etapes.Add({ TEXT("DUR, puis MOYEN"),
		[](FHotPointT08aEssai& E) { E.Scene(190.f); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.3)
			{
				return false;
			}
			UHotPointPrison* Prison = E.Prison();
			E.Verifier(!Prison->DefinirVersion(TEXT("IMPOSSIBLE")), TEXT("Une version inconnue est refusée"));
			E.Verifier(!E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds()), TEXT("MOYEN : 1,9 m, trop loin"));
			E.Verifier(Prison->DefinirVersion(TEXT("DUR")) && E.AB()->GetVersion() == FName(TEXT("DUR")) && E.A()->GetVersion() == FName(TEXT("DUR")), TEXT("DUR : tous les personnages passent en DUR"));
			E.Verifier(E.AB()->ServeurPlaquer(E.P(), E.Monde->GetTimeSeconds()), TEXT("DUR : plaqué à 1,9 m (portée 2 m)"));
			E.AB()->ServeurLiberer();
			UHotPointMouvement* MB = E.B()->GetMouvement();
			E.Verifier(MB && FMath::IsNearlyEqual(MB->GetReserve(), 35.f), FString::Printf(TEXT("DUR : réserve du bandit 35 (%.0f)"), MB ? MB->GetReserve() : -1.f));
			E.Verifier(Prison->DefinirVersion(TEXT("MOYEN")) && E.AB()->GetVersion() == FName(TEXT("MOYEN")), TEXT("Retour à MOYEN"));
			return true;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aVersionsTest, "HotPoint.T08a.Versions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aVersionsTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireVersions);
}

// ============================================================================================================
// 7. A20 : s'accroupir, ramper, grimper
// ============================================================================================================

/** Une boîte posée devant le départ : face avant à 1 m du centre du joueur, `HauteurCm` de haut, 2 m de profondeur, 3 m de large */
static AActor* HotPointT08aPoserBoite(FHotPointT08aEssai& E, float HauteurCm)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	AStaticMeshActor* Boite = E.Monde->SpawnActor<AStaticMeshActor>(FVector(-5000.f + 200.f, 0.f, HauteurCm * 0.5f), FRotator::ZeroRotator);
	if (Boite && Cube)
	{
		Boite->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		Boite->GetStaticMeshComponent()->SetStaticMesh(Cube);
		Boite->SetActorScale3D(FVector(2.f, 3.f, HauteurCm / 100.f));
		Boite->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
	}
	return Boite;
}

static void HotPointT08aConstruireDeplacements(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	Etapes.Add({ TEXT("accroupi"),
		[](FHotPointT08aEssai& E) { E.Repartir(-5000.f); E.P()->BasculerAccroupi(); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.3)
			{
				++E.Compteur;
				E.Verifier(E.P()->GetModeDeplacement() == EHotPointModeDeplacement::Accroupi, TEXT("C : accroupi"));
				E.Verifier(FMath::IsNearlyEqual(E.P()->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), E.Arr.accroupi_demi_hauteur_cm, 1.f), FString::Printf(TEXT("Capsule accroupie : %.0f cm (attendu %.0f)"), E.P()->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), E.Arr.accroupi_demi_hauteur_cm));
				const float MaillageZ = static_cast<float>(E.P()->GetMesh()->GetRelativeLocation().Z);
				E.Verifier(FMath::IsNearlyEqual(MaillageZ, -E.Arr.accroupi_demi_hauteur_cm, 1.f), FString::Printf(TEXT("Accroupi : le corps posé au sol (maillage à %.0f cm, attendu %.0f)"), MaillageZ, -E.Arr.accroupi_demi_hauteur_cm));
				E.Verifier(FMath::IsNearlyEqual(static_cast<float>(E.P()->GetBaseTranslationOffset().Z), MaillageZ, 1.f), TEXT("Accroupi : le repère du lissage du réseau suit le corps"));
				UE_LOG(LogTemp, Display, TEXT("T08a : personnage par défaut, maillage à %.0f cm"), GetDefault<AHotPointPersonnage>()->GetMesh()->GetRelativeLocation().Z);
				E.P()->DefinirEntreesTest(1.f, 0.f, true);
				E.EnduranceDebut = E.Endurance();
				return false;
			}
			if (E.Depuis >= 1.1 && E.Depuis < 2.3)
			{
				E.NoterVitesse();
			}
			if (E.Depuis < 2.3)
			{
				return false;
			}
			const float Cible = E.Arr.accroupi_vitesse_cm_s;
			E.Verifier(E.Proche(E.VitesseMin, Cible, Cible * HotPointT08a::ToleranceVitesse) && E.Proche(E.VitesseMax, Cible, Cible * HotPointT08a::ToleranceVitesse), FString::Printf(TEXT("Accroupi, Maj tenue : %.0f à %.0f cm/s (attendu %.0f, pas de course)"), E.VitesseMin, E.VitesseMax, Cible));
			E.Verifier(E.Endurance() >= E.EnduranceDebut - 0.01f, TEXT("Accroupi : l'endurance ne baisse pas"));
			E.P()->CesserEntreesTest();
			return true;
		} });

	Etapes.Add({ TEXT("couché"),
		[](FHotPointT08aEssai& E) { E.Repartir(-5000.f); E.P()->BasculerRamper(); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.3)
			{
				++E.Compteur;
				E.Verifier(E.P()->GetModeDeplacement() == EHotPointModeDeplacement::Rampe, TEXT("X : couché"));
				E.P()->DefinirEntreesTest(1.f, 0.f, true);
				return false;
			}
			if (E.Depuis >= 1.1 && E.Depuis < 2.3)
			{
				E.NoterVitesse();
			}
			if (E.Depuis < 2.3)
			{
				return false;
			}
			const float Cible = E.Arr.rampe_vitesse_cm_s;
			E.Verifier(E.Proche(E.VitesseMin, Cible, Cible * HotPointT08a::ToleranceVitesse) && E.Proche(E.VitesseMax, Cible, Cible * HotPointT08a::ToleranceVitesse), FString::Printf(TEXT("Couché : %.0f à %.0f cm/s (attendu %.0f)"), E.VitesseMin, E.VitesseMax, Cible));
			E.P()->CesserEntreesTest();
			E.P()->BasculerRamper();
			return true;
		} });

	Etapes.Add({ TEXT("debout"),
		nullptr,
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.4)
			{
				return false;
			}
			E.Verifier(E.P()->GetModeDeplacement() == EHotPointModeDeplacement::Debout, TEXT("X encore : debout"));
			E.Verifier(FMath::IsNearlyEqual(E.P()->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), E.Ligne.demi_hauteur_capsule_cm, 1.f), TEXT("Debout : la capsule de Joueur.csv"));
			const float MaillageZ = static_cast<float>(E.P()->GetMesh()->GetRelativeLocation().Z);
			E.Verifier(FMath::IsNearlyEqual(MaillageZ, -E.Ligne.demi_hauteur_capsule_cm, 1.f), FString::Printf(TEXT("Relevé : le corps posé au sol (maillage à %.0f cm, attendu %.0f ; vu des autres joueurs)"), MaillageZ, -E.Ligne.demi_hauteur_capsule_cm));
			E.Verifier(FMath::IsNearlyEqual(static_cast<float>(E.P()->GetBaseTranslationOffset().Z), -E.Ligne.demi_hauteur_capsule_cm, 1.f), TEXT("Relevé : le repère du lissage du réseau suit le corps"));
			return true;
		} });

	Etapes.Add({ TEXT("grimper 1,5 m"),
		[](FHotPointT08aEssai& E)
		{
			E.Repartir(-5000.f);
			E.Mur = HotPointT08aPoserBoite(E, 150.f);
			E.Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			E.Etat(E.P())->ServeurDefinirRecherche(true);
			E.Second = E.Poser(-5000.f - 120.f, 0.f, 0.f, EHotPointEquipe::Police, false);
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.3)
			{
				++E.Compteur;
				FHotPointEtatEndurance Etat;
				Etat.Endurance = 30.f;
				Etat.SansCourirS = 5.f;
				E.M()->DefinirEtatEndurance(Etat);
				E.EnduranceDebut = 30.f;
				E.P()->Jump();
				E.TempsMesure = E.Depuis;
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= E.TempsMesure + 0.15)
			{
				++E.Compteur;
				E.P()->StopJumping();
				E.Verifier(E.P()->GetModeDeplacement() == EHotPointModeDeplacement::Grimpe, FString::Printf(TEXT("Espace devant une boîte de 1,5 m : il grimpe (mode %d)"), static_cast<int32>(E.P()->GetModeDeplacement())));
				E.Verifier(E.Proche(E.Endurance(), E.EnduranceDebut - E.Arr.endurance_grimper, 0.12f), FString::Printf(TEXT("L'escalade coûte %.0f (%.2f → %.2f)"), E.Arr.endurance_grimper, E.EnduranceDebut, E.Endurance()));
				FString Raison;
				E.Verifier(!E.A()->PeutEtrePlaquePar(E.Second.Get(), false, &Raison), FString::Printf(TEXT("Pendant l'escalade, pas de plaquage (%s)"), *Raison));
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= E.TempsMesure + E.Arr.grimper_duree_s + 0.5)
			{
				const float Pieds = static_cast<float>(E.P()->GetActorLocation().Z) - E.P()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
				E.Verifier(E.P()->GetModeDeplacement() == EHotPointModeDeplacement::Debout && E.P()->GetCharacterMovement()->MovementMode != MOVE_Flying, TEXT("Après 1,2 s : debout, en marche"));
				E.Verifier(FMath::Abs(Pieds - 150.f) < 12.f, FString::Printf(TEXT("En haut de la boîte : pieds à %.0f cm (attendu 150)"), Pieds));
				E.Verifier(FMath::IsNearlyEqual(E.P()->GetEscalade().HauteurCm, 150.f, 5.f), FString::Printf(TEXT("Escalade notée pour les gestes : %.0f cm"), E.P()->GetEscalade().HauteurCm));
				if (E.Mur.IsValid())
				{
					E.Mur->Destroy();
				}
				return true;
			}
			return false;
		} });

	Etapes.Add({ TEXT("3 m : un saut"),
		[](FHotPointT08aEssai& E) { E.Repartir(-5000.f); E.Mur = HotPointT08aPoserBoite(E, 300.f); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.3)
			{
				++E.Compteur;
				E.P()->Jump();
				E.TempsMesure = E.Depuis;
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= E.TempsMesure + 0.15)
			{
				++E.Compteur;
				E.P()->StopJumping();
				E.Verifier(E.P()->GetModeDeplacement() != EHotPointModeDeplacement::Grimpe && E.P()->GetCharacterMovement()->IsFalling(), TEXT("Boîte de 3 m : un saut, pas d'escalade"));
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= E.TempsMesure + 1.5)
			{
				const float Pieds = static_cast<float>(E.P()->GetActorLocation().Z) - E.P()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
				E.Verifier(Pieds < 20.f, FString::Printf(TEXT("Retombé au sol (pieds à %.0f cm)"), Pieds));
				if (E.Mur.IsValid())
				{
					E.Mur->Destroy();
				}
				return true;
			}
			return false;
		} });

	Etapes.Add({ TEXT("accroupi : plaqué"),
		[](FHotPointT08aEssai& E)
		{
			E.Repartir(-5000.f);
			E.Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			E.Etat(E.P())->ServeurDefinirRecherche(true);
			if (E.Second.IsValid())
			{
				E.Second->SetActorLocation(FVector(-5000.f - 120.f, 0.f, E.Ligne.demi_hauteur_capsule_cm + 3.f), false, nullptr, ETeleportType::TeleportPhysics);
			}
			E.P()->BasculerAccroupi();
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.4)
			{
				return false;
			}
			E.Verifier(E.Second.IsValid() && E.A()->ServeurPlaquer(E.Second.Get(), E.Monde->GetTimeSeconds()), TEXT("Accroupi : il se plaque"));
			E.A()->ServeurLiberer();
			E.P()->BasculerAccroupi();
			return true;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aDeplacementsTest, "HotPoint.T08a.Deplacements", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aDeplacementsTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireDeplacements);
}

// ============================================================================================================
// Outil d'atelier : la table livrée d'Arrestation.csv (/Game/Donnees/DT_Arrestation), créée si elle manque, puis remplie
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilTableArrestation, "Atelier.CreerTableArrestation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointOutilTableArrestation::RunTest(const FString& Parameters)
{
	FHotPointTableCsv& Csv = HotPointTableArrestation::Table();
	const FString Chemin = Csv.CheminTable();
	const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
	const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));

	UDataTable* Table = LoadObject<UDataTable>(nullptr, *Chemin);
	if (!Table)
	{
		IAssetTools& Outils = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
		UDataTableFactory* Fabrique = NewObject<UDataTableFactory>();
		Fabrique->Struct = FHotPointLigneArrestation::StaticStruct();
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
	HotPointT08a::Ecrire(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	return true;
}

// ============================================================================================================
// 8. S5 (11/11) : les blessés (gestes IRAP, ramper à terre, relever, dose, civil) et la libération d'un arrêté
//    Fiche TASKS/T08a-arrestation.md, éléments B1 à B9 et L1 à L6 ; GAME_DESIGN §6, §8 et §9
// ============================================================================================================

namespace HotPointT08aS5
{
	/** Le nom de l'animation jouée par le composant des blessés (vide s'il n'y en a pas) */
	static FString Anim(const AActor* Qui)
	{
		const UHotPointBlessure* B = Qui ? Qui->FindComponentByClass<UHotPointBlessure>() : nullptr;
		return B && B->GetAnimationJouee() ? B->GetAnimationJouee()->GetPathName() : FString();
	}

	static EHotPointGesteCorps Geste(const AActor* Qui)
	{
		const UHotPointBlessure* B = Qui ? Qui->FindComponentByClass<UHotPointBlessure>() : nullptr;
		return B ? B->GetGesteCorps() : EHotPointGesteCorps::Aucun;
	}

	/** L'animation est-elle vraiment jouée sur le créneau du personnage (montage) ? */
	static bool SurLeCreneau(const ACharacter* Qui)
	{
		const UHotPointBlessure* B = Qui ? Qui->FindComponentByClass<UHotPointBlessure>() : nullptr;
		const UAnimInstance* Instance = Qui && Qui->GetMesh() ? Qui->GetMesh()->GetAnimInstance() : nullptr;
		return B && Instance && B->GetAnimationJouee() && Instance->IsPlayingSlotAnimation(B->GetAnimationJouee(), TEXT("DefaultSlot"));
	}

	static void Doses(int32 Valeur)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Blesses.DosesEssai")))
		{
			Var->Set(Valeur);
		}
	}
}

/** Le joueur regarde le haut du corps du bandit posé à terre (le sac tombé est à ses pieds) */
static void HotPointT08aViserCorps(FHotPointT08aEssai& E)
{
	APlayerController* C = E.Controleur.Get();
	if (C && E.B() && E.P())
	{
		const FVector Oeil = E.P()->GetPawnViewLocation();
		const FVector Corps = E.B()->GetActorLocation();
		C->SetControlRotation((Corps - Oeil).Rotation());
	}
}

/** Met le joueur local à terre, touché par `Auteur` ; le bandit posé à `Ecart` cm devant (lacet 180) ou derrière lui */
static void HotPointT08aATerre(FHotPointT08aEssai& E, float Ecart)
{
	E.Scene(Ecart, EHotPointEquipe::Bandit);
	if (E.P()->EstATerre())
	{
		E.P()->GetComposantSante()->ServeurRelever(E.B());
	}
	E.P()->GetComposantSante()->RecevoirDegats(1000.f, E.B());
}

static void HotPointT08aConstruireBlesses(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	using namespace HotPointT08aS5;

	Etapes.Add({ TEXT("les 20 gestes du pack et la pose menottée se chargent"),
		nullptr,
		[](FHotPointT08aEssai& E)
		{
			int32 Charges = 0;
			for (const FString& Chemin : UHotPointBlessure::CheminsGestes())
			{
				const bool bLa = LoadObject<UAnimSequenceBase>(nullptr, *Chemin) != nullptr;
				E.Verifier(bLa, FString::Printf(TEXT("Geste %s"), *Chemin));
				Charges += bLa ? 1 : 0;
			}
			E.Ecrire(FString::Printf(TEXT("blessés : %d gestes chargés"), Charges));
			return true;
		} });

	// B1 : touché de face, il tombe sur le dos ; figé pendant la chute
	Etapes.Add({ TEXT("touché de face : sur le dos, chute"),
		[](FHotPointT08aEssai& E) { HotPointT08aATerre(E, 300.f); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.2)
			{
				return false;
			}
			if (E.Compteur == 0)
			{
				++E.Compteur;
				E.Verifier(E.P()->EstATerre() && E.P()->GetBlessure()->EstSurLeDos(), FString::Printf(TEXT("Touché de face : à terre %d, sur le dos %d (auteur à %.0f cm devant)"), E.P()->EstATerre(), E.P()->GetBlessure()->EstSurLeDos(), E.B() ? E.B()->GetActorLocation().X - E.P()->GetActorLocation().X : -1.f));
				E.Verifier(E.P()->GetBlessure()->EstEnChute() && E.P()->GetCharacterMovement()->GetMaxSpeed() < 1.f, TEXT("Pendant la chute : figé"));
				E.Verifier(Geste(E.P()) == EHotPointGesteCorps::Chute && Anim(E.P()).Contains(TEXT("Back_Knocked")) && SurLeCreneau(E.P()), FString::Printf(TEXT("Geste de chute sur le dos joué (%s)"), *Anim(E.P())));
				return false;
			}
			if (E.Depuis < 1.3)
			{
				return false;
			}
			E.Verifier(Geste(E.P()) == EHotPointGesteCorps::ATerre && Anim(E.P()).Contains(TEXT("Back_Injured_Idle")) && SurLeCreneau(E.P()), FString::Printf(TEXT("Puis à terre, sur le dos (%s)"), *Anim(E.P())));
			E.Verifier(FMath::IsNearlyEqual(E.P()->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), E.Arr.accroupi_demi_hauteur_cm, 1.f), TEXT("À terre : la capsule couchée"));
			E.Verifier(E.P()->GetModeDeplacement() == EHotPointModeDeplacement::Rampe, TEXT("À terre : couché pour les autres (vue des policiers IA)"));
			E.Verifier(E.P()->GetInfoCible().Message.ToString().Contains(TEXT("À terre")), FString::Printf(TEXT("Il lit son état (« %s »)"), *E.P()->GetInfoCible().Message.ToString()));
			return true;
		} });

	// B3 : sur le dos, il se tire en arrière (face à la menace) ; pas en avant ; sur le côté
	Etapes.Add({ TEXT("sur le dos : en arrière, pas en avant, sur le côté"),
		[](FHotPointT08aEssai& E) { E.P()->DefinirEntreesTest(-1.f, 0.f, false); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis >= 0.8 && E.Depuis <= 2.3)
			{
				E.NoterVitesse();
			}
			if (E.Compteur == 0 && E.Depuis >= 2.4)
			{
				++E.Compteur;
				E.Verifier(E.Proche(E.VitesseMin, E.Arr.blesse_dos_cm_s, E.Arr.blesse_dos_cm_s * 0.1f) && E.Proche(E.VitesseMax, E.Arr.blesse_dos_cm_s, E.Arr.blesse_dos_cm_s * 0.1f),
					FString::Printf(TEXT("En arrière : %.0f à %.0f cm/s (Arrestation.csv : %.0f)"), E.VitesseMin, E.VitesseMax, E.Arr.blesse_dos_cm_s));
				const float Cadence = E.P()->GetBlessure()->GetCadenceJouee();
				E.Verifier(Geste(E.P()) == EHotPointGesteCorps::Rampe && Anim(E.P()).Contains(TEXT("Back_Crawl_Backward2")) && FMath::Abs(Cadence - E.Arr.blesse_dos_cm_s / 74.7f) <= 0.08f,
					FString::Printf(TEXT("Geste : se tirer en arrière (%s), cadence %.2f (vitesse / 74,7 cm/s mesurés)"), *Anim(E.P()), Cadence));
				E.P()->DefinirEntreesTest(1.f, 0.f, false);
				E.VitesseMax = 0.f;
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 3.0 && E.Depuis <= 3.8)
			{
				E.VitesseMax = FMath::Max(E.VitesseMax, E.Vitesse());
			}
			if (E.Compteur == 1 && E.Depuis >= 3.9)
			{
				++E.Compteur;
				E.Verifier(E.VitesseMax <= 5.f, FString::Printf(TEXT("Sur le dos, en avant : il n'avance pas (%.0f cm/s)"), E.VitesseMax));
				E.P()->DefinirEntreesTest(0.f, 1.f, false);
				E.VitesseMax = 0.f;
				E.VitesseMin = TNumericLimits<float>::Max();
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= 4.8 && E.Depuis <= 6.0)
			{
				E.NoterVitesse();
			}
			if (E.Compteur == 2 && E.Depuis >= 6.1)
			{
				E.Verifier(E.Proche(E.VitesseMax, E.Arr.blesse_cote_cm_s, E.Arr.blesse_cote_cm_s * 0.1f), FString::Printf(TEXT("Sur le côté : %.0f cm/s (Arrestation.csv : %.0f)"), E.VitesseMax, E.Arr.blesse_cote_cm_s));
				E.Verifier(Anim(E.P()).Contains(TEXT("Back_Crawl_Right")), FString::Printf(TEXT("Geste : sur le côté droit (%s)"), *Anim(E.P())));
				E.P()->CesserEntreesTest();
				return true;
			}
			return false;
		} });

	Etapes.Add({ TEXT("à terre : pas de saut, la vue basse ; tenu : il ne rampe plus"),
		[](FHotPointT08aEssai& E) { E.P()->Jump(); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.4)
			{
				++E.Compteur;
				E.P()->StopJumping();
				E.Verifier(!E.P()->GetCharacterMovement()->IsFalling(), TEXT("À terre : pas de saut"));
				E.P()->GetBlessure()->ServeurDefinirTenu(true);
				E.P()->DefinirEntreesTest(-1.f, 0.f, false);
				E.VitesseMax = 0.f;
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 0.9 && E.Depuis <= 1.8)
			{
				E.VitesseMax = FMath::Max(E.VitesseMax, E.Vitesse());
			}
			if (E.Compteur == 1 && E.Depuis >= 1.9)
			{
				E.Verifier(E.VitesseMax <= 5.f, FString::Printf(TEXT("Tenu (quelqu'un maintient E sur lui) : il ne rampe plus (%.0f cm/s)"), E.VitesseMax));
				const float Attendu = E.Arr.blesse_yeux_cm - E.Arr.accroupi_demi_hauteur_cm;
				const float Z = static_cast<float>(E.P()->GetCamera()->GetRelativeLocation().Z);
				E.Verifier(FMath::Abs(Z - Attendu) <= 3.f, FString::Printf(TEXT("À terre : les yeux à %.0f cm du centre (attendu %.0f, Arrestation.csv)"), Z, Attendu));
				E.P()->GetBlessure()->ServeurDefinirTenu(false);
				E.P()->CesserEntreesTest();
				return true;
			}
			return false;
		} });

	// B5 : relevé : le geste de se relever, immobile, puis il marche
	Etapes.Add({ TEXT("relevé : se relever (immobile), puis marcher"),
		[](FHotPointT08aEssai& E) { E.P()->GetComposantSante()->ServeurRelever(E.B()); E.P()->DefinirEntreesTest(1.f, 0.f, false); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.3)
			{
				++E.Compteur;
				E.Verifier(!E.P()->EstATerre() && E.P()->GetBlessure()->EstEnRelevement(), TEXT("Relevé : il se relève"));
				E.Verifier(Geste(E.P()) == EHotPointGesteCorps::Relever && Anim(E.P()).Contains(TEXT("Revive")), FString::Printf(TEXT("Geste de se relever (%s)"), *Anim(E.P())));
				E.VitesseMax = 0.f;
			}
			if (E.Depuis >= 0.4 && E.Depuis <= E.Arr.blesse_relever_s - 0.2)
			{
				E.VitesseMax = FMath::Max(E.VitesseMax, E.Vitesse());
			}
			if (E.Depuis < E.Arr.blesse_relever_s + 0.6) // mesuré avant qu'il bute sur son sauveteur (à 4 m devant lui)
			{
				return false;
			}
			E.Verifier(E.VitesseMax <= 5.f, FString::Printf(TEXT("Pendant qu'il se relève : immobile (%.0f cm/s)"), E.VitesseMax));
			E.Verifier(E.Vitesse() >= E.Ligne.vitesse_marche_cm_s * 0.9f, FString::Printf(TEXT("Puis il marche (%.0f cm/s)"), E.Vitesse()));
			E.Verifier(Geste(E.P()) == EHotPointGesteCorps::Aucun, TEXT("Debout : plus de geste de blessé (l'animation du personnage reprend)"));
			E.P()->CesserEntreesTest();
			return true;
		} });

	// B1, B3 : touché de dos, sur le ventre ; il avance, pas en arrière
	Etapes.Add({ TEXT("touché de dos : sur le ventre, avance, pas en arrière"),
		[](FHotPointT08aEssai& E)
		{
			HotPointT08aATerre(E, -300.f);
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.2)
			{
				++E.Compteur;
				E.Verifier(E.P()->EstATerre() && !E.P()->GetBlessure()->EstSurLeDos(), TEXT("Touché de dos : sur le ventre"));
				E.Verifier(Anim(E.P()).Contains(TEXT("Front_Knocked")), FString::Printf(TEXT("Chute sur le ventre (%s)"), *Anim(E.P())));
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 1.0)
			{
				++E.Compteur;
				E.P()->DefinirEntreesTest(1.f, 0.f, false);
				E.VitesseMin = TNumericLimits<float>::Max();
				E.VitesseMax = 0.f;
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= 1.8 && E.Depuis <= 3.0)
			{
				E.NoterVitesse();
			}
			if (E.Compteur == 2 && E.Depuis >= 3.1)
			{
				++E.Compteur;
				E.Verifier(E.Proche(E.VitesseMax, E.Arr.blesse_ventre_cm_s, E.Arr.blesse_ventre_cm_s * 0.1f), FString::Printf(TEXT("Sur le ventre, en avant : %.0f cm/s (Arrestation.csv : %.0f)"), E.VitesseMax, E.Arr.blesse_ventre_cm_s));
				E.Verifier(Anim(E.P()).Contains(TEXT("Front_Crawl_Forward")), FString::Printf(TEXT("Geste : ramper sur le ventre (%s)"), *Anim(E.P())));
				E.P()->DefinirEntreesTest(-1.f, 0.f, false);
				E.VitesseMax = 0.f;
				return false;
			}
			if (E.Compteur == 3 && E.Depuis >= 3.7 && E.Depuis <= 4.5)
			{
				E.VitesseMax = FMath::Max(E.VitesseMax, E.Vitesse());
			}
			if (E.Compteur == 3 && E.Depuis >= 4.6)
			{
				E.Verifier(E.VitesseMax <= 5.f, FString::Printf(TEXT("Sur le ventre, en arrière : rien (%.0f cm/s)"), E.VitesseMax));
				E.P()->CesserEntreesTest();
				E.P()->GetComposantSante()->ServeurRelever(E.B());
				return true;
			}
			return false;
		} });

	// B6 : le joueur relève un allié à terre (E 5 s) : Revive_Normal ; l'allié est tenu ; le joueur ne bouge pas
	Etapes.Add({ TEXT("relever un allié : 5 s, mains occupées"),
		[](FHotPointT08aEssai& E)
		{
			E.Scene(120.f, EHotPointEquipe::Bandit);
			HotPointT08a::Ecrire(TEXT("blessés : le bandit posé à terre, le joueur le relève"));
			E.B()->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
			HotPointT08aViserCorps(E);
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 1.2)
			{
				++E.Compteur;
				E.Verifier(E.InfoJoueur().Contains(TEXT("Relever")), FString::Printf(TEXT("Le joueur voit « E — Relever » (%s)"), *E.InfoJoueur()));
				E.P()->DebutInteraction();
				E.P()->DefinirEntreesTest(1.f, 0.f, false);
				E.TempsMesure = E.Depuis;
				E.VitesseMax = 0.f;
				return false;
			}
			if (E.Compteur == 1)
			{
				if (E.Depuis >= E.TempsMesure + 0.5 && E.Depuis <= E.TempsMesure + 4.0)
				{
					E.VitesseMax = FMath::Max(E.VitesseMax, E.Vitesse());
				}
				if (E.Depuis >= E.TempsMesure + 2.0 && E.Repere == 0)
				{
					E.Repere = 1;
					E.Verifier(E.P()->GetBlessure()->GetGesteMains() == EHotPointGesteMains::Relever && Anim(E.P()).Contains(TEXT("Revive_Normal")) && SurLeCreneau(E.P()),
						FString::Printf(TEXT("Le joueur relève : geste Revive_Normal (%s)"), *Anim(E.P())));
					E.Verifier(E.B()->GetBlessure()->EstTenu(), TEXT("L'allié est tenu"));
				}
				if (E.B()->EstATerre())
				{
					return E.Depuis > E.TempsMesure + 8.0 && E.Verifier(false, TEXT("L'allié n'est pas relevé"));
				}
				FHotPointLigneSante Sante;
				const float Attendu = HotPointTablesJeu::TrouverSante(Sante) ? Sante.releve_allie_s : 5.f;
				E.Verifier(E.Proche(static_cast<float>(E.Depuis - E.TempsMesure), Attendu, 0.3f), FString::Printf(TEXT("Relevé en %.1f s (Sante.csv : %.0f)"), E.Depuis - E.TempsMesure, Attendu));
				E.Verifier(E.VitesseMax <= 5.f, FString::Printf(TEXT("Pendant qu'il relève, le joueur ne bouge pas (%.0f cm/s)"), E.VitesseMax));
				E.Verifier(E.P()->GetBlessure()->GetGesteMains() == EHotPointGesteMains::Aucun, TEXT("Fini : les mains libres"));
				E.P()->FinInteraction();
				E.P()->CesserEntreesTest();
				return true;
			}
			return false;
		} });

	// B7 : la dose de relevage : 2 s, Revive_Injection
	Etapes.Add({ TEXT("dose de relevage : 2 s, injection"),
		[](FHotPointT08aEssai& E)
		{
			Doses(1);
			E.Scene(120.f, EHotPointEquipe::Bandit);
			E.B()->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
			HotPointT08aViserCorps(E);
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 1.2)
			{
				++E.Compteur;
				E.Verifier(E.InfoJoueur().Contains(TEXT("Dose")), FString::Printf(TEXT("Avec une dose : « E — Dose de relevage » (%s)"), *E.InfoJoueur()));
				E.P()->DebutInteraction();
				E.TempsMesure = E.Depuis;
				return false;
			}
			if (E.Compteur == 1)
			{
				if (E.Depuis >= E.TempsMesure + 1.0 && E.Repere == 0)
				{
					E.Repere = 1;
					E.Verifier(Anim(E.P()).Contains(TEXT("Revive_Injection")), FString::Printf(TEXT("Geste : l'injection (%s)"), *Anim(E.P())));
				}
				if (E.B()->EstATerre())
				{
					return E.Depuis > E.TempsMesure + 5.0 && E.Verifier(false, TEXT("Pas relevé par la dose"));
				}
				E.Verifier(E.Proche(static_cast<float>(E.Depuis - E.TempsMesure), E.Arr.releve_dose_s, 0.3f), FString::Printf(TEXT("Relevé en %.1f s par la dose (Arrestation.csv : %.0f)"), E.Depuis - E.TempsMesure, E.Arr.releve_dose_s));
				E.P()->FinInteraction();
				Doses(0);
				return true;
			}
			return false;
		} });

	Etapes.Add({ TEXT("touché pendant le relevé : annulé"),
		[](FHotPointT08aEssai& E)
		{
			E.Scene(120.f, EHotPointEquipe::Bandit);
			E.B()->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
			HotPointT08aViserCorps(E);
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 1.2)
			{
				++E.Compteur;
				E.P()->DebutInteraction();
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 2.5)
			{
				++E.Compteur;
				E.P()->GetComposantSante()->RecevoirDegats(10.f, nullptr);
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= 7.5)
			{
				E.Verifier(E.B()->EstATerre() && !E.B()->GetBlessure()->EstTenu(), TEXT("Touché pendant le relevé : annulé, l'allié reste à terre"));
				E.P()->FinInteraction();
				return true;
			}
			return false;
		} });

	// B4, B5 : sans aide, sur le dos : la main presse la blessure de temps en temps (SelfHeal2), et reste au sol : personne ne se relève seul
	Etapes.Add({ TEXT("seul : presse sa blessure, ne se relève jamais seul"),
		[](FHotPointT08aEssai& E)
		{
			E.Scene(140.f, EHotPointEquipe::Bandit);
			E.RemettreBandit(140.f);
			E.B()->GetComposantSante()->RecevoirDegats(1000.f, E.P());
		},
		[](FHotPointT08aEssai& E)
		{
			const UHotPointSante* Sante = E.B()->GetComposantSante();
			if (E.Compteur == 0 && E.Depuis >= 0.3)
			{
				++E.Compteur;
				E.Verifier(E.B()->GetBlessure()->EstSurLeDos(), TEXT("Touché par le joueur, devant lui : sur le dos"));
			}
			if (E.Depuis >= 7.6 && E.Depuis <= 8.0 && E.Repere == 0)
			{
				E.Repere = 1;
				E.Verifier(Anim(E.B()).Contains(TEXT("SelfHeal2")), FString::Printf(TEXT("Au repos : la main presse la blessure (%s)"), *Anim(E.B())));
			}
			if (Sante->EstATerre() && E.Depuis < 32.0)
			{
				return false;
			}
			E.Verifier(E.Repere == 1, TEXT("Le geste de la main sur la blessure a été vu"));
			E.Verifier(Sante->EstATerre() && !Sante->EstMort(), TEXT("Après 32 s sans aide : toujours à terre, il ne se relève jamais seul"));
			// pour la suite de l'essai : relevé par le jeu
			E.B()->GetComposantSante()->ServeurRemettreDebout(25.f, nullptr, true);
			E.Verifier(E.B()->GetBlessure()->EstEnRelevement(), TEXT("Relevé : le geste de se relever"));
			return true;
		} });

	// B8 : un policier IA à terre ne rampe pas (GAME_DESIGN §3)
	Etapes.Add({ TEXT("policier IA à terre : ne rampe pas"),
		[](FHotPointT08aEssai& E)
		{
			E.Scene(300.f, EHotPointEquipe::Bandit);
			E.Etat(E.B())->ServeurDefinirEquipe(EHotPointEquipe::Police);
			E.B()->GetComposantSante()->RecevoirDegats(1000.f, E.P());
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 1.5)
			{
				return false;
			}
			E.Verifier(E.B()->EstATerre() && E.B()->GetCharacterMovement()->GetMaxSpeed() < 1.f && (Geste(E.B()) == EHotPointGesteCorps::ATerre || Geste(E.B()) == EHotPointGesteCorps::Soin),
				FString::Printf(TEXT("Policier sans joueur à terre : couché, il ne rampe pas (à terre %d, %.0f cm/s, geste %d, %s)"), E.B()->EstATerre(), E.B()->GetCharacterMovement()->GetMaxSpeed(), static_cast<int32>(Geste(E.B())), *Anim(E.B())));
			E.Etat(E.B())->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			E.RemettreBandit(300.f);
			return true;
		} });

	// B9 : un civil (squelette de Manny, sans santé ni arrestation) : touché, à terre, relevé, tué (poupée de chiffon)
	Etapes.Add({ TEXT("civil : touché, à terre, relevé, tué"),
		[](FHotPointT08aEssai& E)
		{
			FActorSpawnParameters Param;
			Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ACharacter* Civil = E.Monde->SpawnActor<ACharacter>(ACharacter::StaticClass(), FTransform(FRotator(0.f, 180.f, 0.f), FVector(-5000.f + 300.f, 300.f, E.Ligne.demi_hauteur_capsule_cm + 3.f)), Param);
			if (!Civil)
			{
				return;
			}
			USkeletalMesh* Maillage = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/PNJ/Civils/Civil_01/SKM_Civil_01.SKM_Civil_01"));
			UClass* Animation = LoadObject<UClass>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"));
			Civil->GetMesh()->SetSkeletalMesh(Maillage);
			Civil->GetMesh()->SetAnimInstanceClass(Animation);
			Civil->GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -E.Ligne.demi_hauteur_capsule_cm), FRotator(0.f, -90.f, 0.f));
			UHotPointBlessure* Blessure = NewObject<UHotPointBlessure>(Civil, TEXT("Blessure"));
			Blessure->RegisterComponent();
			E.Mur = Civil;
			E.Verifier(Maillage && Animation, TEXT("Civil n°1 et l'animation de Manny chargés"));
		},
		[](FHotPointT08aEssai& E)
		{
			ACharacter* Civil = Cast<ACharacter>(E.Mur.Get());
			UHotPointBlessure* B = Civil ? Civil->FindComponentByClass<UHotPointBlessure>() : nullptr;
			if (!B)
			{
				return E.Verifier(false, TEXT("Civil sans composant des blessés"));
			}
			if (E.Compteur == 0 && E.Depuis >= 0.3)
			{
				++E.Compteur;
				B->ServeurPnjATerre(E.P());
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 0.5)
			{
				++E.Compteur;
				E.Verifier(B->EstATerre() && Geste(Civil) == EHotPointGesteCorps::Chute && SurLeCreneau(Civil), FString::Printf(TEXT("Civil touché : il tombe (%s)"), *Anim(Civil)));
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= 2.0)
			{
				++E.Compteur;
				E.Verifier(Geste(Civil) == EHotPointGesteCorps::ATerre, FString::Printf(TEXT("Civil à terre (%s)"), *Anim(Civil)));
				B->ServeurPnjRelever();
				return false;
			}
			if (E.Compteur == 3 && E.Depuis >= 2.3)
			{
				++E.Compteur;
				E.Verifier(!B->EstATerre() && Geste(Civil) == EHotPointGesteCorps::Relever, FString::Printf(TEXT("Civil relevé : il se relève (%s), puis il fuira (pnj-civils)"), *Anim(Civil)));
				return false;
			}
			if (E.Compteur == 4 && E.Depuis >= 4.8)
			{
				++E.Compteur;
				B->ServeurMourir();
				return false;
			}
			if (E.Compteur == 5 && E.Depuis >= 5.5)
			{
				E.Verifier(B->EstMort() && Geste(Civil) == EHotPointGesteCorps::Mort && Civil->GetMesh()->IsSimulatingPhysics(), TEXT("Civil tué : poupée de chiffon (Chaos)"));
				E.Verifier(Civil->GetMesh()->GetPhysicsAsset() && Civil->GetMesh()->GetPhysicsAsset()->GetName() == TEXT("PA_Mannequin"), TEXT("La matière physique de Manny va au civil (il n'en a pas)"));
				E.Verifier(Civil->GetCapsuleComponent()->GetCollisionEnabled() == ECollisionEnabled::NoCollision, TEXT("Le corps ne bloque plus le passage"));
				Civil->Destroy();
				return true;
			}
			return false;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aBlessesTest, "HotPoint.T08a.Blesses", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aBlessesTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireBlesses);
}

/** Le bandit posé (recherché) est plaqué puis menotté par un policier posé 1 m derrière lui ; le joueur (voleur) le regarde à `Ecart` cm */
static void HotPointT08aMenotteParPolicier(FHotPointT08aEssai& E, float Ecart, bool bLiberable = true)
{
	E.Scene(Ecart, EHotPointEquipe::Bandit);
	E.RemettreBandit(Ecart);
	if (!E.Second.IsValid())
	{
		E.Second = E.Poser(-5000.f + Ecart + 100.f, 0.f, 180.f, EHotPointEquipe::Police, false);
	}
	E.Second->SetActorLocationAndRotation(FVector(-5000.f + Ecart + 100.f, 0.f, E.Ligne.demi_hauteur_capsule_cm + 3.f), FRotator(0.f, 180.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	E.AB()->ServeurPlaquer(E.Second.Get(), E.Monde->GetTimeSeconds());
	E.AB()->ServeurMenotter(E.Second.Get(), bLiberable);
	if (APlayerController* C = E.Controleur.Get())
	{
		C->SetControlRotation(FRotator(-20.f, 0.f, 0.f));
	}
}

static void HotPointT08aConstruireLiberation(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	using namespace HotPointT08aS5;

	Etapes.Add({ TEXT("« E — Libérer » : un voleur à 2 m, pas un policier, pas de loin"),
		[](FHotPointT08aEssai& E) { HotPointT08aMenotteParPolicier(E, 140.f); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			if (E.Compteur == 0)
			{
				++E.Compteur;
				E.Verifier(E.AB()->EstMenotte(), TEXT("Le bandit est menotté par le policier posé"));
				E.Verifier(E.InfoJoueur().Contains(TEXT("Libérer")), FString::Printf(TEXT("Un voleur voit « E — Libérer » (%s)"), *E.InfoJoueur()));
				E.Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Police);
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 0.7)
			{
				++E.Compteur;
				E.Verifier(!E.InfoJoueur().Contains(TEXT("Libérer")), TEXT("Un policier ne libère pas"));
				E.Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
				E.Repartir(-5000.f - 120.f);
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= 1.0)
			{
				E.Verifier(!E.AB()->PeutEtreLiberePar(E.P(), true), TEXT("À 2,6 m : pas de libération"));
				E.Verifier(FMath::IsNearlyEqual(E.B()->GetSante(), E.B()->GetSante()) && E.B()->GetComposantSante()->EstIntouchable(), TEXT("Menotté : intouchable"));
				return true;
			}
			return false;
		} });

	Etapes.Add({ TEXT("lâcher E, ou être touché : rien"),
		[](FHotPointT08aEssai& E) { HotPointT08aMenotteParPolicier(E, 140.f); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.5)
			{
				++E.Compteur;
				E.P()->DebutInteraction();
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 2.5)
			{
				++E.Compteur;
				E.P()->FinInteraction();
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= 3.0)
			{
				++E.Compteur;
				E.P()->DebutInteraction();
				return false;
			}
			if (E.Compteur == 3 && E.Depuis >= 5.0)
			{
				++E.Compteur;
				E.P()->GetComposantSante()->RecevoirDegats(10.f, nullptr);
				return false;
			}
			if (E.Compteur == 4 && E.Depuis >= 9.0)
			{
				E.Verifier(E.AB()->EstMenotte(), TEXT("Lâché à 2 s, puis touché à 2 s : toujours menotté"));
				E.P()->FinInteraction();
				return true;
			}
			return false;
		} });

	Etapes.Add({ TEXT("libéré en 5 s : santé 50, protégé, toujours recherché"),
		[](FHotPointT08aEssai& E) { HotPointT08aMenotteParPolicier(E, 140.f); E.EvAvant = E.Prison()->GetNbLiberations(); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.5)
			{
				++E.Compteur;
				E.P()->DebutInteraction();
				E.TempsMesure = E.Depuis;
				return false;
			}
			if (E.Compteur == 1)
			{
				if (E.Repere == 0 && E.Depuis >= E.TempsMesure + 2.0)
				{
					E.Repere = 1;
					E.Verifier(E.P()->GetBlessure()->GetGesteMains() == EHotPointGesteMains::Liberer && Anim(E.P()).Contains(TEXT("Revive_Normal")), FString::Printf(TEXT("Le voleur défait les menottes (%s)"), *Anim(E.P())));
					E.Verifier(E.B()->GetBlessure()->EstTenu() && Geste(E.B()) == EHotPointGesteCorps::Menotte, FString::Printf(TEXT("L'arrêté à genoux, tenu (%s)"), *Anim(E.B())));
				}
				if (E.AB()->EstMenotte())
				{
					return E.Depuis > E.TempsMesure + 8.0 && E.Verifier(false, TEXT("Pas libéré"));
				}
				++E.Compteur;
				E.Verifier(E.Proche(static_cast<float>(E.Depuis - E.TempsMesure), E.Arr.liberation_s, 0.3f), FString::Printf(TEXT("Libéré en %.1f s (Arrestation.csv : %.0f)"), E.Depuis - E.TempsMesure, E.Arr.liberation_s));
				E.Verifier(FMath::IsNearlyEqual(E.B()->GetSante(), E.Arr.liberation_sante) && !E.B()->GetComposantSante()->EstIntouchable(), FString::Printf(TEXT("Santé %.0f (Arrestation.csv : %.0f), de nouveau touchable"), E.B()->GetSante(), E.Arr.liberation_sante));
				E.Verifier(E.AB()->EstProtege() && !E.AB()->ServeurPlaquer(E.Second.Get(), E.Monde->GetTimeSeconds()), TEXT("Protégé du plaquage (10 s)"));
				E.Verifier(E.Etat(E.B())->EstRecherche(), TEXT("Toujours recherché (GAME_DESIGN §9)"));
				E.Verifier(E.Prison()->GetNbLiberations() == E.EvAvant + 1, TEXT("« Libéré » diffusé une fois"));
				E.Verifier(E.B()->GetBlessure()->EstEnRelevement() && Anim(E.B()).Contains(TEXT("Back_Revive_Adj")), FString::Printf(TEXT("Il se relève depuis les genoux (%s)"), *Anim(E.B())));
				E.P()->FinInteraction();
				return true;
			}
			return false;
		} });

	Etapes.Add({ TEXT("arrêté par les militaires : pas de libération"),
		[](FHotPointT08aEssai& E) { HotPointT08aMenotteParPolicier(E, 140.f, false); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			E.Verifier(E.AB()->EstMenotte() && !E.AB()->EstLiberable() && !E.InfoJoueur().Contains(TEXT("Libérer")), TEXT("Arrêté par les militaires : « Libérer » n'apparaît pas"));
			E.AB()->ServeurLiberer();
			if (E.Second.IsValid())
			{
				E.Second->Destroy();
			}
			return true;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aLiberationTest, "HotPoint.T08a.Liberation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aLiberationTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireLiberation);
}

/** Le joueur local est le bandit : plaqué et menotté par un policier posé, il succombe, regarde un allié, puis retourne au QG */
static void HotPointT08aConstruireSuccombe(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	Etapes.Add({ TEXT("menotté : la vue passe à la troisième personne"),
		[](FHotPointT08aEssai& E)
		{
			E.Repartir(-5000.f);
			E.Etat(E.P())->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			E.Etat(E.P())->ServeurDefinirRecherche(true);
			E.Second = E.Poser(-5000.f - 100.f, 0.f, 0.f, EHotPointEquipe::Police, false);
			E.Allie = E.Poser(-5000.f, 1500.f, 0.f, EHotPointEquipe::Bandit, false);
			E.Prison()->ViderPlanques();
			E.Prison()->AjouterPlanque(TEXT("PLANQUE_ESSAI"), FTransform(FVector(15000.f, 0.f, E.Ligne.demi_hauteur_capsule_cm + 3.f)));
			E.A()->ServeurPlaquer(E.Second.Get(), E.Monde->GetTimeSeconds());
			E.A()->ServeurMenotter(E.Second.Get());
			E.Repere = E.Prison()->GetNbConfirmations();
			HotPointT08a::Saisie = HotPointT08a::FSaisieVue();
			E.Prison()->SaisirButin = [](AActor* Bandit, float Part) { ++HotPointT08a::Saisie.Appels; HotPointT08a::Saisie.Part = Part; HotPointT08a::Saisie.Bandit = Bandit; return 500; };
			E.Prison()->TransferAuQG.Add([](AActor* Ancien, AActor* Nouveau) { ++HotPointT08a::Saisie.Transferts; HotPointT08a::Saisie.Ancien = Ancien; HotPointT08a::Saisie.Nouveau = Nouveau; });
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.8)
			{
				return false;
			}
			E.Verifier(E.A()->EstMenotte() && E.P()->EstVueExterieure(), TEXT("Menotté : vue à la troisième personne"));
			E.Verifier(FVector::Dist(E.P()->GetCamera()->GetComponentLocation(), E.P()->GetActorLocation()) > 150.f, TEXT("La caméra est derrière lui"));
			E.Verifier(E.P()->GetInfoCible().Message.ToString().Contains(TEXT("Menotté")), FString::Printf(TEXT("Il lit son compte à rebours (« %s »)"), *E.P()->GetInfoCible().Message.ToString()));
			E.A()->ServeurDefinirResteSurPlace(0.5f);
			return true;
		} });

	Etapes.Add({ TEXT("il succombe : confirmation, corps, choix"),
		nullptr,
		[](FHotPointT08aEssai& E)
		{
			if (!E.A()->EstSuccombe())
			{
				return E.Depuis > 3.0 && E.Verifier(false, TEXT("Il ne succombe pas"));
			}
			if (E.Depuis < 0.5)
			{
				return false;
			}
			E.Verifier(E.Prison()->GetNbConfirmations() == E.Repere + 1, TEXT("Arrestation confirmée une fois"));
			E.Verifier(HotPointT08a::Saisie.Appels == 1 && HotPointT08a::Saisie.Bandit.Get() == E.P(), TEXT("Confirmée : le sac saisit tout, une fois"));
			E.Verifier(E.P()->GetBlessure()->EstMort() && E.P()->GetMesh()->IsSimulatingPhysics(), TEXT("Le corps tombe (poupée de chiffon)"));
			E.Verifier(E.P()->GetInfoCible().Message.ToString().Contains(TEXT("QG")), FString::Printf(TEXT("Il lit son choix (« %s »)"), *E.P()->GetInfoCible().Message.ToString()));
			return true;
		} });

	Etapes.Add({ TEXT("Espace : il suit un allié"),
		[](FHotPointT08aEssai& E)
		{
			// l'allié posé n'a pas de contrôleur : on lui en donne un (un joueur IA qui ne fait rien) pour qu'il compte comme « en jeu »
			if (E.Allie.IsValid())
			{
				E.Allie->SpawnDefaultController();
			}
			E.P()->DemanderSuivreAllie();
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.8)
			{
				return false;
			}
			E.Verifier(E.Controleur.IsValid() && E.Controleur->GetViewTarget() == E.Allie.Get(), TEXT("La vue suit l'allié"));
			return true;
		} });

	Etapes.Add({ TEXT("E : retour au QG ; le corps reste au sol"),
		[](FHotPointT08aEssai& E)
		{
			E.Mur = E.P();
			E.EvAvant = E.EvReapparitions;
			E.P()->DebutInteraction();
			E.P()->FinInteraction();
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			E.Verifier(E.P() && E.P() != E.Mur.Get(), TEXT("Un nouveau personnage"));
			E.Verifier(E.P() && FVector::Dist2D(E.P()->GetActorLocation(), FVector(15000.f, 0.f, 0.f)) < 100.f && E.DernierePlanque == FName(TEXT("PLANQUE_ESSAI")), TEXT("À la planque"));
			E.Verifier(E.Mur.IsValid() && E.Mur->GetLifeSpan() > 0.f, FString::Printf(TEXT("L'ancien corps reste au sol (%.0f s)"), E.Mur.IsValid() ? E.Mur->GetLifeSpan() : -1.f));
			E.Verifier(E.P() && !E.P()->GetArrestation()->EstImmobilise() && !E.P()->EstVueExterieure(), TEXT("Libre, vue à la première personne"));
			E.Verifier(HotPointT08a::Saisie.Transferts == 1 && HotPointT08a::Saisie.Ancien.Get() == E.Mur.Get() && HotPointT08a::Saisie.Nouveau.Get() == E.P(),
				TEXT("Au QG : le transfert (poche sûre) est appelé de l'ancien corps au nouveau personnage"));
			E.Prison()->SaisirButin = nullptr;
			E.Prison()->TransferAuQG.Pop();
			if (E.Second.IsValid()) E.Second->Destroy();
			if (E.Allie.IsValid()) E.Allie->Destroy();
			return true;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aSuccombeTest, "HotPoint.T08a.Succombe", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aSuccombeTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireSuccombe);
}

// ============================================================================================================
// 9. S5 : les photos des gestes en jeu (preuve visuelle), sur la carte du quartier, éditeur avec écran :
//    HOTPOINT_CAPTURES=<dossier> .\Tools\lancer_tests.ps1 -Filtre "HotPoint.T08a.Photos" -Dossier ... -Editeur
// ============================================================================================================

class FHotPointT08aPhotos : public IAutomationLatentCommand
{
public:
	FHotPointT08aPhotos(FAutomationTestBase* InTest, const FString& InDossier) : Test(InTest), Dossier(InDossier) {}

	virtual bool Update() override
	{
		UWorld* Monde = AutomationCommon::GetAnyGameWorld();
		APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
		AHotPointPersonnage* Joueur = PC ? Cast<AHotPointPersonnage>(PC->GetPawn()) : nullptr;
		if (!Joueur)
		{
			return FPlatformTime::Seconds() - DebutReel > 120.0 && (Test->AddError(TEXT("Pas de joueur à pied")), true);
		}
		const double T = Monde->GetTimeSeconds();
		if (Debut < 0.0)
		{
			Debut = T;
		}
		const double Depuis = T - Debut;
		if (Etape == 0)
		{
			if (Depuis >= 3.0)
			{
				Etape = 1;
				Poser(Monde, Joueur);
				T0 = Depuis + 3.0;
			}
			return false;
		}
		// une vue toutes les 1,5 s : l'ensemble, puis chaque sujet de trois quarts à 2,6 m ; la photo 1 s après la mise en place
		const int32 K = FMath::FloorToInt((Depuis - T0) / 1.5);
		if (K < 0)
		{
			return false;
		}
		if (K > Sujets.Num())
		{
			return true;
		}
		if (K != DernierePlace)
		{
			DernierePlace = K;
			if (K == 0)
			{
				Vue(Monde, PC, Origine + FVector(-260.f, 540.f, 230.f), Origine + FVector(250.f, 540.f, 20.f));
			}
			else if (AActor* Qui = Sujets[K - 1].Get())
			{
				const FVector C = Qui->GetActorLocation() - FVector(0.f, 0.f, 40.f);
				Vue(Monde, PC, C + FVector(-190.f, -170.f, 120.f), C);
			}
		}
		if (Depuis - T0 - K * 1.5 >= 1.0 && K != DerniereCapture)
		{
			DerniereCapture = K;
			Capturer(K == 0 ? TEXT("00_ensemble") : *Noms[K - 1]);
		}
		return false;
	}

private:
	AHotPointPersonnage* Poser1(UWorld* Monde, const FVector& Ou, float Lacet, EHotPointEquipe Camp, bool bRecherche)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointPersonnage* P = Monde->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), FTransform(FRotator(0.f, Lacet, 0.f), Ou), Param);
		if (P)
		{
			AHotPointEtatJoueur* Etat = Monde->SpawnActor<AHotPointEtatJoueur>();
			P->SetPlayerState(Etat);
			Etat->ServeurDefinirEquipe(Camp);
			Etat->ServeurDefinirRecherche(bRecherche);
		}
		return P;
	}

	void Poser(UWorld* Monde, AHotPointPersonnage* Joueur)
	{
		Origine = Joueur->GetActorLocation();
		const float Z = Origine.Z;
		auto Ici = [this, Z](float X, float Y) { return FVector(Origine.X + X, Origine.Y + Y, Z); };
		// 1 : touché de face, à terre sur le dos (l'auteur devant lui, puis retiré)
		AHotPointPersonnage* Dos = Poser1(Monde, Ici(250.f, 0.f), 180.f, EHotPointEquipe::Bandit, false);
		AHotPointPersonnage* Auteur = Poser1(Monde, Ici(100.f, 0.f), 0.f, EHotPointEquipe::Bandit, false);
		Dos->GetComposantSante()->RecevoirDegats(1000.f, Auteur);
		Auteur->Destroy();
		// 2 : à terre sur le ventre
		AHotPointPersonnage* Ventre = Poser1(Monde, Ici(250.f, 180.f), 180.f, EHotPointEquipe::Bandit, false);
		Ventre->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
		// 3 : menotté sur place, à genoux (plaqué puis menotté par un policier posé)
		AHotPointPersonnage* Menotte = Poser1(Monde, Ici(250.f, 360.f), 180.f, EHotPointEquipe::Bandit, true);
		AHotPointPersonnage* Garde = Poser1(Monde, Ici(350.f, 360.f), 180.f, EHotPointEquipe::Police, false);
		Menotte->GetArrestation()->ServeurPlaquer(Garde, Monde->GetTimeSeconds());
		Menotte->GetArrestation()->ServeurMenotter(Garde);
		Garde->SetActorLocation(Ici(420.f, 420.f));
		// 4 : un policier qui menotte un bandit plaqué
		AHotPointPersonnage* Plaque = Poser1(Monde, Ici(250.f, 540.f), 180.f, EHotPointEquipe::Bandit, true);
		AHotPointPersonnage* Policier = Poser1(Monde, Ici(340.f, 540.f), 180.f, EHotPointEquipe::Police, false);
		Plaque->GetArrestation()->ServeurPlaquer(Policier, Monde->GetTimeSeconds());
		Policier->GetBlessure()->ServeurDefinirGesteMains(EHotPointGesteMains::Menotter);
		Plaque->GetBlessure()->ServeurDefinirTenu(true);
		// 5 : un voleur qui relève un allié avec une dose (injection)
		AHotPointPersonnage* Blesse = Poser1(Monde, Ici(250.f, 720.f), 180.f, EHotPointEquipe::Bandit, false);
		AHotPointPersonnage* Sauveur = Poser1(Monde, Ici(170.f, 720.f), 0.f, EHotPointEquipe::Bandit, false);
		Blesse->GetComposantSante()->RecevoirDegats(1000.f, Sauveur);
		Sauveur->GetBlessure()->ServeurDefinirGesteMains(EHotPointGesteMains::Dose);
		Blesse->GetBlessure()->ServeurDefinirTenu(true);
		// 6 : un voleur qui relève à la main
		AHotPointPersonnage* Blesse2 = Poser1(Monde, Ici(250.f, 900.f), 180.f, EHotPointEquipe::Bandit, false);
		AHotPointPersonnage* Sauveur2 = Poser1(Monde, Ici(170.f, 900.f), 0.f, EHotPointEquipe::Bandit, false);
		Blesse2->GetComposantSante()->RecevoirDegats(1000.f, Sauveur2);
		Sauveur2->GetBlessure()->ServeurDefinirGesteMains(EHotPointGesteMains::Relever);
		Blesse2->GetBlessure()->ServeurDefinirTenu(true);
		// 7 : succombé (poupée de chiffon)
		AHotPointPersonnage* Mort = Poser1(Monde, Ici(250.f, 1080.f), 180.f, EHotPointEquipe::Bandit, true);
		AHotPointPersonnage* Garde2 = Poser1(Monde, Ici(350.f, 1080.f), 180.f, EHotPointEquipe::Police, false);
		Mort->GetArrestation()->ServeurPlaquer(Garde2, Monde->GetTimeSeconds());
		Mort->GetArrestation()->ServeurMenotter(Garde2);
		Mort->GetArrestation()->ServeurDefinirResteSurPlace(1.5f);
		Garde2->SetActorLocation(Ici(450.f, 1150.f));
		Sujets = { Dos, Ventre, Menotte, Policier, Sauveur, Sauveur2, Mort };
		Noms = { TEXT("01_a_terre_dos"), TEXT("02_a_terre_ventre"), TEXT("03_menotte_a_genoux"), TEXT("04_policier_menotte"), TEXT("05_dose_relevage"), TEXT("06_relever_allie"), TEXT("07_succombe") };
	}

	void Vue(UWorld* Monde, APlayerController* PC, const FVector& De, const FVector& Vers)
	{
		if (!Camera.IsValid())
		{
			Camera = Monde->SpawnActor<ACameraActor>(De, FRotator::ZeroRotator);
		}
		Camera->SetActorLocationAndRotation(De, (Vers - De).Rotation());
		PC->SetViewTarget(Camera.Get());
	}

	void Capturer(const TCHAR* Nom)
	{
		const FString Fichier = FPaths::Combine(Dossier, FString(Nom) + TEXT(".png"));
		FScreenshotRequest::RequestScreenshot(Fichier, false, false);
		HotPointT08a::Ecrire(FString::Printf(TEXT("photo demandée : %s"), *Fichier));
	}

	FAutomationTestBase* Test;
	FString Dossier;
	FVector Origine = FVector::ZeroVector;
	TArray<TWeakObjectPtr<AActor>> Sujets;
	TArray<FString> Noms;
	TWeakObjectPtr<ACameraActor> Camera;
	int32 Etape = 0;
	double Debut = -1.0;
	double T0 = 0.0;
	int32 DernierePlace = -1;
	int32 DerniereCapture = -1;
	const double DebutReel = FPlatformTime::Seconds();
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aPhotosTest, "HotPoint.T08a.Photos", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aPhotosTest::RunTest(const FString& Parameters)
{
	const FString Dossier = FPlatformMisc::GetEnvironmentVariable(TEXT("HOTPOINT_CAPTURES"));
	if (Dossier.IsEmpty())
	{
		AddInfo(TEXT("HOTPOINT_CAPTURES n'est pas défini : pas de photos (essai ignoré)"));
		return true;
	}
	if (!TestTrue(TEXT("Ouverture de la carte"), FEditorFileUtils::LoadMap(HotPointT08a::CarteQuartier, false, false)))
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
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT08aTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT08aPhotos(this, Dossier));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT08aTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT08aRemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ============================================================================================================
// 10. S5 : la charge à 14 personnages (GAME_DESIGN §12 : 7 contre 7) : coût des blessés, par image, sur la machine qui affiche
// ============================================================================================================

static void HotPointT08aConstruireCharge(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	static TArray<TWeakObjectPtr<AHotPointPersonnage>> Foule;
	static double TempsDebout = 0.0;
	static int32 ImagesDebout = 0;
	Etapes.Add({ TEXT("14 personnages debout : la référence"),
		[](FHotPointT08aEssai& E)
		{
			Foule.Reset();
			TempsDebout = 0.0;
			ImagesDebout = 0;
			for (int32 I = 0; I < 13; ++I)
			{
				Foule.Add(E.Poser(-5000.f + 300.f + (I % 7) * 150.f, (I / 7) * 300.f - 150.f, 180.f, I % 2 ? EHotPointEquipe::Police : EHotPointEquipe::Bandit, I % 2 == 0));
			}
			E.TempsMesure = FPlatformTime::Seconds();
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 1.0)
			{
				E.TempsMesure = FPlatformTime::Seconds();
				return false;
			}
			++ImagesDebout;
			if (E.Depuis < 4.0)
			{
				return false;
			}
			TempsDebout = (FPlatformTime::Seconds() - E.TempsMesure) / FMath::Max(1, ImagesDebout);
			return true;
		} });

	Etapes.Add({ TEXT("14 personnages : à terre, menottés, morts, qui relèvent"),
		[](FHotPointT08aEssai& E)
		{
			// le joueur et 13 posés : 6 à terre, 3 menottés, 2 qui relèvent, 2 morts
			for (int32 I = 0; I < Foule.Num(); ++I)
			{
				AHotPointPersonnage* Qui = Foule[I].Get();
				if (!Qui)
				{
					continue;
				}
				if (I < 6)
				{
					Qui->GetComposantSante()->RecevoirDegats(1000.f, I % 2 ? E.P() : nullptr);
				}
				else if (I < 9)
				{
					AHotPointPersonnage* Garde = Foule[(I + 1) % Foule.Num()].Get();
					E.Etat(Qui)->ServeurDefinirRecherche(true);
					E.Etat(Qui)->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
					AHotPointPersonnage* Policier = E.Poser(Qui->GetActorLocation().X + 80.f, Qui->GetActorLocation().Y, 180.f, EHotPointEquipe::Police, false);
					Qui->GetArrestation()->ServeurPlaquer(Policier, E.Monde->GetTimeSeconds());
					Qui->GetArrestation()->ServeurMenotter(Policier);
					Policier->Destroy();
				}
				else if (I < 11)
				{
					Qui->GetBlessure()->ServeurDefinirGesteMains(I == 9 ? EHotPointGesteMains::Relever : EHotPointGesteMains::Dose);
				}
				else
				{
					Qui->GetBlessure()->ServeurMourir();
				}
			}
			E.Compteur = 0;
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Depuis < 1.5)
			{
				E.TempsMesure = FPlatformTime::Seconds();
				return false;
			}
			++E.Compteur;
			if (E.Depuis < 4.5)
			{
				return false;
			}
			const double Blesses = (FPlatformTime::Seconds() - E.TempsMesure) / FMath::Max(1, E.Compteur);
			const double Ecart = (Blesses - TempsDebout) * 1000.0;
			HotPointT08a::Ecrire(FString::Printf(TEXT("charge 14 : %.2f ms par image debout, %.2f ms avec les blessés (écart %.2f ms ; 6 à terre, 3 menottés, 2 qui relèvent, 2 morts)"), TempsDebout * 1000.0, Blesses * 1000.0, Ecart));
			E.Verifier(Ecart <= 1.5, FString::Printf(TEXT("14 personnages : les blessés coûtent %.2f ms par image de plus (au plus 1,5 ms, 1/11 d'une image à 90 images/s)"), Ecart));
			for (const TWeakObjectPtr<AHotPointPersonnage>& Qui : Foule)
			{
				if (Qui.IsValid())
				{
					Qui->Destroy();
				}
			}
			Foule.Reset();
			return true;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aChargeTest, "HotPoint.T08a.BlessesCharge14", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aChargeTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireCharge);
}


// ============================================================================================================
// 9. S5 (12/11) : les soins du sac (pansement, auto-injecteur, trousse) et les objets du pack First_Aid_Health_Kit
//    Fiche TASKS/T08a-arrestation.md, éléments B10 à B13 ; GAME_DESIGN §6 « Soins »
// ============================================================================================================

namespace HotPointT08aSoins
{
	static const FName Pansement(TEXT("PANSEMENT"));
	static const FName Injecteur(TEXT("AUTOINJECTEUR"));
	static const FName Trousse(TEXT("TROUSSE_SOINS"));

	/** Le sac du joueur (donné par la session sacs à l'apparition ; sinon donné ici) */
	static UHotPointSac* Sac(FHotPointT08aEssai& E)
	{
		UHotPointSac* S = UHotPointSac::De(E.P());
		if (!S)
		{
			if (UHotPointSacs* Sacs = UHotPointSacs::Get(E.Monde))
			{
				S = Sacs->Equiper(E.P());
			}
		}
		return S;
	}

	static int32 Combien(FHotPointT08aEssai& E, FName Objet)
	{
		const UHotPointSac* S = UHotPointSac::De(E.P());
		return S ? S->GetContenu().Combien(Objet) : -1;
	}

	/** Le joueur debout, voleur, à `Sante` points, avec exactement ces soins dans son sac, tourné vers +X, immobile */
	static void Preparer(FHotPointT08aEssai& E, float Sante, int32 NbPansements, int32 NbInjecteurs, int32 NbTrousses)
	{
		E.Repartir(-5000.f);
		if (AHotPointEtatJoueur* Etat = E.Etat(E.P()))
		{
			Etat->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
		}
		UHotPointSoins* Soins = E.P()->GetSoins();
		Soins->ServeurArreter(TEXT("ESSAI"));
		E.P()->GetBlessure()->ServeurDefinirGesteMains(EHotPointGesteMains::Aucun);
		E.P()->GetComposantSante()->ServeurRemettreDebout(Sante, nullptr, false);
		if (UHotPointSac* S = Sac(E))
		{
			for (const FName& Soin : UHotPointSoins::SoinsDuSac())
			{
				S->ServeurRetirer(Soin, 99);
			}
			S->RecevoirObjet(Pansement, NbPansements);
			S->RecevoirObjet(Injecteur, NbInjecteurs);
			S->RecevoirObjet(Trousse, NbTrousses);
		}
	}

	static FString Modele(const FHotPointT08aEssai& E)
	{
		const UStaticMeshComponent* Objet = E.P() ? E.P()->GetSoins()->GetObjetTenu() : nullptr;
		return Objet && Objet->IsVisible() && Objet->GetStaticMesh() ? Objet->GetStaticMesh()->GetName() : FString();
	}

	static FName Accroche(const FHotPointT08aEssai& E)
	{
		const UStaticMeshComponent* Objet = E.P() ? E.P()->GetSoins()->GetObjetTenu() : nullptr;
		return Objet && Objet->GetAttachParent() == E.P()->GetMesh() ? Objet->GetAttachSocketName() : NAME_None;
	}

	/** Ce que le composant a diffusé (fin réussie ou coupée) */
	struct FVu
	{
		int32 Reussis = 0;
		int32 Coupes = 0;
		FName Dernier;
	};
	static FVu Vu;
}

static void HotPointT08aConstruireSoins(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	using namespace HotPointT08aSoins;
	using namespace HotPointT08aS5;

	Etapes.Add({ TEXT("Soins.csv et les objets du pack"),
		nullptr,
		[](FHotPointT08aEssai& E)
		{
			E.Verifier(E.P()->GetSoins() != nullptr, TEXT("Le personnage a le composant des soins"));
			for (const TCHAR* Nom : { TEXT("PANSEMENT"), TEXT("AUTOINJECTEUR"), TEXT("TROUSSE_SOINS"), TEXT("RELEVER"), TEXT("DOSE_RELEVAGE") })
			{
				FHotPointLigneSoin L;
				const bool bLigne = UHotPointSoins::TrouverLigne(Nom, L);
				E.Verifier(bLigne && !L.nom.IsEmpty() && L.duree_s > 0.f, FString::Printf(TEXT("Soins.csv : ligne %s"), Nom));
				E.Verifier(bLigne && LoadObject<UStaticMesh>(nullptr, *L.modele) != nullptr, FString::Printf(TEXT("%s : le modèle du pack se charge (%s)"), Nom, *L.modele));
			}
			E.Verifier(Sac(E) != nullptr, TEXT("Le joueur a un sac (session sacs)"));
			Vu = FVu();
			E.P()->GetSoins()->OnSoin.AddLambda([](AActor*, FName Soin, bool bReussi) { (bReussi ? Vu.Reussis : Vu.Coupes)++; Vu.Dernier = Soin; });
			return true;
		} });

	// B10 : le serveur choisit le soin qui ne gaspille rien
	Etapes.Add({ TEXT("le choix sans gaspiller"),
		nullptr,
		[](FHotPointT08aEssai& E)
		{
			const UHotPointSoins* Soins = E.P()->GetSoins();
			struct FCas { float Sante; int32 P; int32 I; int32 T; FName Attendu; const TCHAR* Pourquoi; };
			const FCas Cas[] = {
				{ 90.f, 2, 1, 1, Pansement, TEXT("il manque 10 : rien de plus petit, le pansement") },
				{ 60.f, 2, 1, 1, Injecteur, TEXT("il manque 40 : l'auto-injecteur (35), pas la trousse (60)") },
				{ 30.f, 2, 1, 1, Trousse, TEXT("il manque 70 : la trousse (60)") },
				{ 50.f, 2, 0, 1, Pansement, TEXT("il manque 50, sans auto-injecteur : le pansement, pas la trousse") },
				{ 30.f, 0, 0, 1, Trousse, TEXT("il manque 70, seulement une trousse") },
				{ 95.f, 0, 0, 1, Trousse, TEXT("il manque 5, seulement une trousse : la trousse") },
				{ 100.f, 2, 1, 1, NAME_None, TEXT("santé pleine : rien") },
				{ 50.f, 0, 0, 0, NAME_None, TEXT("sac sans soin : rien") },
			};
			for (const FCas& C : Cas)
			{
				Preparer(E, C.Sante, C.P, C.I, C.T);
				FString Raison;
				const FName Choix = Soins->ChoisirSoin(&Raison);
				E.Verifier(Choix == C.Attendu, FString::Printf(TEXT("Santé %.0f, sac %d/%d/%d : %s (choisi %s%s%s)"), C.Sante, C.P, C.I, C.T, C.Pourquoi,
					*Choix.ToString(), Raison.IsEmpty() ? TEXT("") : TEXT(" : "), *Raison));
			}
			return true;
		} });

	// B11 : le pansement : H, 2 s en marchant à 60 % (ni course ni saut), +15 à la fin seulement, l'objet du pack dans la main gauche
	Etapes.Add({ TEXT("pansement : en marchant, +15 à la fin"),
		[](FHotPointT08aEssai& E)
		{
			Preparer(E, 50.f, 2, 0, 0);
			E.P()->DefinirEntreesTest(1.f, 0.f, true);
		},
		[](FHotPointT08aEssai& E)
		{
			FHotPointLigneSoin L;
			UHotPointSoins::TrouverLigne(Pansement, L);
			const float Marche = E.M()->MaxWalkSpeed * L.vitesse_pct / 100.f;
			if (E.Compteur == 0 && E.Depuis >= 1.0)
			{
				// il court à pleine vitesse, puis appuie sur H
				++E.Compteur;
				E.Verifier(E.Vitesse() > E.M()->MaxWalkSpeed + 50.f, FString::Printf(TEXT("Avant le soin, il court (%.0f cm/s)"), E.Vitesse()));
				E.P()->GetSoins()->DemanderSoin();
				E.Repere = Vu.Reussis;
				E.TempsMesure = E.Depuis;
				E.VitesseMax = 0.f;
				E.VitesseMin = TNumericLimits<float>::Max();
				return false;
			}
			const double T = E.Depuis - E.TempsMesure;
			if (E.Compteur == 1 && T >= 0.5 && T <= 1.7)
			{
				E.NoterVitesse();
			}
			if (E.Compteur == 1 && T >= 0.6 && T < 0.7)
			{
				E.P()->Jump();
			}
			if (E.Compteur == 1 && T >= 1.0)
			{
				++E.Compteur;
				E.P()->StopJumping();
				E.Verifier(E.P()->GetSoins()->GetSoinEnCours() == Pansement, TEXT("H : le pansement (le seul soin du sac)"));
				E.Verifier(FMath::IsNearlyEqual(E.P()->GetSante(), 50.f) && Combien(E, Pansement) == 2, FString::Printf(TEXT("Pendant le soin : santé %.0f, %d pansement(s) (rien avant la fin)"), E.P()->GetSante(), Combien(E, Pansement)));
				E.Verifier(!E.P()->GetCharacterMovement()->IsFalling(), TEXT("Pendant le soin : pas de saut"));
				E.Verifier(Modele(E) == TEXT("SM_GauzeBandage1_01") && Accroche(E) == TEXT("hand_l"), FString::Printf(TEXT("Le bandage du pack dans la main gauche (%s, %s)"), *Modele(E), *Accroche(E).ToString()));
				const float Progression = E.P()->GetProgressionMaintien();
				E.Verifier(Progression > 0.35f && Progression < 0.65f, FString::Printf(TEXT("La barre du soin à mi-chemin (%.2f)"), Progression));
				E.Verifier(E.InfoJoueur().Contains(L.nom) && E.InfoJoueur().Contains(TEXT("H")), FString::Printf(TEXT("Il lit son soin (« %s »)"), *E.InfoJoueur()));
				return false;
			}
			if (E.Compteur == 2 && T >= L.duree_s + 0.2)
			{
				++E.Compteur;
				E.Verifier(E.Proche(E.VitesseMax, Marche, Marche * 0.08f) && E.VitesseMin >= Marche * 0.85f,
					FString::Printf(TEXT("Pendant le soin, Maj tenue : %.0f à %.0f cm/s (marche à %.0f %% : %.0f)"), E.VitesseMin, E.VitesseMax, L.vitesse_pct, Marche));
				E.Verifier(FMath::IsNearlyEqual(E.P()->GetSante(), 50.f + L.soin_pv) && Combien(E, Pansement) == 1 && !E.P()->GetSoins()->EstEnSoin(),
					FString::Printf(TEXT("Après %.0f s : santé %.0f (+%.0f), %d pansement(s)"), L.duree_s, E.P()->GetSante(), L.soin_pv, Combien(E, Pansement)));
				E.Verifier(Vu.Reussis == E.Repere + 1 && Vu.Dernier == Pansement, TEXT("« Soin réussi » diffusé (sons, mesures)"));
				E.Verifier(Modele(E).IsEmpty(), TEXT("L'objet est rangé"));
				return false;
			}
			if (E.Compteur == 3 && T >= L.duree_s + 1.2)
			{
				E.Verifier(E.Vitesse() > E.M()->MaxWalkSpeed + 50.f, FString::Printf(TEXT("Après le soin, il court de nouveau (%.0f cm/s)"), E.Vitesse()));
				E.P()->CesserEntreesTest();
				return true;
			}
			return false;
		} });

	// B11 : l'auto-injecteur : +35 en 3 s, dans la main droite
	Etapes.Add({ TEXT("auto-injecteur : +35 en 3 s"),
		[](FHotPointT08aEssai& E)
		{
			Preparer(E, 40.f, 1, 1, 0);
			E.P()->GetSoins()->DemanderSoin();
		},
		[](FHotPointT08aEssai& E)
		{
			FHotPointLigneSoin L;
			UHotPointSoins::TrouverLigne(Injecteur, L);
			if (E.Compteur == 0 && E.Depuis >= 1.0)
			{
				++E.Compteur;
				E.Verifier(E.P()->GetSoins()->GetSoinEnCours() == Injecteur, TEXT("Il manque 60 : l'auto-injecteur"));
				E.Verifier(Modele(E) == TEXT("SM_HealthSyringe1_01") && Accroche(E) == TEXT("hand_r"), FString::Printf(TEXT("L'auto-injecteur du pack dans la main droite (%s, %s)"), *Modele(E), *Accroche(E).ToString()));
				return false;
			}
			if (E.Depuis < L.duree_s + 0.2)
			{
				return false;
			}
			E.Verifier(FMath::IsNearlyEqual(E.P()->GetSante(), 40.f + L.soin_pv) && Combien(E, Injecteur) == 0 && Combien(E, Pansement) == 1,
				FString::Printf(TEXT("Après %.0f s : santé %.0f (+%.0f), auto-injecteur utilisé, pansement gardé"), L.duree_s, E.P()->GetSante(), L.soin_pv));
			return true;
		} });

	// B12 : la trousse : à genoux devant la trousse ouverte posée au sol, immobile, le corps ne tourne pas ; +60 en 8 s
	Etapes.Add({ TEXT("trousse : à genoux, immobile, +60 en 8 s"),
		[](FHotPointT08aEssai& E)
		{
			Preparer(E, 20.f, 0, 0, 1);
			E.P()->GetSoins()->DemanderSoin();
			E.P()->DefinirEntreesTest(1.f, 0.f, true);
		},
		[](FHotPointT08aEssai& E)
		{
			FHotPointLigneSoin L;
			UHotPointSoins::TrouverLigne(Trousse, L);
			if (E.Depuis >= 0.6 && E.Depuis <= 2.0)
			{
				E.NoterVitesse();
			}
			if (E.Compteur == 0 && E.Depuis >= 1.0)
			{
				++E.Compteur;
				if (APlayerController* C = E.Controleur.Get())
				{
					C->SetControlRotation(FRotator(0.f, 90.f, 0.f));
				}
				E.Verifier(E.P()->GetSoins()->EstAGenoux() && Geste(E.P()) == EHotPointGesteCorps::Soin && Anim(E.P()).Contains(TEXT("Revive_Normal")) && SurLeCreneau(E.P()),
					FString::Printf(TEXT("À genoux, les mains dans la trousse (%s)"), *Anim(E.P())));
				const UStaticMeshComponent* Objet = E.P()->GetSoins()->GetObjetTenu();
				const FVector Pieds = E.P()->GetActorLocation() - FVector(0.0, 0.0, E.P()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
				const float Distance = Objet ? static_cast<float>(FVector::Dist2D(Objet->GetComponentLocation(), Pieds)) : -1.f;
				E.Verifier(Modele(E) == TEXT("SM_FirstAidKit1_01") && Accroche(E).IsNone() && FMath::Abs(Distance - L.dec_x) <= 5.f && Objet && FMath::Abs(Objet->GetComponentLocation().Z - Pieds.Z) <= 5.f,
					FString::Printf(TEXT("La trousse du pack posée au sol devant lui (%s, à %.0f cm)"), *Modele(E), Distance));
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 2.2)
			{
				++E.Compteur;
				E.Verifier(E.VitesseMax <= 5.f, FString::Printf(TEXT("Trousse : immobile malgré Z et Maj (%.0f cm/s)"), E.VitesseMax));
				E.Verifier(FMath::Abs(FRotator::NormalizeAxis(E.P()->GetActorRotation().Yaw)) <= 1.f, FString::Printf(TEXT("À genoux, le corps ne tourne pas avec la souris (lacet %.0f°)"), E.P()->GetActorRotation().Yaw));
				return false;
			}
			if (E.Depuis < L.duree_s + 0.2)
			{
				return false;
			}
			E.Verifier(FMath::IsNearlyEqual(E.P()->GetSante(), 20.f + L.soin_pv) && Combien(E, Trousse) == 0 && !E.P()->GetSoins()->EstAGenoux(),
				FString::Printf(TEXT("Après %.0f s : santé %.0f (+%.0f), trousse utilisée, debout"), L.duree_s, E.P()->GetSante(), L.soin_pv));
			E.Verifier(Geste(E.P()) != EHotPointGesteCorps::Soin && Modele(E).IsEmpty(), TEXT("Le geste s'arrête, la trousse disparaît"));
			E.P()->CesserEntreesTest();
			if (APlayerController* C = E.Controleur.Get())
			{
				C->SetControlRotation(FRotator::ZeroRotator);
			}
			return true;
		} });

	// B13 : un coup reçu coupe le soin, l'objet reste dans le sac ; H de nouveau l'arrête
	Etapes.Add({ TEXT("coupé par un coup ou par H : rien n'est perdu"),
		[](FHotPointT08aEssai& E)
		{
			Preparer(E, 50.f, 1, 1, 0);
			E.Repere = Vu.Coupes;
			E.P()->GetSoins()->DemanderSoin();
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 1.0)
			{
				++E.Compteur;
				E.P()->GetComposantSante()->RecevoirDegats(10.f, nullptr);
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 1.2)
			{
				++E.Compteur;
				E.Verifier(!E.P()->GetSoins()->EstEnSoin() && Vu.Coupes == E.Repere + 1, TEXT("Touché : le soin est coupé (« coupé » diffusé)"));
				E.Verifier(Combien(E, Injecteur) == 1 && FMath::IsNearlyEqual(E.P()->GetSante(), 40.f), FString::Printf(TEXT("L'auto-injecteur reste dans le sac, rien n'est rendu (santé %.0f)"), E.P()->GetSante()));
				E.P()->GetSoins()->DemanderSoin();
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= 1.6)
			{
				++E.Compteur;
				E.Verifier(E.P()->GetSoins()->EstEnSoin(), TEXT("H : il recommence"));
				E.P()->GetSoins()->DemanderSoin();
				return false;
			}
			if (E.Compteur == 3 && E.Depuis >= 5.0)
			{
				E.Verifier(!E.P()->GetSoins()->EstEnSoin() && Combien(E, Injecteur) == 1 && FMath::IsNearlyEqual(E.P()->GetSante(), 40.f),
					TEXT("H de nouveau : arrêté, l'objet gardé, rien rendu"));
				return true;
			}
			return false;
		} });

	// tirer coupe le soin (demande de S8 : le crime « Tir » diffusé par chaque tir accepté par le serveur)
	Etapes.Add({ TEXT("un tir coupe le soin"),
		[](FHotPointT08aEssai& E)
		{
			Preparer(E, 50.f, 1, 0, 0);
			E.Repere = Vu.Coupes;
			E.P()->GetSoins()->DemanderSoin();
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.8)
			{
				++E.Compteur;
				E.Verifier(E.P()->GetSoins()->EstEnSoin(), TEXT("Soin en cours avant le tir"));
				FHotPointCrime Tir;
				Tir.Type = EHotPointTypeCrime::Tir;
				Tir.Auteur = E.P();
				if (UHotPointEvenements* Canal = UHotPointEvenements::Get(E.Monde))
				{
					Canal->DiffuserCrime(Tir);
				}
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 1.0)
			{
				E.Verifier(!E.P()->GetSoins()->EstEnSoin() && Vu.Coupes == E.Repere + 1 && Combien(E, Pansement) == 1 && FMath::IsNearlyEqual(E.P()->GetSante(), 50.f),
					TEXT("Un tir de ce joueur coupe le soin : pansement gardé, rien rendu"));
				return true;
			}
			return false;
		} });

	// les refus (écrits au journal) : les mains prises, à terre ; la santé ne dépasse pas le maximum
	Etapes.Add({ TEXT("refus : à terre, mains prises"),
		nullptr,
		[](FHotPointT08aEssai& E)
		{
			UHotPointSoins* Soins = E.P()->GetSoins();
			Preparer(E, 50.f, 1, 0, 0);
			const int32 Refus = Soins->GetNbRefus();
			E.P()->GetBlessure()->ServeurDefinirGesteMains(EHotPointGesteMains::Relever);
			E.Verifier(!Soins->ServeurCommencer(), TEXT("En train de relever un allié : pas de soin"));
			E.P()->GetBlessure()->ServeurDefinirGesteMains(EHotPointGesteMains::Aucun);
			E.P()->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
			E.Verifier(E.P()->EstATerre() && !Soins->ServeurCommencer(), TEXT("À terre : pas de soin (on se fait relever)"));
			E.Verifier(Soins->GetNbRefus() == Refus + 2, TEXT("Les refus sont comptés et écrits au journal"));
			E.P()->GetComposantSante()->ServeurRemettreDebout(50.f, nullptr, false);
			E.Verifier(FMath::IsNearlyEqual(E.P()->GetComposantSante()->ServeurSoigner(80.f), 50.f) && FMath::IsNearlyEqual(E.P()->GetSante(), 100.f),
				TEXT("La santé ne dépasse jamais le maximum"));
			return true;
		} });

	// les objets du pack pendant les gestes pour un autre : le bandage roulé (relever), la seringue de la dose de relevage
	Etapes.Add({ TEXT("relever et dose : l'objet du pack dans la main"),
		[](FHotPointT08aEssai& E) { Preparer(E, 100.f, 0, 0, 0); E.P()->GetBlessure()->ServeurDefinirGesteMains(EHotPointGesteMains::Relever); },
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.3)
			{
				++E.Compteur;
				E.Verifier(Modele(E) == TEXT("SM_PackedBandage1_01") && Accroche(E) == TEXT("hand_l"), FString::Printf(TEXT("Relever : le bandage roulé dans la main gauche (%s)"), *Modele(E)));
				E.P()->GetBlessure()->ServeurDefinirGesteMains(EHotPointGesteMains::Dose);
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 0.6)
			{
				++E.Compteur;
				E.Verifier(Modele(E) == TEXT("SM_EnergySyringe1_01") && Accroche(E) == TEXT("hand_r"), FString::Printf(TEXT("Dose de relevage : la seringue dans la main droite (%s)"), *Modele(E)));
				E.P()->GetBlessure()->ServeurDefinirGesteMains(EHotPointGesteMains::Aucun);
				return false;
			}
			if (E.Compteur == 2 && E.Depuis >= 0.9)
			{
				E.Verifier(Modele(E).IsEmpty(), TEXT("Les mains libres : plus d'objet"));
				E.P()->GetSoins()->OnSoin.Clear();
				return true;
			}
			return false;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aSoinsTest, "HotPoint.T08a.Soins", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aSoinsTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireSoins);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aSoinsReseauTest, "HotPoint.T08a.SoinsReseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aSoinsReseauTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancerReseau(this, FHotPointT08aReseau::EMode::Soins);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilTableSoins, "Atelier.CreerTableSoins", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointOutilTableSoins::RunTest(const FString& Parameters)
{
	// la table livrée de Soins.csv (le jeu livré la lit ; l'éditeur lit le CSV) : /Game/Prison/Donnees/DT_Soins
	FHotPointTableCsv Csv(TEXT("/Game/Prison/Donnees/DT_Soins.DT_Soins"), TEXT("Data/Soins.csv"), &FHotPointLigneSoin::StaticStruct);
	const FString Chemin = Csv.CheminTable();
	const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
	const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));
	UDataTable* Table = LoadObject<UDataTable>(nullptr, *Chemin);
	if (!Table)
	{
		IAssetTools& Outils = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
		UDataTableFactory* Fabrique = NewObject<UDataTableFactory>();
		Fabrique->Struct = FHotPointLigneSoin::StaticStruct();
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
	HotPointT08a::Ecrire(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	return true;
}

// ============================================================================================================
// 10. S5 (12/11, note de S10) : arrêté par les militaires (44:00) : à genoux, menotté, hors de la partie ; l'intouchable a des raisons
// ============================================================================================================

static void HotPointT08aConstruireMilitaires(FHotPointT08aEssai& Essai, TArray<FHotPointT08aEtape>& Etapes)
{
	Etapes.Add({ TEXT("arrêté par les militaires : à genoux, sans compte à rebours ni libération"),
		[](FHotPointT08aEssai& E)
		{
			E.Scene(150.f, EHotPointEquipe::Bandit);
			E.RemettreBandit(150.f);
			UHotPointForces* Forces = UHotPointForces::Get(E.Monde);
			if (Forces && Forces->GetEtat())
			{
				// le vrai chemin : les forces (S10) diffusent, la prison (S5) pose la posture
				E.Verifier(Forces->ServeurArreterEtat(E.Etat(E.B()), nullptr), TEXT("Les forces arrêtent le bandit posé (fin de partie, sans militaire)"));
			}
			else
			{
				E.Ecrire(TEXT("militaires : état des forces absent dans ce monde d'essai : posture posée directement"));
				E.AB()->ServeurMenotterParMilitaires(nullptr);
			}
		},
		[](FHotPointT08aEssai& E)
		{
			if (E.Compteur == 0 && E.Depuis >= 0.5)
			{
				++E.Compteur;
				UHotPointArrestation* A = E.AB();
				E.Verifier(A->EstMenotte() && A->EstArreteParMilitaires() && !A->EstLiberable() && A->GetFinSurPlace() == 0.0,
					TEXT("Menotté par les militaires : pas de compte à rebours, pas de libération"));
				E.Verifier(!A->PeutEtreLiberePar(E.P(), false, nullptr), TEXT("Un voleur ne peut pas le libérer"));
				UHotPointSante* S = E.B()->GetComposantSante();
				const float Avant = S->GetSante();
				S->RecevoirDegats(50.f, E.P());
				E.Verifier(S->EstIntouchable() && FMath::IsNearlyEqual(S->GetSante(), Avant), TEXT("Intouchable"));
				// la fin d'une autre raison (la protection du commissariat, sans raison donnée) ne le rend pas touchable
				S->ServeurDefinirIntouchable(false);
				E.Verifier(S->EstIntouchable(), TEXT("L'intouchable a des raisons : celle des menottes tient toujours"));
				return false;
			}
			if (E.Compteur == 1 && E.Depuis >= 2.0)
			{
				++E.Compteur;
				UHotPointArrestation* A = E.AB();
				A->ServeurSuccomber();
				E.Verifier(A->EstMenotte() && !A->EstSuccombe(), TEXT("Il ne succombe jamais (ni saisie ni confirmation : il est hors de la partie)"));
				E.Verifier(HotPointT08aS5::Geste(E.B()) == EHotPointGesteCorps::Menotte, FString::Printf(TEXT("À genoux, menotté (%s)"), *HotPointT08aS5::Anim(E.B())));
				A->ServeurLiberer();
				E.Verifier(!E.B()->GetComposantSante()->EstIntouchable() && !A->EstArreteParMilitaires(), TEXT("Remis libre (essais) : touchable"));
				return true;
			}
			return false;
		} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT08aMilitairesTest, "HotPoint.T08a.Militaires", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT08aMilitairesTest::RunTest(const FString& Parameters)
{
	return HotPointT08aLancer(this, &HotPointT08aConstruireMilitaires);
}

#endif
