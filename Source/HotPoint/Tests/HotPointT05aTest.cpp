// Tests automatiques de la tâche T05a : santé, mise à terre, couteau (fiche, plan 5).
//   HotPoint.T05a.Tables   : Data/Sante.csv se lit ; les chiffres de GAME_DESIGN.md §6 (relevé 5 s, seul 30 s, couteau) y sont
//   HotPoint.T05a.Couteau  : le coup : dégâts, cadence, portée, mur, +1 de chaleur par coup touché (pas pour la police), mise à terre
//   HotPoint.T05a.ATerre   : à terre : immobile ; relevé par un allié avec E (5 s), pas par un adversaire ; jamais seul (agonie puis mort) ; policier réapparu
//   HotPoint.T05a.Reseau   : hôte + invité dans un seul programme (retard 50 ms par sens, 1 % de pertes) : le serveur décide, le client ne triche pas
//   Atelier.CreerTableSante : fabrique /Game/Donnees/DT_Sante d'après Data/Sante.csv (Unreal fermé)
// Couteau et ATerre se jouent dans un monde plat créé par le test (comme T02c), à 60 images par seconde fixes ; Reseau en temps réel (comme T02).
// Les CIBLES viennent des CSV (Sante.csv, Armes.csv, Joueur.csv) et de GAME_DESIGN.md ; seules les tolérances sont des constantes.

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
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
#include "Components/CapsuleComponent.h"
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
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointSante.h"

namespace HotPointT05a
{
	static constexpr double PasDeTemps = 1.0 / 60.0;
	static constexpr float DureeMaxEtapeS = 45.f;
	static constexpr int32 ImagesParSeconde = 60;

	// Le banc réseau se joue sur la vraie carte du quartier (une carte non enregistrée ne sait pas nommer ses acteurs en réseau :
	// le sol sous les pieds, référencé par la réplication du déplacement, fait échouer les corrections). Même rue que T02 :
	// chaussée de X = 0 à 500 m, voie de droite à Y = +2,5 m ; T02 fait partir ses voitures à X = 90 m, la rue y est libre.
	static const TCHAR* CarteQuartier = TEXT("/Game/Maps/L_Quartier_Proto");
	static constexpr float XReseau = 9000.f;
	static constexpr float YReseau = 250.f;

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T05a %s"), *Texte);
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

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT05aTempsFixe);
bool FHotPointT05aTempsFixe::Update()
{
	FApp::SetUseFixedTimeStep(true);
	FApp::SetFixedDeltaTime(HotPointT05a::PasDeTemps);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT05aTempsReel);
bool FHotPointT05aTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(HotPointT05a::ImagesParSeconde);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT05aTempsLibre);
bool FHotPointT05aTempsLibre::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

// ============================================================================================================
// Le banc solo : des étapes jouées l'une après l'autre dans la partie d'essai (comme T02c)
// ============================================================================================================

/** Un essai en cours */
class FHotPointT05aEssai
{
public:
	FAutomationTestBase* Test = nullptr;
	UWorld* Monde = nullptr;
	TWeakObjectPtr<APlayerController> Controleur;
	TWeakObjectPtr<AHotPointPersonnage> Perso;
	FHotPointLigneJoueur Ligne;
	FHotPointLigneSante Sante;
	FHotPointLigneArme Couteau;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	TMap<FString, double> Mesures;
	TWeakObjectPtr<AHotPointPersonnage> Autre;
	TWeakObjectPtr<AActor> Mur;
	TWeakObjectPtr<AActor> AncienPerso;

	// événements du canal Core reçus pendant l'essai (serveur)
	int32 EvMisATerre = 0;
	int32 EvReleve = 0;
	int32 EvCrimes = 0;
	TWeakObjectPtr<AActor> DernierAuteur;
	TWeakObjectPtr<AActor> DernierSauveur;
	bool bDernierSauveurNul = false;
	FHotPointCrime DernierCrime;

	AHotPointPersonnage* P() const { return Perso.Get(); }
	AHotPointPersonnage* V() const { return Autre.Get(); }
	APlayerController* C() const { return Controleur.Get(); }

	/** L'état du joueur (chaleur, camp, statut) de ce personnage */
	static AHotPointEtatJoueur* Etat(const AActor* Acteur) { return AHotPointEtatJoueur::De(Acteur); }

	/** Pose un autre personnage, sans joueur mais avec un état (un camp) : la victime ou le sauveur des essais */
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

	/** Un mur d'un mètre d'épaisseur... non : 10 cm, 4 m de large, 2,5 m de haut, planté en (X, Y) en travers de l'axe X */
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

	float Chaleur(const AActor* Acteur) const
	{
		const AHotPointEtatJoueur* E = Etat(Acteur);
		return E ? E->GetChaleur() : -1.f;
	}

	void Ecrire(const FString& Texte) const { HotPointT05a::Ecrire(Texte); }

	bool Verifier(bool bCondition, const FString& Message) const
	{
		Test->TestTrue(Message, bCondition);
		return bCondition;
	}
};

struct FHotPointT05aEtape
{
	FString Nom;
	TFunction<void(FHotPointT05aEssai&)> Debut;
	TFunction<bool(FHotPointT05aEssai&)> Boucle;
};

class FHotPointT05aCommande : public IAutomationLatentCommand
{
public:
	FHotPointT05aCommande(FAutomationTestBase* InTest, TFunction<void(FHotPointT05aEssai&, TArray<FHotPointT05aEtape>&)> InConstruire)
		: Construire(MoveTemp(InConstruire))
	{
		Essai.Test = InTest;
	}

	virtual ~FHotPointT05aCommande() override
	{
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnMisATerre.Remove(HMisATerre);
			Canal->OnReleve.Remove(HReleve);
			Canal->OnCrime.Remove(HCrime);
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

		// le joueur local, à pied ; son personnage peut changer (réapparition) : on le relit à chaque image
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
			if (!HotPointTableJoueur::Trouver(Essai.Ligne) || !HotPointTablesJeu::TrouverSante(Essai.Sante) || !HotPointTablesJeu::TrouverArme(HotPointTablesJeu::NomCouteau(), Essai.Couteau))
			{
				Essai.Test->AddError(TEXT("Lignes JOUEUR, SANTE ou COUTEAU introuvables"));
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

		FHotPointT05aEtape& Etape = Etapes[Index];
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
		if (Essai.Depuis > HotPointT05a::DureeMaxEtapeS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("Étape '%s' trop longue (> %.0f s)"), *Etape.Nom, HotPointT05a::DureeMaxEtapeS));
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
		FHotPointT05aEssai* Cible = &Essai;
		HMisATerre = Canal->OnMisATerre.AddLambda([Cible](AActor*, AActor* Auteur) { ++Cible->EvMisATerre; Cible->DernierAuteur = Auteur; });
		HReleve = Canal->OnReleve.AddLambda([Cible](AActor*, AActor* Sauveur) { ++Cible->EvReleve; Cible->DernierSauveur = Sauveur; Cible->bDernierSauveurNul = Sauveur == nullptr; });
		HCrime = Canal->OnCrime.AddLambda([Cible](const FHotPointCrime& Crime) { ++Cible->EvCrimes; Cible->DernierCrime = Crime; });
	}

	TWeakObjectPtr<UHotPointEvenements> Canal_;
	FDelegateHandle HMisATerre;
	FDelegateHandle HReleve;
	FDelegateHandle HCrime;
	FHotPointT05aEssai Essai;
	TFunction<void(FHotPointT05aEssai&, TArray<FHotPointT05aEtape>&)> Construire;
	TArray<FHotPointT05aEtape> Etapes;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPrepare = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointT05aLancer(FAutomationTestBase* Test, TFunction<void(FHotPointT05aEssai&, TArray<FHotPointT05aEtape>&)> Construire)
{
	if (!HotPointT05a::CreerMonde(Test))
	{
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05aTempsFixe());
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05aCommande(Test, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05aTempsLibre());
	return true;
}

#define HOTPOINT_T05A_TEST(NomTest, ChaineTest, Constructeur) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(NomTest, ChaineTest, EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter) \
	bool NomTest::RunTest(const FString& Parameters) \
	{ \
		return HotPointT05aLancer(this, Constructeur); \
	}

// ============================================================================================================
// 1. Les tables : Sante.csv et le couteau
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05aTablesTest, "HotPoint.T05a.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT05aTablesTest::RunTest(const FString& Parameters)
{
	FHotPointLigneSante S;
	if (TestTrue(TEXT("Data/Sante.csv : ligne SANTE"), HotPointTablesJeu::TrouverSante(S)))
	{
		TestTrue(TEXT("Relevé par un allié : 5 s (GAME_DESIGN §6)"), FMath::IsNearlyEqual(S.releve_allie_s, 5.f));
		TestTrue(TEXT("Un bandit à terre ne se relève jamais seul : agonie de 2 min 30 puis mort (GAME_DESIGN §6)"), FMath::IsNearlyEqual(S.agonie_s, 150.f));
		FString Texte;
		TestTrue(TEXT("Sante.csv : plus aucune colonne de relève seul"), FFileHelper::LoadFileToString(Texte, *(FPaths::ProjectDir() / TEXT("Data/Sante.csv"))) && !Texte.Contains(TEXT("releve_seul")));
		TestTrue(TEXT("Un policier réapparaît après 30 s (GAME_DESIGN §6)"), FMath::IsNearlyEqual(S.reapparition_police_s, 30.f));
		TestTrue(TEXT("Santé après le relevé par un allié : entre 1 et 100"), S.sante_releve_allie >= 1.f && S.sante_releve_allie <= 100.f);
		TestTrue(TEXT("Largeur du coup : entre 1 et 50 cm"), S.coup_rayon_cm >= 1.f && S.coup_rayon_cm <= 50.f);
	}

	FHotPointLigneArme Couteau;
	if (TestTrue(TEXT("Armes.csv : COUTEAU"), HotPointTablesJeu::TrouverArme(HotPointTablesJeu::NomCouteau(), Couteau)))
	{
		TestTrue(TEXT("Couteau : 25 dégâts, 1 coup/s, 1,5 m, silencieux, sans chargeur (GAME_DESIGN §6)"),
			FMath::IsNearlyEqual(Couteau.degats, 25.f) && FMath::IsNearlyEqual(Couteau.cadence_par_s, 1.f) && FMath::IsNearlyEqual(Couteau.portee_m, 1.5f) && Couteau.silencieux && Couteau.chargeur == 0);
		FHotPointLigneActeChaleur Acte;
		TestTrue(TEXT("Couteau : +1 de chaleur par coup touché (ChaleurActes.csv)"), HotPointTablesJeu::TrouverActeChaleur(Couteau.acte_chaleur, Acte) && FMath::IsNearlyEqual(Acte.points, 1.f));
		FHotPointLigneJoueur Joueur;
		TestTrue(TEXT("Santé 100 : 4 coups de couteau mettent à terre en 4 s"), HotPointTableJoueur::Trouver(Joueur) && FMath::IsNearlyEqual(Joueur.sante_max, 100.f) && FMath::IsNearlyEqual(Couteau.TempsMiseATerreS(Joueur.sante_max), 4.f));
	}
	return true;
}

// ============================================================================================================
// 2. Le coup de couteau
// ============================================================================================================

static void HotPointT05aConstruireCouteau(FHotPointT05aEssai& Essai, TArray<FHotPointT05aEtape>& Etapes)
{
	// la victime, face au joueur, à 1,2 m (de centre à centre) ; le joueur regarde vers +X
	Etapes.Add({ TEXT("poser"),
		[](FHotPointT05aEssai& E)
		{
			E.Autre = E.Poser(-3880.f, 0.f, 180.f, EHotPointEquipe::Bandit);
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
		},
		[](FHotPointT05aEssai& E) { return E.Depuis > 1.0 && E.Verifier(E.V() != nullptr, TEXT("La victime est posée")); } });

	Etapes.Add({ TEXT("premier coup"),
		nullptr,
		[](FHotPointT05aEssai& E)
		{
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			const float SanteAvant = E.V()->GetSante();
			const bool bTouche = E.P()->GetArmes()->ServeurFrapper();
			E.Ecrire(FString::Printf(TEXT("premier coup : touché %d, santé de la victime %.0f -> %.0f, chaleur du joueur %.0f"), bTouche, SanteAvant, E.V()->GetSante(), E.Chaleur(E.P())));
			E.Verifier(bTouche, TEXT("À 1,2 m, en regardant la victime, le coup touche"));
			E.Verifier(FMath::IsNearlyEqual(E.V()->GetSante(), E.Ligne.sante_max - E.Couteau.degats), FString::Printf(TEXT("Un coup : −%.0f de santé (%.0f)"), E.Couteau.degats, E.V()->GetSante()));
			E.Verifier(FMath::IsNearlyEqual(E.Chaleur(E.P()), 1.f), FString::Printf(TEXT("Un coup touché : +1 de chaleur (%.0f)"), E.Chaleur(E.P())));
			E.Verifier(E.Etat(E.P()) && E.Etat(E.P())->EstRecherche(), TEXT("Un bandit qui frappe devient recherché"));
			E.Verifier(E.EvCrimes == 1 && E.DernierCrime.Type == EHotPointTypeCrime::Coup && E.DernierCrime.Auteur == E.P() && E.DernierCrime.Victime == E.V(), TEXT("Un crime « coup » est diffusé, avec l'auteur et la victime"));
			// un deuxième coup tout de suite : la cadence (1 coup/s) le refuse
			E.Verifier(!E.P()->GetArmes()->ServeurFrapper(), TEXT("Un deuxième coup dans la même seconde est refusé (cadence)"));
			E.Verifier(FMath::IsNearlyEqual(E.V()->GetSante(), E.Ligne.sante_max - E.Couteau.degats) && FMath::IsNearlyEqual(E.Chaleur(E.P()), 1.f), TEXT("Le coup refusé ne fait ni dégât ni chaleur"));
			E.Verifier(E.P()->GetArmes()->GetNbCoups() == 1 && E.P()->GetArmes()->GetNbTouches() == 1, TEXT("Compteurs : 1 coup, 1 touché"));
			return true;
		} });

	Etapes.Add({ TEXT("cadence"),
		nullptr,
		[](FHotPointT05aEssai& E)
		{
			if (E.Depuis < 1.0 / E.Couteau.cadence_par_s + 0.05)
			{
				return false;
			}
			E.Verifier(E.P()->GetArmes()->ServeurFrapper(), TEXT("Une seconde plus tard, le coup passe"));
			E.Verifier(FMath::IsNearlyEqual(E.V()->GetSante(), E.Ligne.sante_max - 2.f * E.Couteau.degats), FString::Printf(TEXT("Deux coups : santé %.0f"), E.V()->GetSante()));
			return true;
		} });

	Etapes.Add({ TEXT("trop loin et dos tourné"),
		[](FHotPointT05aEssai& E) { E.Placer(E.V(), -3750.f, 0.f, 180.f); },
		[](FHotPointT05aEssai& E)
		{
			if (E.Depuis < 1.0 / E.Couteau.cadence_par_s + 0.05)
			{
				return false;
			}
			const float Chaleur = E.Chaleur(E.P());
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.Verifier(!E.P()->GetArmes()->ServeurFrapper(), TEXT("À 2,5 m : le coup ne touche pas (portée 1,5 m)"));
			E.Placer(E.V(), -3880.f, 0.f, 180.f);
			E.Placer(E.P(), -4000.f, 0.f, 180.f);
			E.Verifier(!E.P()->GetArmes()->ServeurFrapper(), TEXT("Le dos tourné : le coup ne touche pas"));
			E.Verifier(FMath::IsNearlyEqual(E.Chaleur(E.P()), Chaleur), TEXT("Un coup raté ne donne pas de chaleur"));
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			return true;
		} });

	Etapes.Add({ TEXT("mur"),
		[](FHotPointT05aEssai& E) { E.Mur = E.PoserMur(-3940.f, 0.f); },
		[](FHotPointT05aEssai& E)
		{
			if (E.Depuis < 1.0 / E.Couteau.cadence_par_s + 0.05)
			{
				return false;
			}
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.Verifier(!E.P()->GetArmes()->ServeurFrapper(), TEXT("Un mur entre les deux : le coup ne touche pas"));
			if (E.Mur.IsValid())
			{
				E.Mur->Destroy();
			}
			return true;
		} });

	Etapes.Add({ TEXT("un policier frappe"),
		[](FHotPointT05aEssai& E) { E.DefinirEquipe(E.P(), EHotPointEquipe::Police); },
		[](FHotPointT05aEssai& E)
		{
			if (E.Depuis < 1.0 / E.Couteau.cadence_par_s + 0.05)
			{
				return false;
			}
			const float Chaleur = E.Chaleur(E.P());
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.Verifier(E.P()->GetArmes()->ServeurFrapper(), TEXT("Un policier frappe : le coup touche"));
			E.Verifier(FMath::IsNearlyEqual(E.V()->GetSante(), E.Ligne.sante_max - 3.f * E.Couteau.degats), FString::Printf(TEXT("Trois coups : santé %.0f"), E.V()->GetSante()));
			E.Verifier(FMath::IsNearlyEqual(E.Chaleur(E.P()), Chaleur), TEXT("Un policier n'a pas de chaleur (inchangée)"));
			E.DefinirEquipe(E.P(), EHotPointEquipe::Bandit);
			return true;
		} });

	Etapes.Add({ TEXT("mise à terre"),
		nullptr,
		[](FHotPointT05aEssai& E)
		{
			if (E.Depuis < 1.0 / E.Couteau.cadence_par_s + 0.05)
			{
				return false;
			}
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.Verifier(E.P()->GetArmes()->ServeurFrapper(), TEXT("Le quatrième coup touche"));
			E.Ecrire(FString::Printf(TEXT("quatre coups : santé %.0f, à terre %d, événements « mis à terre » %d"), E.V()->GetSante(), E.V()->EstATerre(), E.EvMisATerre));
			E.Verifier(FMath::IsNearlyEqual(E.V()->GetSante(), 0.f) && E.V()->EstATerre(), TEXT("Santé à zéro : la victime est mise à terre"));
			E.Verifier(E.EvMisATerre == 1 && E.DernierAuteur == E.P(), TEXT("« Mis à terre » diffusé une fois, avec l'auteur"));
			// S5 (11/11, fiche T08a « Blessés ») : à terre, on ne marche plus ; un joueur rampe lentement, un personnage sans joueur pas du tout
			E.Verifier(E.V()->GetCharacterMovement()->GetMaxSpeed() < 1.f, FString::Printf(TEXT("À terre (sans joueur) : il ne bouge plus (%.0f cm/s)"), E.V()->GetCharacterMovement()->GetMaxSpeed()));
			return true;
		} });

	Etapes.Add({ TEXT("déjà à terre"),
		nullptr,
		[](FHotPointT05aEssai& E)
		{
			if (E.Depuis < 1.0 / E.Couteau.cadence_par_s + 0.05)
			{
				return false;
			}
			const float Chaleur = E.Chaleur(E.P());
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			E.Verifier(!E.P()->GetArmes()->ServeurFrapper(), TEXT("Frapper quelqu'un à terre ne fait rien"));
			E.Verifier(FMath::IsNearlyEqual(E.Chaleur(E.P()), Chaleur) && E.EvMisATerre == 1, TEXT("...ni chaleur, ni nouvelle mise à terre"));
			E.Verifier(E.P()->GetArmes()->GetNbTouches() == 4, FString::Printf(TEXT("Compteur : 4 coups touchés (%d)"), E.P()->GetArmes()->GetNbTouches()));
			return true;
		} });
}

HOTPOINT_T05A_TEST(FHotPointT05aCouteauTest, "HotPoint.T05a.Couteau", HotPointT05aConstruireCouteau)

// ============================================================================================================
// 3. À terre : immobile, relevé par un allié, pas par un adversaire, jamais seul (agonie puis mort), policier réapparu
// ============================================================================================================

static void HotPointT05aConstruireATerre(FHotPointT05aEssai& Essai, TArray<FHotPointT05aEtape>& Etapes)
{
	Etapes.Add({ TEXT("poser"),
		[](FHotPointT05aEssai& E)
		{
			E.Autre = E.Poser(-3880.f, 0.f, 180.f, EHotPointEquipe::Bandit);
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
		},
		[](FHotPointT05aEssai& E) { return E.Depuis > 1.0 && E.Verifier(E.V() != nullptr, TEXT("La victime est posée")); } });

	Etapes.Add({ TEXT("mettre à terre"),
		[](FHotPointT05aEssai& E)
		{
			E.V()->GetComposantSante()->RecevoirDegats(E.Ligne.sante_max, E.P());
			E.V()->DefinirEntreesTest(1.f, 0.f, true);
		},
		[](FHotPointT05aEssai& E)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			const double Vitesse = FVector(E.V()->GetVelocity().X, E.V()->GetVelocity().Y, 0.0).Size();
			E.Verifier(E.V()->EstATerre() && FMath::IsNearlyEqual(E.V()->GetSante(), 0.f), TEXT("100 de dégâts : à terre, santé 0"));
			E.Verifier(Vitesse < 5.0, FString::Printf(TEXT("À terre, les touches ne font pas bouger (%.1f cm/s)"), Vitesse));
			E.V()->CesserEntreesTest();
			E.Verifier(!E.V()->GetArmes()->ServeurFrapper(), TEXT("À terre, on ne frappe pas"));
			E.Verifier(E.EvMisATerre == 1 && E.DernierAuteur == E.P(), TEXT("« Mis à terre » diffusé avec l'auteur"));
			return true;
		} });

	Etapes.Add({ TEXT("un adversaire ne relève pas"),
		[](FHotPointT05aEssai& E)
		{
			E.DefinirEquipe(E.P(), EHotPointEquipe::Police);
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			const FHotPointInfoInteraction Info = E.V()->DonnerInfoInteraction(E.P());
			E.Verifier(!Info.bDisponible, TEXT("Un policier ne peut pas relever un bandit à terre (E ne propose rien)"));
			E.P()->DebutInteraction();
		},
		[](FHotPointT05aEssai& E)
		{
			if (E.Depuis < E.Sante.releve_allie_s + 0.6)
			{
				return false;
			}
			E.Verifier(E.V()->EstATerre() && E.EvReleve == 0, TEXT("E maintenu par un adversaire : toujours à terre"));
			return true;
		} });

	Etapes.Add({ TEXT("un allié relève"),
		[](FHotPointT05aEssai& E)
		{
			E.DefinirEquipe(E.P(), EHotPointEquipe::Bandit);
			E.Placer(E.P(), -4000.f, 0.f, 0.f);
			// S5 : à terre, le corps est couché (capsule couchée, gestes IRAP) : on le regarde vers le bas
			E.C()->SetControlRotation(FRotator(-30.f, 0.f, 0.f));
			const FHotPointInfoInteraction Info = E.V()->DonnerInfoInteraction(E.P());
			E.Ecrire(FString::Printf(TEXT("allié : « %s », à maintenir %.1f s"), *Info.Message.ToString(), Info.DureeMaintienS));
			E.Verifier(Info.bDisponible && Info.Message.ToString().Contains(TEXT("Relever")) && FMath::IsNearlyEqual(Info.DureeMaintienS, E.Sante.releve_allie_s), TEXT("Un allié : « E — Relever », à maintenir 5 s"));
			E.Verifier(E.P()->TrouverCibleInteraction() == E.V(), TEXT("En regardant l'allié à terre, E le trouve"));
			E.P()->DebutInteraction();
		},
		[](FHotPointT05aEssai& E)
		{
			if (E.Depuis >= E.Sante.releve_allie_s - 1.0 && E.Depuis < E.Sante.releve_allie_s - 0.9)
			{
				E.Verifier(E.V()->EstATerre(), TEXT("Une seconde avant la fin du maintien : toujours à terre"));
			}
			if (E.Depuis < E.Sante.releve_allie_s + 0.6)
			{
				return false;
			}
			E.Ecrire(FString::Printf(TEXT("relevé par un allié : à terre %d, santé %.0f, événements « relevé » %d"), E.V()->EstATerre(), E.V()->GetSante(), E.EvReleve));
			E.Verifier(!E.V()->EstATerre(), TEXT("E maintenu 5 s par un allié : relevé"));
			E.Verifier(FMath::IsNearlyEqual(E.V()->GetSante(), E.Sante.sante_releve_allie), FString::Printf(TEXT("Santé après le relevé : %.0f (CSV %.0f)"), E.V()->GetSante(), E.Sante.sante_releve_allie));
			E.Verifier(E.EvReleve == 1 && E.DernierSauveur == E.P(), TEXT("« Relevé » diffusé avec le sauveur"));
			E.Verifier(E.V()->GetCharacterMovement()->MovementMode != MOVE_None && !E.V()->EstATerre(), TEXT("Debout : le déplacement est rendu"));
			return true;
		} });

	// agonie raccourcie à 35 s pour l'essai (au-delà des 30 s de l'ancienne relève seul) ; la vraie durée est dans Sante.csv (150 s)
	Etapes.Add({ TEXT("jamais seul : agonie puis mort"),
		[](FHotPointT05aEssai& E)
		{
			IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Sante.AgonieS"))->Set(35.f, ECVF_SetByCode);
			E.V()->GetComposantSante()->RecevoirDegats(E.Ligne.sante_max, E.P());
		},
		[](FHotPointT05aEssai& E)
		{
			if (E.Depuis >= 32.0 && E.Depuis < 32.1)
			{
				E.Verifier(E.V()->EstATerre() && !E.V()->GetComposantSante()->EstMort(), TEXT("Après 32 s sans aide : toujours à terre, pas relevé, pas mort"));
			}
			if (E.Depuis < 35.6)
			{
				return false;
			}
			IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Sante.AgonieS"))->Set(-1.f, ECVF_SetByCode);
			E.Verifier(E.V()->EstATerre() && E.V()->GetComposantSante()->EstMort(), TEXT("Fin de l'agonie : mort"));
			E.Verifier(E.EvReleve == 1, TEXT("Aucun « relevé » sans sauveur"));
			return true;
		} });

	Etapes.Add({ TEXT("un policier réapparaît"),
		[](FHotPointT05aEssai& E)
		{
			E.DefinirEquipe(E.P(), EHotPointEquipe::Police);
			E.Placer(E.P(), -3500.f, 300.f, 0.f);
			E.AncienPerso = E.P();
			E.P()->GetComposantSante()->RecevoirDegats(E.Ligne.sante_max, E.V());
			E.Verifier(E.P()->EstATerre(), TEXT("Le policier est mis à terre"));
		},
		[](FHotPointT05aEssai& E)
		{
			if (E.Depuis < E.Sante.reapparition_police_s + 1.0)
			{
				return false;
			}
			AHotPointPersonnage* Nouveau = E.C() ? Cast<AHotPointPersonnage>(E.C()->GetPawn()) : nullptr;
			if (!Nouveau)
			{
				return false; // la réapparition prend une image
			}
			const FVector Ou = Nouveau->GetActorLocation();
			E.Ecrire(FString::Printf(TEXT("réapparition : nouveau personnage %d, santé %.0f, à (%.0f, %.0f)"), Nouveau != E.AncienPerso.Get(), Nouveau->GetSante(), Ou.X, Ou.Y));
			E.Verifier(Nouveau != E.AncienPerso.Get(), TEXT("Après 30 s, le policier a un nouveau personnage"));
			E.Verifier(!Nouveau->EstATerre() && FMath::IsNearlyEqual(Nouveau->GetSante(), E.Ligne.sante_max), TEXT("...debout, avec toute sa santé"));
			E.Verifier(FVector::Dist2D(Ou, FVector(-4000.f, 0.f, 0.f)) < 150.f, TEXT("...au point de départ (le commissariat viendra plus tard)"));
			return true;
		} });

	// un joueur voleur sur l'ancien personnage : agonie, mort, puis un nouveau personnage (sinon il resterait mort pour toujours)
	Etapes.Add({ TEXT("un joueur voleur meurt puis revient"),
		[](FHotPointT05aEssai& E)
		{
			IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Sante.AgonieS"))->Set(3.f, ECVF_SetByCode);
			E.DefinirEquipe(E.P(), EHotPointEquipe::Bandit);
			E.AncienPerso = E.P();
			E.P()->GetComposantSante()->RecevoirDegats(E.Ligne.sante_max, nullptr, true); // sans le gilet de son passage dans la police
			E.Verifier(E.P()->EstATerre(), TEXT("Le voleur est mis à terre"));
		},
		[](FHotPointT05aEssai& E)
		{
			if (E.Depuis < 4.0)
			{
				return false;
			}
			AHotPointPersonnage* Nouveau = E.C() ? Cast<AHotPointPersonnage>(E.C()->GetPawn()) : nullptr;
			if (!Nouveau || Nouveau == E.AncienPerso.Get())
			{
				if (E.Depuis <= 6.0)
				{
					return false;
				}
				IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Sante.AgonieS"))->Set(-1.f, ECVF_SetByCode); // ne pas gâter les essais suivants
				E.Verifier(false, TEXT("Après l'agonie, le joueur voleur n'a pas de nouveau personnage"));
				return true;
			}
			IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Sante.AgonieS"))->Set(-1.f, ECVF_SetByCode);
			E.Verifier(!Nouveau->EstATerre() && FMath::IsNearlyEqual(Nouveau->GetSante(), E.Ligne.sante_max), TEXT("Nouveau personnage, debout, santé pleine"));
			return true;
		} });
}

HOTPOINT_T05A_TEST(FHotPointT05aATerreTest, "HotPoint.T05a.ATerre", HotPointT05aConstruireATerre)

// ============================================================================================================
// 4. Réseau : hôte + invité dans un seul programme ; le serveur décide, le client ne triche pas
// ============================================================================================================

class FHotPointT05aReseau : public IAutomationLatentCommand
{
public:
	explicit FHotPointT05aReseau(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual ~FHotPointT05aReseau() override
	{
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnMisATerre.Remove(HMisATerre);
			Canal->OnReleve.Remove(HReleve);
		}
	}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		switch (Phase)
		{
		case EPhase::Attente: return Preparer(Maintenant);
		case EPhase::Placement: return Placer(Maintenant);
		case EPhase::Coups: return Frapper(Maintenant);
		case EPhase::Releve: return Relever(Maintenant);
		case EPhase::Fin:
		default: return true;
		}
	}

private:
	enum class EPhase : uint8 { Attente, Placement, Coups, Releve, Fin };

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

		// serveur : le personnage de l'hôte (joueur local) et la copie serveur du personnage de l'invité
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
		// invité : son personnage (prédit chez lui) et la copie du personnage de l'hôte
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
		if (!HotPointTableJoueur::Trouver(Ligne) || !HotPointTablesJeu::TrouverSante(Sante) || !HotPointTablesJeu::TrouverArme(HotPointTablesJeu::NomCouteau(), Couteau))
		{
			return Echouer(TEXT("Lignes JOUEUR, SANTE ou COUTEAU introuvables"));
		}
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(MH))
		{
			Canal_ = Canal;
			HMisATerre = Canal->OnMisATerre.AddLambda([this](AActor*, AActor*) { ++NbMisATerre; });
			HReleve = Canal->OnReleve.AddLambda([this](AActor*, AActor* Sauveur) { ++NbReleve; bSauveurInvite = Sauveur == Cs.Get(); });
		}
		HotPointT05a::Ecrire(FString::Printf(TEXT("réseau : partie prête après %.1f s (hôte %s, invité %s)"), Maintenant - DebutReel, *Hs->GetName(), *Cs->GetName()));
		Passer(EPhase::Placement, Maintenant);
		return false;
	}

	/** Face à face à 1,2 m sur la rue du quartier : l'hôte regarde vers +X, l'invité, 1,2 m plus loin, vers -X */
	bool Placer(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant le placement"));
		}
		using namespace HotPointT05a;
		const float Z = Ligne.demi_hauteur_capsule_cm + 3.f;
		const FVector PlaceHote(XReseau, YReseau, Z);
		const FVector PlaceInvite(XReseau + 120.f, YReseau, Z);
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
		HotPointT05a::Ecrire(TEXT("réseau : les deux personnages sont face à face sur les deux écrans"));
		Passer(EPhase::Coups, Maintenant);
		return false;
	}

	/**
	 * L'invité frappe l'hôte 4 fois (le serveur applique : 75, 50, 25, 0, à terre). Entre le 1er et le 2e coup : triche
	 * (le client change les santés chez lui, envoie 10 demandes d'un coup) : rien ne change sur le serveur.
	 */
	bool Frapper(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant les coups"));
		}
		const float Attendue = Ligne.sante_max - Couteau.degats * NbCoupsDonnes;
		switch (SousEtape)
		{
		case 0: // un coup
			if (NbCoupsDonnes > 0 && Maintenant - DernierCoup < 1.0 / Couteau.cadence_par_s + 0.2)
			{
				return false;
			}
			Cc->GetArmes()->Frapper();
			DernierCoup = Maintenant;
			++NbCoupsDonnes;
			SousEtape = 1;
			return false;
		case 1: // le serveur l'a appliqué ?
			if (Maintenant - DernierCoup < 0.6)
			{
				return false;
			}
			Verifier(FMath::IsNearlyEqual(Hs->GetSante(), Attendue), FString::Printf(TEXT("Coup %d de l'invité : santé de l'hôte sur le serveur %.0f (attendue %.0f)"), NbCoupsDonnes, Hs->GetSante(), Attendue));
			SousEtape = 2;
			return false;
		case 2: // ...et l'invité voit la santé de l'hôte
			if (!FMath::IsNearlyEqual(Hc->GetSante(), Attendue))
			{
				if (Maintenant - DernierCoup > 4.0)
				{
					return Echouer(FString::Printf(TEXT("Coup %d : la santé de l'hôte n'arrive pas chez l'invité (%.0f, attendue %.0f)"), NbCoupsDonnes, Hc->GetSante(), Attendue));
				}
				return false;
			}
			if (NbCoupsDonnes == 1)
			{
				// triche : chez l'invité, on écrit les santés et on demande 10 coups d'affilée
				Hc->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
				Cc->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
				for (int32 I = 0; I < 10; ++I)
				{
					Cc->GetArmes()->Frapper();
				}
				TricheA = Maintenant;
				SousEtape = 3;
				return false;
			}
			if (NbCoupsDonnes * Couteau.degats >= Ligne.sante_max)
			{
				SousEtape = 4;
				return false;
			}
			SousEtape = 0;
			return false;
		case 3: // la triche n'a rien fait
			if (Maintenant - TricheA < 0.8)
			{
				return false;
			}
			HotPointT05a::Ecrire(FString::Printf(TEXT("triche : serveur hôte %.0f, invité %.0f ; écran de l'invité : hôte %.0f, lui-même %.0f"), Hs->GetSante(), Cs->GetSante(), Hc->GetSante(), Cc->GetSante()));
			Verifier(FMath::IsNearlyEqual(Hs->GetSante(), Attendue) && FMath::IsNearlyEqual(Cs->GetSante(), Ligne.sante_max), TEXT("Le client qui écrit des santés chez lui : rien ne change sur le serveur"));
			Verifier(FMath::IsNearlyEqual(Hc->GetSante(), Attendue) && FMath::IsNearlyEqual(Cc->GetSante(), Ligne.sante_max), TEXT("...ni chez lui (seul le serveur écrit)"));
			Verifier(Cs->GetArmes()->GetNbCoups() == 1, FString::Printf(TEXT("10 demandes de coup en une seconde : un seul coup compté (%d)"), Cs->GetArmes()->GetNbCoups()));
			SousEtape = 0;
			return false;
		case 4: // à terre, sur les deux écrans
			Verifier(Hs->EstATerre() && NbMisATerre == 1, TEXT("Quatre coups : l'hôte est à terre sur le serveur, « mis à terre » diffusé une fois"));
			if (!Hc->EstATerre())
			{
				if (Maintenant - DernierCoup > 4.0)
				{
					return Echouer(TEXT("« À terre » n'arrive pas chez l'invité"));
				}
				return false;
			}
			// S5 : à terre, couché (capsule et gestes du blessé) sur les deux écrans
			Verifier(Hc->GetModeDeplacement() == EHotPointModeDeplacement::Rampe, TEXT("Chez l'invité aussi, l'hôte à terre est couché"));
			HotPointT05a::Ecrire(TEXT("réseau : l'hôte est à terre sur les deux écrans"));
			Passer(EPhase::Releve, Maintenant);
			return false;
		default:
			return Echouer(TEXT("Sous-étape inconnue"));
		}
	}

	/** L'invité (allié) maintient E 5 s : le serveur relève l'hôte, l'invité le voit debout */
	bool Relever(double Maintenant)
	{
		if (!Tous())
		{
			return Echouer(TEXT("Un personnage a disparu pendant le relevé"));
		}
		switch (SousEtape)
		{
		case 0:
			// S5 : l'hôte à terre est couché (capsule couchée) : l'invité le regarde vers le bas
			if (PCC.IsValid()) PCC->SetControlRotation(FRotator(-30.f, 180.f, 0.f));
			if (PCCs.IsValid()) PCCs->SetControlRotation(FRotator(-30.f, 180.f, 0.f));
			Verifier(Cc->TrouverCibleInteraction() == Hc.Get(), TEXT("Chez l'invité, E trouve l'hôte à terre"));
			Verifier(Hc->DonnerInfoInteraction(Cc.Get()).bDisponible, TEXT("Chez l'invité, E propose de relever (même camp)"));
			Cc->DebutInteraction();
			DebutMaintien = Maintenant;
			SousEtape = 1;
			return false;
		case 1:
			if (Maintenant - DebutMaintien < Sante.releve_allie_s - 1.0)
			{
				return false;
			}
			Verifier(Hs->EstATerre(), TEXT("Une seconde avant la fin du maintien : toujours à terre sur le serveur"));
			SousEtape = 2;
			return false;
		case 2:
			if (Hs->EstATerre())
			{
				if (Maintenant - DebutMaintien > Sante.releve_allie_s + 3.0)
				{
					return Echouer(TEXT("L'hôte n'est pas relevé 3 s après la fin du maintien"));
				}
				return false;
			}
			Verifier(FMath::IsNearlyEqual(Hs->GetSante(), Sante.sante_releve_allie) && NbReleve == 1 && bSauveurInvite, FString::Printf(TEXT("Relevé par l'invité sur le serveur : santé %.0f, « relevé » diffusé avec le sauveur"), Hs->GetSante()));
			SousEtape = 3;
			return false;
		case 3:
			if (Hc->EstATerre() || !FMath::IsNearlyEqual(Hc->GetSante(), Sante.sante_releve_allie))
			{
				if (Maintenant - DebutMaintien > Sante.releve_allie_s + 6.0)
				{
					return Echouer(TEXT("Le relevé n'arrive pas chez l'invité"));
				}
				return false;
			}
			Verifier(Hc->GetCharacterMovement()->MovementMode != MOVE_None && !Hc->EstATerre(), TEXT("Chez l'invité, l'hôte relevé bouge de nouveau"));
			HotPointT05a::Ecrire(FString::Printf(TEXT("réseau : relevé vu des deux côtés après %.1f s"), Maintenant - DebutMaintien));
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
	double DernierCoup = 0.0;
	double TricheA = 0.0;
	double DebutMaintien = 0.0;
	int32 NbCoupsDonnes = 0;
	int32 NbMisATerre = 0;
	int32 NbReleve = 0;
	bool bSauveurInvite = false;
	FHotPointLigneJoueur Ligne;
	FHotPointLigneSante Sante;
	FHotPointLigneArme Couteau;
	TWeakObjectPtr<UWorld> MondeH;
	TWeakObjectPtr<UWorld> MondeI;
	TWeakObjectPtr<APlayerController> PCH;
	TWeakObjectPtr<APlayerController> PCCs;
	TWeakObjectPtr<APlayerController> PCC;
	TWeakObjectPtr<AHotPointPersonnage> Hs; // l'hôte, sur le serveur
	TWeakObjectPtr<AHotPointPersonnage> Cs; // l'invité, copie serveur
	TWeakObjectPtr<AHotPointPersonnage> Cc; // l'invité, chez lui
	TWeakObjectPtr<AHotPointPersonnage> Hc; // l'hôte, vu par l'invité
	TWeakObjectPtr<UHotPointEvenements> Canal_;
	FDelegateHandle HMisATerre;
	FDelegateHandle HReleve;
};

/** Remet le mode de jeu de la carte comme il était avant le banc (la carte n'a pas été enregistrée) */
DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointT05aRemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointT05aRemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05aReseauTest, "HotPoint.T05a.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT05aReseauTest::RunTest(const FString& Parameters)
{
	// la vraie carte du quartier, avec le mode de jeu du prototype (les deux joueurs apparaissent à pied) ; remis après, sans enregistrer
	if (!TestTrue(FString::Printf(TEXT("Ouverture de la carte %s dans l'éditeur"), HotPointT05a::CarteQuartier), FEditorFileUtils::LoadMap(HotPointT05a::CarteQuartier, false, false)))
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

	// hôte (serveur d'écoute) + 1 invité dans le même éditeur, émulation réseau chez l'invité : 50 ms par sens, 1 % de pertes (comme T02)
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

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05aTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05aReseau(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05aTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05aRemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ============================================================================================================
// Outil d'atelier : la table livrée de Sante.csv (/Game/Donnees/DT_Sante), créée si elle manque, puis remplie
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilTableSante, "Atelier.CreerTableSante", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointOutilTableSante::RunTest(const FString& Parameters)
{
	FHotPointTableCsv& Csv = HotPointTablesJeu::Sante();
	const FString Chemin = Csv.CheminTable();
	const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
	const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));

	UDataTable* Table = LoadObject<UDataTable>(nullptr, *Chemin);
	if (!Table)
	{
		IAssetTools& Outils = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
		UDataTableFactory* Fabrique = NewObject<UDataTableFactory>();
		Fabrique->Struct = FHotPointLigneSante::StaticStruct();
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
	HotPointT05a::Ecrire(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	return true;
}

#endif
