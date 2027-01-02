// Tests automatiques de la tâche T02c : à pied et en voiture (fiche, étape 7).
// Chaque essai se joue dans un monde plat créé par le test (sans World Partition) avec le vrai mode de jeu du prototype
// (AHotPointJeuGameMode : le joueur apparaît à pied), à 60 images par seconde fixes. Les CIBLES sont lues dans Data/Joueur.csv ;
// seules les TOLÉRANCES sont des constantes. Aucun test réseau ici (interdit avant T09).

#include "Misc/AutomationTest.h"
#include "Data/HotPointTableCsv.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "HotPoint.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Player/HotPointControleurJoueur.h"
#include "Data/HotPointTableJoueur.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Player/HotPointPorte.h"
#include "UI/HotPointMessageInteraction.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointEtatJoueur.h"
#include "UI/HotPointPanneauReglage.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace HotPointT02c
{
	/** Tolérance sur les vitesses et la hauteur de saut mesurées : ± 10 % de la cible du CSV (fiche, étape 7.1) */
	static constexpr float Tolerance = 0.10f;
	static constexpr double PasDeTemps = 1.0 / 60.0;
	static constexpr float DureeMaxEtapeS = 30.f;
	static const TCHAR* CarteQuartier = TEXT("/Game/Maps/L_Quartier_Proto");

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02c %s"), *Texte);
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT02cTempsFixe);
bool FHotPointT02cTempsFixe::Update()
{
	FApp::SetUseFixedTimeStep(true);
	FApp::SetFixedDeltaTime(HotPointT02c::PasDeTemps);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT02cTempsLibre);
bool FHotPointT02cTempsLibre::Update()
{
	FApp::SetUseFixedTimeStep(false);
	return true;
}

/** Le banc d'essai : un sol plat de 1 km sur 1 km, un point de départ et le mode de jeu du prototype (le joueur apparaît à pied) */
static bool HotPointT02cCreerMonde(FAutomationTestBase* Test)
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
	// 300 m de côté (03/12) : la Verdict atteint 88 km/h en 3 s (36 m) et freine sur 27 m : le sol de 100 m était trop court
	Sol->SetActorScale3D(FVector(300.f, 300.f, 1.f));
	Sol->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));

	Monde->SpawnActor<APlayerStart>(FVector(-4000.f, 0.f, 120.f), FRotator::ZeroRotator);
	return true;
}

/** Un essai en cours */
class FHotPointT02cEssai
{
public:
	FAutomationTestBase* Test = nullptr;
	UWorld* Monde = nullptr;
	TWeakObjectPtr<AHotPointControleurJoueur> Controleur;
	TWeakObjectPtr<AHotPointPersonnage> Perso;
	FHotPointLigneJoueur Ligne;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	TMap<FString, double> Mesures;
	TWeakObjectPtr<AHotPointVoiture> Voiture;
	TWeakObjectPtr<AHotPointVoiture> VoitureB;
	TWeakObjectPtr<AHotPointPorte> Porte;
	bool bEvenement = false;

	// événements du canal Core (T03) reçus pendant l'essai
	int32 EvMonte = 0;
	int32 EvDescendu = 0;
	int32 EvVolee = 0;
	bool bEvSaut = false;

	AHotPointPersonnage* P() const { return Perso.Get(); }
	AHotPointVoiture* V() const { return Voiture.Get(); }
	AHotPointControleurJoueur* C() const { return Controleur.Get(); }

	/** Pose une voiture de sport à l'arrêt */
	AHotPointVoiture* PoserVoiture(const FVector& Centre, float LacetDeg, bool bGaree)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointVoiture* Nouvelle = Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FRotator(0.f, LacetDeg, 0.f), Centre), Param);
		if (Nouvelle)
		{
			Nouvelle->bGaree = bGaree;
		}
		return Nouvelle;
	}

	/** Place le joueur à pied : pieds en (X, Y), tourné vers LacetDeg */
	void PlacerJoueur(float X, float Y, float LacetDeg)
	{
		if (AHotPointPersonnage* Joueur = P())
		{
			Joueur->SetActorLocationAndRotation(FVector(X, Y, Ligne.demi_hauteur_capsule_cm + 3.f), FRotator(0.f, LacetDeg, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			Joueur->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			if (C())
			{
				C()->SetControlRotation(FRotator(0.f, LacetDeg, 0.f));
			}
		}
	}

	void Ecrire(const FString& Texte) const { HotPointT02c::Ecrire(Texte); }

	bool Verifier(bool bCondition, const FString& Message) const
	{
		Test->TestTrue(Message, bCondition);
		return bCondition;
	}
};

struct FHotPointT02cEtape
{
	FString Nom;
	TFunction<void(FHotPointT02cEssai&)> Debut;
	TFunction<bool(FHotPointT02cEssai&)> Boucle;
};

class FHotPointT02cCommande : public IAutomationLatentCommand
{
public:
	FHotPointT02cCommande(FAutomationTestBase* InTest, TFunction<void(FHotPointT02cEssai&, TArray<FHotPointT02cEtape>&)> InConstruire)
		: Construire(MoveTemp(InConstruire))
	{
		Essai.Test = InTest;
	}

	virtual ~FHotPointT02cCommande() override
	{
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnMonte.Remove(HMonte);
			Canal->OnDescendu.Remove(HDescendu);
			Canal->OnVoitureVolee.Remove(HVolee);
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

		if (!bPrepare)
		{
			// le joueur doit être apparu, à pied
			AHotPointControleurJoueur* Controleur = Cast<AHotPointControleurJoueur>(Monde->GetFirstPlayerController());
			AHotPointPersonnage* Perso = Controleur ? Cast<AHotPointPersonnage>(Controleur->GetPawn()) : nullptr;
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
			Essai.Controleur = Controleur;
			Essai.Perso = Perso;
			if (!HotPointTableJoueur::Trouver(Essai.Ligne))
			{
				Essai.Test->AddError(TEXT("Ligne JOUEUR introuvable"));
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

		FHotPointT02cEtape& Etape = Etapes[Index];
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
		if (Essai.Depuis > HotPointT02c::DureeMaxEtapeS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("Étape '%s' trop longue (> %.0f s)"), *Etape.Nom, HotPointT02c::DureeMaxEtapeS));
			return true;
		}
		if (!IsValid(Essai.P()))
		{
			Essai.Test->AddError(FString::Printf(TEXT("Le personnage a disparu pendant l'étape '%s'"), *Etape.Nom));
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
	/** T03 : l'essai compte les événements « monté », « descendu » et « voiture volée » du canal Core */
	void AbonnerAuCanal(UWorld* Monde)
	{
		UHotPointEvenements* Canal = UHotPointEvenements::Get(Monde);
		if (!Canal)
		{
			Essai.Test->AddError(TEXT("Le canal d'événements Core n'existe pas dans la partie"));
			return;
		}
		Canal_ = Canal;
		FHotPointT02cEssai* Cible = &Essai;
		HMonte = Canal->OnMonte.AddLambda([Cible](AActor*, AActor*) { ++Cible->EvMonte; });
		HDescendu = Canal->OnDescendu.AddLambda([Cible](AActor*, AActor*, bool bSaut) { ++Cible->EvDescendu; Cible->bEvSaut = bSaut; });
		HVolee = Canal->OnVoitureVolee.AddLambda([Cible](AActor*, AActor*) { ++Cible->EvVolee; });
	}

	TWeakObjectPtr<UHotPointEvenements> Canal_;
	FDelegateHandle HMonte;
	FDelegateHandle HDescendu;
	FDelegateHandle HVolee;
	FHotPointT02cEssai Essai;
	TFunction<void(FHotPointT02cEssai&, TArray<FHotPointT02cEtape>&)> Construire;
	TArray<FHotPointT02cEtape> Etapes;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPrepare = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointT02cLancer(FAutomationTestBase* Test, TFunction<void(FHotPointT02cEssai&, TArray<FHotPointT02cEtape>&)> Construire)
{
	if (!HotPointT02cCreerMonde(Test))
	{
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02cTempsFixe());
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02cCommande(Test, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02cTempsLibre());
	return true;
}

#define HOTPOINT_T02C_TEST(NomTest, ChaineTest, Constructeur) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(NomTest, ChaineTest, EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter) \
	bool NomTest::RunTest(const FString& Parameters) \
	{ \
		return HotPointT02cLancer(this, Constructeur); \
	}

// ============================================================================================================
// 1. À pied : marche, course, saut, hauteur des yeux
// ============================================================================================================

static void HotPointT02cConstruireAPied(FHotPointT02cEssai& Essai, TArray<FHotPointT02cEtape>& Etapes)
{
	using namespace HotPointT02c;

	Etapes.Add({ TEXT("à l'arrêt"),
		[](FHotPointT02cEssai& E) { E.PlacerJoueur(-5200.f, 0.f, 0.f); },
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			const FHotPointLigneJoueur& L = E.Ligne;
			const double Pieds = E.P()->GetActorLocation().Z - E.P()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			const double Yeux = E.P()->GetCamera()->GetComponentLocation().Z - Pieds;
			E.Ecrire(FString::Printf(TEXT("yeux à %.1f cm au-dessus des pieds (cible %.0f), champ de vision %.0f deg (cible %.0f)"), Yeux, L.hauteur_yeux_cm, E.P()->GetCamera()->FieldOfView, L.champ_vision_deg));
			E.Verifier(FMath::Abs(Yeux - L.hauteur_yeux_cm) < 3.0, FString::Printf(TEXT("Caméra à hauteur des yeux : %.1f cm (cible %.0f)"), Yeux, L.hauteur_yeux_cm));
			E.Verifier(FMath::IsNearlyEqual(E.P()->GetCamera()->FieldOfView, L.champ_vision_deg, 0.5f), TEXT("Champ de vision du CSV"));
			E.Verifier(E.P()->GetCamera()->bUsePawnControlRotation, TEXT("La caméra suit la souris (première personne)"));
			E.Verifier(!E.P()->GetCharacterMovement()->IsFalling(), TEXT("Le joueur est au sol"));
			E.Verifier(E.P()->GetSante() == L.sante_max, FString::Printf(TEXT("Santé de départ : %.0f"), E.P()->GetSante()));
			E.Mesures.Add(TEXT("x20"), E.P()->GetActorLocation().X);
			E.P()->DefinirEntreesTest(1.f, 0.f, false);
			return true;
		} });

	Etapes.Add({ TEXT("marche"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			if (E.P()->GetActorLocation().X - E.Mesures[TEXT("x20")] < 2000.0) { return false; }
			const double Ideal = 2000.0 / E.Ligne.vitesse_marche_cm_s;
			E.Ecrire(FString::Printf(TEXT("20 m en marche : %.3f s"), E.Depuis));
			E.Verifier(E.Depuis >= Ideal - .05 && E.Depuis <= Ideal + .5, TEXT("Temps sur 20 m en marche, accélération comprise"));
			const double Vitesse = FVector(E.P()->GetVelocity().X, E.P()->GetVelocity().Y, 0.0).Size();
			E.Ecrire(FString::Printf(TEXT("marche : %.0f cm/s (cible %.0f)"), Vitesse, E.Ligne.vitesse_marche_cm_s));
			E.Verifier(FMath::Abs(Vitesse - E.Ligne.vitesse_marche_cm_s) <= E.Ligne.vitesse_marche_cm_s * Tolerance,
				FString::Printf(TEXT("Vitesse de marche : %.0f cm/s, cible %.0f ± %.0f %%"), Vitesse, E.Ligne.vitesse_marche_cm_s, Tolerance * 100.f));
			E.Mesures.Add(TEXT("x20"), E.P()->GetActorLocation().X);
			E.P()->DefinirEntreesTest(1.f, 0.f, true);
			return true;
		} });

	Etapes.Add({ TEXT("course"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			if (E.P()->GetActorLocation().X - E.Mesures[TEXT("x20")] < 2000.0) { return false; }
			const double Ideal = 2000.0 / E.Ligne.vitesse_course_cm_s;
			E.Ecrire(FString::Printf(TEXT("20 m en course : %.3f s"), E.Depuis));
			E.Verifier(E.Depuis >= Ideal - .05 && E.Depuis <= Ideal + .5, TEXT("Temps sur 20 m en course, accélération comprise"));
			const double Vitesse = FVector(E.P()->GetVelocity().X, E.P()->GetVelocity().Y, 0.0).Size();
			E.Ecrire(FString::Printf(TEXT("course : %.0f cm/s (cible %.0f)"), Vitesse, E.Ligne.vitesse_course_cm_s));
			E.Verifier(FMath::Abs(Vitesse - E.Ligne.vitesse_course_cm_s) <= E.Ligne.vitesse_course_cm_s * Tolerance,
				FString::Printf(TEXT("Vitesse de course : %.0f cm/s, cible %.0f ± %.0f %%"), Vitesse, E.Ligne.vitesse_course_cm_s, Tolerance * 100.f));
			E.P()->DefinirEntreesTest(0.f, 0.f, false);
			return true;
		} });

	Etapes.Add({ TEXT("arrêt"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			const double Vitesse = FVector(E.P()->GetVelocity().X, E.P()->GetVelocity().Y, 0.0).Size();
			E.Verifier(Vitesse < 5.0, FString::Printf(TEXT("Le joueur s'arrête quand on lâche les touches (%.1f cm/s)"), Vitesse));
			E.Mesures.Add(TEXT("z0"), E.P()->GetActorLocation().Z);
			E.Mesures.Add(TEXT("zMax"), E.P()->GetActorLocation().Z);
			E.P()->Jump();
			return true;
		} });

	Etapes.Add({ TEXT("saut"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			E.Mesures[TEXT("zMax")] = FMath::Max(E.Mesures[TEXT("zMax")], static_cast<double>(E.P()->GetActorLocation().Z));
			if (E.Depuis < 1.5)
			{
				return false;
			}
			const double Hauteur = E.Mesures[TEXT("zMax")] - E.Mesures[TEXT("z0")];
			const double Attendue = FMath::Square(E.Ligne.saut_cm_s) / (2.0 * 980.0);
			E.Ecrire(FString::Printf(TEXT("saut : %.1f cm (attendu %.1f d'après %.0f cm/s)"), Hauteur, Attendue, E.Ligne.saut_cm_s));
			E.Verifier(FMath::Abs(Hauteur - Attendue) <= Attendue * Tolerance, FString::Printf(TEXT("Hauteur du saut : %.1f cm, attendu %.1f ± %.0f %%"), Hauteur, Attendue, Tolerance * 100.f));
			E.Verifier(!E.P()->GetCharacterMovement()->IsFalling(), TEXT("Le joueur a retouché le sol"));
			E.P()->CesserEntreesTest();
			return true;
		} });
}

// ============================================================================================================
// 2. L'interaction : ce que E ferait sur la chose regardée
// ============================================================================================================

static void HotPointT02cConstruireInteraction(FHotPointT02cEssai& Essai, TArray<FHotPointT02cEtape>& Etapes)
{
	Etapes.Add({ TEXT("deux voitures"),
		[](FHotPointT02cEssai& E)
		{
			E.Voiture = E.PoserVoiture(FVector(0.f, 0.f, 75.f), 0.f, false);    // libre
			E.VoitureB = E.PoserVoiture(FVector(0.f, 1500.f, 75.f), 0.f, true); // garée
			E.PlacerJoueur(0.f, -250.f, 90.f);
		},
		[](FHotPointT02cEssai& E) { return E.Depuis > 1.0; } });

	Etapes.Add({ TEXT("regarder la voiture libre"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			E.PlacerJoueur(0.f, -250.f, 90.f);
			AActor* Cible = E.P()->TrouverCibleInteraction();
			E.Verifier(Cible == E.V(), TEXT("À 1,45 m, en regardant la voiture libre, E la trouve"));
			const FHotPointInfoInteraction Info = E.V()->DonnerInfoInteraction(E.P());
			E.Verifier(Info.bDisponible && Info.DureeMaintienS <= 0.f && Info.Message.ToString().Contains(TEXT("Monter")), FString::Printf(TEXT("Voiture libre : « %s », instantané"), *Info.Message.ToString()));
			E.Ecrire(FString::Printf(TEXT("voiture libre : « %s »"), *Info.Message.ToString()));
			return true;
		} });

	Etapes.Add({ TEXT("regarder ailleurs et trop loin"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			// le dos tourné à la voiture
			E.PlacerJoueur(0.f, -250.f, -90.f);
			E.Verifier(E.P()->TrouverCibleInteraction() == nullptr, TEXT("Le dos tourné à la voiture : rien à faire"));
			// trop loin (6 m)
			E.PlacerJoueur(0.f, -700.f, 90.f);
			E.Verifier(E.P()->TrouverCibleInteraction() == nullptr, TEXT("À 6 m : rien à faire (portée de E : 2 m)"));
			return true;
		} });

	Etapes.Add({ TEXT("regarder la voiture garée"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			E.PlacerJoueur(0.f, 1250.f, 90.f);
			AActor* Cible = E.P()->TrouverCibleInteraction();
			E.Verifier(Cible == E.VoitureB.Get(), TEXT("En regardant la voiture garée : E la trouve"));
			const FHotPointInfoInteraction Info = E.VoitureB->DonnerInfoInteraction(E.P());
			E.Verifier(Info.bDisponible && FMath::IsNearlyEqual(Info.DureeMaintienS, E.Ligne.duree_vol_voiture_s, 1e-3f) && Info.Message.ToString().Contains(TEXT("Voler")),
				FString::Printf(TEXT("Voiture garée : « %s », à maintenir %.1f s"), *Info.Message.ToString(), Info.DureeMaintienS));
			E.Ecrire(FString::Printf(TEXT("voiture garée : « %s », %.1f s"), *Info.Message.ToString(), Info.DureeMaintienS));
			return true;
		} });

	Etapes.Add({ TEXT("mur entre les yeux et la voiture"),
		[](FHotPointT02cEssai& E)
		{
			// un mur entre le joueur et la voiture garée : on ne la voit pas
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			AStaticMeshActor* Mur = E.Monde->SpawnActor<AStaticMeshActor>(FVector(0.f, 1360.f, 150.f), FRotator::ZeroRotator);
			Mur->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Mur->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Mur->SetActorScale3D(FVector(8.f, 0.2f, 3.f));
			Mur->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		},
		[](FHotPointT02cEssai& E)
		{
			E.PlacerJoueur(0.f, 1250.f, 90.f);
			E.Verifier(E.P()->TrouverCibleInteraction() == nullptr, TEXT("Un mur devant la voiture : E ne la trouve pas"));
			return E.Depuis > 0.1;
		} });
}

// ============================================================================================================
// 3. Monter, conduire, descendre (sortie normale à l'arrêt), reprendre la voiture
// ============================================================================================================

static void HotPointT02cConstruireMonterDescendre(FHotPointT02cEssai& Essai, TArray<FHotPointT02cEtape>& Etapes)
{
	Etapes.Add({ TEXT("voiture libre"),
		[](FHotPointT02cEssai& E)
		{
			E.Voiture = E.PoserVoiture(FVector(0.f, 0.f, 75.f), 0.f, false);
			E.PlacerJoueur(0.f, -250.f, 90.f);
		},
		[](FHotPointT02cEssai& E) { return E.Depuis > 1.0; } });

	Etapes.Add({ TEXT("monter"),
		[](FHotPointT02cEssai& E)
		{
			E.P()->DebutInteraction();
			E.P()->FinInteraction();
		},
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 0.3)
			{
				return false;
			}
			E.Verifier(E.P()->GetVoiture() == E.V() && E.V()->GetConducteur() == E.P(), TEXT("E sur une voiture libre : le joueur est au volant"));
			E.Verifier(E.C()->GetPawn() == E.V(), TEXT("Le contrôleur conduit la voiture"));
			E.Verifier(E.P()->IsHidden(), TEXT("Le personnage disparaît pendant qu'il conduit"));
			E.Verifier(E.V()->GetEntrees().Gaz == 0.f && !E.V()->GetEntrees().bFreinMain, TEXT("Les entrées de la voiture repartent à zéro"));
			// une voiture conduite est fermée
			E.Verifier(!E.V()->DonnerInfoInteraction(E.P()).bDisponible, TEXT("Une voiture conduite est fermée (E ne fait rien)"));
			E.Verifier(E.EvMonte == 1 && E.EvVolee == 0, TEXT("Core : l'événement « monté » est diffusé une fois ; une voiture libre n'est pas « volée »"));
			return true;
		} });

	Etapes.Add({ TEXT("conduire 3 s"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			FHotPointEntreesVoiture Entrees;
			Entrees.Gaz = E.Depuis < 3.0 ? 1.f : 0.f;
			Entrees.Frein = E.Depuis >= 3.0 ? 1.f : 0.f;
			E.V()->DefinirEntrees(Entrees);
			if (E.Depuis >= 3.0 && E.Mesures.FindRef(TEXT("vMax")) == 0.0)
			{
				E.Mesures.Add(TEXT("vMax"), E.V()->GetVitesseKmh());
			}
			// trace (03/12, étape trop longue) : la vitesse toutes les 0,5 s
			const double Tranche = FMath::FloorToDouble(E.Depuis * 2.0);
			if (Tranche > E.Mesures.FindRef(TEXT("tranche")))
			{
				E.Mesures.Add(TEXT("tranche"), Tranche);
				E.Ecrire(FString::Printf(TEXT("conduire : %.1f s, %.1f km/h (au sol %.1f), roues au sol %d, gaz %.0f frein %.0f, voiture à (%.0f, %.0f, %.0f), simule %d"),
					E.Depuis, E.V()->GetVitesseKmh(), E.V()->GetVitesseSolKmh(), E.V()->GetRouesAuSol(), Entrees.Gaz, Entrees.Frein,
					E.V()->GetActorLocation().X, E.V()->GetActorLocation().Y, E.V()->GetActorLocation().Z, E.V()->GetRootComponent() && Cast<UPrimitiveComponent>(E.V()->GetRootComponent()) ? Cast<UPrimitiveComponent>(E.V()->GetRootComponent())->IsSimulatingPhysics() : -1));
			}
			if (E.Depuis < 3.0 || E.V()->GetVitesseSolKmh() > 2.f)
			{
				return false;
			}
			E.Ecrire(FString::Printf(TEXT("conduite : %.0f km/h après 3 s, puis freinage jusqu'à l'arrêt"), E.Mesures[TEXT("vMax")]));
			E.Verifier(E.Mesures[TEXT("vMax")] > 40.0, FString::Printf(TEXT("Le joueur conduit vraiment la voiture (%.0f km/h)"), E.Mesures[TEXT("vMax")]));
			E.Mesures.Add(TEXT("x"), E.V()->GetActorLocation().X);
			E.Mesures.Add(TEXT("y"), E.V()->GetActorLocation().Y);
			E.V()->DefinirEntrees(FHotPointEntreesVoiture());
			E.V()->EntreeDescendre();
			return true;
		} });

	Etapes.Add({ TEXT("descendre à l'arrêt"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 0.4)
			{
				return false;
			}
			const FVector Voiture = E.V()->GetActorLocation();
			const FVector Joueur = E.P()->GetActorLocation();
			E.Ecrire(FString::Printf(TEXT("sortie : le joueur est à (%.0f, %.0f), la voiture à (%.0f, %.0f), santé %.0f"), Joueur.X, Joueur.Y, Voiture.X, Voiture.Y, E.P()->GetSante()));
			E.Verifier(E.C()->GetPawn() == E.P() && !E.P()->IsHidden() && !E.P()->EstEnVoiture(), TEXT("E au volant : le joueur est de nouveau à pied"));
			E.Verifier(FVector::Dist2D(Joueur, Voiture) < 300.0, FString::Printf(TEXT("Le joueur sort à côté de la voiture (%.0f cm)"), FVector::Dist2D(Joueur, Voiture)));
			const FVector Droite = E.V()->GetActorRightVector();
			E.Verifier(FVector::DotProduct(Joueur - Voiture, Droite) < 0.0, TEXT("Il sort côté conducteur (à gauche)"));
			E.Verifier(E.V()->GetController() == nullptr && E.V()->GetConducteur() == nullptr, TEXT("La voiture quittée n'a plus de conducteur"));
			E.Verifier(E.V()->GetEntrees().Gaz == 0.f && E.V()->GetEntrees().bFreinMain, TEXT("Moteur coupé, frein à main serré"));
			E.Verifier(FMath::Abs(E.V()->GetActorLocation().X - E.Mesures[TEXT("x")]) < 50.0 && FMath::Abs(E.V()->GetActorLocation().Y - E.Mesures[TEXT("y")]) < 50.0, TEXT("La voiture reste où elle est"));
			E.Verifier(E.P()->GetSante() == E.Ligne.sante_max, TEXT("Sortie normale : aucune santé perdue"));
			E.Verifier(!E.V()->bGaree, TEXT("La voiture quittée est libre pour tous"));
			E.Verifier(E.EvDescendu == 1 && !E.bEvSaut, TEXT("Core : l'événement « descendu » est diffusé une fois, sans saut"));
			// n'importe qui peut la reprendre : on se met à côté d'elle, face à elle
			E.PlacerJoueur(E.V()->GetActorLocation().X, E.V()->GetActorLocation().Y - 250.f, 90.f);
			return true;
		} });

	Etapes.Add({ TEXT("reprendre la voiture"),
		[](FHotPointT02cEssai& E)
		{
			E.P()->DebutInteraction();
			E.P()->FinInteraction();
		},
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 0.3)
			{
				return false;
			}
			E.Verifier(E.P()->GetVoiture() == E.V() && E.C()->GetPawn() == E.V(), TEXT("La voiture quittée se reprend avec E"));
			E.Verifier(E.EvMonte == 2, TEXT("Core : « monté » diffusé de nouveau à la reprise"));
			return true;
		} });
}

// ============================================================================================================
// 4. Sauter d'une voiture en marche
// ============================================================================================================

static void HotPointT02cConstruireSaut(FHotPointT02cEssai& Essai, TArray<FHotPointT02cEtape>& Etapes)
{
	Etapes.Add({ TEXT("monter"),
		[](FHotPointT02cEssai& E)
		{
			E.Voiture = E.PoserVoiture(FVector(0.f, 0.f, 75.f), 0.f, false);
			E.PlacerJoueur(0.f, -250.f, 90.f);
		},
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			E.P()->DebutInteraction();
			E.P()->FinInteraction();
			return true;
		} });

	Etapes.Add({ TEXT("rouler à 60 km/h"),
		[](FHotPointT02cEssai& E) { E.V()->Teleporter(FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, 75.f)), 60.f / 0.036f); },
		[](FHotPointT02cEssai& E)
		{
			FHotPointEntreesVoiture Entrees;
			Entrees.Gaz = static_cast<float>(FMath::Clamp((60.0 - E.V()->GetVitesseSolKmh()) * 0.05 + 0.15, 0.0, 1.0));
			E.V()->DefinirEntrees(Entrees);
			if (E.Depuis < 0.5)
			{
				return false;
			}
			E.Mesures.Add(TEXT("vVoiture"), E.V()->GetVitesseSolKmh());
			E.V()->EntreeDescendre();
			return true;
		} });

	Etapes.Add({ TEXT("sauter"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 0.3)
			{
				return false;
			}
			const FHotPointLigneJoueur& L = E.Ligne;
			const double VitesseJoueur = FVector(E.P()->GetVelocity().X, E.P()->GetVelocity().Y, 0.0).Size();
			E.Ecrire(FString::Printf(TEXT("saut à %.0f km/h : santé %.0f, le joueur file à %.0f cm/s"), E.Mesures[TEXT("vVoiture")], E.P()->GetSante(), VitesseJoueur));
			E.Verifier(E.Mesures[TEXT("vVoiture")] > L.vitesse_sortie_normale_kmh + 20.0, TEXT("La voiture roulait bien au-dessus de la vitesse de sortie normale"));
			E.Verifier(E.C()->GetPawn() == E.P() && !E.P()->IsHidden(), TEXT("Le joueur est à pied"));
			E.Verifier(FMath::IsNearlyEqual(E.P()->GetSante(), L.sante_max - L.sante_perdue_saut), FString::Printf(TEXT("Santé : %.0f (%.0f - %.0f)"), E.P()->GetSante(), L.sante_max, L.sante_perdue_saut));
			E.Verifier(VitesseJoueur > 100.0, FString::Printf(TEXT("Le joueur est lancé avec la voiture (%.0f cm/s)"), VitesseJoueur));
			E.Verifier(E.EvDescendu == 1 && E.bEvSaut, TEXT("Core : l'événement « descendu » annonce un saut"));
			return true;
		} });

	Etapes.Add({ TEXT("la voiture continue"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 1.5)
			{
				return false;
			}
			const double Kmh = E.V()->GetVitesseSolKmh();
			E.Ecrire(FString::Printf(TEXT("1,5 s après le saut la voiture roule encore à %.0f km/h"), Kmh));
			E.Verifier(Kmh > 45.0, FString::Printf(TEXT("La voiture continue sur sa lancée (%.0f km/h)"), Kmh));
			E.Verifier(E.V()->GetController() == nullptr && E.V()->GetEntrees().Gaz == 0.f, TEXT("Moteur coupé : personne ne la conduit"));
			return true;
		} });
}

// ============================================================================================================
// 5. Voler une voiture garée : E maintenu 2 s ; relâcher avant annule
// ============================================================================================================

static void HotPointT02cConstruireVol(FHotPointT02cEssai& Essai, TArray<FHotPointT02cEtape>& Etapes)
{
	Etapes.Add({ TEXT("deux voitures garées"),
		[](FHotPointT02cEssai& E)
		{
			E.Voiture = E.PoserVoiture(FVector(0.f, 0.f, 75.f), 0.f, true);
			E.VoitureB = E.PoserVoiture(FVector(0.f, 1500.f, 75.f), 0.f, true);
			E.PlacerJoueur(0.f, 1250.f, 90.f);
		},
		[](FHotPointT02cEssai& E) { return E.Depuis > 1.0; } });

	// annulation : on lâche E après 1 s
	Etapes.Add({ TEXT("maintenir 1 s puis lâcher"),
		[](FHotPointT02cEssai& E) { E.P()->DebutInteraction(); },
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			E.Verifier(!E.P()->EstEnVoiture(), TEXT("Après 1 s de maintien, le joueur n'est pas encore dans la voiture"));
			const float Progression = E.P()->GetProgressionMaintien();
			E.Verifier(Progression > 0.35f && Progression < 0.65f, FString::Printf(TEXT("La barre de progression est à la moitié (%.2f)"), Progression));
			E.P()->FinInteraction();
			return true;
		} });

	Etapes.Add({ TEXT("attendre après l'annulation"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 2.5)
			{
				return false;
			}
			E.Verifier(!E.P()->EstEnVoiture() && E.VoitureB->bGaree, TEXT("E relâché avant 2 s : le vol est annulé"));
			E.PlacerJoueur(0.f, -250.f, 90.f);
			// on écoute le vol
			AHotPointVoiture* Volee = E.V();
			bool* bEvenement = &E.bEvenement;
			Volee->OnVolee.AddLambda([bEvenement](AHotPointVoiture*, AHotPointPersonnage*) { *bEvenement = true; });
			return true;
		} });

	Etapes.Add({ TEXT("maintenir 2,1 s"),
		[](FHotPointT02cEssai& E) { E.P()->DebutInteraction(); },
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 1.0)
			{
				E.Verifier(!E.P()->EstEnVoiture(), TEXT("Avant la fin des 2 s, la voiture n'est pas volée"));
				return false;
			}
			if (E.Depuis < E.Ligne.duree_vol_voiture_s + 0.3)
			{
				return false;
			}
			E.Ecrire(FString::Printf(TEXT("vol : voiture garée volée après %.1f s de maintien (événement %s)"), E.Ligne.duree_vol_voiture_s, E.bEvenement ? TEXT("reçu") : TEXT("absent")));
			E.Verifier(E.P()->GetVoiture() == E.V() && E.C()->GetPawn() == E.V(), TEXT("E maintenu 2 s : la voiture garée est volée, le joueur est au volant"));
			E.Verifier(E.bEvenement, TEXT("L'événement « voiture volée » est envoyé (T04 en fera l'alarme)"));
			E.Verifier(E.EvVolee == 1 && E.EvMonte == 1, TEXT("Core : « voiture volée » et « monté » sont diffusés une fois chacun"));
			// T04 : l'alarme se déclenche, le voleur est recherché et sa chaleur est montée de 10 (ChaleurActes.csv : VOL_VOITURE)
			const AHotPointEtatJoueur* Etat = Cast<AHotPointEtatJoueur>(E.C()->PlayerState);
			if (E.Verifier(Etat != nullptr, TEXT("Le joueur a l'état de joueur de T04 (le mode de jeu le crée)")))
			{
				E.Ecrire(FString::Printf(TEXT("vol : chaleur %.0f (palier %d), recherché : %s"), Etat->GetChaleur(), Etat->GetPalier(), Etat->EstRecherche() ? TEXT("oui") : TEXT("non")));
				E.Verifier(Etat->EstRecherche() && FMath::IsNearlyEqual(Etat->GetChaleur(), 10.f), TEXT("T04 : voler une voiture garée déclenche l'alarme : recherché, chaleur 10"));
#if !UE_BUILD_SHIPPING
				const TSharedPtr<IHotPointSourceReglage> Source = FHotPointPanneauReglage::CreerSourcePied(E.P());
				E.Verifier(Source.IsValid() && Source->Lecture().Contains(TEXT("RECHERCHÉ")) && Source->Lecture().Contains(TEXT("chaleur 10")), TEXT("T04 : le panneau F10 affiche « RECHERCHÉ » et la chaleur"));
#endif
			}
			E.Verifier(!E.V()->bGaree, TEXT("La voiture volée n'est plus « garée »"));
			E.P()->FinInteraction();
			return true;
		} });
}

// ============================================================================================================
// 6. Une porte qui s'ouvre et se ferme avec E
// ============================================================================================================

static void HotPointT02cConstruirePorte(FHotPointT02cEssai& Essai, TArray<FHotPointT02cEtape>& Etapes)
{
	Etapes.Add({ TEXT("la porte"),
		[](FHotPointT02cEssai& E)
		{
			E.Porte = E.Monde->SpawnActor<AHotPointPorte>(FVector(0.f, -1500.f, 0.f), FRotator::ZeroRotator);
			E.PlacerJoueur(-10.f, -1650.f, 90.f);
		},
		[](FHotPointT02cEssai& E) { return E.Depuis > 0.5; } });

	Etapes.Add({ TEXT("ouvrir"),
		[](FHotPointT02cEssai& E)
		{
			E.Verifier(E.P()->TrouverCibleInteraction() == E.Porte.Get(), TEXT("E trouve la porte"));
			E.Verifier(E.Porte->DonnerInfoInteraction(E.P()).Message.ToString().Contains(TEXT("Ouvrir")), TEXT("Message « E — Ouvrir »"));
			E.P()->DebutInteraction();
			E.P()->FinInteraction();
		},
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 1.2)
			{
				return false;
			}
			E.Ecrire(FString::Printf(TEXT("porte ouverte : %.1f deg (cible %.0f)"), E.Porte->GetAngleActuel(), E.Ligne.porte_angle_deg));
			E.Verifier(E.Porte->EstOuverte() && FMath::Abs(E.Porte->GetAngleActuel() - E.Ligne.porte_angle_deg) < 1.f,
				FString::Printf(TEXT("E ouvre la porte : %.1f deg (cible %.0f)"), E.Porte->GetAngleActuel(), E.Ligne.porte_angle_deg));
			E.Verifier(E.Porte->DonnerInfoInteraction(E.P()).Message.ToString().Contains(TEXT("Fermer")), TEXT("Message « E — Fermer »"));
			return true;
		} });

	Etapes.Add({ TEXT("fermer"),
		[](FHotPointT02cEssai& E)
		{
			E.P()->DebutInteraction();
			E.P()->FinInteraction();
		},
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 1.2)
			{
				return false;
			}
			E.Verifier(!E.Porte->EstOuverte() && FMath::Abs(E.Porte->GetAngleActuel()) < 1.f, FString::Printf(TEXT("E referme la porte : %.1f deg"), E.Porte->GetAngleActuel()));
			return true;
		} });
}

// ============================================================================================================
// 7. Descente côté conducteur bloqué : le joueur sort de l'autre côté
// ============================================================================================================

static void HotPointT02cConstruireDescenteBloquee(FHotPointT02cEssai& Essai, TArray<FHotPointT02cEtape>& Etapes)
{
	Etapes.Add({ TEXT("voiture et mur"),
		[](FHotPointT02cEssai& E)
		{
			E.Voiture = E.PoserVoiture(FVector(0.f, 0.f, 75.f), 0.f, false);
			// un mur contre le côté conducteur (à gauche) : la place de sortie est prise
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			AStaticMeshActor* Mur = E.Monde->SpawnActor<AStaticMeshActor>(FVector(0.f, -195.f, 150.f), FRotator::ZeroRotator);
			Mur->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Mur->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Mur->SetActorScale3D(FVector(8.f, 1.f, 3.f));
			Mur->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			// on monte par le côté libre (à droite)
			E.PlacerJoueur(0.f, 250.f, -90.f);
		},
		[](FHotPointT02cEssai& E) { return E.Depuis > 1.0; } });

	Etapes.Add({ TEXT("monter puis descendre"),
		[](FHotPointT02cEssai& E)
		{
			E.P()->DebutInteraction();
			E.P()->FinInteraction();
		},
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 0.3)
			{
				return false;
			}
			E.Verifier(E.P()->EstEnVoiture(), TEXT("Le joueur est monté par le côté libre"));
			E.V()->EntreeDescendre();
			return true;
		} });

	Etapes.Add({ TEXT("sortie de l'autre côté"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 0.4)
			{
				return false;
			}
			const FVector Joueur = E.P()->GetActorLocation();
			E.Ecrire(FString::Printf(TEXT("côté conducteur bloqué : le joueur sort en y = %.0f (la voiture en 0)"), Joueur.Y));
			E.Verifier(!E.P()->EstEnVoiture() && E.C()->GetPawn() == E.P(), TEXT("Le joueur n'est pas resté coincé dans la voiture"));
			E.Verifier(Joueur.Y > 100.0, FString::Printf(TEXT("Il sort de l'autre côté, à droite (y = %.0f)"), Joueur.Y));
			return true;
		} });
}

HOTPOINT_T02C_TEST(FHotPointT02cMonterDescendreTest, "HotPoint.T02c.MonterDescendre", HotPointT02cConstruireMonterDescendre)
HOTPOINT_T02C_TEST(FHotPointT02cSautVoitureTest, "HotPoint.T02c.SautVoiture", HotPointT02cConstruireSaut)
HOTPOINT_T02C_TEST(FHotPointT02cVolTest, "HotPoint.T02c.Vol", HotPointT02cConstruireVol)
HOTPOINT_T02C_TEST(FHotPointT02cPorteTest, "HotPoint.T02c.Porte", HotPointT02cConstruirePorte)
HOTPOINT_T02C_TEST(FHotPointT02cDescenteBloqueeTest, "HotPoint.T02c.DescenteBloquee", HotPointT02cConstruireDescenteBloquee)

HOTPOINT_T02C_TEST(FHotPointT02cAPiedTest, "HotPoint.T02c.APied", HotPointT02cConstruireAPied)
HOTPOINT_T02C_TEST(FHotPointT02cInteractionTest, "HotPoint.T02c.Interaction", HotPointT02cConstruireInteraction)


// ============================================================================================================
// 7 bis. Le panneau F10 règle le joueur à pied, suit le joueur dans la voiture, enregistre dans Data/Joueur.csv
// ============================================================================================================

#if !UE_BUILD_SHIPPING
static void HotPointT02cConstruirePanneau(FHotPointT02cEssai& Essai, TArray<FHotPointT02cEtape>& Etapes)
{
	using namespace HotPointT02c;

	Etapes.Add({ TEXT("ouvrir le panneau à pied"),
		[](FHotPointT02cEssai& E) { E.PlacerJoueur(-4000.f, 0.f, 0.f); },
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			E.C()->BasculerPanneauReglage();
			FHotPointPanneauReglage* Panneau = E.C()->GetPanneauReglage();
			if (!E.Verifier(Panneau != nullptr && Panneau->EstOuvert(), TEXT("F10 à pied : le panneau s'ouvre")))
			{
				return true;
			}
			E.Verifier(Panneau->GetCible() == E.P(), TEXT("Le panneau règle le joueur à pied"));
			E.Verifier(FMath::IsNearlyEqual(Panneau->Lire(TEXT("vitesse_marche_cm_s")), E.Ligne.vitesse_marche_cm_s), TEXT("Le curseur de marche affiche la valeur du CSV"));

			// un curseur agit tout de suite
			Panneau->Ecrire(TEXT("vitesse_marche_cm_s"), 250.f);
			E.Verifier(FMath::IsNearlyEqual(E.P()->GetLigne().vitesse_marche_cm_s, 250.f), TEXT("Le curseur change la ligne du joueur tout de suite"));
			E.P()->DefinirEntreesTest(1.f, 0.f, false);
			return true;
		} });

	Etapes.Add({ TEXT("marcher à la vitesse réglée puis annuler"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 2.0)
			{
				return false;
			}
			const double Vitesse = FVector(E.P()->GetVelocity().X, E.P()->GetVelocity().Y, 0.0).Size();
			E.Ecrire(FString::Printf(TEXT("panneau : marche réglée à 250 cm/s, mesurée %.0f cm/s"), Vitesse));
			E.Verifier(FMath::Abs(Vitesse - 250.0) <= 25.0, FString::Printf(TEXT("Le réglage de la marche agit en jeu : %.0f cm/s (réglé : 250)"), Vitesse));
			E.P()->CesserEntreesTest();

			FHotPointPanneauReglage* Panneau = E.C()->GetPanneauReglage();
			Panneau->Annuler();
			E.Verifier(FMath::IsNearlyEqual(E.P()->GetLigne().vitesse_marche_cm_s, E.Ligne.vitesse_marche_cm_s), TEXT("Annuler : retour à la ligne du CSV"));
			return true;
		} });

	Etapes.Add({ TEXT("enregistrer dans Data/Joueur.csv"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			FHotPointPanneauReglage* Panneau = E.C()->GetPanneauReglage();
			FString TexteAvant;
			if (!E.Verifier(FFileHelper::LoadFileToString(TexteAvant, *HotPointTableJoueur::CheminCsv()), TEXT("Data/Joueur.csv se lit")))
			{
				return true;
			}
			Panneau->Ecrire(TEXT("porte_angle_deg"), 77.f);
			Panneau->Enregistrer();
			FHotPointLigneJoueur Relue;
			E.Verifier(HotPointTableJoueur::Trouver(Relue) && FMath::IsNearlyEqual(Relue.porte_angle_deg, 77.f), TEXT("Enregistrer : la ligne relue dans le CSV a le nouvel angle de porte (77)"));
			E.Verifier(Panneau->GetMessage().Contains(TEXT("Enregistré")), TEXT("Enregistrer : message de réussite"));

			// remet le CSV et la table livrée comme avant
			FFileHelper::SaveStringToFile(TexteAvant, *HotPointTableJoueur::CheminCsv(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			FHotPointTableCsv::ToutRelire();
			FString Erreur;
			HotPointTableJoueur::MettreAJourTableLivree(Erreur);
			FHotPointLigneJoueur Remise;
			E.Verifier(HotPointTableJoueur::Trouver(Remise) && FMath::IsNearlyEqual(Remise.porte_angle_deg, E.Ligne.porte_angle_deg), TEXT("Le CSV est remis comme avant le test"));
			Panneau->Annuler();

			// une voiture libre devant le joueur
			E.Voiture = E.PoserVoiture(FVector(0.f, 0.f, 75.f), 0.f, false);
			E.PlacerJoueur(0.f, -250.f, 90.f);
			return true;
		} });

	Etapes.Add({ TEXT("monter : le panneau se ferme"),
		[](FHotPointT02cEssai& E) { },
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			E.P()->DebutInteraction();
			E.P()->FinInteraction();
			return true;
		} });

	// T02z (base blanche, 24/10) : au volant, le panneau se ferme
	Etapes.Add({ TEXT("descendre : le panneau se rouvre à pied"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			FHotPointPanneauReglage* Panneau = E.C()->GetPanneauReglage();
			E.Verifier(!Panneau->EstOuvert(), TEXT("Au volant : le panneau se ferme (la conduite n'a pas de panneau)"));
			E.V()->EntreeDescendre();
			return true;
		} });

	Etapes.Add({ TEXT("fermer"),
		nullptr,
		[](FHotPointT02cEssai& E)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			FHotPointPanneauReglage* Panneau = E.C()->GetPanneauReglage();
			E.C()->BasculerPanneauReglage();
			E.Verifier(Panneau->EstOuvert() && Panneau->GetCible() == E.P(), TEXT("Descendu : F10 rouvre le panneau, qui règle le joueur à pied"));
			E.C()->BasculerPanneauReglage();
			E.Verifier(!Panneau->EstOuvert(), TEXT("F10 : le panneau se ferme"));
			return true;
		} });
}

HOTPOINT_T02C_TEST(FHotPointT02cPanneauTest, "HotPoint.T02c.PanneauAPied", HotPointT02cConstruirePanneau)
#endif

// ============================================================================================================
// 8. Le joueur de L_Quartier_Proto apparaît à pied ; les voitures posées sont garées, sans conducteur
// ============================================================================================================

class FHotPointT02cQuartierCommande : public IAutomationLatentCommand
{
public:
	explicit FHotPointT02cQuartierCommande(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* Monde = AutomationCommon::GetAnyGameWorld();
		if (!Monde)
		{
			if (FPlatformTime::Seconds() - DebutReel > 120.0)
			{
				Test->AddError(TEXT("Aucune partie lancée"));
				return true;
			}
			return false;
		}
		APlayerController* Controleur = Monde->GetFirstPlayerController();
		if (!Controleur || !Controleur->GetPawn())
		{
			if (FPlatformTime::Seconds() - DebutReel > 120.0)
			{
				Test->AddError(TEXT("Le joueur n'est pas apparu dans L_Quartier_Proto"));
				return true;
			}
			return false;
		}
		if (++Images < 120)
		{
			return false;
		}

		AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(Controleur->GetPawn());
		Test->TestNotNull(TEXT("Le joueur de L_Quartier_Proto apparaît à pied"), Perso);
		Test->TestTrue(TEXT("Le contrôleur est celui du prototype"), Cast<AHotPointControleurJoueur>(Controleur) != nullptr);
		if (Perso)
		{
			Test->TestFalse(TEXT("Le joueur a les pieds au sol (pas de chute à l'apparition)"), Perso->GetCharacterMovement()->IsFalling());
			Test->TestTrue(TEXT("Le joueur n'est pas dans une voiture"), !Perso->EstEnVoiture());
			HotPointT02c::Ecrire(FString::Printf(TEXT("quartier : le joueur apparaît à pied en (%.0f, %.0f, %.0f)"), Perso->GetActorLocation().X, Perso->GetActorLocation().Y, Perso->GetActorLocation().Z));
		}

		int32 Voitures = 0;
		int32 Garees = 0;
		for (TActorIterator<AHotPointVoiture> It(Monde); It; ++It)
		{
			++Voitures;
			Garees += (It->bGaree && It->GetController() == nullptr && It->GetConducteur() == nullptr) ? 1 : 0;
		}
		Test->TestEqual(TEXT("3 voitures arcade posées dans la rue"), Voitures, 3);
		Test->TestEqual(TEXT("Les 3 sont garées, sans conducteur (aucune prise en main automatique)"), Garees, 3);
		return true;
	}

private:
	FAutomationTestBase* Test;
	const double DebutReel = FPlatformTime::Seconds();
	int32 Images = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02cQuartierTest, "HotPoint.T02c.QuartierAPied",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02cQuartierTest::RunTest(const FString& Parameters)
{
	if (!TestTrue(TEXT("Ouverture de la carte"), AutomationOpenMap(HotPointT02c::CarteQuartier)))
	{
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02cQuartierCommande(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

// ============================================================================================================
// 9. Les 3 captures d'écran de la fiche : à pied devant une voiture libre (« E — Monter »), au volant, juste après le saut.
// Sans la variable d'environnement HOTPOINT_CAPTURES (dossier de sortie) le test ne fait rien ; il demande l'éditeur complet
// avec rendu (Tools/lancer_tests.ps1 -Editeur).
// ============================================================================================================

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT02cCapturesTempsFixe);
bool FHotPointT02cCapturesTempsFixe::Update()
{
	FApp::SetUseFixedTimeStep(true);
	FApp::SetFixedDeltaTime(HotPointT02c::PasDeTemps);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(60);
	}
	return true;
}

class FHotPointT02cCapturesCommande : public IAutomationLatentCommand
{
public:
	FHotPointT02cCapturesCommande(FAutomationTestBase* InTest, const FString& InDossier) : Test(InTest), Dossier(InDossier) {}

	virtual bool Update() override
	{
		UWorld* Monde = AutomationCommon::GetAnyGameWorld();
		if (!Monde)
		{
			if (FPlatformTime::Seconds() - DebutReel > 120.0)
			{
				Test->AddError(TEXT("Aucune partie lancée"));
				return true;
			}
			return false;
		}

		const double Maintenant = Monde->GetTimeSeconds();
		AHotPointControleurJoueur* Controleur = Cast<AHotPointControleurJoueur>(Monde->GetFirstPlayerController());
		AHotPointPersonnage* Perso = Controleur ? Cast<AHotPointPersonnage>(Controleur->GetPawn()) : nullptr;

		if (Etape == EEtape::Attente)
		{
			if (!Perso)
			{
				if (FPlatformTime::Seconds() - DebutReel > 120.0)
				{
					Test->AddError(TEXT("Le joueur n'est pas apparu à pied"));
					return true;
				}
				return false;
			}
			if (DebutEtape < 0.0)
			{
				DebutEtape = Maintenant;
			}
			if (Maintenant - DebutEtape >= 3.0)
			{
				Aller(EEtape::Viser, Maintenant);
			}
			return false;
		}

		const double Depuis = Maintenant - DebutEtape;
		if (Depuis > 40.0)
		{
			Test->AddError(FString::Printf(TEXT("Étape %d trop longue"), static_cast<int32>(Etape)));
			return true;
		}

		AHotPointVoiture* Voit = Voiture.Get();
		if (Etape != EEtape::Viser && Etape != EEtape::Fin && !IsValid(Voit))
		{
			Test->AddError(TEXT("La voiture a disparu"));
			return true;
		}

		switch (Etape)
		{
		case EEtape::Viser:
		{
			// la voiture posée la plus proche du point de départ, rendue libre ; le joueur se place à son côté, face à elle
			AHotPointVoiture* Proche = nullptr;
			double Meilleure = TNumericLimits<double>::Max();
			for (TActorIterator<AHotPointVoiture> It(Monde); It; ++It)
			{
				const double Distance = FVector::Dist(It->GetActorLocation(), Perso->GetActorLocation());
				if (Distance < Meilleure)
				{
					Meilleure = Distance;
					Proche = *It;
				}
			}
			if (!Test->TestNotNull(TEXT("Une voiture dans le quartier"), Proche))
			{
				return true;
			}
			Voiture = Proche;
			Proche->bGaree = false;

			FVector Place = Proche->GetActorLocation() + Proche->GetActorRightVector() * 260.0;
			FHitResult Sol;
			FCollisionQueryParams Requete(SCENE_QUERY_STAT(CapturesT02c), false, Proche);
			Requete.AddIgnoredActor(Perso);
			if (Monde->LineTraceSingleByChannel(Sol, Place + FVector(0.0, 0.0, 300.0), Place - FVector(0.0, 0.0, 600.0), ECC_Visibility, Requete))
			{
				Place.Z = Sol.ImpactPoint.Z + Perso->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3.0;
			}
			const FRotator Regard(0.0, (Proche->GetActorLocation() - Place).Rotation().Yaw, 0.0);
			Perso->SetActorLocationAndRotation(Place, Regard, false, nullptr, ETeleportType::TeleportPhysics);
			Perso->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			Controleur->SetControlRotation(Regard);
			Aller(EEtape::CaptureMonter, Maintenant);
			return false;
		}

		case EEtape::CaptureMonter:
			if (!bCaptureFaite && Depuis >= 1.0)
			{
				bCaptureFaite = true;
				Test->TestTrue(TEXT("Le message « E — Monter » s'affiche"), Perso->GetInfoCible().bDisponible && Perso->GetInfoCible().Message.ToString().Contains(TEXT("Monter")));
				Capturer(TEXT("capture1_a_pied_E_monter"), Perso->GetInfoCible().Message.ToString());
			}
			if (Depuis >= 1.6)
			{
				Perso->DebutInteraction();
				Perso->FinInteraction();
				Aller(EEtape::Monte, Maintenant);
			}
			return false;

		case EEtape::Monte:
			if (Depuis >= 0.5)
			{
				if (!Test->TestTrue(TEXT("Le joueur est monté dans la voiture"), Controleur->GetPawn() == Voit))
				{
					return true;
				}
				// la route la plus dégagée, devant ou derrière : on ne veut pas rouler dans la voiture garée d'à côté
				const FVector Depart = Voit->GetActorLocation() + FVector(0.0, 0.0, 60.0);
				FCollisionQueryParams Requete(SCENE_QUERY_STAT(CapturesT02cRoute), false, Voit);
				const FCollisionObjectQueryParams Objets(FCollisionObjectQueryParams::AllObjects);
				auto Libre = [&](const FVector& Direction)
				{
					FHitResult Touche;
					return Monde->SweepSingleByObjectType(Touche, Depart, Depart + Direction * 9000.0, FQuat::Identity, Objets, FCollisionShape::MakeSphere(90.f), Requete) ? static_cast<double>(Touche.Distance) : 9000.0;
				};
				const double Devant = Libre(Voit->GetActorForwardVector());
				const double Derriere = Libre(-Voit->GetActorForwardVector());
				HotPointT02c::Ecrire(FString::Printf(TEXT("route libre : %.0f cm devant, %.0f cm derrière"), Devant, Derriere));
				if (Derriere > Devant)
				{
					FRotator Demi = Voit->GetActorRotation();
					Demi.Yaw += 180.0;
					Voit->Teleporter(FTransform(Demi, Voit->GetActorLocation()), 0.f);
				}
				Aller(EEtape::Rouler, Maintenant);
			}
			return false;

		case EEtape::Rouler:
		{
			FHotPointEntreesVoiture E;
			E.Gaz = 1.f;
			Voit->DefinirEntrees(E);
			// la rue ne mesure que 27 m entre les voitures garées : 40 km/h suffisent pour sauter (seuil de sortie normale : 20)
			if (Voit->GetVitesseSolKmh() >= 40.f || Depuis > 8.0)
			{
				Aller(EEtape::CaptureVolant, Maintenant);
			}
			return false;
		}

		case EEtape::CaptureVolant:
		{
			FHotPointEntreesVoiture E;
			E.Gaz = 1.f;
			Voit->DefinirEntrees(E);
			if (!bCaptureFaite && Depuis >= 0.2)
			{
				bCaptureFaite = true;
				Capturer(TEXT("capture2_au_volant"), FString::Printf(TEXT("%.0f km/h"), Voit->GetVitesseSolKmh()));
			}
			if (Depuis >= 0.4)
			{
				Voit->EntreeDescendre();
				Aller(EEtape::Sauter, Maintenant);
			}
			return false;
		}

		case EEtape::Sauter:
			if (!bCaptureFaite && Depuis >= 0.3)
			{
				bCaptureFaite = true;
				Capturer(TEXT("capture3_apres_le_saut"), FString::Printf(TEXT("santé %.0f, voiture à %.0f km/h"), Perso->GetSante(), Voit->GetVitesseSolKmh()));
			}
			if (Depuis >= 1.2)
			{
				Aller(EEtape::Fin, Maintenant);
			}
			return false;

		case EEtape::Fin:
		default:
			return true;
		}
	}

private:
	enum class EEtape : uint8
	{
		Attente, Viser, CaptureMonter, Monte, Rouler, CaptureVolant, Sauter, Fin
	};

	void Aller(EEtape Suivante, double Maintenant)
	{
		Etape = Suivante;
		DebutEtape = Maintenant;
		bCaptureFaite = false;
	}

	void Capturer(const TCHAR* Nom, const FString& Info)
	{
		const FString Fichier = FPaths::Combine(Dossier, FString(Nom) + TEXT(".png"));
		FScreenshotRequest::RequestScreenshot(Fichier, true, false);
		HotPointT02c::Ecrire(FString::Printf(TEXT("capture demandée : %s (%s)"), *Fichier, *Info));
	}

	FAutomationTestBase* Test;
	FString Dossier;
	EEtape Etape = EEtape::Attente;
	double DebutEtape = -1.0;
	const double DebutReel = FPlatformTime::Seconds();
	bool bCaptureFaite = false;
	TWeakObjectPtr<AHotPointVoiture> Voiture;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02cCapturesTest, "HotPoint.T02c.Captures",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02cCapturesTest::RunTest(const FString& Parameters)
{
	const FString Dossier = FPlatformMisc::GetEnvironmentVariable(TEXT("HOTPOINT_CAPTURES"));
	if (Dossier.IsEmpty())
	{
		AddInfo(TEXT("HOTPOINT_CAPTURES n'est pas défini : pas de captures (test ignoré)"));
		return true;
	}
	if (!TestTrue(TEXT("Ouverture de la carte"), AutomationOpenMap(HotPointT02c::CarteQuartier)))
	{
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02cCapturesTempsFixe());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02cCapturesCommande(this, Dossier));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02cTempsLibre());
	return true;
}

#endif
