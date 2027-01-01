// Tests automatiques de la tâche T05b : le pistolet, le tir vérifié par le serveur malgré le retard (fiche, plan 7).
//   HotPoint.T05b.Tables       : Armes.csv (PISTOLET), Munitions.csv (LEGER), ChaleurActes.csv (TIR_PISTOLET) et Tir.csv se lisent ; les chiffres
//                                de GAME_DESIGN.md §6 y sont (12 dégâts, 3 tirs/s, chargeur 12, 40 m, 1,5 s, +2, 0,5 % ; 36 / 36 / 90 ; 3 s au pistolet)
//   HotPoint.T05b.Pistolet     : couteau en main au départ, pistolet rangé ; sortir le pistolet = recherché (OnObjetIllegalSorti + crime, 0 chaleur) ;
//                                tir : dégâts, +2 de chaleur par tir (touché ou non), crime Tir, cadence, portée, mur, balle sur une voiture d'essai,
//                                chargeur et rechargement (automatique et R), plafond des munitions, police sans chaleur, police IA illimitée, à terre
//   HotPoint.T05b.Rembobinage  : la cible court en travers ; le tir vise là où elle était 0,1 s plus tôt : avec l'instant juste, touché ; avec
//                                « maintenant », raté ; au-delà du rembobinage maximal, raté ; dans le futur, borné à maintenant ; œil trop loin, remplacé
//   HotPoint.T05b.Reseau       : hôte + invité dans un seul programme (retard 50 ms par sens, 1 % de pertes, L_Quartier_Proto) : le pistolet sorti
//                                par l'invité le rend recherché sur le serveur ; un tir de l'invité touche l'hôte sur le serveur et l'invité le voit ;
//                                la triche (munitions, santé, tir direct, 10 demandes) n'a aucun effet ; un mur côté serveur refuse le tir ;
//                                l'hôte court en travers : ce que l'invité touche à son écran est touché sur le serveur (rembobinage)
//   Atelier.CreerTableTir      : fabrique /Game/Donnees/DT_Tir d'après Data/Tir.csv (Unreal fermé)
// Pistolet et Rembobinage se jouent dans un monde plat créé par le test (comme T05a), à 60 images par seconde fixes ; Reseau en temps réel.
// Les CIBLES viennent des CSV et de GAME_DESIGN.md ; seules les tolérances sont des constantes. Aucun fichier n'est écrit (ni .uasset ni CSV).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "AIController.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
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
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointCibleBalleEssai.h"
#include "Weapons/HotPointSante.h"

namespace HotPointT05b
{
	static constexpr double PasDeTemps = 1.0 / 60.0;
	static constexpr float DureeMaxEtapeS = 45.f;
	static constexpr int32 ImagesParSeconde = 60;

	// Le banc réseau se joue sur la vraie carte du quartier (voir T05a) : chaussée de X = 0 à 500 m, voie de droite à Y = +2,5 m
	static const TCHAR* CarteQuartier = TEXT("/Game/Maps/L_Quartier_Proto");
	static constexpr float XReseau = 9000.f;
	/** Au milieu de la chaussée (Y de −5 à +5 m) : l'hôte y court en travers sans toucher les trottoirs */
	static constexpr float YReseau = 0.f;
	/** Retard chez l'invité dans chaque sens [ms] (100 ms aller-retour) et pertes [%], comme T02 et T05a */
	static constexpr int32 RetardParSensMs = 50;
	static constexpr int32 PertesPct = 1;

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T05b %s"), *Texte);
	}

	/** Le banc d'essai : un sol plat de 1 km sur 1 km, un point de départ et le mode de jeu du prototype (le joueur apparaît à pied) */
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
		Sol->SetActorScale3D(FVector(100.f, 100.f, 1.f));
		Sol->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));

		Monde->SpawnActor<APlayerStart>(FVector(-4000.f, 0.f, 120.f), FRotator::ZeroRotator);
		return true;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT05bTempsFixe);
bool FHotPointT05bTempsFixe::Update()
{
	FApp::SetUseFixedTimeStep(true);
	FApp::SetFixedDeltaTime(HotPointT05b::PasDeTemps);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT05bTempsReel);
bool FHotPointT05bTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(HotPointT05b::ImagesParSeconde);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT05bTempsLibre);
bool FHotPointT05bTempsLibre::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

// ============================================================================================================
// Le banc solo : des étapes jouées l'une après l'autre dans la partie d'essai (comme T05a)
// ============================================================================================================

/** Un essai en cours */
class FHotPointT05bEssai
{
public:
	FAutomationTestBase* Test = nullptr;
	UWorld* Monde = nullptr;
	TWeakObjectPtr<APlayerController> Controleur;
	TWeakObjectPtr<AHotPointPersonnage> Perso;
	FHotPointLigneJoueur Ligne;
	FHotPointLigneArme Pistolet;
	FHotPointLigneMunitions Legeres;
	FHotPointLigneTir Tir;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	TWeakObjectPtr<AHotPointPersonnage> Autre;
	TWeakObjectPtr<AActor> Mur;
	TWeakObjectPtr<AHotPointCibleBalleEssai> Voiture;
	TWeakObjectPtr<AAIController> ControleurIA;
	double DernierTir = -1.0e9;
	int32 Compteur = 0;
	float SanteAvant = 0.f;
	float ChaleurAvant = 0.f;

	// événements du canal Core reçus pendant l'essai (serveur)
	int32 EvCrimes = 0;
	int32 EvIllegal = 0;
	FHotPointCrime DernierCrime;
	FName DernierObjetIllegal;
	TWeakObjectPtr<AActor> DernierPorteur;

	AHotPointPersonnage* P() const { return Perso.Get(); }
	AHotPointPersonnage* V() const { return Autre.Get(); }
	APlayerController* C() const { return Controleur.Get(); }
	UHotPointArmes* Armes() const { return P() ? P()->GetArmes() : nullptr; }

	static AHotPointEtatJoueur* Etat(const AActor* Acteur) { return AHotPointEtatJoueur::De(Acteur); }

	/**
	 * Pose un autre personnage, sans joueur mais avec un état (un camp). Un contrôleur d'IA le prend (comme un policier IA de T07a) :
	 * ses touches simulées le font courir, et ses yeux suivent sa rotation. Le contrôleur remplace l'état du personnage : on le remet.
	 */
	AHotPointPersonnage* Poser(float X, float Y, float LacetDeg, EHotPointEquipe Equipe)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FTransform Ou(FRotator(0.f, LacetDeg, 0.f), FVector(X, Y, Ligne.demi_hauteur_capsule_cm + 3.f));
		AHotPointPersonnage* Nouveau = Monde->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), Ou, Param);
		if (Nouveau)
		{
			AHotPointEtatJoueur* NouvelEtat = Monde->SpawnActor<AHotPointEtatJoueur>();
			if (AAIController* IA = Monde->SpawnActor<AAIController>())
			{
				IA->Possess(Nouveau);
				ControleurIA = IA;
			}
			Nouveau->SetPlayerState(NouvelEtat);
			NouvelEtat->ServeurDefinirEquipe(Equipe);
		}
		return Nouveau;
	}

	/** Santé pleine, debout : avec les dégâts du GDD maître, trois balles suffisent à coucher la cible (T132) */
	void Remettre(AHotPointPersonnage* Pion) const
	{
		if (UHotPointSante* Sante = Pion ? Pion->GetComposantSante() : nullptr)
		{
			Sante->ServeurRemettreDebout(Sante->GetSanteMax(), nullptr, false);
		}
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

	/** Une « voiture » d'essai : un bloc de 2 m qui compte les balles (l'interface des cibles de balles) */
	AHotPointCibleBalleEssai* PoserVoiture(float X, float Y)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		AHotPointCibleBalleEssai* Nouveau = Monde->SpawnActor<AHotPointCibleBalleEssai>(FVector(X, Y, 100.f), FRotator::ZeroRotator);
		if (Nouveau && Cube)
		{
			Nouveau->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Nouveau->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Nouveau->SetActorScale3D(FVector(2.f, 2.f, 2.f));
			Nouveau->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		}
		return Nouveau;
	}

	/** Le joueur tire droit devant lui, « maintenant » (comme l'hôte d'une partie) */
	bool TirerDevant()
	{
		FVector Oeil;
		FRotator Regard;
		P()->GetActorEyesViewPoint(Oeil, Regard);
		return Armes()->ServeurTirer(Oeil, Regard.Vector(), Monde->GetTimeSeconds());
	}

	/** Le joueur tire vers un point (centre de la capsule visée), avec l'instant de vue donné */
	bool TirerVers(const FVector& Point, double TempsVue, const FVector* OeilForce = nullptr)
	{
		FVector Oeil;
		FRotator Regard;
		P()->GetActorEyesViewPoint(Oeil, Regard);
		const FVector Direction = (Point - Oeil).GetSafeNormal();
		return Armes()->ServeurTirer(OeilForce ? *OeilForce : Oeil, Direction, TempsVue);
	}

	float Chaleur(const AActor* Acteur) const
	{
		const AHotPointEtatJoueur* E = Etat(Acteur);
		return E ? E->GetChaleur() : -1.f;
	}

	bool Recherche(const AActor* Acteur) const
	{
		const AHotPointEtatJoueur* E = Etat(Acteur);
		return E && E->EstRecherche();
	}

	/** Le temps minimal entre deux tirs est passé (cadence du pistolet, plus une marge) ; S8 (11/11) : la cadence se vérifie sur l'instant
	 *  annoncé du tir, et les étapes du rembobinage annoncent des instants passés : on attend aussi le rembobinage maximal */
	bool CadencePassee() const { return Depuis >= 1.0 / Pistolet.cadence_par_s + 0.05 + Tir.rembobinage_max_s; }

	void Ecrire(const FString& Texte) const { HotPointT05b::Ecrire(Texte); }

	bool Verifier(bool bCondition, const FString& Message) const
	{
		Test->TestTrue(Message, bCondition);
		return bCondition;
	}
};

struct FHotPointT05bEtape
{
	FString Nom;
	TFunction<void(FHotPointT05bEssai&)> Debut;
	TFunction<bool(FHotPointT05bEssai&)> Boucle;
};

class FHotPointT05bCommande : public IAutomationLatentCommand
{
public:
	FHotPointT05bCommande(FAutomationTestBase* InTest, TFunction<void(FHotPointT05bEssai&, TArray<FHotPointT05bEtape>&)> InConstruire)
		: Construire(MoveTemp(InConstruire))
	{
		Essai.Test = InTest;
	}

	virtual ~FHotPointT05bCommande() override
	{
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnCrime.Remove(HCrime);
			Canal->OnObjetIllegalSorti.Remove(HIllegal);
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
			bPrepare = true;
			if (!HotPointTableJoueur::Trouver(Essai.Ligne) || !HotPointTablesJeu::TrouverArme(HotPointTablesJeu::NomPistolet(), Essai.Pistolet)
				|| !HotPointTablesJeu::TrouverMunitions(Essai.Pistolet.calibre, Essai.Legeres) || !HotPointTablesJeu::TrouverTir(Essai.Tir))
			{
				Essai.Test->AddError(TEXT("Lignes JOUEUR, PISTOLET, LEGER ou TIR introuvables"));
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

		FHotPointT05bEtape& Etape = Etapes[Index];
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
		if (Essai.Depuis > HotPointT05b::DureeMaxEtapeS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("Étape '%s' trop longue (> %.0f s)"), *Etape.Nom, HotPointT05b::DureeMaxEtapeS));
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
	void AbonnerAuCanal(UWorld* Monde)
	{
		UHotPointEvenements* Canal = UHotPointEvenements::Get(Monde);
		if (!Canal)
		{
			Essai.Test->AddError(TEXT("Le canal d'événements Core n'existe pas dans la partie"));
			return;
		}
		Canal_ = Canal;
		FHotPointT05bEssai* Cible = &Essai;
		HCrime = Canal->OnCrime.AddLambda([Cible](const FHotPointCrime& Crime) { ++Cible->EvCrimes; Cible->DernierCrime = Crime; });
		HIllegal = Canal->OnObjetIllegalSorti.AddLambda([Cible](AActor* Joueur, FName Objet) { ++Cible->EvIllegal; Cible->DernierPorteur = Joueur; Cible->DernierObjetIllegal = Objet; });
	}

	TWeakObjectPtr<UHotPointEvenements> Canal_;
	FDelegateHandle HCrime;
	FDelegateHandle HIllegal;
	FHotPointT05bEssai Essai;
	TFunction<void(FHotPointT05bEssai&, TArray<FHotPointT05bEtape>&)> Construire;
	TArray<FHotPointT05bEtape> Etapes;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPrepare = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointT05bLancer(FAutomationTestBase* Test, TFunction<void(FHotPointT05bEssai&, TArray<FHotPointT05bEtape>&)> Construire)
{
	if (!HotPointT05b::CreerMonde(Test))
	{
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05bTempsFixe());
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05bCommande(Test, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05bTempsLibre());
	return true;
}

#define HOTPOINT_T05B_TEST(NomTest, ChaineTest, Constructeur) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(NomTest, ChaineTest, EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter) \
	bool NomTest::RunTest(const FString& Parameters) \
	{ \
		return HotPointT05bLancer(this, Constructeur); \
	}

// ============================================================================================================
// 1. Les tables : le pistolet, les munitions légères, Tir.csv
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05bTablesTest, "HotPoint.T05b.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT05bTablesTest::RunTest(const FString& Parameters)
{
	FHotPointLigneArme Pistolet;
	if (TestTrue(TEXT("Armes.csv : PISTOLET"), HotPointTablesJeu::TrouverArme(HotPointTablesJeu::NomPistolet(), Pistolet)))
	{
		TestTrue(TEXT("Pistolet : 34 dégâts (12 tenu par une IA), 3 tirs/s, chargeur 12, 40 m, rechargement 1,5 s, pas silencieux (GAME_DESIGN §6)"),
			FMath::IsNearlyEqual(Pistolet.degats, 34.f) && FMath::IsNearlyEqual(Pistolet.degats_ia, 12.f) && FMath::IsNearlyEqual(Pistolet.cadence_par_s, 3.33f) && Pistolet.chargeur == 12
			&& FMath::IsNearlyEqual(Pistolet.portee_m, 40.f) && FMath::IsNearlyEqual(Pistolet.rechargement_s, 1.5f) && !Pistolet.silencieux);
		TestTrue(TEXT("Pistolet : calibre LEGER, 0,5 % de la vie d'un véhicule par balle (GAME_DESIGN §6)"), Pistolet.calibre == TEXT("LEGER") && FMath::IsNearlyEqual(Pistolet.degats_vehicule_pct, 0.5f));
		FHotPointLigneActeChaleur Acte;
		TestTrue(TEXT("Pistolet : +2 de chaleur par tir (ChaleurActes.csv, TIR_PISTOLET)"), Pistolet.acte_chaleur == TEXT("TIR_PISTOLET") && HotPointTablesJeu::TrouverActeChaleur(Pistolet.acte_chaleur, Acte) && FMath::IsNearlyEqual(Acte.points, 2.f));
		FHotPointLigneJoueur Joueur;
		TestTrue(TEXT("Santé 100 : 3 balles de pistolet mettent à terre (GDD maître §9) ; tenu par une IA il en faut 9"), HotPointTableJoueur::Trouver(Joueur) && FMath::IsNearlyEqual(Pistolet.TempsMiseATerreS(Joueur.sante_max), 3.f / 3.33f) && FMath::CeilToFloat(Joueur.sante_max / Pistolet.degats_ia) == 9.f);

		FHotPointLigneMunitions Legeres;
		if (TestTrue(TEXT("Munitions.csv : le calibre du pistolet"), HotPointTablesJeu::TrouverMunitions(Pistolet.calibre, Legeres)))
		{
			TestTrue(TEXT("Léger : 36 au départ, 36 à la réapparition, plafond 90 (GAME_DESIGN §6)"), Legeres.depart == 36 && Legeres.reapparition == 36 && Legeres.plafond == 90);
			TestTrue(TEXT("Le chargeur plein tient dans les munitions de départ"), Pistolet.chargeur <= Legeres.depart);
		}
	}

	FHotPointLigneTir Tir;
	if (TestTrue(TEXT("Data/Tir.csv : ligne TIR"), HotPointTablesJeu::TrouverTir(Tir)))
	{
		TestTrue(TEXT("Historique entre 0,5 et 5 s, rembobinage maximal entre 0,1 s et l'historique"), Tir.historique_s >= 0.5f && Tir.historique_s <= 5.f && Tir.rembobinage_max_s >= 0.1f && Tir.rembobinage_max_s <= Tir.historique_s);
		TestTrue(TEXT("Réglage de l'instant de vue entre −0,1 et 0,1 s ; tolérance de l'œil entre 10 cm et 5 m ; balle entre 0,5 et 20 cm"), Tir.vue_delai_s >= -0.1f && Tir.vue_delai_s <= 0.1f && Tir.oeil_tolerance_cm >= 10.f && Tir.oeil_tolerance_cm <= 500.f && Tir.balle_rayon_cm >= 0.5f && Tir.balle_rayon_cm <= 20.f);
		TestTrue(TEXT("Trait provisoire : au plus 1 s"), Tir.trait_duree_s >= 0.f && Tir.trait_duree_s <= 1.f);
	}
	return true;
}

// ============================================================================================================
// 2. Le pistolet : sortir, tirer, recharger
// ============================================================================================================

static void HotPointT05bConstruirePistolet(FHotPointT05bEssai& Essai, TArray<FHotPointT05bEtape>& Etapes)
{
	// la victime, face au joueur, à 10 m (de centre à centre) ; le joueur regarde vers +X
	Etapes.Add({ TEXT("poser"),
		[](FHotPointT05bEssai& E)
		{
			E.Autre = E.Poser(-3000.f, 0.f, 180.f, EHotPointEquipe::Bandit);
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
		},
		[](FHotPointT05bEssai& E) { return E.Depuis > 1.0 && E.Verifier(E.V() != nullptr, TEXT("La victime est posée")); } });

	Etapes.Add({ TEXT("au départ"),
		nullptr,
		[](FHotPointT05bEssai& E)
		{
			E.Ecrire(FString::Printf(TEXT("départ : arme %s, chargeur %d, réserve %d, recherché %d"), *E.Armes()->GetArme().ToString(), E.Armes()->GetChargeur(), E.Armes()->GetReserve(), E.Recherche(E.P())));
			E.Verifier(E.Armes()->GetArme() == HotPointTablesJeu::NomCouteau() && !E.Armes()->EstArmeAFeu(), TEXT("Au départ, le couteau est en main (le pistolet est rangé)"));
			E.Verifier(E.Armes()->GetChargeur() == E.Pistolet.chargeur, FString::Printf(TEXT("Chargeur plein au départ : %d (CSV %d)"), E.Armes()->GetChargeur(), E.Pistolet.chargeur));
			E.Verifier(E.Armes()->GetReserve() == E.Legeres.depart - E.Pistolet.chargeur, FString::Printf(TEXT("Réserve au départ : %d = %d − %d (36 balles en tout)"), E.Armes()->GetReserve(), E.Legeres.depart, E.Pistolet.chargeur));
			E.Verifier(!E.Recherche(E.P()) && E.EvIllegal == 0 && E.EvCrimes == 0, TEXT("Pistolet rangé : pas recherché, aucun événement"));
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.Verifier(!E.TirerDevant() && E.Armes()->GetNbTirs() == 0, TEXT("Tirer avec le couteau en main : aucun tir"));
			E.Verifier(!E.Armes()->ServeurRecharger(), TEXT("Recharger avec le couteau en main : rien"));
			return true;
		} });

	Etapes.Add({ TEXT("sortir le pistolet"),
		nullptr,
		[](FHotPointT05bEssai& E)
		{
			E.Verifier(E.Armes()->ServeurChoisirArme(HotPointTablesJeu::NomPistolet()), TEXT("Touche 2 : le pistolet sort"));
			E.Ecrire(FString::Printf(TEXT("pistolet sorti : arme %s, recherché %d, chaleur %.0f, événements objet illégal %d, crimes %d"), *E.Armes()->GetArme().ToString(), E.Recherche(E.P()), E.Chaleur(E.P()), E.EvIllegal, E.EvCrimes));
			E.Verifier(E.Armes()->GetArme() == HotPointTablesJeu::NomPistolet() && E.Armes()->EstArmeAFeu(), TEXT("Le pistolet est en main"));
			E.Verifier(E.EvIllegal == 1 && E.DernierPorteur == E.P() && E.DernierObjetIllegal == HotPointTablesJeu::NomPistolet(), TEXT("« Objet illégal sorti » diffusé, avec le joueur et PISTOLET"));
			E.Verifier(E.EvCrimes == 1 && E.DernierCrime.Type == EHotPointTypeCrime::ObjetIllegalSorti && E.DernierCrime.Auteur == E.P(), TEXT("Un crime « objet illégal sorti » est diffusé"));
			E.Verifier(E.Recherche(E.P()), TEXT("Sortir le pistolet dehors : le bandit est recherché (GAME_DESIGN §8)"));
			E.Verifier(FMath::IsNearlyEqual(E.Chaleur(E.P()), 0.f), TEXT("...sans chaleur"));
			E.Verifier(E.Armes()->ServeurChoisirArme(HotPointTablesJeu::NomPistolet()) && E.EvIllegal == 1, TEXT("Le pistolet déjà en main : rien de plus"));
			E.Test->AddExpectedError(TEXT("Ligne introuvable dans Data/Armes.csv : 'BAZOOKA'"), EAutomationExpectedErrorFlags::Contains, 1);
			E.Verifier(!E.Armes()->ServeurChoisirArme(TEXT("BAZOOKA")) && E.Armes()->GetArme() == HotPointTablesJeu::NomPistolet(), TEXT("Une arme inconnue est refusée"));
			E.Verifier(E.Armes()->ServeurChoisirArme(HotPointTablesJeu::NomCouteau()) && E.EvIllegal == 1 && E.EvCrimes == 1, TEXT("Touche 1 : retour au couteau, le pistolet est rangé, rien n'est diffusé"));
			E.Verifier(E.Armes()->ServeurChoisirArme(HotPointTablesJeu::NomPistolet()) && E.EvIllegal == 2, TEXT("Ressorti : diffusé de nouveau"));
			return true;
		} });

	Etapes.Add({ TEXT("premier tir"),
		nullptr,
		[](FHotPointT05bEssai& E)
		{
			// S8 (11/11) : sortir une arme prend du temps (Armes_Tir.csv, sortie_s : 0,35 s pour le pistolet) ; le serveur refuse le tir avant
			if (E.Depuis < 0.5)
			{
				return false;
			}
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			const float SanteAvant = E.V()->GetSante();
			const int32 CrimesAvant = E.EvCrimes;
			const bool bParti = E.TirerDevant();
			E.Ecrire(FString::Printf(TEXT("premier tir : parti %d, santé de la victime %.0f -> %.0f, chaleur du joueur %.0f, chargeur %d"), bParti, SanteAvant, E.V()->GetSante(), E.Chaleur(E.P()), E.Armes()->GetChargeur()));
			E.Verifier(bParti, TEXT("À 10 m, en regardant la victime, le tir part"));
			E.Verifier(FMath::IsNearlyEqual(E.V()->GetSante(), E.Ligne.sante_max - E.Pistolet.degats), FString::Printf(TEXT("Un tir : −%.0f de santé (%.0f)"), E.Pistolet.degats, E.V()->GetSante()));
			E.Verifier(FMath::IsNearlyEqual(E.Chaleur(E.P()), 2.f), FString::Printf(TEXT("Un tir : +2 de chaleur (%.0f)"), E.Chaleur(E.P())));
			E.Verifier(E.EvCrimes == CrimesAvant + 1 && E.DernierCrime.Type == EHotPointTypeCrime::Tir && E.DernierCrime.Auteur == E.P() && E.DernierCrime.Victime == E.V() && E.DernierCrime.Acte == E.Pistolet.acte_chaleur, TEXT("Un crime « tir » est diffusé, avec l'auteur, la victime et l'acte TIR_PISTOLET"));
			E.Verifier(E.Armes()->GetChargeur() == E.Pistolet.chargeur - 1, TEXT("Une balle de moins dans le chargeur"));
			E.Verifier(E.Armes()->GetNbTirs() == 1 && E.Armes()->GetNbTirsTouches() == 1, TEXT("Compteurs : 1 tir, 1 touché"));
			// un deuxième tir tout de suite : la cadence (3 tirs/s) le refuse
			E.Verifier(!E.TirerDevant(), TEXT("Un deuxième tir dans le même tiers de seconde est refusé (cadence)"));
			E.Verifier(FMath::IsNearlyEqual(E.V()->GetSante(), E.Ligne.sante_max - E.Pistolet.degats) && FMath::IsNearlyEqual(E.Chaleur(E.P()), 2.f) && E.Armes()->GetChargeur() == E.Pistolet.chargeur - 1, TEXT("Le tir refusé ne fait ni dégât, ni chaleur, ni balle"));
			E.Verifier(!E.Armes()->ServeurFrapper(), TEXT("Frapper avec le pistolet en main : rien"));
			return true;
		} });

	Etapes.Add({ TEXT("cadence"),
		nullptr,
		[](FHotPointT05bEssai& E)
		{
			if (!E.CadencePassee())
			{
				return false;
			}
			E.Verifier(E.TirerDevant(), TEXT("Un tiers de seconde plus tard, le tir part"));
			E.Verifier(FMath::IsNearlyEqual(E.V()->GetSante(), E.Ligne.sante_max - 2.f * E.Pistolet.degats), FString::Printf(TEXT("Deux tirs : santé %.0f"), E.V()->GetSante()));
			return true;
		} });

	Etapes.Add({ TEXT("un tir raté compte"),
		[](FHotPointT05bEssai& E) { E.Placer(E.P(), -4000.f, 0.f, 180.f); },
		[](FHotPointT05bEssai& E)
		{
			if (!E.CadencePassee())
			{
				return false;
			}
			const float Chaleur = E.Chaleur(E.P());
			const float Sante = E.V()->GetSante();
			const int32 Crimes = E.EvCrimes;
			E.Placer(E.P(), -4000.f, 0.f, 180.f);
			E.Verifier(E.TirerDevant(), TEXT("Le dos tourné : le tir part quand même"));
			E.Verifier(FMath::IsNearlyEqual(E.V()->GetSante(), Sante), TEXT("...sans toucher la victime"));
			E.Verifier(FMath::IsNearlyEqual(E.Chaleur(E.P()), Chaleur + 2.f), TEXT("...mais +2 de chaleur (GAME_DESIGN §6 : par tir)"));
			E.Verifier(E.EvCrimes == Crimes + 1 && E.DernierCrime.Type == EHotPointTypeCrime::Tir && E.DernierCrime.Victime == nullptr, TEXT("...et un crime « tir » sans victime"));
			E.Verifier(E.Armes()->GetNbTirsTouches() == 2, TEXT("Compteur : toujours 2 touchés"));
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			return true;
		} });

	Etapes.Add({ TEXT("portée"),
		[](FHotPointT05bEssai& E) { E.Placer(E.V(), 500.f, 0.f, 180.f); },
		[](FHotPointT05bEssai& E)
		{
			if (!E.CadencePassee())
			{
				return false;
			}
			const float Sante = E.V()->GetSante();
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.Verifier(E.TirerDevant() && FMath::IsNearlyEqual(E.V()->GetSante(), Sante), TEXT("À 45 m : le tir ne touche pas (portée 40 m)"));
			E.Placer(E.V(), -3000.f, 0.f, 180.f);
			return true;
		} });

	Etapes.Add({ TEXT("mur"),
		[](FHotPointT05bEssai& E) { E.Mur = E.PoserMur(-3500.f, 0.f); },
		[](FHotPointT05bEssai& E)
		{
			if (!E.CadencePassee())
			{
				return false;
			}
			const float Sante = E.V()->GetSante();
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.Verifier(E.TirerDevant() && FMath::IsNearlyEqual(E.V()->GetSante(), Sante), TEXT("Un mur entre les deux : la balle s'arrête au mur"));
			if (E.Mur.IsValid())
			{
				E.Mur->Destroy();
			}
			return true;
		} });

	Etapes.Add({ TEXT("balle sur une voiture"),
		[](FHotPointT05bEssai& E) { E.Voiture = E.PoserVoiture(-3500.f, 0.f); },
		[](FHotPointT05bEssai& E)
		{
			if (!E.CadencePassee())
			{
				return false;
			}
			const float Sante = E.V()->GetSante();
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.Verifier(E.TirerDevant() && FMath::IsNearlyEqual(E.V()->GetSante(), Sante), TEXT("Une voiture devant : la balle s'y arrête"));
			E.Verifier(E.Voiture.IsValid() && E.Voiture->NbBalles == 1 && FMath::IsNearlyEqual(E.Voiture->PartDeVieRecuePct, E.Pistolet.degats_vehicule_pct) && E.Voiture->DernierTireur == E.P(),
				FString::Printf(TEXT("La voiture reçoit la balle : %.1f %% de sa vie (CSV %.1f), avec le tireur"), E.Voiture.IsValid() ? E.Voiture->PartDeVieRecuePct : -1.f, E.Pistolet.degats_vehicule_pct));
			if (E.Voiture.IsValid())
			{
				E.Voiture->Destroy();
			}
			return true;
		} });

	// vider le chargeur en l'air (le dos tourné), puis le chargeur vide recharge tout seul
	Etapes.Add({ TEXT("vider le chargeur"),
		[](FHotPointT05bEssai& E) { E.Placer(E.P(), -4000.f, 0.f, 180.f); E.DernierTir = E.Maintenant; },
		[](FHotPointT05bEssai& E)
		{
			if (E.Armes()->GetChargeur() > 0)
			{
				if (E.Maintenant - E.DernierTir < 1.0 / E.Pistolet.cadence_par_s + 0.05)
				{
					return false;
				}
				E.Placer(E.P(), -4000.f, 0.f, 180.f);
				E.Verifier(E.TirerDevant(), FString::Printf(TEXT("Tir avec %d balle(s) dans le chargeur : part"), E.Armes()->GetChargeur() + 1));
				E.DernierTir = E.Maintenant;
				return false;
			}
			if (E.Maintenant - E.DernierTir < 1.0 / E.Pistolet.cadence_par_s + 0.05)
			{
				return false;
			}
			const int32 Refuses = E.Armes()->GetNbTirsRefuses();
			E.Verifier(!E.TirerDevant() && E.Armes()->GetNbTirsRefuses() == Refuses + 1, TEXT("Chargeur vide : le tir est refusé"));
			E.Verifier(E.Armes()->EstEnRechargement(), TEXT("...et le rechargement démarre tout seul"));
			E.Ecrire(FString::Printf(TEXT("chargeur vide : tirs %d, touchés %d, refusés %d, réserve %d, chaleur %.0f"), E.Armes()->GetNbTirs(), E.Armes()->GetNbTirsTouches(), E.Armes()->GetNbTirsRefuses(), E.Armes()->GetReserve(), E.Chaleur(E.P())));
			E.Verifier(E.Armes()->GetNbTirs() == E.Pistolet.chargeur, FString::Printf(TEXT("%d tirs partis en tout, un par balle du chargeur"), E.Armes()->GetNbTirs()));
			E.Verifier(FMath::IsNearlyEqual(E.Chaleur(E.P()), 2.f * E.Pistolet.chargeur), FString::Printf(TEXT("Chaleur : +2 par tir, %.0f pour %d tirs"), E.Chaleur(E.P()), E.Pistolet.chargeur));
			E.Verifier(E.Armes()->GetReserve() == E.Legeres.depart - E.Pistolet.chargeur, TEXT("La réserve n'a pas bougé pendant les tirs"));
			E.Verifier(!E.TirerDevant(), TEXT("Pendant le rechargement : pas de tir"));
			return true;
		} });

	Etapes.Add({ TEXT("rechargement"),
		nullptr,
		[](FHotPointT05bEssai& E)
		{
			if (E.Depuis >= E.Pistolet.rechargement_s - 0.3 && E.Depuis < E.Pistolet.rechargement_s - 0.25)
			{
				E.Verifier(E.Armes()->EstEnRechargement() && E.Armes()->GetChargeur() == 0, TEXT("Un quart de seconde avant la fin : toujours en rechargement, chargeur vide"));
			}
			if (E.Depuis < E.Pistolet.rechargement_s + 0.1)
			{
				return false;
			}
			E.Ecrire(FString::Printf(TEXT("rechargé : chargeur %d, réserve %d"), E.Armes()->GetChargeur(), E.Armes()->GetReserve()));
			E.Verifier(!E.Armes()->EstEnRechargement(), TEXT("Après 1,5 s : rechargement fini"));
			E.Verifier(E.Armes()->GetChargeur() == E.Pistolet.chargeur, TEXT("Chargeur plein"));
			E.Verifier(E.Armes()->GetReserve() == E.Legeres.depart - 2 * E.Pistolet.chargeur, FString::Printf(TEXT("Réserve : %d (un chargeur de moins)"), E.Armes()->GetReserve()));
			E.Verifier(!E.Armes()->ServeurRecharger(), TEXT("R avec le chargeur plein : rien"));
			return true;
		} });

	Etapes.Add({ TEXT("R après un tir"),
		[](FHotPointT05bEssai& E) { E.Placer(E.P(), -4000.f, 0.f, 180.f); E.Verifier(E.TirerDevant(), TEXT("Un tir")); E.Verifier(E.Armes()->ServeurRecharger(), TEXT("R : le rechargement démarre")); },
		[](FHotPointT05bEssai& E)
		{
			if (E.Depuis < E.Pistolet.rechargement_s + 0.1)
			{
				return false;
			}
			E.Verifier(E.Armes()->GetChargeur() == E.Pistolet.chargeur && E.Armes()->GetReserve() == E.Legeres.depart - 2 * E.Pistolet.chargeur - 1, FString::Printf(TEXT("Une balle prise dans la réserve : chargeur %d, réserve %d"), E.Armes()->GetChargeur(), E.Armes()->GetReserve()));
			return true;
		} });

	Etapes.Add({ TEXT("changer d'arme annule le rechargement"),
		[](FHotPointT05bEssai& E) { E.Placer(E.P(), -4000.f, 0.f, 180.f); E.DernierTir = E.Maintenant; E.Verifier(E.TirerDevant(), TEXT("Un tir")); },
		[](FHotPointT05bEssai& E)
		{
			if (E.Depuis < 0.1)
			{
				return false;
			}
			E.Verifier(E.Armes()->ServeurRecharger() && E.Armes()->EstEnRechargement(), TEXT("R : rechargement en cours"));
			E.Verifier(E.Armes()->ServeurChoisirArme(HotPointTablesJeu::NomCouteau()) && !E.Armes()->EstEnRechargement(), TEXT("Touche 1 pendant le rechargement : annulé"));
			E.Verifier(E.Armes()->GetChargeur() == E.Pistolet.chargeur - 1, TEXT("Le chargeur n'a pas été rempli"));
			E.Verifier(E.Armes()->ServeurChoisirArme(HotPointTablesJeu::NomPistolet()), TEXT("Le pistolet ressort"));
			return true;
		} });

	Etapes.Add({ TEXT("plafond des munitions"),
		nullptr,
		[](FHotPointT05bEssai& E)
		{
			const int32 Reserve = E.Armes()->GetReserve();
			const int32 Pris = E.Armes()->ServeurAjouterMunitions(E.Pistolet.calibre, 200);
			E.Ecrire(FString::Printf(TEXT("boîte de 200 : %d pris, réserve %d -> %d"), Pris, Reserve, E.Armes()->GetReserve()));
			E.Verifier(E.Armes()->GetReserve() == E.Legeres.plafond && Pris == E.Legeres.plafond - Reserve, FString::Printf(TEXT("La réserve s'arrête au plafond (%d)"), E.Legeres.plafond));
			E.Verifier(E.Armes()->ServeurAjouterMunitions(E.Pistolet.calibre, 10) == 0 && E.Armes()->GetReserve() == E.Legeres.plafond, TEXT("Au plafond, une boîte de plus ne donne rien"));
			E.Verifier(E.Armes()->ServeurAjouterMunitions(TEXT("LOURD"), 10) == 10 && E.Armes()->GetReserveLourde() >= 10, TEXT("Le calibre lourd a son stock (S8, T05c : fusils et mitrailleuse)"));
			E.Test->AddExpectedError(TEXT("Ligne introuvable dans Data/Munitions.csv : 'INCONNU'"), EAutomationExpectedErrorFlags::Contains, 1);
			E.Verifier(E.Armes()->ServeurAjouterMunitions(TEXT("INCONNU"), 10) == 0, TEXT("Un calibre inconnu ne donne rien"));
			return true;
		} });

	// 03.21 (R13) : la balle d'un policier ne blesse pas un voleur non recherché, et blesse un recherché
	Etapes.Add({ TEXT("un policier tire sur un voleur non recherché"),
		[](FHotPointT05bEssai& E)
		{
			E.DefinirEquipe(E.P(), EHotPointEquipe::Police);
			if (AHotPointEtatJoueur* EV = E.Etat(E.V()))
			{
				EV->ServeurDefinirRecherche(false);
			}
			E.DernierTir = E.Maintenant;
		},
		[](FHotPointT05bEssai& E)
		{
			if (!E.CadencePassee())
			{
				return false;
			}
			const float Sante = E.V()->GetSante();
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.TirerDevant();
			E.Verifier(FMath::IsNearlyEqual(E.V()->GetSante(), Sante), TEXT("Un policier tire sur un voleur non recherché : aucun dégât (03.21)"));
			if (AHotPointEtatJoueur* EV = E.Etat(E.V()))
			{
				EV->ServeurDefinirRecherche(true);
			}
			return true;
		} });

	Etapes.Add({ TEXT("un policier tire"),
		[](FHotPointT05bEssai& E) { E.DefinirEquipe(E.P(), EHotPointEquipe::Police); E.DernierTir = E.Maintenant; },
		[](FHotPointT05bEssai& E)
		{
			if (!E.CadencePassee())
			{
				return false;
			}
			const float Chaleur = E.Chaleur(E.P());
			E.Remettre(E.V());
			const float Sante = E.V()->GetSante();
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.Verifier(E.TirerDevant() && FMath::IsNearlyEqual(E.V()->GetSante(), Sante - E.Pistolet.degats), TEXT("Un policier tire sur un voleur recherché : le tir touche"));
			if (AHotPointEtatJoueur* EV = E.Etat(E.V()))
			{
				EV->ServeurDefinirRecherche(false);   // la victime redevient innocente (elle sera ensuite policier IA)
			}
			E.Verifier(FMath::IsNearlyEqual(E.Chaleur(E.P()), Chaleur), TEXT("Un policier n'a pas de chaleur (inchangée)"));
			E.DefinirEquipe(E.P(), EHotPointEquipe::Bandit);
			return true;
		} });

	Etapes.Add({ TEXT("la police IA a des munitions illimitées"),
		[](FHotPointT05bEssai& E)
		{
			// la victime (déjà prise par un contrôleur d'IA, comme un policier IA de T07a) passe dans le camp de la police
			E.Verifier(E.ControleurIA.IsValid() && E.V()->GetController() == E.ControleurIA.Get(), TEXT("La victime est tenue par un contrôleur d'IA"));
			E.DefinirEquipe(E.V(), EHotPointEquipe::Police);
			E.Remettre(E.V());
			E.Remettre(E.P());
			E.Placer(E.V(), -3000.f, 0.f, 180.f);
			// S8 (11/11) : l'arme sort ici, le tir part une fois la sortie finie (0,5 s plus tard)
			E.V()->GetArmes()->ServeurChoisirArme(HotPointTablesJeu::NomPistolet());
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
		},
		[](FHotPointT05bEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			UHotPointArmes* ArmesIA = E.V()->GetArmes();
			const float SanteJoueur = E.P()->GetSante();
			E.Verifier(ArmesIA->ServeurChoisirArme(HotPointTablesJeu::NomPistolet()), TEXT("Le policier IA sort son pistolet"));
			E.Verifier(!E.Recherche(E.V()), TEXT("La police n'est jamais recherchée"));
			FVector Oeil;
			FRotator Regard;
			E.V()->GetActorEyesViewPoint(Oeil, Regard);
			const bool bParti = ArmesIA->ServeurTirer(Oeil, Regard.Vector(), E.Maintenant);
			E.Ecrire(FString::Printf(TEXT("policier IA : tir parti %d, santé du joueur %.0f -> %.0f, chargeur %d, réserve %d"), bParti, SanteJoueur, E.P()->GetSante(), ArmesIA->GetChargeur(), ArmesIA->GetReserve()));
			E.Verifier(bParti && FMath::IsNearlyEqual(E.P()->GetSante(), SanteJoueur - E.Pistolet.degats_ia), TEXT("Le policier IA touche le joueur, avec les dégâts d'une IA"));
			E.Verifier(ArmesIA->GetChargeur() == E.Pistolet.chargeur, TEXT("Munitions illimitées : le chargeur ne baisse pas (GAME_DESIGN §6)"));
			E.Verifier(FMath::IsNearlyEqual(E.Chaleur(E.V()), 0.f), TEXT("...et pas de chaleur"));
			return true;
		} });

	Etapes.Add({ TEXT("à terre"),
		[](FHotPointT05bEssai& E) { E.P()->GetComposantSante()->RecevoirDegats(E.Ligne.sante_max, E.V()); E.DernierTir = E.Maintenant; },
		[](FHotPointT05bEssai& E)
		{
			if (!E.CadencePassee())
			{
				return false;
			}
			E.Verifier(E.P()->EstATerre(), TEXT("Le joueur est à terre"));
			E.Verifier(!E.TirerDevant(), TEXT("À terre, on ne tire pas"));
			E.Verifier(!E.Armes()->ServeurChoisirArme(HotPointTablesJeu::NomCouteau()) && E.Armes()->GetArme() == HotPointTablesJeu::NomPistolet(), TEXT("À terre, on ne change pas d'arme"));
			E.Verifier(!E.Armes()->ServeurRecharger(), TEXT("À terre, on ne recharge pas"));
			// un tir sur quelqu'un à terre ne fait rien : le policier IA tire sur le joueur à terre
			FVector Oeil;
			FRotator Regard;
			E.V()->GetActorEyesViewPoint(Oeil, Regard);
			const float Sante = E.P()->GetSante();
			E.V()->GetArmes()->ServeurTirer(Oeil, Regard.Vector(), E.Maintenant);
			E.Verifier(FMath::IsNearlyEqual(E.P()->GetSante(), Sante) && E.V()->GetArmes()->GetNbTirsTouches() == 1, TEXT("Tirer sur quelqu'un à terre ne le touche pas"));
			return true;
		} });
}

HOTPOINT_T05B_TEST(FHotPointT05bPistoletTest, "HotPoint.T05b.Pistolet", HotPointT05bConstruirePistolet)

// ============================================================================================================
// 3. Le rembobinage : la cible court, le tir vise là où elle était à l'instant de la vue
// ============================================================================================================

static void HotPointT05bConstruireRembobinage(FHotPointT05bEssai& Essai, TArray<FHotPointT05bEtape>& Etapes)
{
	// la victime, à 10 m devant le joueur, tournée comme lui : elle court sur sa droite (+Y), en travers du regard
	Etapes.Add({ TEXT("poser"),
		[](FHotPointT05bEssai& E)
		{
			E.Autre = E.Poser(-3000.f, -600.f, 0.f, EHotPointEquipe::Bandit);
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.Verifier(E.Armes()->ServeurChoisirArme(HotPointTablesJeu::NomPistolet()), TEXT("Le pistolet sort"));
		},
		[](FHotPointT05bEssai& E)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			if (E.Verifier(E.V() != nullptr, TEXT("La victime est posée")))
			{
				E.V()->DefinirEntreesTest(0.f, 1.f, true);
			}
			return true;
		} });

	// après une seconde de course, la victime est lancée : l'historique couvre une seconde
	Etapes.Add({ TEXT("elle court"),
		nullptr,
		[](FHotPointT05bEssai& E)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			const double Vitesse = FVector(E.V()->GetVelocity().X, E.V()->GetVelocity().Y, 0.0).Size();
			E.Ecrire(FString::Printf(TEXT("la victime court à %.0f cm/s (CSV %.0f)"), Vitesse, E.Ligne.vitesse_course_cm_s));
			E.Verifier(Vitesse > 0.9 * E.Ligne.vitesse_course_cm_s, TEXT("La victime court à la vitesse de course"));
			const FVector IlYaUnDixieme = E.V()->GetArmes()->PositionA(E.Maintenant - 0.1);
			const double Ecart = FVector::Dist2D(IlYaUnDixieme, E.V()->GetActorLocation());
			E.Verifier(FMath::IsNearlyEqual(Ecart, 0.1 * E.Ligne.vitesse_course_cm_s, 12.0), FString::Printf(TEXT("L'historique : il y a 0,1 s, elle était %.0f cm plus loin (attendu %.0f)"), Ecart, 0.1 * E.Ligne.vitesse_course_cm_s));
			E.Verifier(FVector::Dist(E.V()->GetArmes()->PositionA(E.Maintenant + 1.0), E.V()->GetActorLocation()) < 1.0, TEXT("Dans le futur : la position actuelle"));
			return true;
		} });

	// 1. viser là où elle était il y a 0,1 s, avec l'instant juste : touché (sans rembobinage, elle est déjà 60 cm plus loin que sa capsule de 34 cm)
	Etapes.Add({ TEXT("instant juste"),
		nullptr,
		[](FHotPointT05bEssai& E)
		{
			if (E.Depuis < 0.4)
			{
				return false;
			}
			const double Instant = E.Maintenant - 0.1;
			const FVector Vue = E.V()->GetArmes()->PositionA(Instant);
			const float Sante = E.V()->GetSante();
			const bool bParti = E.TirerVers(Vue, Instant);
			E.Ecrire(FString::Printf(TEXT("instant juste : parti %d, santé %.0f -> %.0f"), bParti, Sante, E.V()->GetSante()));
			E.Verifier(bParti && FMath::IsNearlyEqual(E.V()->GetSante(), Sante - E.Pistolet.degats), TEXT("Viser la cible là où le tireur la voyait, avec l'instant juste : touché"));
			return true;
		} });

	// 2. même visée (0,1 s de retard), mais l'instant dit « maintenant » : raté
	Etapes.Add({ TEXT("sans rembobinage"),
		nullptr,
		[](FHotPointT05bEssai& E)
		{
			if (!E.CadencePassee())
			{
				return false;
			}
			const FVector Vue = E.V()->GetArmes()->PositionA(E.Maintenant - 0.1);
			const float Sante = E.V()->GetSante();
			const bool bParti = E.TirerVers(Vue, E.Maintenant);
			E.Verifier(bParti && FMath::IsNearlyEqual(E.V()->GetSante(), Sante), TEXT("Même visée, instant « maintenant » : la balle passe derrière elle (raté)"));
			return true;
		} });

	// 3. viser trop loin dans le passé (0,5 s) : le rembobinage est borné à 0,3 s, la cible n'y est plus : raté
	Etapes.Add({ TEXT("trop loin dans le passé"),
		nullptr,
		[](FHotPointT05bEssai& E)
		{
			if (!E.CadencePassee())
			{
				return false;
			}
			const double TropVieux = E.Maintenant - E.Tir.rembobinage_max_s - 0.2;
			const FVector Vue = E.V()->GetArmes()->PositionA(TropVieux);
			const float Sante = E.V()->GetSante();
			const bool bParti = E.TirerVers(Vue, TropVieux);
			E.Verifier(bParti && FMath::IsNearlyEqual(E.V()->GetSante(), Sante), FString::Printf(TEXT("Un instant plus vieux que %.1f s : rejoué à %.1f s au plus, raté"), E.Tir.rembobinage_max_s, E.Tir.rembobinage_max_s));
			return true;
		} });

	// 4. un instant dans le futur est ramené à maintenant : viser la position actuelle touche
	Etapes.Add({ TEXT("dans le futur"),
		nullptr,
		[](FHotPointT05bEssai& E)
		{
			if (!E.CadencePassee())
			{
				return false;
			}
			const float Sante = E.V()->GetSante();
			const bool bParti = E.TirerVers(E.V()->GetActorLocation(), E.Maintenant + 5.0);
			E.Verifier(bParti && FMath::IsNearlyEqual(E.V()->GetSante(), Sante - E.Pistolet.degats), TEXT("Un instant dans le futur est ramené à maintenant : touché"));
			return true;
		} });

	// 5. un œil envoyé trop loin de l'œil du serveur est remplacé par celui du serveur : la direction (vers la cible) touche encore
	Etapes.Add({ TEXT("œil trop loin"),
		// la cible s'arrête : l'étape juge l'œil, pas le rembobinage (une image longue suffisait à manquer une cible qui court)
		[](FHotPointT05bEssai& E) { E.V()->CesserEntreesTest(); },
		[](FHotPointT05bEssai& E)
		{
			if (!E.CadencePassee())
			{
				return false;
			}
			E.Remettre(E.V());
			const float Sante = E.V()->GetSante();
			FVector Oeil;
			FRotator Regard;
			E.P()->GetActorEyesViewPoint(Oeil, Regard);
			const FVector OeilMenteur = Oeil + FVector(0.f, 0.f, E.Tir.oeil_tolerance_cm * 4.f);
			const bool bParti = E.TirerVers(E.V()->GetActorLocation(), E.Maintenant, &OeilMenteur);
			E.Verifier(bParti && FMath::IsNearlyEqual(E.V()->GetSante(), Sante - E.Pistolet.degats), TEXT("Un œil envoyé trop loin : le serveur prend le sien, la balle part des vrais yeux"));
			return true;
		} });
}

HOTPOINT_T05B_TEST(FHotPointT05bRembobinageTest, "HotPoint.T05b.Rembobinage", HotPointT05bConstruireRembobinage)

// ============================================================================================================
// 4. Réseau : hôte + invité dans un seul programme ; le serveur décide, le client ne triche pas, le retard est rejoué
// ============================================================================================================

class FHotPointT05bReseau : public IAutomationLatentCommand
{
public:
	explicit FHotPointT05bReseau(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual ~FHotPointT05bReseau() override
	{
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnCrime.Remove(HCrime);
			Canal->OnObjetIllegalSorti.Remove(HIllegal);
		}
		if (AActor* M = Mur.Get())
		{
			M->Destroy();
		}
	}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		switch (Phase)
		{
		case EPhase::Attente: return Preparer(Maintenant);
		case EPhase::Placement: return Placer(Maintenant);
		case EPhase::Sortie: return Sortir(Maintenant);
		case EPhase::TirImmobile: return TirerImmobile(Maintenant);
		case EPhase::Triche: return Tricher(Maintenant);
		case EPhase::MurServeur: return TirerDansLeMur(Maintenant);
		case EPhase::CibleMobile: return TirerSurCibleMobile(Maintenant);
		case EPhase::Fin:
		default: return true;
		}
	}

private:
	enum class EPhase : uint8 { Attente, Placement, Sortie, TirImmobile, Triche, MurServeur, CibleMobile, Fin };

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

	bool Tous() const { return Hs.IsValid() && Cs.IsValid() && Cc.IsValid() && Hc.IsValid(); }

	/** L'invité tourne sa vue vers un point de son monde et tire (le vrai chemin du joueur : clic gauche → demande au serveur) */
	void InviteTireVers(const FVector& Point)
	{
		FVector Oeil;
		FRotator Regard;
		Cc->GetActorEyesViewPoint(Oeil, Regard);
		if (PCC.IsValid())
		{
			PCC->SetControlRotation((Point - Oeil).Rotation());
		}
		Cc->GetArmes()->Tirer();
	}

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
			for (TActorIterator<AHotPointPersonnage> It(MI); It; ++It)
			{
				if (*It != PionInvite && It->GetPlayerState() != nullptr)
				{
					Hc = *It;
				}
			}
		}
		if (!Tous() || !Cc->GetPlayerState())
		{
			return false;
		}
		if (!HotPointTableJoueur::Trouver(Ligne) || !HotPointTablesJeu::TrouverArme(HotPointTablesJeu::NomPistolet(), Pistolet) || !HotPointTablesJeu::TrouverMunitions(Pistolet.calibre, Legeres))
		{
			return Echouer(TEXT("Lignes JOUEUR, PISTOLET ou LEGER introuvables"));
		}
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(MH))
		{
			Canal_ = Canal;
			HCrime = Canal->OnCrime.AddLambda([this](const FHotPointCrime& Crime) { ++NbCrimes; DernierCrime = Crime; });
			HIllegal = Canal->OnObjetIllegalSorti.AddLambda([this](AActor* Joueur, FName) { ++NbIllegal; bIllegalParInvite = Joueur == Cs.Get(); });
		}
		HotPointT05b::Ecrire(FString::Printf(TEXT("réseau : partie prête après %.1f s (hôte %s, invité %s)"), Maintenant - DebutReel, *Hs->GetName(), *Cs->GetName()));
		Passer(EPhase::Placement, Maintenant);
		return false;
	}

	/** Face à face à 10 m sur la rue du quartier : l'hôte regarde vers +X, l'invité, 10 m plus loin, vers −X */
	bool Placer(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant le placement"));
		}
		using namespace HotPointT05b;
		const float Z = Ligne.demi_hauteur_capsule_cm + 3.f;
		const FVector PlaceHote(XReseau, YReseau, Z);
		const FVector PlaceInvite(XReseau + 1000.f, YReseau, Z);
		if (SousEtape == 0)
		{
			SousEtape = 1;
			Hs->SetActorLocationAndRotation(PlaceHote, FRotator(0.f, 0.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			Hs->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			if (PCH.IsValid()) PCH->SetControlRotation(FRotator::ZeroRotator);
			Cs->SetActorLocationAndRotation(PlaceInvite, FRotator(0.f, 180.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			Cs->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			if (PCCs.IsValid()) PCCs->SetControlRotation(FRotator(0.f, 180.f, 0.f));
			if (PCC.IsValid()) PCC->SetControlRotation(FRotator(0.f, 180.f, 0.f));
			return false;
		}
		if (Maintenant - DebutPhase < 1.5)
		{
			return false;
		}
		const bool bHote = FVector::Dist2D(Hc->GetActorLocation(), PlaceHote) < 60.f;
		const bool bInvite = FVector::Dist2D(Cs->GetActorLocation(), PlaceInvite) < 60.f && FVector::Dist2D(Cc->GetActorLocation(), PlaceInvite) < 60.f;
		if (!bHote || !bInvite)
		{
			if (Maintenant - DebutPhase > 8.0)
			{
				return Echouer(FString::Printf(TEXT("Placement non répliqué après 8 s (hôte vu par l'invité %d, invité sur le serveur (%.0f, %.0f), chez lui (%.0f, %.0f))"),
					bHote, Cs->GetActorLocation().X, Cs->GetActorLocation().Y, Cc->GetActorLocation().X, Cc->GetActorLocation().Y));
			}
			return false;
		}
		HotPointT05b::Ecrire(TEXT("réseau : les deux personnages sont face à face, à 10 m, sur les deux écrans"));
		Passer(EPhase::Sortie, Maintenant);
		return false;
	}

	/** L'invité sort son pistolet (touche 2) : le serveur le note, il devient recherché ; l'invité reçoit l'arme en main */
	bool Sortir(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu"));
		}
		switch (SousEtape)
		{
		case 0:
			Verifier(Cs->GetArmes()->GetArme() == HotPointTablesJeu::NomCouteau() && !AHotPointEtatJoueur::De(Cs.Get())->EstRecherche(), TEXT("Au départ, le couteau en main et pas recherché sur le serveur"));
			Verifier(Cc->GetArmes()->GetChargeur() == Pistolet.chargeur && Cc->GetArmes()->GetReserve() == Legeres.depart - Pistolet.chargeur, FString::Printf(TEXT("L'invité voit ses munitions : chargeur %d, réserve %d"), Cc->GetArmes()->GetChargeur(), Cc->GetArmes()->GetReserve()));
			Cc->GetArmes()->ChoisirArme(HotPointTablesJeu::NomPistolet());
			SousEtape = 1;
			return false;
		case 1:
			if (Cs->GetArmes()->GetArme() != HotPointTablesJeu::NomPistolet())
			{
				if (Maintenant - DebutPhase > 4.0)
				{
					return Echouer(TEXT("La demande « sortir le pistolet » n'arrive pas au serveur"));
				}
				return false;
			}
			Verifier(NbIllegal == 1 && bIllegalParInvite && NbCrimes == 1 && DernierCrime.Type == EHotPointTypeCrime::ObjetIllegalSorti, TEXT("Sur le serveur : « objet illégal sorti » et le crime, pour l'invité"));
			Verifier(AHotPointEtatJoueur::De(Cs.Get())->EstRecherche(), TEXT("L'invité est recherché sur le serveur"));
			SousEtape = 2;
			return false;
		case 2:
			if (Cc->GetArmes()->GetArme() != HotPointTablesJeu::NomPistolet() || !Cc->GetArmes()->EstArmeAFeu() || !AHotPointEtatJoueur::De(Cc.Get()) || !AHotPointEtatJoueur::De(Cc.Get())->EstRecherche())
			{
				if (Maintenant - DebutPhase > 8.0)
				{
					return Echouer(TEXT("L'arme en main ou le statut recherché n'arrive pas chez l'invité"));
				}
				return false;
			}
			HotPointT05b::Ecrire(TEXT("réseau : l'invité a sorti son pistolet, recherché des deux côtés"));
			Passer(EPhase::TirImmobile, Maintenant);
			return false;
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/** L'invité tire sur l'hôte immobile : le serveur applique, l'invité voit la santé de l'hôte et son chargeur */
	bool TirerImmobile(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu"));
		}
		const float Attendue = Ligne.sante_max - Pistolet.degats;
		switch (SousEtape)
		{
		case 0:
			InviteTireVers(Hc->GetActorLocation());
			DernierTir = Maintenant;
			SousEtape = 1;
			return false;
		case 1:
			if (Maintenant - DernierTir < 0.6)
			{
				return false;
			}
			HotPointT05b::Ecrire(FString::Printf(TEXT("tir immobile : serveur : tirs %d, touchés %d, santé de l'hôte %.0f, chargeur de l'invité %d"), Cs->GetArmes()->GetNbTirs(), Cs->GetArmes()->GetNbTirsTouches(), Hs->GetSante(), Cs->GetArmes()->GetChargeur()));
			Verifier(Cs->GetArmes()->GetNbTirs() == 1 && Cs->GetArmes()->GetNbTirsTouches() == 1, TEXT("Le tir de l'invité est parti sur le serveur et a touché"));
			Verifier(FMath::IsNearlyEqual(Hs->GetSante(), Attendue), FString::Printf(TEXT("Santé de l'hôte sur le serveur : %.0f (attendue %.0f)"), Hs->GetSante(), Attendue));
			Verifier(Cs->GetArmes()->GetChargeur() == Pistolet.chargeur - 1, TEXT("Une balle de moins, comptée sur le serveur"));
			Verifier(NbCrimes == 2 && DernierCrime.Type == EHotPointTypeCrime::Tir && DernierCrime.Auteur == Cs.Get() && DernierCrime.Victime == Hs.Get(), TEXT("Un crime « tir » avec l'invité et l'hôte"));
			Verifier(FMath::IsNearlyEqual(AHotPointEtatJoueur::De(Cs.Get())->GetChaleur(), 2.f), TEXT("+2 de chaleur pour l'invité"));
			SousEtape = 2;
			return false;
		case 2:
			if (!FMath::IsNearlyEqual(Hc->GetSante(), Attendue) || Cc->GetArmes()->GetChargeur() != Pistolet.chargeur - 1)
			{
				if (Maintenant - DernierTir > 4.0)
				{
					return Echouer(FString::Printf(TEXT("La santé de l'hôte (%.0f) ou le chargeur (%d) n'arrivent pas chez l'invité"), Hc->GetSante(), Cc->GetArmes()->GetChargeur()));
				}
				return false;
			}
			HotPointT05b::Ecrire(TEXT("réseau : l'invité voit la santé de l'hôte et son chargeur"));
			Passer(EPhase::Triche, Maintenant);
			return false;
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/** Triche chez l'invité : il écrit ses munitions, les santés, tire « sur le serveur » chez lui, et demande 10 tirs d'un coup : rien ne change */
	bool Tricher(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu"));
		}
		const float Attendue = Ligne.sante_max - Pistolet.degats;
		switch (SousEtape)
		{
		case 0:
		{
			Cc->GetArmes()->ServeurAjouterMunitions(Pistolet.calibre, 50);
			Cc->GetArmes()->ServeurRecharger();
			Hc->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
			Cc->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
			FVector Oeil;
			FRotator Regard;
			Cc->GetActorEyesViewPoint(Oeil, Regard);
			Cc->GetArmes()->ServeurTirer(Oeil, Regard.Vector(), 0.0);
			for (int32 I = 0; I < 10; ++I)
			{
				InviteTireVers(Hc->GetActorLocation());
			}
			DernierTir = Maintenant;
			SousEtape = 1;
			return false;
		}
		case 1:
			if (Maintenant - DernierTir < 0.8)
			{
				return false;
			}
			HotPointT05b::Ecrire(FString::Printf(TEXT("triche : serveur : hôte %.0f, invité %.0f, tirs %d, chargeur %d, réserve %d ; écran de l'invité : hôte %.0f, lui-même %.0f, chargeur %d, réserve %d"),
				Hs->GetSante(), Cs->GetSante(), Cs->GetArmes()->GetNbTirs(), Cs->GetArmes()->GetChargeur(), Cs->GetArmes()->GetReserve(), Hc->GetSante(), Cc->GetSante(), Cc->GetArmes()->GetChargeur(), Cc->GetArmes()->GetReserve()));
			Verifier(FMath::IsNearlyEqual(Hs->GetSante(), Attendue - Pistolet.degats) && FMath::IsNearlyEqual(Cs->GetSante(), Ligne.sante_max), TEXT("10 demandes de tir en une fois : un seul tir sur le serveur (cadence) ; les santés écrites chez le client n'y changent rien"));
			Verifier(Cs->GetArmes()->GetNbTirs() == 2 && Cs->GetArmes()->GetChargeur() == Pistolet.chargeur - 2 && Cs->GetArmes()->GetReserve() == Legeres.depart - Pistolet.chargeur, TEXT("Sur le serveur : 2 tirs en tout, chargeur et réserve justes (la boîte et le rechargement du client n'existent pas)"));
			Verifier(FMath::IsNearlyEqual(Cc->GetSante(), Ligne.sante_max) && Cc->GetArmes()->GetReserve() == Legeres.depart - Pistolet.chargeur, TEXT("Chez l'invité aussi : seul le serveur écrit"));
			SousEtape = 2;
			return false;
		case 2:
			if (!FMath::IsNearlyEqual(Hc->GetSante(), Attendue - Pistolet.degats) || Cc->GetArmes()->GetChargeur() != Pistolet.chargeur - 2)
			{
				if (Maintenant - DernierTir > 4.0)
				{
					return Echouer(TEXT("Après la triche, l'état du serveur n'arrive pas chez l'invité"));
				}
				return false;
			}
			Passer(EPhase::MurServeur, Maintenant);
			return false;
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/** Un mur posé sur le serveur seulement (l'invité ne le voit pas) : son tir part mais la balle s'arrête au mur */
	bool TirerDansLeMur(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu"));
		}
		switch (SousEtape)
		{
		case 0:
		{
			UWorld* MH = MondeH.Get();
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			AStaticMeshActor* M = MH ? MH->SpawnActor<AStaticMeshActor>(FVector(HotPointT05b::XReseau + 500.f, HotPointT05b::YReseau, 125.f), FRotator::ZeroRotator) : nullptr;
			if (!M || !Cube)
			{
				return Echouer(TEXT("Mur impossible à poser sur le serveur"));
			}
			M->SetReplicates(false); // le mur n'existe que sur le serveur : l'invité ne le voit pas
			M->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			M->GetStaticMeshComponent()->SetStaticMesh(Cube);
			M->SetActorScale3D(FVector(0.1f, 4.f, 2.5f));
			M->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			Mur = M;
			SanteAvantMur = Hs->GetSante();
			TirsAvantMur = Cs->GetArmes()->GetNbTirs();
			SousEtape = 1;
			return false;
		}
		case 1:
			if (Maintenant - DebutPhase < 0.5)
			{
				return false;
			}
			InviteTireVers(Hc->GetActorLocation());
			DernierTir = Maintenant;
			SousEtape = 2;
			return false;
		case 2:
			if (Maintenant - DernierTir < 0.6)
			{
				return false;
			}
			HotPointT05b::Ecrire(FString::Printf(TEXT("mur côté serveur : tirs %d -> %d, santé de l'hôte %.0f -> %.0f"), TirsAvantMur, Cs->GetArmes()->GetNbTirs(), SanteAvantMur, Hs->GetSante()));
			Verifier(Cs->GetArmes()->GetNbTirs() == TirsAvantMur + 1, TEXT("Le tir de l'invité part sur le serveur"));
			Verifier(FMath::IsNearlyEqual(Hs->GetSante(), SanteAvantMur), TEXT("...mais le mur, que seul le serveur connaît, arrête la balle : l'hôte n'est pas touché"));
			if (AActor* M = Mur.Get())
			{
				M->Destroy();
			}
			Passer(EPhase::CibleMobile, Maintenant);
			return false;
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/**
	 * L'hôte court en travers (sur le serveur, où il est joué) ; l'invité, chez lui, vise le centre de l'hôte tel qu'il le voit (en retard de ~60 ms)
	 * et tire 6 fois : grâce au rembobinage, le serveur touche à chaque fois (sans lui, l'hôte serait déjà 40 cm plus loin que sa capsule de 34 cm)
	 */
	bool TirerSurCibleMobile(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu"));
		}
		constexpr int32 NbTirsVoulus = 6;
		constexpr double EntreDeuxTirsS = 0.45;
		constexpr double DemiTourS = 0.7;
		switch (SousEtape)
		{
		case 0:
			Hs->GetComposantSante()->ServeurRemettreDebout(Hs->GetComposantSante()->GetSanteMax(), nullptr, false);
			SanteAvantCourse = 0.f; // ici : la santé perdue cumulée
			TouchesAvantCourse = Cs->GetArmes()->GetNbTirsTouches();
			TirsAvantMur = Cs->GetArmes()->GetNbTirs();
			SensCourse = 1.f;
			DernierDemiTour = Maintenant;
			Hs->DefinirEntreesTest(0.f, SensCourse, true);
			DernierTir = Maintenant;
			TirsFaits = 0;
			SousEtape = 1;
			return false;
		case 1:
		{
			// l'hôte fait des allers-retours de 0,7 s (≈ 4 m) devant l'invité, au milieu de la chaussée
			if (Maintenant - DernierDemiTour >= DemiTourS)
			{
				SensCourse = -SensCourse;
				Hs->DefinirEntreesTest(0.f, SensCourse, true);
				DernierDemiTour = Maintenant;
			}
			const double VitesseHote = FVector(Hs->GetVelocity().X, Hs->GetVelocity().Y, 0.0).Size();
			if (TirsFaits < NbTirsVoulus && Maintenant - DernierTir >= EntreDeuxTirsS && VitesseHote > 0.8 * Ligne.vitesse_course_cm_s)
			{
				// l'hôte est soigné avant chaque balle (trois le coucheraient) ; ce qu'il a perdu est compté au fur et à mesure
				SanteAvantCourse += Hs->GetComposantSante()->GetSanteMax() - Hs->GetSante();
				Hs->GetComposantSante()->ServeurRemettreDebout(Hs->GetComposantSante()->GetSanteMax(), nullptr, false);
				InviteTireVers(Hc->GetActorLocation());
				DernierTir = Maintenant;
				++TirsFaits;
				HotPointT05b::Ecrire(FString::Printf(TEXT("cible mobile : tir %d, hôte à %.0f cm/s, vu par l'invité en (%.0f, %.0f), sur le serveur en (%.0f, %.0f) ; ping de l'invité %.0f ms (vu par lui), %.0f ms (vu par le serveur)"),
					TirsFaits, VitesseHote, Hc->GetActorLocation().X, Hc->GetActorLocation().Y, Hs->GetActorLocation().X, Hs->GetActorLocation().Y,
					Cc->GetPlayerState() ? Cc->GetPlayerState()->GetPingInMilliseconds() : -1.f, Cs->GetPlayerState() ? Cs->GetPlayerState()->GetPingInMilliseconds() : -1.f));
			}
			if (TirsFaits < NbTirsVoulus)
			{
				if (Maintenant - DebutPhase > 20.0)
				{
					return Echouer(TEXT("L'hôte ne court pas assez vite pour l'essai"));
				}
				return false;
			}
			if (Maintenant - DernierTir < 0.8)
			{
				return false;
			}
			Hs->CesserEntreesTest();
			const int32 Partis = Cs->GetArmes()->GetNbTirs() - TirsAvantMur;
			const int32 Touches = Cs->GetArmes()->GetNbTirsTouches() - TouchesAvantCourse;
			const float Perdue = SanteAvantCourse + Hs->GetComposantSante()->GetSanteMax() - Hs->GetSante();
			HotPointT05b::Ecrire(FString::Printf(TEXT("cible mobile : %d tirs demandés, %d partis sur le serveur, %d touchés, santé perdue %.0f"), NbTirsVoulus, Partis, Touches, Perdue));
			Verifier(Partis == NbTirsVoulus, FString::Printf(TEXT("Les %d tirs sont partis sur le serveur (%d)"), NbTirsVoulus, Partis));
			Verifier(Touches >= NbTirsVoulus - 1, FString::Printf(TEXT("Ce que l'invité touche à son écran est touché sur le serveur : %d sur %d (au moins %d)"), Touches, NbTirsVoulus, NbTirsVoulus - 1));
			Verifier(FMath::IsNearlyEqual(Perdue, Touches * Pistolet.degats), TEXT("La santé perdue par l'hôte = les touchés × les dégâts de la table"));
			Phase = EPhase::Fin;
			return true;
		}
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	FAutomationTestBase* Test;
	EPhase Phase = EPhase::Attente;
	int32 SousEtape = 0;
	double DebutReel = FPlatformTime::Seconds();
	double DebutPhase = 0.0;
	double DernierTir = 0.0;
	double DernierDemiTour = 0.0;
	float SensCourse = 1.f;
	int32 TirsFaits = 0;
	int32 TirsAvantMur = 0;
	int32 TouchesAvantCourse = 0;
	float SanteAvantMur = 0.f;
	float SanteAvantCourse = 0.f;
	int32 NbCrimes = 0;
	int32 NbIllegal = 0;
	bool bIllegalParInvite = false;
	FHotPointCrime DernierCrime;
	FHotPointLigneJoueur Ligne;
	FHotPointLigneArme Pistolet;
	FHotPointLigneMunitions Legeres;
	TWeakObjectPtr<UWorld> MondeH;
	TWeakObjectPtr<UWorld> MondeI;
	TWeakObjectPtr<APlayerController> PCH;
	TWeakObjectPtr<APlayerController> PCCs;
	TWeakObjectPtr<APlayerController> PCC;
	TWeakObjectPtr<AHotPointPersonnage> Hs; // l'hôte, sur le serveur
	TWeakObjectPtr<AHotPointPersonnage> Cs; // l'invité, copie serveur
	TWeakObjectPtr<AHotPointPersonnage> Cc; // l'invité, chez lui
	TWeakObjectPtr<AHotPointPersonnage> Hc; // l'hôte, vu par l'invité
	TWeakObjectPtr<AActor> Mur;
	TWeakObjectPtr<UHotPointEvenements> Canal_;
	FDelegateHandle HCrime;
	FDelegateHandle HIllegal;
};

/** Remet le mode de jeu de la carte comme il était avant le banc (la carte n'a pas été enregistrée) */
DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointT05bRemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointT05bRemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05bReseauTest, "HotPoint.T05b.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT05bReseauTest::RunTest(const FString& Parameters)
{
	if (!TestTrue(FString::Printf(TEXT("Ouverture de la carte %s dans l'éditeur"), HotPointT05b::CarteQuartier), FEditorFileUtils::LoadMap(HotPointT05b::CarteQuartier, false, false)))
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

	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(PIE_ListenServer);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(2);
	Reglages->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
	Emulation.bIsNetworkEmulationEnabled = true;
	Emulation.EmulationTarget = NetworkEmulationTarget::Client;
	Emulation.CurrentProfile = TEXT("Custom");
	Emulation.OutPackets.MinLatency = HotPointT05b::RetardParSensMs;
	Emulation.OutPackets.MaxLatency = HotPointT05b::RetardParSensMs;
	Emulation.OutPackets.PacketLossPercentage = HotPointT05b::PertesPct;
	Emulation.InPackets.MinLatency = HotPointT05b::RetardParSensMs;
	Emulation.InPackets.MaxLatency = HotPointT05b::RetardParSensMs;
	Emulation.InPackets.PacketLossPercentage = HotPointT05b::PertesPct;
	Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05bTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05bReseau(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05bTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05bRemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ============================================================================================================
// Outil d'atelier : la table livrée de Tir.csv (/Game/Donnees/DT_Tir), créée si elle manque, puis remplie
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilTableTir, "Atelier.CreerTableTir", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointOutilTableTir::RunTest(const FString& Parameters)
{
	FHotPointTableCsv& Csv = HotPointTablesJeu::Tir();
	const FString Chemin = Csv.CheminTable();
	const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
	const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));

	UDataTable* Table = LoadObject<UDataTable>(nullptr, *Chemin);
	if (!Table)
	{
		IAssetTools& Outils = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
		UDataTableFactory* Fabrique = NewObject<UDataTableFactory>();
		Fabrique->Struct = FHotPointLigneTir::StaticStruct();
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
	HotPointT05b::Ecrire(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	return true;
}

#endif
