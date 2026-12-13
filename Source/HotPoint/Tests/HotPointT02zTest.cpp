// Essais automatiques de la tâche T02z : la voiture du jeu (AHotPointVoiture).
//   HotPoint.T02z.Plat.<cadence>   : sur un sol plat de 2 km créé par l'essai, à 30, 60 et 144 images par seconde (la physique
//                                    est toujours à 60 pas par seconde) : la voiture posée tient sur ses 4 roues ; le joueur
//                                    monte (E) : la caméra 20/20 se pose (5,25 m derrière l'arrière, 2,05 m au-dessus du sol) ;
//                                    0 à 100 km/h, vitesse maximale, tout droit ; freinage ; marche arrière ; virage ; frein à
//                                    main (conduite V2 : pas de remise sur roues automatique, la touche R ramène au départ) ;
//                                    nitro (plus vite que sans, le réservoir se vide), score de dérive, tableau de bord, son.
//   (HotPoint.T02z.Ville, sur l'ancienne ville L_Ville, est retiré le 06/12 avec elle.)
//   HotPoint.T02z.Piste            : sur la piste d'essai locale (RaceTrackComplex du pack, copiée hors Git ; sautée si elle n'est
//                                    pas là) : la voiture posée sur ses 4 roues, un soleil, le joueur monte, tout droit à fond
//                                    (elle roule, sans chute, le chrono part à la ligne), puis la touche R.
//   HotPoint.T02z.Reseau           : hôte + invité dans un seul programme (retard 50 ms par sens, 1 % de pertes,
//                                    L_Quartier_Proto) : l'invité monte et conduit, le serveur décide (seule sa copie calcule),
//                                    l'invité voit sa voiture où le serveur la met, sans téléportation ; sa nitro passe par le
//                                    serveur et il reçoit le tableau de bord du serveur.
//   HotPoint.T02z.Son              : le son calculé, hors du jeu (sans carte son) : la note suit le régime et les cylindres, silence
//                                    moteur coupé, pneus, vent, limiteur ; écrit des fichiers à écouter (Saved/Claude/T02z/son/).
// Conduite V2 (30/10, fiche T02z-conduite-V2, audit du QG) : la voiture roule avec le plugin DriftVehicleKit du pack (Plugins/), sa
// Thunderbolt T40 au départ, avec l'anti-dérapage du jeu d'origine ajouté au plugin (Data/VoitureDVK.csv) ; Plat, Ville et Reseau
// l'essaient avec les chiffres du banc d'essai du plugin lui-même (0 à 100 km/h en 4,35 s depuis les réglages arcade du 03/11, commit
// 0ff3d18 ; 4,80 s depuis la vague V1 du PluginPackage du 01/11 ; 6,07 s avant) ; Plat.60-PluginTelQuel sans l'anti-dérapage ; le tour
// de la ville est conduit par le pilote du plugin
// (UDVKAIDriverComponent). Mesures : Saved/Claude/T02z/.
// Depuis T02p (conduite neuve de poursuite au départ de la voiture) : Plat, Ville, Piste et Reseau choisissent eux-mêmes la conduite du
// pack (AHotPointVoiture::ForcerModePourEssai au début, rendu à la fin).
// T02s (fiche TASKS/T02s-plugin-package.md, décision 10) : les seuils de la conduite du pack suivent la physique V1 du plugin (0 à
// 100 km/h, vitesse après 12 s, rayon du virage à 60 km/h ; « ancien → nouveau » dans la fiche) ; la série de dérive du frein à main est
// encaissée avant la course suivante (une téléportation la perd sans points depuis T02s : LoseChain).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Editor.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/CollisionProfile.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "HotPoint.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Voiture/HotPointCameraVoiture.h"
#include "Vehicles/Voiture/HotPointSonVoiture.h"
#include "Vehicles/Voiture/HotPointTourEssai.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "DVKAIDriver.h"
#include "DVKDriftScoreComponent.h"
#include "DVKVehicleComponent.h"
#include "DVKVehicleDataAsset.h"
#include "Engine/DirectionalLight.h"
#include "Misc/PackageName.h"

namespace HotPointT02z
{
	static const TCHAR* const CarteQuartier = TEXT("/Game/Maps/L_Quartier_Proto");
	/** Durée la plus longue d'une étape d'essai [s de jeu] */
	constexpr double DureeMaxEtapeS = 40.0;

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02z %s"), *Texte);
	}

	static FString Dossier()
	{
		return FPaths::ProjectSavedDir() / TEXT("Claude/T02z");
	}

	/** Le temps de jeu fixe de l'essai (images par seconde), puis le temps libre */
	static void TempsFixe(double ImagesParSeconde)
	{
		FApp::SetUseFixedTimeStep(true);
		FApp::SetFixedDeltaTime(1.0 / ImagesParSeconde);
		if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
		{
			MaxFps->Set(0);
		}
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT02zTempsLibre);
bool FHotPointT02zTempsLibre::Update()
{
	FApp::SetUseFixedTimeStep(false);
	UHotPointTourEssai::ForcerPourEssai(false);
	AHotPointVoiture::ForcerModePourEssai(false);
	return true;
}

// ============================================================================================================
// Les essais dans une partie : un déroulé d'étapes (comme les essais de T02c)
// ============================================================================================================

/** Un essai en cours dans une partie (solo) */
struct FHotPointT02zEssai
{
	FAutomationTestBase* Test = nullptr;
	UWorld* Monde = nullptr;
	TWeakObjectPtr<APlayerController> Controleur;
	TWeakObjectPtr<AHotPointPersonnage> Perso;
	TWeakObjectPtr<AHotPointVoiture> Voiture;
	FString Nom;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	TMap<FString, double> Mesures;
	TArray<FString> Bilan;

	AHotPointVoiture* V() const { return Voiture.Get(); }
	AHotPointPersonnage* P() const { return Perso.Get(); }
	APlayerController* C() const { return Controleur.Get(); }

	double& M(const TCHAR* Cle) { return Mesures.FindOrAdd(Cle); }

	void Ecrire(const FString& Texte)
	{
		HotPointT02z::Ecrire(FString::Printf(TEXT("%s : %s"), *Nom, *Texte));
		Bilan.Add(Texte);
	}

	bool Verifier(bool bCondition, const FString& Message) const
	{
		Test->TestTrue(FString::Printf(TEXT("%s : %s"), *Nom, *Message), bCondition);
		return bCondition;
	}

	void Commander(float Gaz, float Frein, float Volant, bool bFreinMain)
	{
		FHotPointEntreesVoiture E;
		E.Gaz = Gaz;
		E.Frein = Frein;
		E.Volant = Volant;
		E.bFreinMain = bFreinMain;
		if (V())
		{
			V()->DefinirEntrees(E);
		}
	}

	/** La voiture dans son propre repère : la position d'un point du monde */
	FVector DansVoiture(const FVector& Point) const
	{
		return V() ? V()->GetActorTransform().InverseTransformPositionNoScale(Point) : FVector::ZeroVector;
	}
};

struct FHotPointT02zEtape
{
	FString Nom;
	TFunction<void(FHotPointT02zEssai&)> Debut;
	TFunction<bool(FHotPointT02zEssai&)> Boucle;
};

class FHotPointT02zCommande : public IAutomationLatentCommand
{
public:
	FHotPointT02zCommande(FAutomationTestBase* InTest, const FString& InNom, TFunction<bool(FHotPointT02zEssai&)> InPreparer,
		TFunction<void(TArray<FHotPointT02zEtape>&)> InConstruire)
		: Preparer(MoveTemp(InPreparer)), Construire(MoveTemp(InConstruire))
	{
		Essai.Test = InTest;
		Essai.Nom = InNom;
	}

	virtual bool Update() override
	{
		UWorld* Monde = AutomationCommon::GetAnyGameWorld();
		if (!Monde)
		{
			return Attendre(TEXT("aucune partie lancée"), 300.0);
		}
		Essai.Monde = Monde;
		Essai.Maintenant = Monde->GetTimeSeconds();
		if (!bPret)
		{
			// le joueur est apparu, à pied ; puis la préparation propre à l'essai (poser la voiture, attendre le tour…)
			APlayerController* Controleur = Monde->GetFirstPlayerController();
			AHotPointPersonnage* Perso = Controleur ? Cast<AHotPointPersonnage>(Controleur->GetPawn()) : nullptr;
			if (!Perso || ++ImagesAttente < 30)
			{
				return Attendre(TEXT("le joueur n'est pas apparu à pied"), 600.0);
			}
			Essai.Controleur = Controleur;
			Essai.Perso = Perso;
			if (!Preparer(Essai))
			{
				return Attendre(TEXT("la préparation de l'essai ne finit pas"), 900.0);
			}
			bPret = true;
			Construire(Etapes);
		}
		if (Index >= Etapes.Num())
		{
			Finir();
			return true;
		}
		FHotPointT02zEtape& Etape = Etapes[Index];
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
		if (Essai.Depuis > HotPointT02z::DureeMaxEtapeS && Etape.Nom != TEXT("tour"))
		{
			Essai.Test->AddError(FString::Printf(TEXT("%s : étape « %s » trop longue (> %.0f s)"), *Essai.Nom, *Etape.Nom, HotPointT02z::DureeMaxEtapeS));
			Finir();
			return true;
		}
		if (!Essai.V())
		{
			Essai.Test->AddError(FString::Printf(TEXT("%s : la voiture a disparu pendant l'étape « %s »"), *Essai.Nom, *Etape.Nom));
			Finir();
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
	bool Attendre(const TCHAR* Quoi, double Delai)
	{
		if (FPlatformTime::Seconds() - DebutReel > Delai)
		{
			Essai.Test->AddError(FString::Printf(TEXT("%s : %s (après %.0f s)"), *Essai.Nom, Quoi, Delai));
			return true;
		}
		return false;
	}

	void Finir()
	{
		const FString Dossier = HotPointT02z::Dossier();
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Dossier);
		FFileHelper::SaveStringArrayToFile(Essai.Bilan, *(Dossier / FString::Printf(TEXT("%s.txt"), *Essai.Nom.Replace(TEXT(" "), TEXT("_")))),
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		if (APlayerController* C = Essai.C())
		{
			C->UnPossess();
		}
	}

	FHotPointT02zEssai Essai;
	TFunction<bool(FHotPointT02zEssai&)> Preparer;
	TFunction<void(TArray<FHotPointT02zEtape>&)> Construire;
	TArray<FHotPointT02zEtape> Etapes;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPret = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

// ============================================================================================================
// 2. Sur un sol plat
// ============================================================================================================

namespace HotPointT02zPlat
{
	/** Le départ de la voiture [cm] : le sol fait 2 km de côté, centré sur l'origine ; la voiture roule vers +X */
	const FVector Depart(-90000.f, 0.f, 100.f);

	/** La nitro : deux courses pareilles, l'une sans, l'autre avec la nitro à partir de 185 km/h, pendant 3 s. La T40 est alors en 4e ;
	 *  jusqu'en 3e, ses roues arrière patinent déjà sans nitro et l'antipatinage ramène la force à ce qu'elle était (mesuré le 31/10 :
	 *  778 N·m avec nitro en 3e, ramenés à 520 en 0,5 s) */
	constexpr float NitroDesKmh = 185.f;
	constexpr double NitroDureeS = 3.0;

	/** La vitesse visée tenue à l'accélérateur seul (virage) */
	static float GazPour(const AHotPointVoiture* V, float Kmh)
	{
		return V && V->GetVitesseKmh() < Kmh ? 1.f : 0.f;
	}

	/** Pour comprendre une accélération : rapport, régime, couple, antipatinage, glissement et température des roues arrière */
	static FString EtatMoteur(const AHotPointVoiture* V)
	{
		// le plugin n'a d'état que si sa conduite est en service (T02p : conduite neuve au départ, ces essais choisissent le pack)
		const UDVKVehicleComponent* C = V->FindComponentByClass<UDVKVehicleComponent>();
		if (!C || V->GetModeConduite() != EHotPointModeConduite::Pack)
		{
			return FString::Printf(TEXT("%.0f km/h (conduite du pack pas en service)"), V->GetVitesseKmh());
		}
		const FDVKTelemetry& T = C->GetTelemetry();
		const FDVKWheelState G = C->GetWheelState(2);
		const FDVKWheelState D = C->GetWheelState(3);
		return FString::Printf(TEXT("%.0f km/h, rapport %d, %.0f tr/min, couple %.0f N·m, antipatinage %s, glissement arrière %.2f / %.2f, pneus arrière %.0f / %.0f °C"),
			V->GetVitesseKmh(), T.Gear, T.EngineRpm, T.EngineTorqueNm, T.bTractionControlActive ? TEXT("OUI") : TEXT("non"), G.SlipRatio, D.SlipRatio,
			G.TemperatureC, D.TemperatureC);
	}

	/** Une ligne d'état toutes les 0,5 s (Cle : le prochain instant) */
	static void Tracer(FHotPointT02zEssai& E, const TCHAR* Cle, const TCHAR* Quoi)
	{
		if (E.Depuis >= E.M(Cle))
		{
			E.M(Cle) = E.Depuis + 0.5;
			HotPointT02z::Ecrire(FString::Printf(TEXT("%s : %s : %.1f s : %s"), *E.Nom, Quoi, E.Depuis, *EtatMoteur(E.V())));
		}
	}

	/** Une course de la nitro : ramenée au départ comme neuve (pneus à 85 °C : les dérapages des étapes d'avant les ont chauffés à
	 *  150 °C), accélérateur à fond jusqu'à NitroDesKmh, puis NitroDureeS secondes avec ou sans nitro ; vrai à la fin (la vitesse
	 *  finale dans E.M(Cle)) */
	static bool CourseNitro(FHotPointT02zEssai& E, bool bNitro, const TCHAR* Cle)
	{
		AHotPointVoiture* V = E.V();
		if (E.M(TEXT("phase")) < 1.0)
		{
			// arrêtée sur place, quelle que soit sa vitesse (sans anti-dérapage, le frein à main la laisse en marche arrière)
			V->Teleporter(FTransform(FRotator::ZeroRotator, Depart), 0.f);
			if (UDVKVehicleComponent* Conduite = V->FindComponentByClass<UDVKVehicleComponent>())
			{
				Conduite->SetTireTemperatureC(85.f);
				Conduite->SetGear(1);
			}
			E.Commander(0.f, 0.f, 0.f, true);
			E.M(TEXT("phase")) = 1.0;
			E.M(TEXT("t0")) = E.Depuis;
			return false;
		}
		if (E.M(TEXT("phase")) < 2.0)
		{
			if (E.Depuis - E.M(TEXT("t0")) < 2.0)
			{
				return false;
			}
			E.M(TEXT("phase")) = 2.0;
		}
		const float Kmh = V->GetVitesseKmh();
		if (E.M(TEXT("phase")) < 3.0 && Kmh >= NitroDesKmh)
		{
			E.M(TEXT("phase")) = 3.0;
			E.M(TEXT("t0")) = E.Depuis;
			E.M(TEXT("nitro0")) = V->GetTableau().Nitro;
		}
		const bool bLancee = E.M(TEXT("phase")) >= 3.0;
		FHotPointEntreesVoiture Touches;
		Touches.Gaz = 1.f;
		Touches.bNitro = bNitro && bLancee;
		V->DefinirEntrees(Touches);
		if (!bLancee)
		{
			return false;
		}
		Tracer(E, TEXT("trace"), bNitro ? TEXT("avec nitro") : TEXT("sans nitro"));
		if (E.Depuis - E.M(TEXT("t0")) < NitroDureeS)
		{
			return false;
		}
		E.M(Cle) = Kmh;
		return true;
	}

	static void Construire(TArray<FHotPointT02zEtape>& Etapes)
	{
		Etapes.Add({ TEXT("posée"), nullptr, [](FHotPointT02zEssai& E)
		{
			if (E.Depuis < 2.0)
			{
				return false;
			}
			const FVector Ici = E.V()->GetActorLocation();
			const FRotator Assiette = E.V()->GetActorRotation();
			E.Ecrire(FString::Printf(TEXT("posée : centre de la boîte à %.1f cm du sol, %d roues au sol, assiette %.2f / %.2f °, %.2f km/h"), Ici.Z,
				E.V()->GetRouesAuSol(), Assiette.Pitch, Assiette.Roll, E.V()->GetVitesseSolKmh()));
			E.Verifier(E.V()->GetRouesAuSol() == 4, TEXT("posée : les 4 roues au sol"));
			const double Hauteur = -E.V()->GetSolSousCentreLocal().Z;
			E.Verifier(FMath::Abs(Ici.Z - Hauteur) < 6.0, FString::Printf(TEXT("posée : la caisse à sa hauteur (%.1f cm, %.1f voulus)"), Ici.Z, Hauteur));
			E.Verifier(FMath::Abs(Assiette.Pitch) < 1.0 && FMath::Abs(Assiette.Roll) < 1.0, TEXT("posée : à plat"));
			E.Verifier(E.V()->GetVitesseSolKmh() < 0.5f, TEXT("posée : immobile"));
			E.Verifier(E.V()->GetController() == nullptr, TEXT("posée : personne ne la prend en main"));
			return true;
		} });

		Etapes.Add({ TEXT("monter"),
			[](FHotPointT02zEssai& E)
			{
				E.P()->SetActorLocation(E.V()->GetActorLocation() - E.V()->GetActorRightVector() * 300.f + FVector(0.f, 0.f, 20.f));
				E.Verifier(E.P()->MonterDans(E.V()), TEXT("monter : le joueur monte (E)"));
			},
			[](FHotPointT02zEssai& E)
			{
				if (E.Depuis < 1.0)
				{
					return false;
				}
				E.Verifier(E.C()->GetPawn() == E.V() && E.V()->GetConducteur() == E.P(), TEXT("monter : le joueur conduit"));
				// la caméra 20/20 : 5,25 m derrière l'arrière, 2,05 m au-dessus du sol sous la voiture, 72° à l'arrêt
				const UHotPointCameraVoiture* Camera = E.C()->PlayerCameraManager ? Cast<UHotPointCameraVoiture>(
					E.C()->PlayerCameraManager->FindCameraModifierByClass(UHotPointCameraVoiture::StaticClass())) : nullptr;
				const FMinimalViewInfo& Vue = E.C()->PlayerCameraManager->GetCameraCacheView();
				const FVector Local = E.DansVoiture(Vue.Location);
				const float Recul = static_cast<float>(-Local.X - E.V()->GetDemiLongueurCm());
				const float Hauteur = static_cast<float>(Local.Z - E.V()->GetSolSousCentreLocal().Z);
				E.Ecrire(FString::Printf(TEXT("caméra : %.0f cm derrière l'arrière, %.0f cm au-dessus du sol, %.0f cm de côté, regard %.1f °, champ %.1f °"),
					Recul, Hauteur, Local.Y, Vue.Rotation.Pitch, Vue.FOV));
				E.Verifier(Camera && Camera->EstEnService(), TEXT("caméra : la caméra de la voiture est en service"));
				E.Verifier(FMath::Abs(Recul - 525.f) < 15.f && FMath::Abs(Hauteur - 205.f) < 15.f && FMath::Abs(Local.Y) < 15.f,
					TEXT("caméra : la place notée 20/20 (5,25 m derrière, 2,05 m de haut)"));
				E.Verifier(FMath::Abs(Vue.FOV - HotPointCameraVoitureCalcul::ChampArretDeg) < 1.f && FMath::Abs(Vue.Rotation.Pitch + HotPointCameraVoitureCalcul::PlongeeDeg) < 1.f,
					TEXT("caméra : champ de vision 72° et regard 4° vers le bas à l'arrêt"));
				return true;
			} });

		Etapes.Add({ TEXT("accélération"),
			[](FHotPointT02zEssai& E) { E.Commander(1.f, 0.f, 0.f, false); E.M(TEXT("cent")) = -1.0; E.M(TEXT("y0")) = E.V()->GetActorLocation().Y; E.M(TEXT("cap0")) = E.V()->GetActorRotation().Yaw; },
			[](FHotPointT02zEssai& E)
			{
				const float Kmh = E.V()->GetVitesseKmh();
				if (E.M(TEXT("cent")) < 0.0 && Kmh >= 100.f)
				{
					E.M(TEXT("cent")) = E.Depuis;
				}
				E.M(TEXT("penche")) = FMath::Max(E.M(TEXT("penche")), static_cast<double>(FMath::Abs(E.V()->GetPencheDeg().Y)));
				if (E.Depuis < 12.0)
				{
					return false;
				}
				const double Ecart = E.V()->GetActorLocation().Y - E.M(TEXT("y0"));
				const double Cap = FMath::FindDeltaAngleDegrees(E.M(TEXT("cap0")), E.V()->GetActorRotation().Yaw);
				E.Ecrire(FString::Printf(TEXT("accélération : 0 à 100 km/h en %.2f s (banc, T40 arcade du 03/11 : 4,35 s ; 4,80 s depuis T02s, 6,07 s avant ; fiche du créateur : 3,0 s) ; %.0f km/h après 12 s ; écart %.1f cm, cap %.2f ° ; caisse cabrée au plus %.1f °"),
					E.M(TEXT("cent")), Kmh, Ecart, Cap, E.M(TEXT("penche"))));
				// réglages arcade du 03/11 (commit 0ff3d18 : la T40 prend ceux de la Violane Toccata dans Plugins/DriftVehicleKit/DVK_CarPresets.csv) :
				// banc du plugin dans une copie du jeu 4,35 s, ici 4,22 s (-3 %, comme 4,65 s contre 4,80 avant) ; la borne haute à 4,55 s
				// sépare ces réglages des anciens (4,65 s ici avec la vague V1 de T02s, décision 10 ; 6,07 s avant)
				// 03/12 : la voiture de départ est la Kestrane Verdict (car_039) depuis le 12/11 (Data/VoitureDVK.csv, voiture_depart ; conduite
				// notée 20/20 avec elle) : 3,18 à 3,21 s mesurés aux trois cadences et sans anti-dérapage ; même marge qu'avant (± 8 %)
				E.Verifier(E.M(TEXT("cent")) > 2.95 && E.M(TEXT("cent")) < 3.45, FString::Printf(TEXT("0 à 100 km/h en %.2f s : voiture de départ (Verdict : 3,2 s, entre 2,95 et 3,45 s)"), E.M(TEXT("cent"))));
				// 234 km/h mesurés après 12 s avec les réglages arcade (211 avec la vague V1 de T02s, seuil 195) ; même marge (× 0,92)
				E.Verifier(Kmh > 215.f, FString::Printf(TEXT("rapide : %.0f km/h après 12 s (plus de 215)"), Kmh));
				E.Verifier(FMath::Abs(Ecart) < 100.0 && FMath::Abs(Cap) < 2.0, TEXT("accélération : tout droit"));
				E.Verifier(E.M(TEXT("penche")) < 5.0, TEXT("accélération : la caisse reste à plat (moins de 5°)"));
				return true;
			} });

		Etapes.Add({ TEXT("freinage"),
			[](FHotPointT02zEssai& E) { E.Commander(0.f, 1.f, 0.f, false); E.M(TEXT("v0")) = E.V()->GetVitesseKmh() / 3.6; E.M(TEXT("x0")) = E.V()->GetActorLocation().X; E.M(TEXT("cap0")) = E.V()->GetActorRotation().Yaw; },
			[](FHotPointT02zEssai& E)
			{
				if (E.V()->GetVitesseKmh() > 0.5f && E.Depuis < 15.0)
				{
					return false;
				}
				const double Distance = (E.V()->GetActorLocation().X - E.M(TEXT("x0"))) / 100.0;
				// au moins 0,9 g en moyenne (les freins de la T40 seuls donnent 1,4 g)
				const double Theorie = FMath::Square(E.M(TEXT("v0"))) / (2.0 * 0.9 * 9.81);
				const double Cap = FMath::FindDeltaAngleDegrees(E.M(TEXT("cap0")), E.V()->GetActorRotation().Yaw);
				E.Ecrire(FString::Printf(TEXT("freinage : de %.0f km/h à l'arrêt en %.1f m (0,9 g : %.1f m), %.1f s, cap %.2f °"), E.M(TEXT("v0")) * 3.6, Distance, Theorie, E.Depuis, Cap));
				E.Verifier(Distance > 10.0 && Distance < Theorie, TEXT("freinage : au moins 0,9 g en moyenne"));
				E.Verifier(FMath::Abs(Cap) < 3.0, TEXT("freinage : tout droit"));
				return true;
			} });

		Etapes.Add({ TEXT("marche arrière"),
			[](FHotPointT02zEssai& E) { E.Commander(0.f, 1.f, 0.f, false); },
			[](FHotPointT02zEssai& E)
			{
				if (E.Depuis < 7.0)
				{
					return false;
				}
				const float Kmh = E.V()->GetVitesseKmh();
				E.Ecrire(FString::Printf(TEXT("marche arrière : %.1f km/h après 7 s"), Kmh));
				E.Verifier(Kmh < -10.f, TEXT("marche arrière : le frein recule à l'arrêt"));
				E.Commander(1.f, 0.f, 0.f, false);
				return true;
			} });

		Etapes.Add({ TEXT("arrêt"), nullptr, [](FHotPointT02zEssai& E)
		{
			if (E.V()->GetVitesseKmh() < -0.5f)
			{
				return false;
			}
			E.Commander(0.f, 0.f, 0.f, false);
			if (E.M(TEXT("arret")) <= 0.0)
			{
				E.M(TEXT("arret")) = E.Depuis;
			}
			if (E.Depuis - E.M(TEXT("arret")) < 1.5)
			{
				return false;
			}
			// la T40 n'a pas de frein pour se tenir : sans pédale, elle roule au pas sur sa lancée (frein moteur seulement)
			E.Ecrire(FString::Printf(TEXT("arrêt : %.2f km/h après 1,5 s sans pédale"), E.V()->GetVitesseSolKmh()));
			E.Verifier(E.V()->GetVitesseSolKmh() < 5.f, TEXT("arrêt : sans pédale, elle ne part pas toute seule"));
			return true;
		} });

		Etapes.Add({ TEXT("virage"),
			[](FHotPointT02zEssai& E) { E.M(TEXT("glisse")) = 0.0; E.M(TEXT("roulis")) = 0.0; E.M(TEXT("roues")) = 4.0; E.M(TEXT("penche")) = 0.0; },
			[](FHotPointT02zEssai& E)
			{
				// à 60 km/h, puis volant à fond à droite pendant 4 s
				const bool bVirage = E.M(TEXT("debut")) > 0.0;
				if (!bVirage)
				{
					E.Commander(1.f, 0.f, 0.f, false);
					if (E.V()->GetVitesseKmh() >= 60.f)
					{
						E.M(TEXT("debut")) = E.Depuis;
					}
					return false;
				}
				const double T = E.Depuis - E.M(TEXT("debut"));
				E.Commander(HotPointT02zPlat::GazPour(E.V(), 60.f), 0.f, 1.f, false);
				if (T > 1.0)
				{
					E.M(TEXT("glisse")) = FMath::Max(E.M(TEXT("glisse")), static_cast<double>(FMath::Abs(E.V()->GetGlisseDeg())));
					E.M(TEXT("roulis")) = FMath::Max(E.M(TEXT("roulis")), static_cast<double>(FMath::Abs(E.V()->GetActorRotation().Roll)));
					E.M(TEXT("roues")) = FMath::Min(E.M(TEXT("roues")), static_cast<double>(E.V()->GetRouesAuSol()));
					E.M(TEXT("penche")) = FMath::Max(E.M(TEXT("penche")), static_cast<double>(FMath::Abs(E.V()->GetPencheDeg().X)));
				}
				if (T < 2.0)
				{
					E.M(TEXT("cap")) = E.V()->GetActorRotation().Yaw;
					return false;
				}
				if (T < 4.0)
				{
					return false;
				}
				const double RotationDegS = FMath::FindDeltaAngleDegrees(E.M(TEXT("cap")), E.V()->GetActorRotation().Yaw) / 2.0;
				const double RayonM = E.V()->GetVitesseSolKmh() / 3.6 / FMath::Max(FMath::DegreesToRadians(FMath::Abs(RotationDegS)), 0.01);
				E.Ecrire(FString::Printf(TEXT("virage à 60 km/h, volant à fond : %.0f °/s, rayon %.1f m, glissement au plus %.1f °, roulis de la caisse physique au plus %.1f °, caisse penchée à l'écran %.1f °, roues au sol au moins %.0f"),
					RotationDegS, RayonM, E.M(TEXT("glisse")), E.M(TEXT("roulis")), E.M(TEXT("penche")), E.M(TEXT("roues"))));
				E.Verifier(RotationDegS > 20.0, TEXT("virage : la voiture tourne vers la droite"));
				// T02s, décision 10 : 23,3 à 24,1 m mesurés avec la vague V1 (avant : 35,5 m, seuil 40 m) ; même marge
				E.Verifier(RayonM < 27.0, TEXT("virage : rayon de moins de 27 m à 60 km/h (plus de 1 g ; banc du plugin V1 : 1,28 g au plus)"));
				E.Verifier(E.M(TEXT("glisse")) < 15.0, TEXT("virage : elle tient sa trajectoire (glissement sous 15°)"));
				E.Verifier(E.M(TEXT("roulis")) < 8.0 && E.M(TEXT("roues")) >= 3.0, TEXT("virage : la voiture reste sur ses roues"));
				// 03/12 : la Verdict (car_039, voiture de départ depuis le 12/11) penche de 0,2° à 60 km/h aux trois cadences (la T40 : plus de
				// 0,5°) ; l'essai vérifie que les ressorts agissent (la caisse n'est pas figée), pas l'angle d'une voiture
				E.Verifier(E.M(TEXT("penche")) > 0.1, TEXT("virage : la caisse penche (ressorts ; Verdict : 0,2°)"));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		Etapes.Add({ TEXT("virage rapide"),
			[](FHotPointT02zEssai& E) { E.M(TEXT("debut")) = -1.0; E.M(TEXT("glisse")) = 0.0; E.M(TEXT("esc")) = 0.0; E.M(TEXT("roues")) = 4.0; },
			[](FHotPointT02zEssai& E)
			{
				// tout droit jusqu'à 120 km/h, puis volant à fond à droite et accélérateur à fond pendant 3 s (ce qu'on fait au clavier)
				if (E.M(TEXT("debut")) < 0.0)
				{
					E.Commander(1.f, 0.f, 0.f, false);
					if (E.V()->GetVitesseKmh() >= 120.f)
					{
						E.M(TEXT("debut")) = E.Depuis;
						E.M(TEXT("cap")) = E.V()->GetActorRotation().Yaw;
					}
					return false;
				}
				const double T = E.Depuis - E.M(TEXT("debut"));
				E.Commander(1.f, 0.f, 1.f, false);
				E.M(TEXT("glisse")) = FMath::Max(E.M(TEXT("glisse")), static_cast<double>(FMath::Abs(E.V()->GetGlisseDeg())));
				E.M(TEXT("esc")) = FMath::Max(E.M(TEXT("esc")), static_cast<double>(E.V()->GetEsc()));
				E.M(TEXT("roues")) = FMath::Min(E.M(TEXT("roues")), static_cast<double>(E.V()->GetRouesAuSol()));
				if (T < 3.0)
				{
					return false;
				}
				const double Tourne = FMath::FindDeltaAngleDegrees(E.M(TEXT("cap")), E.V()->GetActorRotation().Yaw);
				E.Ecrire(FString::Printf(TEXT("virage à 120 km/h, volant et accélérateur à fond 3 s : %.0f km/h à la fin, la voiture a tourné de %.0f °, glissement au plus %.0f °, anti-dérapage au plus %.0f %%, roues au sol au moins %.0f"),
					E.V()->GetVitesseKmh(), Tourne, E.M(TEXT("glisse")), 100.0 * E.M(TEXT("esc")), E.M(TEXT("roues"))));
				E.Verifier(Tourne > 45.0, TEXT("virage rapide : la voiture tourne"));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		Etapes.Add({ TEXT("frein à main"),
			[](FHotPointT02zEssai& E) { E.M(TEXT("debut")) = -1.0; E.M(TEXT("glisse")) = 0.0; E.M(TEXT("roues")) = 4.0; E.M(TEXT("fin_main")) = 0.0; },
			[](FHotPointT02zEssai& E)
			{
				// tout droit jusqu'à 90 km/h, frein à main et volant à fond 1 s, puis relâché
				if (E.M(TEXT("debut")) < 0.0)
				{
					E.Commander(1.f, 0.f, 0.f, false);
					if (E.V()->GetVitesseKmh() >= 90.f)
					{
						E.M(TEXT("debut")) = E.Depuis;
						E.M(TEXT("cap")) = E.V()->GetActorRotation().Yaw;
					}
					return false;
				}
				const double T = E.Depuis - E.M(TEXT("debut"));
				E.M(TEXT("roues")) = FMath::Min(E.M(TEXT("roues")), static_cast<double>(E.V()->GetRouesAuSol()));
				if (T < 1.0)
				{
					E.Commander(0.f, 0.f, 1.f, true);
					E.M(TEXT("glisse")) = FMath::Max(E.M(TEXT("glisse")), static_cast<double>(FMath::Abs(E.V()->GetGlisseDeg())));
					return false;
				}
				E.Commander(0.3f, 0.f, 0.f, false);
				if (T < 3.5)
				{
					return false;
				}
				if (E.M(TEXT("fin_main")) <= 0.0)
				{
					E.M(TEXT("fin_main")) = 1.0;
					E.M(TEXT("tourne")) = FMath::FindDeltaAngleDegrees(E.M(TEXT("cap")), E.V()->GetActorRotation().Yaw);
					E.M(TEXT("glisse_fin")) = E.V()->GetGlisseDeg();
					E.M(TEXT("kmh_fin")) = E.V()->GetVitesseKmh();
				}
				// T02s : la série de dérive du frein à main encore en cours est encaissée par le plugin (fin de la glisse puis TimeToEndDrift)
				// avant que la course suivante ne téléporte la voiture (une téléportation la perd sans points : LoseChain, choix 12 de la
				// fiche T02s) ; freinage tout droit, 4 s au plus
				const UDVKDriftScoreComponent* Score = E.V()->FindComponentByClass<UDVKDriftScoreComponent>();
				if (Score && Score->IsDrifting() && T < 7.5)
				{
					E.Commander(0.f, 1.f, 0.f, false);
					return false;
				}
				const double Tourne = E.M(TEXT("tourne"));
				E.Ecrire(FString::Printf(TEXT("frein à main à 90 km/h : glissement au plus %.0f ° ; 2,5 s après le relâchement : %.1f ° à %.0f km/h, la voiture a tourné de %.0f °, roues au sol au moins %.0f ; série de dérive encaissée %.1f s après"),
					E.M(TEXT("glisse")), E.M(TEXT("glisse_fin")), E.M(TEXT("kmh_fin")), Tourne, E.M(TEXT("roues")), T - 3.5));
				E.Verifier(E.M(TEXT("glisse")) > 12.0, TEXT("frein à main : la voiture glisse (plus de 12°, seuil de glisse du plugin)"));
				E.Verifier(E.V()->GetActorUpVector().Z > 0.95 && E.M(TEXT("roues")) >= 2.0, TEXT("frein à main : elle reste sur ses roues"));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		Etapes.Add({ TEXT("sans nitro"),
			[](FHotPointT02zEssai& E) { E.M(TEXT("phase")) = 0.0; E.M(TEXT("trace")) = 0.0; },
			[](FHotPointT02zEssai& E) { return HotPointT02zPlat::CourseNitro(E, false, TEXT("v_sans")); } });

		Etapes.Add({ TEXT("nitro"),
			[](FHotPointT02zEssai& E) { E.M(TEXT("phase")) = 0.0; E.M(TEXT("trace")) = 0.0; },
			[](FHotPointT02zEssai& E)
			{
				// la même course, avec la nitro (Maj) à partir de 185 km/h : plus vite
				if (!HotPointT02zPlat::CourseNitro(E, true, TEXT("v_avec")))
				{
					return false;
				}
				AHotPointVoiture* V = E.V();
				const double NitroFin = V->GetTableau().Nitro;
				E.Ecrire(FString::Printf(TEXT("nitro (Maj) dès 185 km/h, 3 s : %.1f km/h (sans nitro : %.1f km/h) ; réservoir %.0f %% au départ, %.0f %% après 3 s"),
					E.M(TEXT("v_avec")), E.M(TEXT("v_sans")), E.M(TEXT("nitro0")), NitroFin));
				E.Verifier(E.M(TEXT("v_avec")) > E.M(TEXT("v_sans")) + 4.0, TEXT("nitro : plus vite que sans (plus de 4 km/h en 3 s, en 4e)"));
				E.Verifier(E.M(TEXT("nitro0")) > 90.0 && NitroFin < 70.0, TEXT("nitro : le réservoir plein au départ se vide"));

				// le score de dérive du plugin : les glissades des virages et du frein à main ont rapporté des points
				const FHotPointTableauVoiture& Tableau = V->GetTableau();
				E.Ecrire(FString::Printf(TEXT("score de dérive (plugin) : %d points encaissés"), Tableau.DeriveTotale));
				E.Verifier(Tableau.DeriveTotale > 0, TEXT("score de dérive : les glissades rapportent des points"));

				// le tableau de bord du conducteur
				const FString Texte = V->TexteTableauBord();
				E.Ecrire(FString::Printf(TEXT("tableau de bord : « %s » ; à l'écran : %s"), *Texte.Replace(TEXT("\n"), TEXT(" / ")), V->TableauBordAffiche() ? TEXT("oui") : TEXT("non")));
				E.Verifier(Texte.Contains(TEXT("km/h")) && Texte.Contains(TEXT("NITRO")) && Tableau.Regime > 1000, TEXT("tableau de bord : vitesse, rapport, régime et nitro"));
				if (FApp::CanEverRender())
				{
					E.Verifier(V->TableauBordAffiche(), TEXT("tableau de bord : affiché pour le conducteur"));
				}

				// le son calculé (il tourne aussi sans écran, 31/10 ; une machine sans aucun son ne fait que le dire)
				const UHotPointSonVoiture* Son = V->GetSon();
				const int64 Echantillons = Son ? Son->GetEchantillons() : 0;
				const float Niveau = Son ? Son->GetNiveau() : 0.f;
				E.Ecrire(FString::Printf(TEXT("son calculé : %lld échantillons, niveau %.3f"), Echantillons, Niveau));
				if (Echantillons > 0 || FApp::CanEverRender())
				{
					E.Verifier(Echantillons > 0 && Niveau > 0.01f && Niveau < 0.95f, TEXT("son : le moteur s'entend (ni silence, ni saturation)"));
				}
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });
	}

	/** Le sol plat de 2 km, un départ de joueur, le mode de jeu du prototype (le joueur apparaît à pied) */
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
		Monde->SpawnActor<APlayerStart>(Depart + FVector(0.f, -800.f, 20.f), FRotator::ZeroRotator);
		return true;
	}
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FHotPointT02zPlatTest, "HotPoint.T02z.Plat", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
void FHotPointT02zPlatTest::GetTests(TArray<FString>& OutBeautifiedNames, TArray<FString>& OutTestCommands) const
{
	// « PluginTelQuel » : l'anti-dérapage du jeu d'origine coupé (AHotPointVoiture::DefinirAntiDerapage, touche F6 du tour d'essai)
	for (const TCHAR* Cadence : { TEXT("30"), TEXT("60"), TEXT("144"), TEXT("60-PluginTelQuel") })
	{
		OutBeautifiedNames.Add(Cadence);
		OutTestCommands.Add(Cadence);
	}
}

bool FHotPointT02zPlatTest::RunTest(const FString& Parameters)
{
	// la conduite du pack (T02p : la conduite neuve est celle du départ) ; rendue par FHotPointT02zTempsLibre
	AHotPointVoiture::ForcerModePourEssai(true);
	if (!HotPointT02zPlat::CreerMonde(this))
	{
		AHotPointVoiture::ForcerModePourEssai(false);
		return false;
	}
	HotPointT02z::TempsFixe(FCString::Atoi(*Parameters));
	const bool bTelQuel = Parameters.Contains(TEXT("PluginTelQuel"));
	auto Preparer = [bTelQuel](FHotPointT02zEssai& E)
	{
		if (!E.V())
		{
			FActorSpawnParameters Param;
			Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			E.Voiture = E.Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FRotator::ZeroRotator, HotPointT02zPlat::Depart), Param);
			if (E.V())
			{
				E.V()->bGaree = false;
				if (bTelQuel)
				{
					E.V()->DefinirAntiDerapage(false);
				}
			}
		}
		return E.V() != nullptr;
	};
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02zCommande(this, FString::Printf(TEXT("plat %s images par seconde"), *Parameters), Preparer, &HotPointT02zPlat::Construire));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02zTempsLibre());
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointT02zRemettreMode, TWeakObjectPtr<AWorldSettings>, Reglages, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointT02zRemettreMode::Update()
{
	if (AWorldSettings* R = Reglages.Get())
	{
		R->DefaultGameMode = ModeAvant;
	}
	// la conduite de départ normale revient (forcée au pack au début de l'essai)
	AHotPointVoiture::ForcerModePourEssai(false);
	return true;
}

/** Ouvre la carte dans l'éditeur et y met le mode de jeu du prototype pendant l'essai (remis après) */
static AWorldSettings* HotPointT02zOuvrir(FAutomationTestBase* Test, const TCHAR* Carte, TSubclassOf<AGameModeBase>& ModeAvant)
{
	if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de %s dans l'éditeur"), Carte), FEditorFileUtils::LoadMap(Carte, false, false)))
	{
		return nullptr;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* Reglages = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!Test->TestNotNull(TEXT("Réglages de la carte ouverte"), Reglages))
	{
		return nullptr;
	}
	ModeAvant = Reglages->DefaultGameMode;
	Reglages->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
	return Reglages;
}

// ============================================================================================================
// 3 bis. La piste d'essai locale (RaceTrackComplex du pack, copiée hors Git : l'essai est sauté si elle n'est pas là)
// ============================================================================================================

namespace HotPointT02zPiste
{
	static const TCHAR* const Carte = TEXT("/Game/Maps/RaceTrackComplex/RaceTrackComplex_Master");
	/** Tout droit, accélérateur à fond, depuis l'arrêt [s] (la route est droite sur 89 m devant la voiture) */
	constexpr double DureeLigneS = 4.5;

	static void Construire(TArray<FHotPointT02zEtape>& Etapes)
	{
		Etapes.Add({ TEXT("posée"),
			[](FHotPointT02zEssai& E) {},
			[](FHotPointT02zEssai& E)
			{
				if (E.Depuis < 2.0)
				{
					return false;
				}
				const UHotPointTourEssai* Tour = E.Monde->GetSubsystem<UHotPointTourEssai>();
				const double RouteCm = Tour && Tour->GetParcours() ? Tour->GetParcours()->Portes[0].ZM * 100.0 : 0.0;
				const bool bSoleil = TActorIterator<ADirectionalLight>(E.Monde) ? true : false;
				E.Ecrire(FString::Printf(TEXT("posée sur la piste : %d roues au sol, centre de la boîte %.0f cm au-dessus de la route de la ligne, %.2f km/h ; soleil : %s"),
					E.V()->GetRouesAuSol(), E.V()->GetActorLocation().Z - RouteCm, E.V()->GetVitesseSolKmh(), bSoleil ? TEXT("oui") : TEXT("non")));
				E.Verifier(E.V()->GetRouesAuSol() == 4, TEXT("posée sur la piste : les 4 roues au sol"));
				E.Verifier(E.V()->GetVitesseSolKmh() < 1.f, TEXT("posée : immobile"));
				E.Verifier(bSoleil, TEXT("un soleil éclaire la piste"));
				// le personnage du joueur, posé à côté : debout sur la route (pas tombé à travers)
				if (E.P())
				{
					const FVector Pieds = E.P()->GetActorLocation();
					FHitResult Sol;
					const bool bSol = E.Monde->LineTraceSingleByChannel(Sol, Pieds + FVector(0.0, 0.0, 300.0), Pieds - FVector(0.0, 0.0, 3000.0), ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(HotPointT02zPiste), false, E.P()));
					const double Dessus = bSol ? Pieds.Z - Sol.ImpactPoint.Z : -1.0e6;
					E.Ecrire(FString::Printf(TEXT("personnage en %s ; route sous lui : %s, centre %.0f cm au-dessus"), *Pieds.ToCompactString(), bSol ? TEXT("oui") : TEXT("non"), Dessus));
					E.Verifier(bSol && Dessus > 0.0 && Dessus < 200.0, TEXT("le personnage est debout sur la route"));
				}
				return true;
			} });

		Etapes.Add({ TEXT("monter"),
			[](FHotPointT02zEssai& E) { E.Verifier(E.P()->MonterDans(E.V()), TEXT("le joueur monte dans la voiture du départ")); },
			[](FHotPointT02zEssai& E) { return E.Depuis > 1.0; } });

		Etapes.Add({ TEXT("ligne droite"),
			[](FHotPointT02zEssai& E)
			{
				E.M(TEXT("x0")) = E.V()->GetActorLocation().X;
				E.M(TEXT("y0")) = E.V()->GetActorLocation().Y;
				E.M(TEXT("z0")) = E.V()->GetActorLocation().Z;
				E.M(TEXT("roues")) = 4.0;
				E.M(TEXT("chute")) = 0.0;
				E.Commander(1.f, 0.f, 0.f, false);
			},
			[](FHotPointT02zEssai& E)
			{
				E.Commander(1.f, 0.f, 0.f, false);
				E.M(TEXT("roues")) = FMath::Min(E.M(TEXT("roues")), static_cast<double>(E.V()->GetRouesAuSol()));
				E.M(TEXT("chute")) = FMath::Max(E.M(TEXT("chute")), E.M(TEXT("z0")) - E.V()->GetActorLocation().Z);
				if (E.Depuis < DureeLigneS)
				{
					return false;
				}
				const double Distance = FVector2D::Distance(FVector2D(E.V()->GetActorLocation()), FVector2D(E.M(TEXT("x0")), E.M(TEXT("y0")))) / 100.0;
				const UHotPointTourEssai* Tour = E.Monde->GetSubsystem<UHotPointTourEssai>();
				const bool bChrono = Tour && Tour->GetSuivi().bEnCours;
				E.Ecrire(FString::Printf(TEXT("ligne droite à fond %.1f s : %.0f m, %.0f km/h, roues au sol au moins %.0f, descendue de %.0f cm au plus ; chrono parti à la ligne : %s"),
					DureeLigneS, Distance, E.V()->GetVitesseKmh(), E.M(TEXT("roues")), E.M(TEXT("chute")), bChrono ? TEXT("oui") : TEXT("non")));
				E.Verifier(Distance > 40.0, TEXT("ligne droite : la voiture roule sur la piste"));
				E.Verifier(E.M(TEXT("roues")) >= 3.0, TEXT("ligne droite : sur ses roues"));
				E.Verifier(E.M(TEXT("chute")) < 300.0, TEXT("ligne droite : pas de chute à travers la route"));
				E.Verifier(bChrono, TEXT("ligne droite : le chrono part en passant la ligne de départ"));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		Etapes.Add({ TEXT("touche R"),
			[](FHotPointT02zEssai& E)
			{
				E.Commander(0.f, 0.f, 0.f, false);
				if (UHotPointTourEssai* Tour = E.Monde->GetSubsystem<UHotPointTourEssai>())
				{
					Tour->Retour();
				}
			},
			[](FHotPointT02zEssai& E)
			{
				if (E.Depuis < 2.0)
				{
					return false;
				}
				const UHotPointTourEssai* Tour = E.Monde->GetSubsystem<UHotPointTourEssai>();
				const double Distance = Tour ? FVector::Dist2D(E.V()->GetActorLocation(), Tour->GetPlaceDepart().GetLocation()) / 100.0 : 1.0e6;
				E.Ecrire(FString::Printf(TEXT("touche R : la voiture à %.1f m de son départ, %d roues au sol"), Distance, E.V()->GetRouesAuSol()));
				E.Verifier(Distance < 2.0 && E.V()->GetRouesAuSol() == 4, TEXT("touche R : la voiture est revenue au départ, sur ses roues"));
				return true;
			} });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02zPisteTest, "HotPoint.T02z.Piste", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02zPisteTest::RunTest(const FString& Parameters)
{
	if (!FPackageName::DoesPackageExist(HotPointT02zPiste::Carte))
	{
		AddInfo(TEXT("piste d'essai locale absente (copie hors Git, voir Tools/Essayer_piste.bat) : essai sauté"));
		return true;
	}
	TSubclassOf<AGameModeBase> ModeAvant;
	UHotPointTourEssai::ForcerPourEssai(true);
	AHotPointVoiture::ForcerModePourEssai(true);
	AWorldSettings* Reglages = HotPointT02zOuvrir(this, HotPointT02zPiste::Carte, ModeAvant);
	if (!Reglages)
	{
		UHotPointTourEssai::ForcerPourEssai(false);
		AHotPointVoiture::ForcerModePourEssai(false);
		return false;
	}
	HotPointT02z::TempsFixe(60);
	auto Preparer = [](FHotPointT02zEssai& E)
	{
		// le tour pose la voiture avant la ligne de départ de la piste et le joueur à côté
		const UHotPointTourEssai* Tour = E.Monde->GetSubsystem<UHotPointTourEssai>();
		if (Tour && Tour->GetVoiture() && E.Monde->GetTimeSeconds() > 3.0)
		{
			E.Voiture = Tour->GetVoiture();
			return true;
		}
		return false;
	};
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02zCommande(this, TEXT("piste 60 images par seconde"), Preparer, &HotPointT02zPiste::Construire));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02zTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02zRemettreMode(Reglages, ModeAvant));
	return true;
}

// ============================================================================================================
// 4. En réseau : hôte + invité dans un seul programme
// ============================================================================================================

namespace HotPointT02zReseau
{
	/** Retard chez l'invité dans chaque sens [ms] et pertes [%], comme les autres bancs réseau (T02, T05a, T05b) */
	constexpr int32 RetardParSensMs = 50;
	constexpr int32 PertesPct = 1;
	/** La rue du quartier : chaussée de X = 0 à 500 m, voie de droite à Y = +2,5 m */
	constexpr float YVoie = 250.f;
	/** Une image où la voiture de l'invité saute de plus que ça est une téléportation [cm] */
	constexpr float SautMaxCm = 300.f;
	/** Le petit choc (03/12) : mur à 12 m devant la voiture arrêtée, l'invité lâche le gaz à 30 km/h */
	constexpr float MurDevantCm = 1200.f;
	constexpr float ChocKmh = 30.f;

	/** Colonnes de trace : roulis et tangage des deux [degrés], le dernier recalage de l'invité (reçus, appliqués, écart place, angle) */
	static const TCHAR* EnteteAssiette = TEXT("roulis_serveur,roulis_invite,tangage_serveur,tangage_invite,recalages_recus,recalages_appliques,dernier_place_cm,dernier_angle_deg");
	FString Assiette(const AHotPointVoiture* VH, const AHotPointVoiture* VI)
	{
		const FRotator RH = VH->GetActorRotation();
		const FRotator RI = VI->GetActorRotation();
		const FHotPointMesuresRecalage M = VI->GetMesuresRecalage();
		return FString::Printf(TEXT("%.2f,%.2f,%.2f,%.2f,%d,%d,%.2f,%.3f"), RH.Roll, RI.Roll, RH.Pitch, RI.Pitch, M.Recus, M.Appliques, M.Dernier.PlaceCm, M.Dernier.AngleDeg);
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT02zTempsReel);
bool FHotPointT02zTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	return true;
}

class FHotPointT02zReseau : public IAutomationLatentCommand
{
public:
	explicit FHotPointT02zReseau(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		using namespace HotPointT02zReseau;
		const double Maintenant = FPlatformTime::Seconds();
		if (!bPret)
		{
			if (Maintenant - DebutReel > 180.0)
			{
				return Echouer(TEXT("la partie à deux n'est pas prête après 180 s"));
			}
			Preparer();
			return bEchec;
		}
		AHotPointVoiture* VH = VoitureH.Get();
		UWorld* MI = MondeI.Get();
		if (!VH || !MI)
		{
			return Echouer(TEXT("la voiture ou la partie de l'invité a disparu"));
		}
		// la copie de l'invité : la même voiture, répliquée
		if (!VoitureI.IsValid())
		{
			for (TActorIterator<AHotPointVoiture> It(MI); It; ++It)
			{
				if (It->IsLocallyControlled())
				{
					VoitureI = *It;
				}
			}
			if (!VoitureI.IsValid())
			{
				return Maintenant - DebutPhase > 15.0 ? Echouer(TEXT("l'invité ne conduit pas la voiture après 15 s")) : false;
			}
			DebutPhase = Maintenant;
			Ecrire(TEXT("l'invité est au volant de sa copie de la voiture"));
		}
		AHotPointVoiture* VI = VoitureI.Get();
		const double T = Maintenant - DebutPhase;
		if (bPhaseChoc)
		{
			return AvancerChoc(VH, VI, Maintenant);
		}
		// l'invité accélère 4 s, puis freine jusqu'à l'arrêt et lâche le frein (tenu, il ferait reculer) ; ses touches partent au serveur
		if (T >= 4.0 && FinFreinage < 0.0 && FMath::Abs(VI->GetVitesseKmh()) < 1.f)
		{
			FinFreinage = T;
		}
		FHotPointEntreesVoiture Touches;
		Touches.Gaz = T < 4.0 ? 1.f : 0.f;
		Touches.Frein = T >= 4.0 && FinFreinage < 0.0 ? 1.f : 0.f;
		Touches.bNitro = T < 4.0;
		VI->DefinirEntrees(Touches);
		// le tableau de bord calculé par le serveur arrive chez l'invité (régime, nitro)
		RegimeMaxInvite = FMath::Max(RegimeMaxInvite, static_cast<int32>(VI->GetTableau().Regime));
		NitroMinServeur = FMath::Min(NitroMinServeur, static_cast<int32>(VH->GetTableau().Nitro));
		NitroMinInvite = FMath::Min(NitroMinInvite, static_cast<int32>(VI->GetTableau().Nitro));

		const FVector IciI = VI->GetActorLocation();
		if (bPrecedent && T > 0.5)
		{
			SautMax = FMath::Max(SautMax, static_cast<float>(FVector::Dist(IciI, PrecedentI)));
			Teleportations += FVector::Dist(IciI, PrecedentI) > SautMaxCm ? 1 : 0;
		}
		PrecedentI = IciI;
		bPrecedent = true;
		VMaxServeur = FMath::Max(VMaxServeur, VH->GetVitesseKmh());
		VMaxInvite = FMath::Max(VMaxInvite, VI->GetVitesseKmh());
		Trace.Add(FString::Printf(TEXT("%.3f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.0f,%.0f,%d,%d,%s"), T, VH->GetActorLocation().X, VI->GetActorLocation().X,
			VH->GetActorLocation().Y, VI->GetActorLocation().Y, VH->GetActorLocation().Z, VI->GetActorLocation().Z, VH->GetVitesseKmh(), VI->GetVitesseKmh(),
			Touches.Gaz, Touches.Frein, VH->GetRouesAuSol(), VI->GetRouesAuSol(), *HotPointT02zReseau::Assiette(VH, VI)));
		// à l'arrêt depuis 2 s (ou 20 s au plus) : la mesure
		if (T < 20.0 && (FinFreinage < 0.0 || T - FinFreinage < 2.0))
		{
			return false;
		}
		const float Ecart = static_cast<float>(FVector::Dist(VH->GetActorLocation(), VI->GetActorLocation()));
		const float EcartCap = FMath::Abs(FMath::FindDeltaAngleDegrees(VH->GetActorRotation().Yaw, VI->GetActorRotation().Yaw));
		const float Distance = static_cast<float>(FVector::Dist2D(VH->GetActorLocation(), DepartH)) / 100.f;
		Ecrire(FString::Printf(TEXT("le serveur a roulé %.0f m (au plus %.0f km/h ; l'invité a vu %.0f km/h) ; à l'arrêt, l'invité voit sa voiture à %.1f cm et %.2f ° de celle du serveur ; plus grand saut d'une image chez l'invité %.0f cm, %d téléportation(s)"),
			Distance, VMaxServeur, VMaxInvite, Ecart, EcartCap, SautMax, Teleportations));
		Trace.Insert(FString(TEXT("t_s,x_serveur_cm,x_invite_cm,y_serveur_cm,y_invite_cm,z_serveur_cm,z_invite_cm,kmh_serveur,kmh_invite,gaz,frein,roues_serveur,roues_invite,"))
			+ HotPointT02zReseau::EnteteAssiette, 0);
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*HotPointT02z::Dossier());
		FFileHelper::SaveStringArrayToFile(Trace, *(HotPointT02z::Dossier() / TEXT("reseau_trace.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		Test->TestTrue(TEXT("Réseau : les touches de l'invité font rouler la voiture du serveur (plus de 30 m)"), Distance > 30.f);
		Test->TestTrue(TEXT("Réseau : à l'arrêt, l'invité voit sa voiture où le serveur la met (moins de 30 cm, 3°)"), Ecart < 30.f && EcartCap < 3.f);
		Test->TestTrue(TEXT("Réseau : aucune téléportation chez l'invité"), Teleportations == 0);
		Test->TestTrue(TEXT("Réseau : le serveur décide (sa voiture est la seule à calculer : l'invité n'a pas d'autorité)"), !VI->HasAuthority() && VH->HasAuthority());
		Ecrire(FString::Printf(TEXT("tableau de bord : l'invité a reçu un régime de %d tr/min au plus ; nitro (Maj de l'invité) : réservoir à %d %% au plus bas sur le serveur, %d %% vu par l'invité"),
			RegimeMaxInvite, NitroMinServeur, NitroMinInvite));
		Test->TestTrue(TEXT("Réseau : l'invité reçoit le tableau de bord du serveur (régime)"), RegimeMaxInvite > 2000);
		Test->TestTrue(TEXT("Réseau : la nitro de l'invité passe par le serveur, qui la vide, et l'invité voit le même réservoir (à 10 % près)"),
			NitroMinServeur < 90 && FMath::Abs(NitroMinInvite - NitroMinServeur) <= 10);
		// puis le petit choc (03/12, fiche T02 : la voiture vue en travers chez le conducteur après un choc)
		return !PoserMur(VH);
	}

private:
	bool Echouer(const FString& Message)
	{
		Test->AddError(Message);
		bEchec = true;
		return true;
	}

	/** Un mur posé chez les deux (non répliqué : le même aux mêmes coordonnées) 12 m devant la voiture arrêtée ; faux si raté */
	bool PoserMur(AHotPointVoiture* VH)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!Cube)
		{
			Echouer(TEXT("choc : cube du moteur introuvable"));
			return false;
		}
		const FVector Avant = VH->GetActorForwardVector().GetSafeNormal2D();
		const FVector Place = VH->GetActorLocation() + Avant * HotPointT02zReseau::MurDevantCm + FVector(0.f, 0.f, 100.f);
		for (UWorld* W : { MondeH.Get(), MondeI.Get() })
		{
			FActorSpawnParameters Param;
			Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AStaticMeshActor* Mur = W ? W->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform(Avant.Rotation(), Place, FVector(1.f, 8.f, 3.f)), Param) : nullptr;
			if (!Mur)
			{
				Echouer(TEXT("choc : mur non posé"));
				return false;
			}
			Mur->SetReplicates(false);
			Mur->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Mur->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Mur->GetStaticMeshComponent()->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		}
		bPhaseChoc = true;
		DebutChoc = FPlatformTime::Seconds();
		Trace.Reset();
		Ecrire(FString::Printf(TEXT("choc : mur posé à %.0f m devant la voiture arrêtée ; l'invité accélère jusqu'à %.0f km/h puis lâche tout"),
			HotPointT02zReseau::MurDevantCm / 100.f, HotPointT02zReseau::ChocKmh));
		return true;
	}

	/** L'invité accélère jusqu'à 30 km/h puis lâche tout : la voiture tape le mur ; mesure de l'écart chez l'invité dans le temps */
	bool AvancerChoc(AHotPointVoiture* VH, AHotPointVoiture* VI, double Maintenant)
	{
		using namespace HotPointT02zReseau;
		const double T = Maintenant - DebutChoc;
		const float KmhI = FMath::Abs(VI->GetVitesseKmh());
		const float KmhH = FMath::Abs(VH->GetVitesseKmh());
		VitesseChocH = FMath::Max(VitesseChocH, KmhH);
		if (KmhI >= ChocKmh)
		{
			bLacheChoc = true;
		}
		FHotPointEntreesVoiture Touches;
		Touches.Gaz = bLacheChoc ? 0.f : 1.f;
		VI->DefinirEntrees(Touches);
		// le choc : le serveur perd plus de la moitié de sa vitesse d'un coup
		if (TChoc < 0.0 && VitesseChocH > 15.f && KmhH < 0.5f * VitesseChocH)
		{
			TChoc = T;
			Ecrire(FString::Printf(TEXT("choc : la voiture du serveur tape le mur à %.0f km/h (%.2f s)"), VitesseChocH, T));
		}
		const FRotator RH = VH->GetActorRotation();
		const FRotator RI = VI->GetActorRotation();
		const float EcartAssiette = FMath::Max(FMath::Abs(FMath::FindDeltaAngleDegrees(RH.Roll, RI.Roll)), FMath::Abs(FMath::FindDeltaAngleDegrees(RH.Pitch, RI.Pitch)));
		const float EcartZ = FMath::Abs(VH->GetActorLocation().Z - VI->GetActorLocation().Z);
		if (TChoc >= 0.0 && T - TChoc > 0.5)
		{
			AssietteMaxApres = FMath::Max(AssietteMaxApres, EcartAssiette);
			HauteurMaxApres = FMath::Max(HauteurMaxApres, EcartZ);
		}
		Trace.Add(FString::Printf(TEXT("%.3f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.0f,%.0f,%d,%d,%s"), T, VH->GetActorLocation().X, VI->GetActorLocation().X,
			VH->GetActorLocation().Y, VI->GetActorLocation().Y, VH->GetActorLocation().Z, VI->GetActorLocation().Z, VH->GetVitesseKmh(), VI->GetVitesseKmh(),
			Touches.Gaz, Touches.Frein, VH->GetRouesAuSol(), VI->GetRouesAuSol(), *Assiette(VH, VI)));
		// arrêtées toutes les deux depuis 2 s après le choc (ou 15 s au plus)
		const bool bArretees = KmhH < 1.f && KmhI < 1.f;
		if (bArretees && FinChoc < 0.0)
		{
			FinChoc = T;
		}
		else if (!bArretees)
		{
			FinChoc = -1.0;
		}
		if (T < 15.0 && (TChoc < 0.0 || FinChoc < 0.0 || T - FinChoc < 2.0))
		{
			return false;
		}
		Trace.Insert(FString(TEXT("t_s,x_serveur_cm,x_invite_cm,y_serveur_cm,y_invite_cm,z_serveur_cm,z_invite_cm,kmh_serveur,kmh_invite,gaz,frein,roues_serveur,roues_invite,"))
			+ EnteteAssiette, 0);
		FFileHelper::SaveStringArrayToFile(Trace, *(HotPointT02z::Dossier() / TEXT("reseau_choc.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		const float Ecart = static_cast<float>(FVector::Dist(VH->GetActorLocation(), VI->GetActorLocation()));
		const float EcartCap = FMath::Abs(FMath::FindDeltaAngleDegrees(RH.Yaw, RI.Yaw));
		const FHotPointMesuresRecalage M = VI->GetMesuresRecalage();
		Ecrire(FString::Printf(TEXT("choc : %s à %.0f km/h ; à l'arrêt, l'invité voit sa voiture à %.1f cm, cap %.2f °, assiette %.2f ° de celle du serveur ; après le choc (dès 0,5 s), au plus %.1f cm de hauteur et %.2f ° d'assiette d'écart ; recalages %d reçus, %d appliqués, angle au plus %.2f °"),
			TChoc >= 0.0 ? TEXT("mur touché") : TEXT("mur PAS touché"), VitesseChocH, Ecart, EcartCap, EcartAssiette, HauteurMaxApres, AssietteMaxApres,
			M.Recus, M.Appliques, M.AngleMaxDeg));
		Test->TestTrue(TEXT("Choc : la voiture tape le mur entre 20 et 40 km/h"), TChoc >= 0.0 && VitesseChocH >= 20.f && VitesseChocH <= 40.f);
		Test->TestTrue(TEXT("Choc : à l'arrêt après le choc, l'invité voit sa voiture où le serveur la met (moins de 30 cm, 3° de cap, 3° d'assiette)"),
			Ecart < 30.f && EcartCap < 3.f && EcartAssiette < 3.f);
		return true;
	}

	void Ecrire(const FString& Texte)
	{
		HotPointT02z::Ecrire(FString::Printf(TEXT("réseau : %s"), *Texte));
		Test->AddInfo(Texte);
	}

	bool Preparer()
	{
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
		if (!MH || !MondeI.IsValid())
		{
			return false;
		}
		// sur le serveur : le personnage de l'invité (celui qu'un contrôleur distant possède)
		AHotPointPersonnage* Invite = nullptr;
		for (FConstPlayerControllerIterator It = MH->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (PC && !PC->IsLocalController())
			{
				Invite = Cast<AHotPointPersonnage>(PC->GetPawn());
			}
		}
		if (!Invite || MH->GetTimeSeconds() < 3.0)
		{
			return false;
		}
		// une place sur la rue sans voiture posée devant (100 m)
		float XDepart = -1.f;
		for (const float X : { 5000.f, 15000.f, 25000.f, 35000.f })
		{
			bool bLibre = true;
			for (TActorIterator<AHotPointVoiture> It(MH); It; ++It)
			{
				const FVector P = It->GetActorLocation();
				bLibre &= !(P.X > X - 1000.f && P.X < X + 11000.f && FMath::Abs(P.Y - HotPointT02zReseau::YVoie) < 400.f);
			}
			if (bLibre)
			{
				XDepart = X;
				break;
			}
		}
		if (XDepart < 0.f)
		{
			Echouer(TEXT("pas de place libre sur la rue du quartier"));
			return false;
		}
		FHitResult Sol;
		const FVector Haut(XDepart, HotPointT02zReseau::YVoie, 2000.f);
		const float Z = MH->LineTraceSingleByChannel(Sol, Haut, Haut - FVector(0.f, 0.f, 4000.f), ECC_Visibility) ? Sol.ImpactPoint.Z : 0.f;
		DepartH = FVector(XDepart, HotPointT02zReseau::YVoie, Z + 100.f);
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointVoiture* Voiture = MH->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FRotator::ZeroRotator, DepartH), Param);
		if (!Voiture)
		{
			Echouer(TEXT("voiture non posée sur le serveur"));
			return false;
		}
		Voiture->bGaree = false;
		Invite->SetActorLocation(DepartH - FVector(0.f, 300.f, 0.f));
		if (!Invite->MonterDans(Voiture))
		{
			Echouer(TEXT("l'invité ne monte pas dans la voiture (serveur)"));
			return false;
		}
		VoitureH = Voiture;
		bPret = true;
		DebutPhase = FPlatformTime::Seconds();
		Ecrire(FString::Printf(TEXT("voiture posée sur le serveur en %s, l'invité y monte"), *DepartH.ToCompactString()));
		return true;
	}

	FAutomationTestBase* Test;
	TWeakObjectPtr<UWorld> MondeH;
	TWeakObjectPtr<UWorld> MondeI;
	TWeakObjectPtr<AHotPointVoiture> VoitureH;
	TWeakObjectPtr<AHotPointVoiture> VoitureI;
	FVector DepartH = FVector::ZeroVector;
	FVector PrecedentI = FVector::ZeroVector;
	bool bPrecedent = false;
	bool bPret = false;
	bool bEchec = false;
	float SautMax = 0.f;
	int32 Teleportations = 0;
	float VMaxServeur = 0.f;
	float VMaxInvite = 0.f;
	int32 RegimeMaxInvite = 0;
	int32 NitroMinServeur = 100;
	int32 NitroMinInvite = 100;
	double FinFreinage = -1.0;
	bool bPhaseChoc = false;
	bool bLacheChoc = false;
	double DebutChoc = 0.0;
	double TChoc = -1.0;
	double FinChoc = -1.0;
	float VitesseChocH = 0.f;
	float AssietteMaxApres = 0.f;
	float HauteurMaxApres = 0.f;
	TArray<FString> Trace;
	double DebutReel = FPlatformTime::Seconds();
	double DebutPhase = 0.0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02zReseauTest, "HotPoint.T02z.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02zReseauTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02zReseau;
	TSubclassOf<AGameModeBase> ModeAvant;
	// la conduite du pack (T02p : la conduite neuve est celle du départ) ; rendue par FHotPointT02zRemettreMode
	AHotPointVoiture::ForcerModePourEssai(true);
	AWorldSettings* ReglagesCarte = HotPointT02zOuvrir(this, HotPointT02z::CarteQuartier, ModeAvant);
	if (!ReglagesCarte)
	{
		AHotPointVoiture::ForcerModePourEssai(false);
		return false;
	}
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(PIE_ListenServer);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(2);
	Reglages->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
	Emulation.bIsNetworkEmulationEnabled = true;
	Emulation.EmulationTarget = NetworkEmulationTarget::Client;
	Emulation.CurrentProfile = TEXT("Custom");
	Emulation.OutPackets.MinLatency = RetardParSensMs;
	Emulation.OutPackets.MaxLatency = RetardParSensMs;
	Emulation.OutPackets.PacketLossPercentage = PertesPct;
	Emulation.InPackets.MinLatency = RetardParSensMs;
	Emulation.InPackets.MaxLatency = RetardParSensMs;
	Emulation.InPackets.PacketLossPercentage = PertesPct;
	Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02zTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02zReseau(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02zRemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ============================================================================================================
// 6. Le son calculé, hors du jeu (sans carte son) : la note suit le régime et les cylindres ; des fichiers à écouter
// ============================================================================================================

namespace HotPointT02zSon
{
	constexpr int32 Taux = 48000;

	/** L'amplitude de la fréquence F [Hz] dans le son (algorithme de Goertzel) */
	static double Amplitude(TConstArrayView<float> S, double F)
	{
		const double C = 2.0 * FMath::Cos(2.0 * PI * F / Taux);
		double A = 0.0;
		double B = 0.0;
		for (const float X : S)
		{
			const double Suivant = X + C * A - B;
			B = A;
			A = Suivant;
		}
		return 2.0 * FMath::Sqrt(FMath::Max(A * A + B * B - C * A * B, 0.0)) / FMath::Max(S.Num(), 1);
	}

	/** L'amplitude moyenne d'une bande de fréquences [Hz], tous les 5 Hz */
	static double Bande(TConstArrayView<float> S, double De, double A)
	{
		double Somme = 0.0;
		int32 Nombre = 0;
		for (double F = De; F <= A; F += 5.0)
		{
			Somme += Amplitude(S, F);
			++Nombre;
		}
		return Somme / FMath::Max(Nombre, 1);
	}

	/** Le niveau (moyenne quadratique) */
	static double Niveau(TConstArrayView<float> S)
	{
		double Somme = 0.0;
		for (const float X : S)
		{
			Somme += static_cast<double>(X) * X;
		}
		return FMath::Sqrt(Somme / FMath::Max(S.Num(), 1));
	}

	/** Un état tenu 1,5 s (ralenti 900 tr/min, limiteur 7 600) ; on garde la dernière seconde, quand régime et charge sont arrivés */
	static TArray<float> Tenu(int32 Cylindres, float Regime, float Charge, float Crissement, float VitesseKmh, bool bMoteur)
	{
		TArray<float> S = UHotPointSonVoiture::CalculerHorsJeu(Cylindres, 900.f, 7600.f, Taux, 1.5f,
			[=](float, float& R, float& C, float& Cr, float& V, bool& bM)
			{
				R = Regime;
				C = Charge;
				Cr = Crissement;
				V = VitesseKmh;
				bM = bMoteur;
			});
		S.RemoveAt(0, S.Num() - Taux);
		return S;
	}

	/** Un fichier WAV (16 bits, un canal) */
	static bool EcrireWav(const FString& Chemin, TConstArrayView<float> S)
	{
		TArray<uint8> Octets;
		auto Nombre = [&Octets](uint32 Valeur, int32 Taille)
		{
			for (int32 Index = 0; Index < Taille; ++Index)
			{
				Octets.Add(static_cast<uint8>(Valeur >> (8 * Index)));
			}
		};
		auto Mot = [&Octets](const char* Texte)
		{
			for (int32 Index = 0; Index < 4; ++Index)
			{
				Octets.Add(static_cast<uint8>(Texte[Index]));
			}
		};
		const uint32 Donnees = S.Num() * 2;
		Mot("RIFF");
		Nombre(36 + Donnees, 4);
		Mot("WAVE");
		Mot("fmt ");
		Nombre(16, 4);
		Nombre(1, 2);
		Nombre(1, 2);
		Nombre(Taux, 4);
		Nombre(Taux * 2, 4);
		Nombre(2, 2);
		Nombre(16, 2);
		Mot("data");
		Nombre(Donnees, 4);
		for (const float X : S)
		{
			Nombre(static_cast<uint16>(static_cast<int16>(FMath::Clamp(FMath::RoundToInt(X * 32767.f), -32767, 32767))), 2);
		}
		return FFileHelper::SaveArrayToFile(Octets, *Chemin);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02zSonTest, "HotPoint.T02z.Son", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02zSonTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02zSon;
	auto Noter = [this](const FString& Texte)
	{
		HotPointT02z::Ecrire(FString::Printf(TEXT("son : %s"), *Texte));
		AddInfo(Texte);
	};

	// la note : un moteur à quatre temps fait un cycle tous les deux tours, chaque cylindre y explose une fois ; à 3 000 tr/min, un
	// 4 cylindres explose 100 fois par seconde, un V8 200 fois
	{
		const TArray<float> S = Tenu(4, 3000.f, 1.f, 0.f, 0.f, true);
		const double A100 = Amplitude(S, 100.0);
		const double A50 = Amplitude(S, 50.0);
		const double A75 = Amplitude(S, 75.0);
		const double A125 = Amplitude(S, 125.0);
		Noter(FString::Printf(TEXT("4 cylindres à 3 000 tr/min : 100 Hz (les explosions) %.4f ; 50 Hz %.4f, 75 Hz %.4f, 125 Hz %.4f"), A100, A50, A75, A125));
		TestTrue(TEXT("Son : un 4 cylindres à 3 000 tr/min chante à 100 Hz (ses explosions)"), A100 > 2.0 * FMath::Max3(A50, A75, A125));
	}
	{
		const TArray<float> S = Tenu(8, 3000.f, 1.f, 0.f, 0.f, true);
		const double A200 = Amplitude(S, 200.0);
		const double A100 = Amplitude(S, 100.0);
		const double A150 = Amplitude(S, 150.0);
		Noter(FString::Printf(TEXT("V8 à 3 000 tr/min : 200 Hz (les explosions) %.4f ; 100 Hz %.4f, 150 Hz %.4f"), A200, A100, A150));
		TestTrue(TEXT("Son : un V8 à 3 000 tr/min chante à 200 Hz"), A200 > 2.0 * FMath::Max(A100, A150));
	}
	{
		const TArray<float> S = Tenu(4, 6000.f, 1.f, 0.f, 0.f, true);
		const double A200 = Amplitude(S, 200.0);
		const double A100 = Amplitude(S, 100.0);
		Noter(FString::Printf(TEXT("4 cylindres à 6 000 tr/min : 200 Hz %.4f ; 100 Hz %.4f"), A200, A100));
		TestTrue(TEXT("Son : la note monte avec le régime (4 cylindres à 6 000 tr/min : 200 Hz)"), A200 > 2.0 * A100);
	}

	// le niveau : silence moteur coupé à l'arrêt ; le ralenti s'entend ; pied au plancher, bien plus fort ; le vent à 180 km/h
	const TArray<float> Plancher = Tenu(4, 6000.f, 1.f, 0.f, 0.f, true);
	const double Coupe = Niveau(Tenu(4, 900.f, 0.f, 0.f, 0.f, false));
	const double Ralenti = Niveau(Tenu(4, 900.f, 0.f, 0.f, 0.f, true));
	const double Fort = Niveau(Plancher);
	const double Vent = Niveau(Tenu(4, 900.f, 0.f, 0.f, 180.f, false));
	float Crete = 0.f;
	for (const float X : Plancher)
	{
		Crete = FMath::Max(Crete, FMath::Abs(X));
	}
	Noter(FString::Printf(TEXT("niveaux : moteur coupé à l'arrêt %.4f ; ralenti %.4f ; pied au plancher à 6 000 tr/min %.4f (crête %.3f) ; vent à 180 km/h, moteur coupé %.4f"),
		Coupe, Ralenti, Fort, Crete, Vent));
	TestTrue(TEXT("Son : silence, moteur coupé à l'arrêt"), Coupe < 0.001);
	TestTrue(TEXT("Son : le ralenti s'entend"), Ralenti > 0.01);
	TestTrue(TEXT("Son : pied au plancher, plus de deux fois plus fort qu'au ralenti"), Fort > 2.0 * Ralenti);
	TestTrue(TEXT("Son : jamais saturé (crête sous 0,85)"), Crete <= 0.85f);
	TestTrue(TEXT("Son : le vent s'entend à 180 km/h"), Vent > 0.02);

	// les pneus qui glissent : un crissement autour de 1 400 Hz
	{
		const double Sans = Bande(Tenu(4, 3000.f, 0.5f, 0.f, 60.f, true), 1300.0, 1500.0);
		const double Avec = Bande(Tenu(4, 3000.f, 0.5f, 1.f, 60.f, true), 1300.0, 1500.0);
		Noter(FString::Printf(TEXT("pneus, de 1 300 à 1 500 Hz : %.5f sans glisser, %.5f en glissant"), Sans, Avec));
		TestTrue(TEXT("Son : les pneus qui glissent crissent (trois fois plus de 1 300 à 1 500 Hz)"), Avec > 3.0 * Sans);
	}

	// le limiteur : au régime le plus haut, pied au plancher, le moteur est coupé par à-coups (16 par seconde) ; mesuré par 10 ms
	{
		const TArray<float> S = Tenu(4, 7600.f, 1.f, 0.f, 0.f, true);
		constexpr int32 Fenetre = Taux / 100;
		double Bas = TNumericLimits<double>::Max();
		double Haut = 0.0;
		for (int32 Debut = 0; Debut + Fenetre <= S.Num(); Debut += Fenetre)
		{
			const double N = Niveau(TConstArrayView<float>(S.GetData() + Debut, Fenetre));
			Bas = FMath::Min(Bas, N);
			Haut = FMath::Max(Haut, N);
		}
		Noter(FString::Printf(TEXT("au limiteur : niveau de %.4f à %.4f par tranche de 10 ms"), Bas, Haut));
		TestTrue(TEXT("Son : au limiteur, le moteur est coupé par à-coups"), Bas < 0.6 * Haut);
	}

	// à écouter (Saved/Claude/T02z/son/) : chaque sorte de moteur des voitures du pack (la première voiture de chaque nombre de
	// cylindres, et la T40), du ralenti au limiteur pied au plancher, 1 s au limiteur, puis pied levé ; et une dérive de la T40
	const FString Dossier = HotPointT02z::Dossier() / TEXT("son");
	FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Dossier);
	TArray<FHotPointVoitureDVKInfo> Choisies;
	for (const FHotPointVoitureDVKInfo& Voiture : HotPointVoitureDVK::ListerVoitures())
	{
		const bool bDejaCeMoteur = Choisies.ContainsByPredicate([&Voiture](const FHotPointVoitureDVKInfo& Autre) { return Autre.Cylindres == Voiture.Cylindres; });
		if (!bDejaCeMoteur || Voiture.Ligne == HotPointVoitureDVK::VoitureDepart())
		{
			Choisies.Add(Voiture);
		}
	}
	int32 Ecrits = 0;
	for (const FHotPointVoitureDVKInfo& Voiture : Choisies)
	{
		FHotPointVoitureDVKInfo Info;
		FString Erreur;
		const UDVKVehicleDataAsset* Donnees = HotPointVoitureDVK::Construire(Voiture.Ligne, 55.f, Info, Erreur);
		if (!Donnees)
		{
			AddError(FString::Printf(TEXT("Son : %s ne se construit pas (%s)"), *Voiture.Ligne.ToString(), *Erreur));
			continue;
		}
		const float Ralenti0 = Donnees->Engine.IdleRpm;
		const float Limite = Donnees->Engine.LimitRpm;
		const TArray<float> Montee = UHotPointSonVoiture::CalculerHorsJeu(Info.Cylindres, Ralenti0, Limite, Taux, 7.f,
			[Ralenti0, Limite](float T, float& R, float& C, float& Cr, float& V, bool& bM)
			{
				const float Monte = FMath::Clamp((T - 1.f) / 3.f, 0.f, 1.f);
				const float Descend = FMath::Clamp(T - 5.f, 0.f, 1.f);
				C = T >= 1.f && T < 5.f ? 1.f : 0.f;
				R = Ralenti0 + (Limite - Ralenti0) * (Monte - Descend);
				V = 150.f * Monte * (1.f - 0.5f * FMath::Clamp(T - 5.f, 0.f, 2.f));
				Cr = 0.f;
				bM = true;
			});
		const FString Fichier = Dossier / FString::Printf(TEXT("%s_%dcyl_montee.wav"), *Voiture.Ligne.ToString(), Info.Cylindres);
		Ecrits += EcrireWav(Fichier, Montee) ? 1 : 0;
		Noter(FString::Printf(TEXT("à écouter : %s (%s, %d cylindres, ralenti %.0f, limiteur %.0f tr/min)"), *Fichier, *Info.Nom, Info.Cylindres, Ralenti0, Limite));

		if (Voiture.Ligne == HotPointVoitureDVK::VoitureDepart())
		{
			// une dérive : 80 km/h, le régime qui joue entre 5 000 et 6 000 tr/min, les pneus qui crissent 3 s
			const TArray<float> Glisse = UHotPointSonVoiture::CalculerHorsJeu(Info.Cylindres, Ralenti0, Limite, Taux, 6.f,
				[](float T, float& R, float& C, float& Cr, float& V, bool& bM)
				{
					R = 5500.f + 500.f * FMath::Sin(T * 2.f);
					C = 0.8f;
					Cr = FMath::Clamp(FMath::Min(T - 1.f, 5.f - T), 0.f, 1.f);
					V = 80.f;
					bM = true;
				});
			const FString FichierDerive = Dossier / FString::Printf(TEXT("%s_derive.wav"), *Voiture.Ligne.ToString());
			Ecrits += EcrireWav(FichierDerive, Glisse) ? 1 : 0;
			Noter(FString::Printf(TEXT("à écouter : %s (dérive)"), *FichierDerive));
		}
	}
	TestTrue(TEXT("Son : les fichiers à écouter sont écrits"), Ecrits == Choisies.Num() + 1);
	return true;
}

#endif
