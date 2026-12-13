// Essais automatiques de la tâche T02s : le PluginPackage du 01/11 dans le jeu (fiche TASKS/T02s-plugin-package.md, « Essais »).
//   HotPoint.T02s.Fusion        : nos ajouts réseau marchent avec la physique V1 du plugin fusionné. Sans physique (un corps simulé par
//                                 l'essai) : SimulateStep(…, false) fait le pas complet (le moteur pousse), SimulateStep(…, true) les
//                                 ressorts seuls (aucune force des pneus ni du moteur, la caisse portée par ses ressorts) ; l'anti-dérapage
//                                 du jeu (bGameEsc) freine en survirage, seulement en service. Dans une partie (conduite du pack) :
//                                 ApplyVehicleDataToBody repose la masse et l'inertie après un changement de voiture (Tab) ; F6 bascule
//                                 Aids.bGameEsc et PlayerOptions.bESC ensemble ; les options du joueur et l'adhérence du sol sont celles de
//                                 Data/VoitureDVK.csv. (La copie d'un vrai invité : HotPoint.T02s.Presentation.Hote.)
//   HotPoint.T02s.Sol           : l'adhérence d'une roue : sol sans matériau, matériau absent de la table du plugin, DefaultPhysicalMaterial
//                                 → adherence_sol_sans_matiere (0,9) ; matériau de la table → sa valeur ; UnknownMaterialGrip à 0,8 → 0,8.
//   HotPoint.T02s.Noms          : les noms des voitures (ceux du paquet) : chaque nom de Data/ et des essais T02p, T02q, T02s, T02z existe dans
//                                 les tableaux du plugin ; aucun ancien nom (Tools/dvk/noms_voitures.csv) dans les clés de Data/ ni dans ces
//                                 essais ; car_059 et car_012 lues sans problème sur les 84 colonnes ; Thunderbolt_T40 construite.
//   HotPoint.T02s.Derive        : LoseChain (ajoutée au plugin) jette la série sans rien encaisser, BreakChain l'encaisse ; dans une partie,
//                                 une vraie dérive puis R (Teleporter) ou F7 : le total ne bouge pas.
//   HotPoint.T02s.Turbo         : Tableau.bTurbo suit la règle de la nouvelle nitro (touche, réserve d'au moins 10 %, pédale au-dessus de 0,
//                                 moteur pas cassé) ; quand il est vrai, la voiture accélère plus fort que sans la touche.
//   HotPoint.T02s.Presentation  : le plugin DVKPresentation. Solo (sol plat, outil d'essai en lieu libre, vraies touches K et J) : vibrations créées pour la
//                                 voiture conduite seulement, rig jamais actif, K fait les 10 vues puis revient à la 20/20 de T02z.Plat.60,
//                                 J pose l'écran du pack puis rend l'écran d'avant (aussi en sortant de la voiture), aucun son, voiture 3D,
//                                 gyrophare ni flash du plugin. Hote (hôte + invité) et Dedie (serveur dédié + invité) : tout sur la voiture
//                                 que conduit le joueur de chaque machine, rien sur les autres ni sur le serveur dédié ; réglages ou table du
//                                 rig absents : au moins un avertissement et aucune erreur pour ce fichier (comptés au journal par
//                                 l'essai, FCompteJournal).
// Mesures : Saved/Claude/T02s/essais/.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Vehicles/Habillage/HotPointVisuel3D.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Paths.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PlayInEditorDataTypes.h"
#include "Serialization/Csv/CsvParser.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "HotPoint.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/DVK/HotPointCameraRigDVK.h"
#include "Vehicles/DVK/HotPointPresentationDVK.h"
#include "Vehicles/Effets/HotPointEffetsVoiture.h"
#include "Vehicles/Effets/HotPointReglagesEffets.h"
#include "Vehicles/Effets/HotPointTurboEcran.h"
#include "Vehicles/Voiture/HotPointCameraVoiture.h"
#include "Vehicles/Voiture/HotPointTourEssai.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Vehicles/Voiture/HotPointVoitureDVK.h"
#include "DVKCarPreset.h"
#include "DVKDriftScoreComponent.h"
#include "DVKVehicleComponent.h"
#include "DVKVehicleDataAsset.h"
#include "DVKCameraRig.h"
#include "DVKCarVisual.h"
#include "DVKEmergencyLights.h"
#include "DVKForceFeedback.h"
#include "DVKHud.h"
#include "DVKPoliceFlash.h"
#include "DVKVehicleAudio.h"

namespace HotPointT02s
{
	/** La voiture du départ ; une autre voiture du paquet (Tab), sa masse est différente */
	static const TCHAR* const VoitureDepart = TEXT("Thunderbolt_T40");
	static const TCHAR* const AutreVoiture = TEXT("car_001");
	/** Le centre de la boîte de nos voitures, au-dessus du sol (comme HotPointVoiture.cpp, HotPointVoitureForme::CentreBoiteCm) [cm] */
	constexpr float CentreBoiteCm = 55.f;
	/** Le pas du banc sans physique (celui de la physique du jeu) [s] */
	constexpr float Pas = 1.f / 60.f;
	/** Une partie à pied ou en voiture : le départ de la voiture (le sol plat fait 2 km de côté, son dessus à Z = 0 ; elle roule vers +X) [cm] */
	const FVector Depart(-90000.f, 0.f, 100.f);
	/** Durée la plus longue d'une étape [s de jeu] */
	constexpr double EtapeMaxS = 40.0;
	/** Décision 4 : l'adhérence d'un sol sans matériau ou inconnu, celle de Data/VoitureDVK.csv */
	constexpr float AdherenceAttendue = 0.9f;
	/** L'essai change UnknownMaterialGrip pour voir qu'elle est bien suivie */
	constexpr float AdherenceEssai = 0.8f;

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02s %s"), *Texte);
	}

	static FString Dossier()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Claude/T02s/essais"));
	}

	static void EcrireBilan(const FString& Nom, const TArray<FString>& Lignes)
	{
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Dossier());
		FFileHelper::SaveStringArrayToFile(Lignes, *(Dossier() / FString::Printf(TEXT("%s.txt"), *Nom.Replace(TEXT(" "), TEXT("_")))),
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	/** Le temps de jeu fixe (images par seconde ; la physique reste à 60 pas par seconde) */
	static void TempsFixe(double ImagesParSeconde)
	{
		FApp::SetUseFixedTimeStep(true);
		FApp::SetFixedDeltaTime(1.0 / ImagesParSeconde);
		if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
		{
			MaxFps->Set(0);
		}
	}

	/**
	 * Un sol plat de 2 km (dessus à Z = 0), le mode de jeu du prototype ; un départ de joueur (solo) ou deux, 150 m en l'air (réseau, comme
	 * T02q.Reseau : les joueurs montent en voiture avant de toucher le sol ; un personnage posé sur ce sol, créé par l'essai dans une carte
	 * jamais enregistrée, ne se retrouve pas chez l'invité : « Invalid LongPackageName StaticMeshActor_0 »)
	 */
	static UWorld* CreerMonde(FAutomationTestBase* Test, bool bReseau)
	{
		UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
		if (!Test->TestNotNull(TEXT("Nouvelle carte de test"), Monde))
		{
			return nullptr;
		}
		Monde->GetWorldSettings()->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		AStaticMeshActor* Sol = Monde->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, -50.f), FRotator::ZeroRotator);
		if (!Test->TestNotNull(TEXT("Sol"), Sol) || !Test->TestNotNull(TEXT("Cube de base"), Cube))
		{
			return nullptr;
		}
		Sol->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		Sol->GetStaticMeshComponent()->SetStaticMesh(Cube);
		Sol->SetActorScale3D(FVector(2000.f, 2000.f, 1.f));
		Sol->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		if (bReseau)
		{
			Monde->SpawnActor<APlayerStart>(Depart + FVector(-1500.f, -800.f, 15000.f), FRotator::ZeroRotator);
			Monde->SpawnActor<APlayerStart>(Depart + FVector(-1500.f, 800.f, 15000.f), FRotator::ZeroRotator);
		}
		else
		{
			Monde->SpawnActor<APlayerStart>(Depart + FVector(0.f, -800.f, 20.f), FRotator::ZeroRotator);
		}
		return Monde;
	}

	/** Une voiture du jeu posée par l'essai (serveur), libre */
	static AHotPointVoiture* PoserVoiture(UWorld* Monde, const FVector& Place)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointVoiture* Voiture = Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FRotator::ZeroRotator, Place), Param);
		if (Voiture)
		{
			Voiture->bGaree = false;
		}
		return Voiture;
	}

	// ============================================================================================================
	// Le banc sans physique : un corps simulé par l'essai, que le pas du plugin voit à travers FDVKBodyAccess (notre ajout réseau)
	// ============================================================================================================

	/**
	 * Le corps : à plat, immobile ou à la vitesse donnée (il ne bouge pas : l'essai lit seulement les forces que le pas lui applique). Ses
	 * rayons de roue touchent un sol plat à SolZ, du matériau physique Matiere (nul : sans matériau).
	 */
	struct FCorps final : FDVKBodyAccess
	{
		FTransform Transform = FTransform::Identity;
		/** Vitesse du centre [cm/s] et rotation [rad/s], dans le monde */
		FVector Vitesse = FVector::ZeroVector;
		FVector Rotation = FVector::ZeroVector;
		float SolZ = 0.f;
		TWeakObjectPtr<UPhysicalMaterial> Matiere;
		/** Les forces reçues depuis le dernier Vider [kg·cm/s², comme Unreal] */
		FVector Force = FVector::ZeroVector;
		FVector Couple = FVector::ZeroVector;

		void Vider()
		{
			Force = FVector::ZeroVector;
			Couple = FVector::ZeroVector;
		}

		virtual FTransform GetComponentTransform() const override { return Transform; }
		virtual FVector GetPhysicsLinearVelocity() const override { return Vitesse; }
		virtual FVector GetPhysicsAngularVelocityInRadians() const override { return Rotation; }
		virtual FVector GetPhysicsLinearVelocityAtPoint(const FVector& Point) const override
		{
			return Vitesse + FVector::CrossProduct(Rotation, Point - Transform.GetLocation());
		}
		virtual void AddForce(const FVector& F) override { Force += F; }
		virtual void AddForceAtLocation(const FVector& F, const FVector& Lieu) override
		{
			Force += F;
			Couple += FVector::CrossProduct(Lieu - Transform.GetLocation(), F);
		}
		virtual void AddTorqueInRadians(const FVector& C) override { Couple += C; }
		virtual bool TraceSuspension(FHitResult& OutHit, const FVector& Start, const FVector& End, ECollisionChannel, const FCollisionQueryParams&) const override
		{
			const double Descente = Start.Z - End.Z;
			if (Descente <= KINDA_SMALL_NUMBER || Start.Z < SolZ || End.Z > SolZ)
			{
				return false;
			}
			const double Part = (Start.Z - SolZ) / Descente;
			OutHit = FHitResult(Start, End);
			OutHit.bBlockingHit = true;
			OutHit.Time = static_cast<float>(Part);
			OutHit.Distance = static_cast<float>(FVector::Dist(Start, End) * Part);
			OutHit.Location = FMath::Lerp(Start, End, Part);
			OutHit.ImpactPoint = OutHit.Location;
			OutHit.Normal = FVector::UpVector;
			OutHit.ImpactNormal = FVector::UpVector;
			OutHit.PhysMaterial = Matiere;
			return true;
		}
	};

	/** Le banc : un acteur sans corps physique (racine : un maillage vide) dans le monde de l'éditeur, qui porte des composants du plugin */
	struct FBanc
	{
		FAutomationTestBase* Test = nullptr;
		UWorld* Monde = nullptr;
		AStaticMeshActor* Acteur = nullptr;
		TArray<FString> Bilan;

		bool Ouvrir(FAutomationTestBase* InTest, UWorld* InMonde)
		{
			Test = InTest;
			Monde = InMonde;
			Acteur = Monde ? Monde->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, 50000.f), FRotator::ZeroRotator) : nullptr;
			return Test->TestNotNull(TEXT("Banc sans physique : l'acteur du banc"), Acteur);
		}

		void Fermer()
		{
			if (Monde && Acteur)
			{
				Monde->DestroyActor(Acteur);
			}
			Acteur = nullptr;
		}

		void Ecrire(const FString& Texte)
		{
			HotPointT02s::Ecrire(Texte);
			Bilan.Add(Texte);
		}

		/** Un composant de conduite du plugin pour la voiture Ligne, construite comme dans le jeu, avec les options du joueur du jeu */
		UDVKVehicleComponent* Creer(const TCHAR* Ligne, const TCHAR* Nom)
		{
			FHotPointVoitureDVKInfo Info;
			FString Erreur;
			UDVKVehicleDataAsset* Donnees = HotPointVoitureDVK::Construire(FName(Ligne), CentreBoiteCm, Info, Erreur);
			if (!Test->TestNotNull(FString::Printf(TEXT("Banc : la voiture %s se construit (%s)"), Ligne, *Erreur), Donnees))
			{
				return nullptr;
			}
			UDVKVehicleComponent* C = NewObject<UDVKVehicleComponent>(Acteur, FName(Nom));
			C->PrimaryComponentTick.bStartWithTickEnabled = false;
			C->VehicleData = Donnees;
			C->SetPlayerOptions(HotPointVoitureDVK::OptionsJoueur());
			C->UnknownMaterialGrip = HotPointVoitureDVK::AdherenceSolSansMatiere();
			C->RegisterComponent();
			C->SetComponentTickEnabled(false);
			C->ApplyVehicleDataToBody();
			return C;
		}

		/** Le corps posé à plat, ses roues enfoncées à mi-course, sur un sol sans matériau */
		static FCorps CorpsAuSol(const UDVKVehicleComponent* C)
		{
			FCorps Corps;
			const UDVKVehicleDataAsset* D = C->VehicleData;
			float Hauteur = 0.f;
			for (int32 Roue = 0; Roue < 4; ++Roue)
			{
				const FDVKWheelSetup& W = D->GetWheel(Roue);
				Hauteur += (W.RadiusCm + 0.5f * D->GetSuspensionForWheel(Roue).TravelCm - W.Location.Z) / 4.f;
			}
			Corps.Transform = FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, Hauteur));
			return Corps;
		}

		/** N pas du plugin sur le corps (forces vidées avant chaque pas : elles sont celles du dernier) */
		static void Avancer(UDVKVehicleComponent* C, FCorps& Corps, int32 N, bool bRessortsSeuls)
		{
			for (int32 I = 0; I < N; ++I)
			{
				Corps.Vider();
				C->SimulateStep(HotPointT02s::Pas, Corps, bRessortsSeuls);
			}
		}

		/** L'essieu avant de la voiture, devant le centre [cm] */
		static float EssieuAvantCm(const UDVKVehicleComponent* C)
		{
			const UDVKVehicleDataAsset* D = C->VehicleData;
			return 0.5f * (D->FrontLeft.Location.X + D->FrontRight.Location.X);
		}

		/**
		 * Une glisse de l'arrière (survirage) : le corps avance à VitesseCmS, l'avant glisse peu, l'arrière part sur le côté (+Y) :
		 * vitesse de côté au centre Cote, rotation choisie pour que l'essieu avant n'ait aucune vitesse de côté
		 */
		static void Survirage(FCorps& Corps, const UDVKVehicleComponent* C, float VitesseCmS, float Cote)
		{
			const float A = FMath::Max(EssieuAvantCm(C), 50.f);
			Corps.Vitesse = FVector(VitesseCmS, Cote, 0.f);
			Corps.Rotation = FVector(0.f, 0.f, -Cote / A);
		}
	};

	// ============================================================================================================
	// Les essais dans une partie solo : un déroulé d'étapes (comme les essais de T02z)
	// ============================================================================================================

	struct FEssai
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
		int32 Images = 0;
		TMap<FString, double> Mesures;
		TArray<FString> Bilan;

		AHotPointVoiture* V() const { return Voiture.Get(); }
		AHotPointPersonnage* P() const { return Perso.Get(); }
		APlayerController* C() const { return Controleur.Get(); }
		double& M(const TCHAR* Cle) { return Mesures.FindOrAdd(Cle); }

		void Ecrire(const FString& Texte)
		{
			HotPointT02s::Ecrire(FString::Printf(TEXT("%s : %s"), *Nom, *Texte));
			Bilan.Add(Texte);
		}

		bool Verifier(bool bCondition, const FString& Message) const
		{
			Test->TestTrue(FString::Printf(TEXT("%s : %s"), *Nom, *Message), bCondition);
			return bCondition;
		}

		void Commander(float Gaz, float Frein, float Volant, bool bFreinMain, bool bNitro = false)
		{
			FHotPointEntreesVoiture E;
			E.Gaz = Gaz;
			E.Frein = Frein;
			E.Volant = Volant;
			E.bFreinMain = bFreinMain;
			E.bNitro = bNitro;
			if (V())
			{
				V()->DefinirEntrees(E);
			}
		}

		/** Une touche enfoncée ou relâchée chez ce joueur, comme son clavier (son contrôleur la prend à sa prochaine image) */
		void Appuyer(const FKey& Touche, bool bEnfoncee) const
		{
			if (APlayerController* Joueur = C())
			{
				Joueur->InputKey(FInputKeyEventArgs::CreateSimulated(Touche, bEnfoncee ? IE_Pressed : IE_Released, bEnfoncee ? 1.f : 0.f));
			}
		}

		UDVKDriftScoreComponent* Derive() const { return V() ? V()->FindComponentByClass<UDVKDriftScoreComponent>() : nullptr; }
	};

	struct FEtape
	{
		FString Nom;
		TFunction<void(FEssai&)> Debut;
		TFunction<bool(FEssai&)> Boucle;
	};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointT02sRemettre, TWeakObjectPtr<AWorldSettings>, Reglages, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointT02sRemettre::Update()
{
	// tout ce que l'essai a forcé revient : temps libre, conduite de départ normale, outil d'essai, réglages de la présentation, mode de jeu
	FApp::SetUseFixedTimeStep(false);
	AHotPointVoiture::ForcerModePourEssai(false);
	UHotPointTourEssai::ForcerPourEssai(false);
	UHotPointTourEssai::ForcerLieuPourEssai(FString());
	UHotPointPresentationDVK::ForcerReglagesPourEssai(FString());
	if (AWorldSettings* R = Reglages.Get())
	{
		R->DefaultGameMode = ModeAvant;
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT02sTempsReel);
bool FHotPointT02sTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	return true;
}

/** Le déroulé d'un essai solo : la partie lancée, le joueur apparu à pied, la préparation propre à l'essai, puis les étapes */
class FHotPointT02sCommande : public IAutomationLatentCommand
{
public:
	FHotPointT02sCommande(FAutomationTestBase* InTest, const FString& InNom, TFunction<bool(HotPointT02s::FEssai&)> InPreparer,
		TFunction<void(TArray<HotPointT02s::FEtape>&)> InConstruire, double InPreteDelaiS = 300.0)
		: Preparer(MoveTemp(InPreparer)), Construire(MoveTemp(InConstruire)), PreteDelaiS(InPreteDelaiS)
	{
		Essai.Test = InTest;
		Essai.Nom = InNom;
	}

	virtual bool Update() override
	{
		UWorld* Monde = AutomationCommon::GetAnyGameWorld();
		if (!Monde)
		{
			return Attendre(TEXT("aucune partie lancée"), PreteDelaiS);
		}
		Essai.Monde = Monde;
		Essai.Maintenant = Monde->GetTimeSeconds();
		if (!bPret)
		{
			APlayerController* Controleur = Monde->GetFirstPlayerController();
			AHotPointPersonnage* Perso = Controleur ? Cast<AHotPointPersonnage>(Controleur->GetPawn()) : nullptr;
			if (!Perso || ++ImagesAttente < 30)
			{
				return Attendre(TEXT("le joueur n'est pas apparu à pied"), PreteDelaiS);
			}
			Essai.Controleur = Controleur;
			Essai.Perso = Perso;
			if (!Preparer(Essai))
			{
				return Attendre(TEXT("la préparation de l'essai ne finit pas"), PreteDelaiS + 300.0);
			}
			bPret = true;
			Construire(Etapes);
		}
		++Essai.Images;
		if (Index >= Etapes.Num())
		{
			Finir();
			return true;
		}
		HotPointT02s::FEtape& Etape = Etapes[Index];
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
		if (Essai.Depuis > HotPointT02s::EtapeMaxS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("%s : étape « %s » trop longue (> %.0f s)"), *Essai.Nom, *Etape.Nom, HotPointT02s::EtapeMaxS));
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
		HotPointT02s::EcrireBilan(Essai.Nom, Essai.Bilan);
	}

	HotPointT02s::FEssai Essai;
	TFunction<bool(HotPointT02s::FEssai&)> Preparer;
	TFunction<void(TArray<HotPointT02s::FEtape>&)> Construire;
	TArray<HotPointT02s::FEtape> Etapes;
	double PreteDelaiS = 300.0;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPret = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

namespace HotPointT02s
{
	/** La préparation d'une partie sur le sol plat : une voiture posée au départ, libre, que personne ne conduit */
	static bool PreparerVoiture(FEssai& E)
	{
		if (!E.V())
		{
			E.Voiture = PoserVoiture(E.Monde, Depart);
		}
		return E.V() != nullptr && E.Monde->GetTimeSeconds() > 1.0;
	}

	/** Lancer une partie solo sur le monde de l'éditeur (temps fixe à 60 images par seconde), puis tout remettre */
	static void LancerSolo(FAutomationTestBase* Test, const FString& Nom, TFunction<bool(FEssai&)> Preparer, TFunction<void(TArray<FEtape>&)> Construire,
		TWeakObjectPtr<AWorldSettings> Reglages = TWeakObjectPtr<AWorldSettings>(), TSubclassOf<AGameModeBase> ModeAvant = TSubclassOf<AGameModeBase>(), double PreteDelaiS = 300.0)
	{
		TempsFixe(60.0);
		ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02sCommande(Test, Nom, MoveTemp(Preparer), MoveTemp(Construire), PreteDelaiS));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02sRemettre(Reglages, ModeAvant));
	}
}

// ============================================================================================================
// HotPoint.T02s.Fusion
// ============================================================================================================

namespace HotPointT02sFusion
{
	using namespace HotPointT02s;

	static void Construire(TArray<FEtape>& Etapes)
	{
		Etapes.Add({ TEXT("posée"), nullptr, [](FEssai& E)
		{
			if (E.Depuis < 1.5)
			{
				return false;
			}
			AHotPointVoiture* V = E.V();
			const UDVKVehicleComponent* C = V->GetConduite();
			const UDVKVehicleDataAsset* D = C ? C->VehicleData.Get() : nullptr;
			if (!E.Verifier(V->GetModeConduite() == EHotPointModeConduite::Pack && D, TEXT("la voiture roule en conduite du pack, avec sa voiture du plugin")))
			{
				return true;
			}
			const float Masse = V->GetCorps()->GetMass();
			E.M(TEXT("masse0")) = Masse;
			const FVector Inertie = V->GetCorps()->GetInertiaTensor();
			E.M(TEXT("ix0")) = Inertie.X;
			E.M(TEXT("iz0")) = Inertie.Z;
			E.Ecrire(FString::Printf(TEXT("posée : %s, masse du corps %.1f kg (tableau du plugin : %.1f kg), inertie (%.0f ; %.0f ; %.0f) kg·cm²"), *V->GetInfoVoiture().Ligne.ToString(),
				Masse, D->MassKg, Inertie.X, Inertie.Y, Inertie.Z));
			E.Verifier(FMath::Abs(Masse - D->MassKg) <= 0.01f * D->MassKg, TEXT("ApplyVehicleDataToBody : la masse du corps est celle de la voiture du plugin (à 1 % près)"));
			// les options du joueur et l'adhérence du sol : celles de Data/VoitureDVK.csv, posées par RechargerVoiture
			const FDVKPlayerOptions Voulues = HotPointVoitureDVK::OptionsJoueur();
			const FDVKPlayerOptions& O = C->PlayerOptions;
			E.Ecrire(FString::Printf(TEXT("options du joueur : ABS %d, TCS %d, aide de direction %d, appareil %d, ESC %d (anti-dérapage %d) ; adhérence d'un sol inconnu %.2f"),
				O.bABS, O.bTCS, O.bSteeringAid, static_cast<int32>(O.SteeringDevice), O.bESC, V->GetAntiDerapage(), C->UnknownMaterialGrip));
			E.Verifier(O.bABS == Voulues.bABS && O.bTCS == Voulues.bTCS && O.bSteeringAid == Voulues.bSteeringAid && O.SteeringDevice == EDVKSteeringDevice::Keyboard,
				TEXT("les options du joueur sont celles de Data/VoitureDVK.csv (clavier)"));
			E.Verifier(O.bTCS, TEXT("décision 3 : le TCS est en service (option_tcs = 1)"));
			E.Verifier(O.bESC == V->GetAntiDerapage() && D->Aids.bGameEsc == V->GetAntiDerapage(), TEXT("ESC du joueur et anti-dérapage du jeu d'accord au départ"));
			E.Verifier(FMath::IsNearlyEqual(C->UnknownMaterialGrip, HotPointVoitureDVK::AdherenceSolSansMatiere()) && FMath::IsNearlyEqual(C->UnknownMaterialGrip, AdherenceAttendue),
				TEXT("décision 4 : la voiture pose UnknownMaterialGrip = adherence_sol_sans_matiere (0,9)"));
			return true;
		} });

		Etapes.Add({ TEXT("Tab"),
			[](FEssai& E)
			{
				E.Verifier(E.V()->ChoisirVoiture(AutreVoiture), FString::Printf(TEXT("Tab : la voiture devient %s"), AutreVoiture));
			},
			[](FEssai& E)
			{
				if (E.Depuis < 0.5)
				{
					return false;
				}
				AHotPointVoiture* V = E.V();
				const UDVKVehicleDataAsset* D = V->GetConduite()->VehicleData;
				const float Masse = V->GetCorps()->GetMass();
				const FVector Inertie = V->GetCorps()->GetInertiaTensor();
				E.Ecrire(FString::Printf(TEXT("Tab : %s, masse du corps %.1f kg (tableau : %.1f kg ; avant : %.1f kg), inertie (%.0f ; %.0f ; %.0f) kg·cm² (avant X %.0f, Z %.0f)"),
					*V->GetInfoVoiture().Ligne.ToString(), Masse, D ? D->MassKg : -1.f, E.M(TEXT("masse0")), Inertie.X, Inertie.Y, Inertie.Z, E.M(TEXT("ix0")), E.M(TEXT("iz0"))));
				E.Verifier(D && V->GetInfoVoiture().Ligne == FName(AutreVoiture), TEXT("Tab : la voiture du plugin a changé"));
				E.Verifier(D && FMath::Abs(Masse - D->MassKg) <= 0.01f * D->MassKg && FMath::Abs(Masse - E.M(TEXT("masse0"))) > 10.0,
					TEXT("Tab : ApplyVehicleDataToBody repose la masse de la nouvelle voiture (à 1 % près, différente de la T40)"));
				E.Verifier(FMath::Abs(Inertie.Z - E.M(TEXT("iz0"))) > 0.01 * FMath::Abs(E.M(TEXT("iz0"))), TEXT("Tab : l'inertie du corps a changé"));
				E.Verifier(D && D->Aids.bGameEsc == V->GetAntiDerapage() && V->GetConduite()->PlayerOptions.bTCS, TEXT("Tab : la nouvelle voiture garde l'anti-dérapage et les options du joueur"));
				return true;
			} });

		Etapes.Add({ TEXT("F6"), nullptr, [](FEssai& E)
		{
			AHotPointVoiture* V = E.V();
			const UDVKVehicleComponent* C = V->GetConduite();
			V->DefinirAntiDerapage(false);
			const bool bCoupe = !C->VehicleData->Aids.bGameEsc && !C->PlayerOptions.bESC && !V->GetAntiDerapage();
			V->DefinirAntiDerapage(true);
			const bool bRemis = C->VehicleData->Aids.bGameEsc && C->PlayerOptions.bESC && V->GetAntiDerapage();
			E.Ecrire(FString::Printf(TEXT("F6 : coupé → bGameEsc %d, bESC %d ; remis → bGameEsc %d, bESC %d ; TCS gardé %d"), !bCoupe, !bCoupe, bRemis, bRemis, C->PlayerOptions.bTCS));
			E.Verifier(bCoupe, TEXT("F6 coupé : Aids.bGameEsc et PlayerOptions.bESC faux ensemble"));
			E.Verifier(bRemis, TEXT("F6 remis : Aids.bGameEsc et PlayerOptions.bESC vrais ensemble"));
			E.Verifier(C->PlayerOptions.bTCS && C->PlayerOptions.bABS, TEXT("F6 ne touche pas aux autres options du joueur"));
			return true;
		} });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02sFusionTest, "HotPoint.T02s.Fusion", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02sFusionTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02s;
	UWorld* Monde = CreerMonde(this, false);
	if (!Monde)
	{
		return false;
	}
	FBanc Banc;
	if (!Banc.Ouvrir(this, Monde))
	{
		return false;
	}

	// 1. le serveur : le pas complet, à l'arrêt, pédale à fond
	if (UDVKVehicleComponent* Serveur = Banc.Creer(VoitureDepart, TEXT("Serveur")))
	{
		FCorps Corps = FBanc::CorpsAuSol(Serveur);
		Serveur->SetThrottleInput(1.f);
		// le couple est lu au premier pas : la T40 arcade du 03/11 fait patiner ses roues et touche son limiteur avant 1/6 s ; là, le
		// carburant est coupé (couple 0) et la mesure ne dit plus si le moteur pousse
		FBanc::Avancer(Serveur, Corps, 1, false);
		const float CoupleDepart = Serveur->GetTelemetry().EngineTorqueNm;
		const float RegimeDepart = Serveur->GetTelemetry().EngineRpm;
		FBanc::Avancer(Serveur, Corps, 59, false);
		float Rotation = 0.f;
		for (int32 Roue = 0; Roue < 4; ++Roue)
		{
			Rotation = FMath::Max(Rotation, Serveur->GetWheelState(Roue).AngularVelocity);
		}
		const FDVKTelemetry& T = Serveur->GetTelemetry();
		Banc.Ecrire(FString::Printf(TEXT("serveur (pas complet), à l'arrêt, pédale à fond : au premier pas couple du moteur %.0f N·m, %.0f tr/min ; à 1 s couple %.0f N·m, %.0f tr/min, roue la plus rapide %.1f rad/s, force en long %.0f N, vers le haut %.0f N"),
			CoupleDepart, RegimeDepart, T.EngineTorqueNm, T.EngineRpm, Rotation, Corps.Force.X / 100.f, Corps.Force.Z / 100.f));
		TestTrue(TEXT("Fusion : serveur : SimulateStep(…, false) fait le pas complet (le moteur pousse)"), CoupleDepart > 0.f && RegimeDepart > 0.f);
		TestTrue(TEXT("Fusion : serveur : les roues motrices tournent et les pneus poussent la voiture vers l'avant"), Rotation > 1.f && Corps.Force.X > 100.f * 100.f);
	}

	// 2. la copie d'un invité : les ressorts seuls, à l'arrêt, pédale à fond
	if (UDVKVehicleComponent* Copie = Banc.Creer(VoitureDepart, TEXT("Copie")))
	{
		FCorps Corps = FBanc::CorpsAuSol(Copie);
		Copie->SetThrottleInput(1.f);
		FBanc::Avancer(Copie, Corps, 60, true);
		float Rotation = 0.f;
		for (int32 Roue = 0; Roue < 4; ++Roue)
		{
			Rotation = FMath::Max(Rotation, FMath::Abs(Copie->GetWheelState(Roue).AngularVelocity));
		}
		const FDVKTelemetry& T = Copie->GetTelemetry();
		Banc.Ecrire(FString::Printf(TEXT("copie (ressorts seuls), à l'arrêt, pédale à fond, 1 s : couple du moteur %.0f N·m, %.0f tr/min, roue la plus rapide %.3f rad/s, force en long %.2f N, de côté %.2f N, vers le haut %.0f N"),
			T.EngineTorqueNm, T.EngineRpm, Rotation, Corps.Force.X / 100.f, Corps.Force.Y / 100.f, Corps.Force.Z / 100.f));
		TestTrue(TEXT("Fusion : copie : SimulateStep(…, true) ne fait pas tourner le moteur (télémétrie du moteur jamais remplie)"), T.EngineTorqueNm == 0.f && T.EngineRpm == 0.f);
		TestTrue(TEXT("Fusion : copie : aucune force des pneus (en long et de côté) et les roues ne tournent pas"),
			FMath::Abs(Corps.Force.X) < 100.f && FMath::Abs(Corps.Force.Y) < 100.f && Rotation < 1.e-3f);
		TestTrue(TEXT("Fusion : copie : la caisse est portée par ses ressorts (force vers le haut)"), Corps.Force.Z > 1000.f * 100.f);

		// lancée à 72 km/h, pédale relâchée : la seule force en long de la copie est la traînée de l'air (ni frein moteur, ni pneus)
		const UDVKVehicleDataAsset* D = Copie->VehicleData;
		const float Vms = 20.f;
		const float Trainee = 0.5f * D->Aerodynamics.AirDensity * D->Aerodynamics.DragCd * D->Aerodynamics.DragAreaM2 * Vms * Vms;
		Copie->SetThrottleInput(0.f);
		Copie->SetInitialSpeedKph(Vms * 3.6f);
		Corps.Vitesse = FVector(Vms * 100.f, 0.f, 0.f);
		FBanc::Avancer(Copie, Corps, 90, true);
		const float FxCopie = Corps.Force.X / 100.f;

		UDVKVehicleComponent* Serveur2 = Banc.Creer(VoitureDepart, TEXT("Serveur2"));
		float FxServeur = 0.f;
		if (Serveur2)
		{
			FCorps CorpsS = FBanc::CorpsAuSol(Serveur2);
			CorpsS.Vitesse = Corps.Vitesse;
			Serveur2->SetInitialSpeedKph(Vms * 3.6f);
			FBanc::Avancer(Serveur2, CorpsS, 60, false);
			for (int32 I = 0; I < 30; ++I)
			{
				CorpsS.Vider();
				Serveur2->SimulateStep(Pas, CorpsS, false);
				FxServeur += CorpsS.Force.X / 100.f / 30.f;
			}
		}
		Banc.Ecrire(FString::Printf(TEXT("à 72 km/h, pédale relâchée : force en long de la copie %.1f N (traînée de l'air seule : %.1f N) ; du serveur (pas complet) %.1f N en moyenne"),
			FxCopie, -Trainee, FxServeur));
		TestTrue(TEXT("Fusion : copie lancée : la seule force en long est la traînée de l'air (ni frein moteur ni pneus, à 1 % près)"),
			Trainee > 1.f && FMath::Abs(FxCopie + Trainee) <= 0.01f * Trainee + 1.f);
		TestTrue(TEXT("Fusion : serveur lancé : le pas complet freine plus que l'air seul (frein moteur, pneus)"), Serveur2 && FxServeur < -Trainee - 50.f);
	}

	// 2 bis. (04/11) une voiture en première qui recule, pédales relâchées (après une marche arrière) : le frein moteur la retient, il
	// pousse vers l'avant. Avant la correction du plugin (DVKVehicleComponent.cpp, EngineBrakeSign), il poussait dans le sens du recul :
	// sur le plat, la T40 repartait seule en arrière jusqu'à 70 km/h en 30 s.
	if (UDVKVehicleComponent* Recul = Banc.Creer(VoitureDepart, TEXT("Recul")))
	{
		const UDVKVehicleDataAsset* D = Recul->VehicleData;
		const float Vms = 10.f;
		const float Trainee = 0.5f * D->Aerodynamics.AirDensity * D->Aerodynamics.DragCd * D->Aerodynamics.DragAreaM2 * Vms * Vms;
		FCorps Corps = FBanc::CorpsAuSol(Recul);
		Corps.Vitesse = FVector(-Vms * 100.f, 0.f, 0.f);
		Recul->SetGear(1);
		Recul->SetThrottleInput(0.f);
		FBanc::Avancer(Recul, Corps, 60, false);
		float Fx = 0.f;
		for (int32 I = 0; I < 30; ++I)
		{
			Corps.Vider();
			Recul->SimulateStep(Pas, Corps, false);
			Fx += Corps.Force.X / 100.f / 30.f;
		}
		Banc.Ecrire(FString::Printf(TEXT("en première, reculant à %.0f km/h, pédales relâchées : rapport %d, %.0f tr/min, force en long %.1f N en moyenne (traînée de l'air seule : +%.1f N)"),
			Vms * 3.6f, Recul->GetTelemetry().Gear, Recul->GetTelemetry().EngineRpm, Fx, Trainee));
		TestTrue(TEXT("Fusion : en première en reculant, pédales relâchées : le frein moteur retient la voiture (force vers l'avant, plus que l'air seul)"),
			Fx > Trainee + 200.f);
	}

	// 3. l'anti-dérapage du jeu (bGameEsc, notre ajout) : il freine en survirage seulement en service, rien tout droit
	if (UDVKVehicleComponent* Esc = Banc.Creer(VoitureDepart, TEXT("AntiDerapage")))
	{
		UDVKVehicleDataAsset* D = Esc->VehicleData;
		FCorps Corps = FBanc::CorpsAuSol(Esc);
		Esc->SetInitialSpeedKph(72.f);
		D->Aids.bGameEsc = true;
		FBanc::Survirage(Corps, Esc, 2000.f, 300.f);
		FBanc::Avancer(Esc, Corps, 40, false);
		const float EnService = Esc->GetTelemetry().GameEscActivity;
		D->Aids.bGameEsc = false;
		FBanc::Avancer(Esc, Corps, 5, false);
		const float Coupe = Esc->GetTelemetry().GameEscActivity;
		D->Aids.bGameEsc = true;
		Corps.Vitesse = FVector(2000.f, 0.f, 0.f);
		Corps.Rotation = FVector::ZeroVector;
		FBanc::Avancer(Esc, Corps, 40, false);
		const float ToutDroit = Esc->GetTelemetry().GameEscActivity;
		Banc.Ecrire(FString::Printf(TEXT("anti-dérapage du jeu : survirage (l'arrière part de côté à 72 km/h) : freinage %.2f en service, %.2f coupé ; tout droit, en service : %.2f"),
			EnService, Coupe, ToutDroit));
		TestTrue(TEXT("Fusion : anti-dérapage en service : il freine en survirage (GameEscActivity > 0,5)"), EnService > 0.5f);
		TestTrue(TEXT("Fusion : anti-dérapage coupé : aucun freinage en survirage"), Coupe == 0.f);
		TestTrue(TEXT("Fusion : anti-dérapage en service, tout droit : aucun freinage"), ToutDroit == 0.f);
	}
	EcrireBilan(TEXT("fusion_banc"), Banc.Bilan);
	Banc.Fermer();

	// 4. dans une partie (conduite du pack) : masse et inertie après Tab, F6, options du joueur, adhérence du sol
	AHotPointVoiture::ForcerModePourEssai(true);
	LancerSolo(this, TEXT("fusion"), &PreparerVoiture, &HotPointT02sFusion::Construire);
	return true;
}

// ============================================================================================================
// HotPoint.T02s.Sol
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02sSolTest, "HotPoint.T02s.Sol", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02sSolTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02s;
	// la valeur de Data/VoitureDVK.csv, lue par le jeu et par l'essai lui-même
	FString Texte;
	float DuFichier = -1.f;
	if (FFileHelper::LoadFileToString(Texte, *FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data/VoitureDVK.csv"))))
	{
		const FCsvParser Lecteur(Texte);
		for (const TArray<const TCHAR*>& Rang : Lecteur.GetRows())
		{
			if (Rang.Num() >= 2 && FCString::Strcmp(Rang[0], TEXT("adherence_sol_sans_matiere")) == 0)
			{
				DuFichier = FCString::Atof(Rang[1]);
			}
		}
	}
	const float Lue = HotPointVoitureDVK::AdherenceSolSansMatiere();
	AddInfo(FString::Printf(TEXT("adherence_sol_sans_matiere : %.3f dans Data/VoitureDVK.csv, %.3f lue par le jeu"), DuFichier, Lue));
	TestTrue(TEXT("Sol : Data/VoitureDVK.csv donne adherence_sol_sans_matiere = 0,9 (décision 4), lue telle quelle par le jeu"),
		FMath::IsNearlyEqual(DuFichier, AdherenceAttendue) && FMath::IsNearlyEqual(Lue, DuFichier));

	UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
	FBanc Banc;
	if (!TestNotNull(TEXT("Nouvelle carte de test"), Monde) || !Banc.Ouvrir(this, Monde))
	{
		return false;
	}
	UDVKVehicleComponent* C = Banc.Creer(VoitureDepart, TEXT("Sol"));
	if (!C)
	{
		Banc.Fermer();
		return false;
	}
	// des matériaux physiques créés par l'essai (le plugin les reconnaît à leur nom) ; celui du moteur pour les surfaces sans matériau
	UPhysicalMaterial* Absent = NewObject<UPhysicalMaterial>(Banc.Acteur, TEXT("PhysicalMaterial_EssaiT02s"));
	UPhysicalMaterial* Bitume = NewObject<UPhysicalMaterial>(Banc.Acteur, TEXT("PhysicalMaterial_Tarmac"));
	UPhysicalMaterial* Terre = NewObject<UPhysicalMaterial>(Banc.Acteur, TEXT("PhysicalMaterial_Dirt"));
	UPhysicalMaterial* DuMoteur = GEngine ? GEngine->DefaultPhysMaterial.Get() : nullptr;
	TestNotNull(TEXT("Sol : le matériau physique par défaut du moteur existe"), DuMoteur);
	const FDVKSurfaceGrip* GripBitume = C->GripByMaterialName.Find(FName(TEXT("PhysicalMaterial_Tarmac")));
	const FDVKSurfaceGrip* GripTerre = C->GripByMaterialName.Find(FName(TEXT("PhysicalMaterial_Dirt")));
	if (!TestTrue(TEXT("Sol : le bitume et la terre sont dans la table du plugin, DefaultPhysicalMaterial et le matériau de l'essai n'y sont pas"),
		GripBitume && GripTerre && !C->GripByMaterialName.Contains(FName(TEXT("PhysicalMaterial_EssaiT02s"))) && (!DuMoteur || !C->GripByMaterialName.Contains(DuMoteur->GetFName()))))
	{
		Banc.Fermer();
		return false;
	}
	auto Adherence = [C](UPhysicalMaterial* Matiere, float Mouille)
	{
		FCorps Corps = FBanc::CorpsAuSol(C);
		Corps.Matiere = Matiere;
		C->SetWetness(Mouille);
		FBanc::Avancer(C, Corps, 2, true);
		float Plus = 0.f;
		float Moins = 10.f;
		for (int32 Roue = 0; Roue < 4; ++Roue)
		{
			const FDVKWheelState W = C->GetWheelState(Roue);
			Plus = FMath::Max(Plus, W.bGrounded ? W.SurfaceGrip : -1.f);
			Moins = FMath::Min(Moins, W.bGrounded ? W.SurfaceGrip : -1.f);
		}
		return Plus == Moins ? Plus : -1.f;
	};
	struct FCas
	{
		const TCHAR* Nom;
		UPhysicalMaterial* Matiere;
		float Inconnu;
		float Mouille;
		float Attendu;
	};
	const FCas Cas[] = {
		{ TEXT("sol sans matériau physique"), nullptr, Lue, 0.f, AdherenceAttendue },
		{ TEXT("matériau absent de la table du plugin"), Absent, Lue, 0.f, AdherenceAttendue },
		{ TEXT("DefaultPhysicalMaterial du moteur"), DuMoteur, Lue, 0.f, AdherenceAttendue },
		{ TEXT("bitume (table du plugin)"), Bitume, Lue, 0.f, GripBitume->Dry },
		{ TEXT("terre (table du plugin)"), Terre, Lue, 0.f, GripTerre->Dry },
		{ TEXT("sans matériau, UnknownMaterialGrip changée par l'essai"), nullptr, AdherenceEssai, 0.f, AdherenceEssai },
		{ TEXT("matériau absent, UnknownMaterialGrip changée par l'essai"), Absent, AdherenceEssai, 0.f, AdherenceEssai },
		{ TEXT("DefaultPhysicalMaterial, UnknownMaterialGrip changée par l'essai"), DuMoteur, AdherenceEssai, 0.f, AdherenceEssai },
		{ TEXT("bitume, UnknownMaterialGrip changée par l'essai (la table ne change pas)"), Bitume, AdherenceEssai, 0.f, GripBitume->Dry },
		{ TEXT("matériau absent, mouillé (même valeur qu'au sec)"), Absent, AdherenceEssai, 1.f, AdherenceEssai },
		{ TEXT("bitume, mouillé (table du plugin)"), Bitume, AdherenceEssai, 1.f, GripBitume->Wet },
	};
	for (const FCas& Un : Cas)
	{
		if (!DuMoteur && FCString::Strstr(Un.Nom, TEXT("DefaultPhysicalMaterial")))
		{
			continue;
		}
		C->UnknownMaterialGrip = Un.Inconnu;
		const float Mesure = Adherence(Un.Matiere, Un.Mouille);
		Banc.Ecrire(FString::Printf(TEXT("sol : %s : adhérence des 4 roues %.3f (attendue %.3f)"), Un.Nom, Mesure, Un.Attendu));
		TestTrue(FString::Printf(TEXT("Sol : %s : adhérence %.3f (attendue %.3f ; jamais le 0,7 du paquet)"), Un.Nom, Mesure, Un.Attendu), FMath::IsNearlyEqual(Mesure, Un.Attendu, 1.e-4f));
	}
	C->SetWetness(0.f);
	EcrireBilan(TEXT("sol"), Banc.Bilan);
	Banc.Fermer();
	return true;
}

// ============================================================================================================
// HotPoint.T02s.Noms
// ============================================================================================================

namespace HotPointT02sNoms
{
	/** Les rangées d'un CSV (cases sans espaces au bord) ; faux s'il ne se lit pas */
	static bool LireCsv(const FString& Chemin, TArray<TArray<FString>>& Rangs)
	{
		FString Texte;
		if (!FFileHelper::LoadFileToString(Texte, *Chemin))
		{
			return false;
		}
		const FCsvParser Lecteur(Texte);
		for (const TArray<const TCHAR*>& Rang : Lecteur.GetRows())
		{
			TArray<FString>& Ligne = Rangs.AddDefaulted_GetRef();
			for (const TCHAR* Case : Rang)
			{
				Ligne.Add(FString(Case).TrimStartAndEnd());
			}
		}
		return true;
	}

	/** La première colonne d'un CSV, sans l'en-tête */
	static TSet<FString> Cles(const TArray<TArray<FString>>& Rangs)
	{
		TSet<FString> Sortie;
		for (int32 Index = 1; Index < Rangs.Num(); ++Index)
		{
			if (Rangs[Index].Num() > 0 && !Rangs[Index][0].IsEmpty())
			{
				Sortie.Add(Rangs[Index][0]);
			}
		}
		return Sortie;
	}

	static bool EstLettre(TCHAR Car)
	{
		return FChar::IsAlnum(Car) || Car == TEXT('_');
	}

	/** Le mot Mot est dans Texte, entier (ni lettre, ni chiffre, ni « _ » juste avant ou juste après) */
	static bool ContientMot(const FString& Texte, const FString& Mot)
	{
		int32 Depuis = 0;
		while (true)
		{
			const int32 Ici = Texte.Find(Mot, ESearchCase::CaseSensitive, ESearchDir::FromStart, Depuis);
			if (Ici == INDEX_NONE)
			{
				return false;
			}
			const int32 Apres = Ici + Mot.Len();
			if ((Ici == 0 || !EstLettre(Texte[Ici - 1])) && (Apres >= Texte.Len() || !EstLettre(Texte[Apres])))
			{
				return true;
			}
			Depuis = Ici + 1;
		}
	}

	/** Les noms de voitures du paquet écrits dans un texte : car_ suivi de 3 chiffres (et la suite du mot), Cotes_…, Thunderbolt_T40 */
	static TSet<FString> NomsDansTexte(const FString& Texte)
	{
		TSet<FString> Noms;
		for (const TCHAR* Debut : { TEXT("car_"), TEXT("Cotes_"), TEXT("Thunderbolt_") })
		{
			int32 Depuis = 0;
			while (true)
			{
				const int32 Ici = Texte.Find(Debut, ESearchCase::CaseSensitive, ESearchDir::FromStart, Depuis);
				if (Ici == INDEX_NONE)
				{
					break;
				}
				Depuis = Ici + 1;
				if (Ici > 0 && EstLettre(Texte[Ici - 1]))
				{
					continue;
				}
				int32 Fin = Ici;
				while (Fin < Texte.Len() && EstLettre(Texte[Fin]))
				{
					++Fin;
				}
				// un nom de fichier (« …_Config.json ») n'est pas un nom de voiture
				if (Fin + 1 < Texte.Len() && Texte[Fin] == TEXT('.') && FChar::IsAlpha(Texte[Fin + 1]))
				{
					continue;
				}
				const FString Mot = Texte.Mid(Ici, Fin - Ici);
				const FString Suite = Mot.Mid(FCString::Strlen(Debut));
				if (FCString::Strcmp(Debut, TEXT("car_")) == 0 && (Suite.Len() < 3 || !FChar::IsDigit(Suite[0]) || !FChar::IsDigit(Suite[1]) || !FChar::IsDigit(Suite[2])))
				{
					continue;
				}
				if (!Suite.IsEmpty())
				{
					Noms.Add(Mot);
				}
			}
		}
		return Noms;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02sNomsTest, "HotPoint.T02s.Noms", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02sNomsTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02sNoms;
	TArray<FString> Bilan;
	auto Noter = [this, &Bilan](const FString& Texte)
	{
		HotPointT02s::Ecrire(FString::Printf(TEXT("noms : %s"), *Texte));
		Bilan.Add(Texte);
	};
	const FString Projet = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
	const FString Plugin = Projet / TEXT("Plugins/DriftVehicleKit");
	TArray<TArray<FString>> Geometrie, Preglages, Renommage;
	if (!TestTrue(TEXT("Noms : les tableaux du plugin et Tools/dvk/noms_voitures.csv se lisent"),
		LireCsv(Plugin / TEXT("DVK_CarGeometry.csv"), Geometrie) && LireCsv(Plugin / TEXT("DVK_CarPresets.csv"), Preglages) && LireCsv(Projet / TEXT("Tools/dvk/noms_voitures.csv"), Renommage)))
	{
		return false;
	}
	const TSet<FString> Geo = Cles(Geometrie);
	const TSet<FString> Pre = Cles(Preglages);
	TArray<FString> Anciens;
	for (int32 Index = 1; Index < Renommage.Num(); ++Index)
	{
		if (Renommage[Index].Num() >= 2 && !Renommage[Index][0].IsEmpty())
		{
			Anciens.Add(Renommage[Index][0]);
			TestTrue(FString::Printf(TEXT("Noms : le nouveau nom %s (ancien %s) est dans la géométrie du plugin"), *Renommage[Index][1], *Renommage[Index][0]), Geo.Contains(Renommage[Index][1]));
			TestFalse(FString::Printf(TEXT("Noms : l'ancien nom %s n'est plus dans les tableaux du plugin"), *Renommage[Index][0]), Geo.Contains(Renommage[Index][0]) || Pre.Contains(Renommage[Index][0]));
		}
	}
	Noter(FString::Printf(TEXT("tableaux du plugin : %d voitures dans la géométrie, %d préréglages (%d colonnes) ; %d noms changés (Tools/dvk/noms_voitures.csv)"), Geo.Num(), Pre.Num(),
		Preglages.Num() > 0 ? Preglages[0].Num() : 0, Anciens.Num()));
	TestEqual(TEXT("Noms : Tools/dvk/noms_voitures.csv a ses 65 noms (fiche, choix 5)"), Anciens.Num(), 65);

	// 1. les noms lus dans Data/ : chacun dans les tableaux du plugin (ou DEFAUT) ; aucun ancien nom dans les cases de Data/ (sauf les colonnes
	//    de texte « source » et « Explication », qui citent les dossiers d'origine du pack)
	struct FFichier
	{
		const TCHAR* Chemin;
		bool bGeometrie;
		bool bPreglages;
	};
	const FFichier AvecNoms[] = {
		{ TEXT("Data/CamerasVoitures.csv"), true, true },
		// des préréglages hors de la géométrie (BosozokuScooter, Semi_Trailer, Base, Special, Test) : comme avant T02s, jamais construits
		{ TEXT("Data/VoitureDVK_Moteurs.csv"), false, true },
		// la voiture « Hideo » de car_046 : dans la géométrie, sans préréglage (comme avant T02s)
		{ TEXT("Data/DVK/cameras_datatable.csv"), true, false },
	};
	for (const FFichier& F : AvecNoms)
	{
		TArray<TArray<FString>> Rangs;
		if (!TestTrue(FString::Printf(TEXT("Noms : %s se lit"), F.Chemin), LireCsv(Projet / F.Chemin, Rangs)))
		{
			continue;
		}
		int32 Inconnus = 0;
		FString Liste;
		const TSet<FString> Lues = Cles(Rangs);
		for (const FString& Nom : Lues)
		{
			const bool bConnu = Nom == TEXT("DEFAUT") || ((!F.bGeometrie || Geo.Contains(Nom)) && (!F.bPreglages || Pre.Contains(Nom)));
			if (!bConnu)
			{
				++Inconnus;
				Liste += Nom + TEXT(" ");
			}
		}
		Noter(FString::Printf(TEXT("%s : %d noms, %d inconnus du plugin %s"), F.Chemin, Lues.Num(), Inconnus, *Liste));
		TestEqual(FString::Printf(TEXT("Noms : chaque nom de %s est dans les tableaux du plugin (%s)"), F.Chemin, *Liste), Inconnus, 0);
	}
	const FName VoitureDuDepart = HotPointVoitureDVK::VoitureDepart();
	TestTrue(FString::Printf(TEXT("Noms : la voiture du départ (Data/VoitureDVK.csv) %s est dans les deux tableaux"), *VoitureDuDepart.ToString()),
		Geo.Contains(VoitureDuDepart.ToString()) && Pre.Contains(VoitureDuDepart.ToString()));
	TArray<FString> FichiersData;
	IFileManager::Get().FindFiles(FichiersData, *(Projet / TEXT("Data/*.csv")), true, false);
	TArray<FString> Chemins;
	for (const FString& Nom : FichiersData)
	{
		Chemins.Add(Projet / TEXT("Data") / Nom);
	}
	TArray<FString> FichiersDVK;
	IFileManager::Get().FindFiles(FichiersDVK, *(Projet / TEXT("Data/DVK/*.csv")), true, false);
	for (const FString& Nom : FichiersDVK)
	{
		Chemins.Add(Projet / TEXT("Data/DVK") / Nom);
	}
	int32 AnciensData = 0;
	FString ListeData;
	for (const FString& Chemin : Chemins)
	{
		TArray<TArray<FString>> Rangs;
		if (!LireCsv(Chemin, Rangs) || Rangs.Num() == 0)
		{
			continue;
		}
		for (int32 R = 0; R < Rangs.Num(); ++R)
		{
			for (int32 Col = 0; Col < Rangs[R].Num(); ++Col)
			{
				const FString Entete = Rangs[0].IsValidIndex(Col) ? Rangs[0][Col] : FString();
				// 03/12 : « fichier » (Data/CarrosseriesLegeres.csv, TC1) garde le nom du fichier d'origine de chaque modèle : une provenance,
				// comme « source », jamais affichée
				if (Entete.Equals(TEXT("source"), ESearchCase::IgnoreCase) || Entete.Equals(TEXT("Explication"), ESearchCase::IgnoreCase)
					|| Entete.Equals(TEXT("fichier"), ESearchCase::IgnoreCase))
				{
					continue;
				}
				for (const FString& Ancien : Anciens)
				{
					if (ContientMot(Rangs[R][Col], Ancien))
					{
						++AnciensData;
						ListeData += FString::Printf(TEXT("%s:%d:%s "), *FPaths::GetCleanFilename(Chemin), R + 1, *Ancien);
					}
				}
			}
		}
	}
	Noter(FString::Printf(TEXT("Data/ : %d fichiers CSV lus, %d ancien(s) nom(s) %s"), Chemins.Num(), AnciensData, *ListeData));
	TestEqual(FString::Printf(TEXT("Noms : aucun ancien nom dans les cases de Data/ (%s)"), *ListeData), AnciensData, 0);

	// 2. les noms écrits dans les essais T02p, T02q, T02s, T02z : dans les deux tableaux ; aucun ancien nom
	for (const TCHAR* Essai : { TEXT("HotPointT02pTest.cpp"), TEXT("HotPointT02qTest.cpp"), TEXT("HotPointT02sTest.cpp"), TEXT("HotPointT02zTest.cpp") })
	{
		FString Texte;
		if (!TestTrue(FString::Printf(TEXT("Noms : Source/HotPoint/Tests/%s se lit"), Essai),
			FFileHelper::LoadFileToString(Texte, *(Projet / TEXT("Source/HotPoint/Tests") / Essai))))
		{
			continue;
		}
		const TSet<FString> Noms = NomsDansTexte(Texte);
		FString Inconnus;
		for (const FString& Nom : Noms)
		{
			if (!Geo.Contains(Nom) || !Pre.Contains(Nom))
			{
				Inconnus += Nom + TEXT(" ");
			}
		}
		FString Restes;
		for (const FString& Ancien : Anciens)
		{
			if (ContientMot(Texte, Ancien))
			{
				Restes += Ancien + TEXT(" ");
			}
		}
		Noter(FString::Printf(TEXT("%s : %d noms du paquet ; inconnus : %s ; anciens noms : %s"), Essai, Noms.Num(), Inconnus.IsEmpty() ? TEXT("aucun") : *Inconnus,
			Restes.IsEmpty() ? TEXT("aucun") : *Restes));
		TestTrue(FString::Printf(TEXT("Noms : chaque nom de voiture de %s est dans les deux tableaux du plugin (%s)"), Essai, *Inconnus), Inconnus.IsEmpty());
		TestTrue(FString::Printf(TEXT("Noms : aucun ancien nom dans %s (%s)"), Essai, *Restes), Restes.IsEmpty());
	}

	// 3. car_059 (police) et car_012 remises : sur les 84 colonnes, lues sans problème par le plugin, construites ; la T40 construite
	const int32 Colonnes = Preglages.Num() > 0 ? Preglages[0].Num() : 0;
	TestEqual(TEXT("Noms : DVK_CarPresets.csv a les 84 colonnes du paquet"), Colonnes, 84);
	for (const TArray<FString>& Rang : Preglages)
	{
		if (Rang.Num() > 0 && (Rang[0] == TEXT("car_059") || Rang[0] == TEXT("car_012")))
		{
			TestEqual(FString::Printf(TEXT("Noms : la ligne %s a %d cases"), *Rang[0], Colonnes), Rang.Num(), Colonnes);
		}
	}
	FString TextePreglages;
	FFileHelper::LoadFileToString(TextePreglages, *(Plugin / TEXT("DVK_CarPresets.csv")));
	UDataTable* Table = NewObject<UDataTable>(GetTransientPackage());
	Table->RowStruct = FDVKCarPresetRow::StaticStruct();
	const TArray<FString> Problemes = Table->CreateTableFromCSVString(TextePreglages);
	int32 ProblemesRemises = 0;
	for (const FString& Probleme : Problemes)
	{
		ProblemesRemises += Probleme.Contains(TEXT("car_059")) || Probleme.Contains(TEXT("car_012")) ? 1 : 0;
	}
	const FDVKCarPresetRow* Police = Table->FindRow<FDVKCarPresetRow>(TEXT("car_059"), TEXT("T02s"), false);
	const FDVKCarPresetRow* Douze = Table->FindRow<FDVKCarPresetRow>(TEXT("car_012"), TEXT("T02s"), false);
	Noter(FString::Printf(TEXT("DVK_CarPresets.csv lu par le plugin : %d lignes, %d problème(s) en tout (premier : %s), %d sur car_059 / car_012 ; car_059 « %s », %.0f kg ; car_012 %.0f kg"),
		Table->GetRowMap().Num(), Problemes.Num(), Problemes.Num() > 0 ? *Problemes[0] : TEXT("aucun"), ProblemesRemises, Police ? *Police->DisplayName : TEXT("ABSENTE"),
		Police ? Police->MassKg : -1.f, Douze ? Douze->MassKg : -1.f));
	TestTrue(TEXT("Noms : car_059 (police) et car_012 sont lues par le plugin, sans problème"), Police && Douze && ProblemesRemises == 0);
	TestTrue(TEXT("Noms : car_059 est la voiture de police (DisplayName « Police »)"), Police && Police->DisplayName == TEXT("Police"));
	for (const TCHAR* Ligne : { TEXT("car_059"), TEXT("car_012"), HotPointT02s::VoitureDepart })
	{
		FHotPointVoitureDVKInfo Info;
		FString Erreur;
		const UDVKVehicleDataAsset* Donnees = HotPointVoitureDVK::Construire(FName(Ligne), HotPointT02s::CentreBoiteCm, Info, Erreur);
		Noter(FString::Printf(TEXT("%s : %s (%s, %.0f kg, %d cylindres) %s"), Ligne, Donnees ? TEXT("construite") : TEXT("PAS CONSTRUITE"), *Info.Nom, Donnees ? Donnees->MassKg : -1.f,
			Info.Cylindres, *Erreur));
		TestTrue(FString::Printf(TEXT("Noms : %s se construit avec les tableaux du plugin"), Ligne), Donnees != nullptr && Donnees->MassKg > 100.f);
	}
	HotPointT02s::EcrireBilan(TEXT("noms"), Bilan);
	return true;
}

// ============================================================================================================
// HotPoint.T02s.Derive
// ============================================================================================================

namespace HotPointT02sDerive
{
	using namespace HotPointT02s;

	/** Vitesse visée avant la dérive [km/h] ; la dérive doit commencer en DeriveMaxS au plus [s] */
	constexpr float ElanKmh = 100.f;
	constexpr double DeriveMaxS = 6.0;

	/** Élan jusqu'à ElanKmh, puis frein à main et volant à fond jusqu'à ce que le score de dérive du plugin ait une série en cours */
	static void AjouterDerive(TArray<FEtape>& Etapes, const FString& Nom)
	{
		Etapes.Add({ FString::Printf(TEXT("élan %s"), *Nom), [](FEssai& E) { E.Commander(1.f, 0.f, 0.f, false); },
			[](FEssai& E) { return E.V()->GetVitesseKmh() >= ElanKmh; } });
		Etapes.Add({ FString::Printf(TEXT("dérive %s"), *Nom), [](FEssai& E) { E.Commander(0.f, 0.f, 1.f, true); },
			[Nom](FEssai& E)
			{
				const UDVKDriftScoreComponent* D = E.Derive();
				if (D && D->IsDrifting() && D->GetChainScore() > 0.f)
				{
					E.Ecrire(FString::Printf(TEXT("dérive %s : série en cours après %.2f s : %.0f points, multiplicateur %.1f, total %.0f, à %.0f km/h, glisse %.0f °"), *Nom, E.Depuis,
						D->GetChainScore(), D->GetMultiplier(), D->GetTotalScore(), E.V()->GetVitesseKmh(), E.V()->GetGlisseDeg()));
					return true;
				}
				if (E.Depuis > DeriveMaxS)
				{
					E.Verifier(false, FString::Printf(TEXT("dérive %s : une série de dérive commence en %.0f s (frein à main et volant à fond depuis %.0f km/h)"), *Nom, DeriveMaxS, ElanKmh));
					return true;
				}
				return false;
			} });
	}

	static void Construire(TArray<FEtape>& Etapes)
	{
		Etapes.Add({ TEXT("posée"), [](FEssai& E)
			{
				// l'anti-dérapage du jeu coupé : il n'est pas l'objet de cet essai, et il retient la glisse
				E.V()->DefinirAntiDerapage(false);
			},
			[](FEssai& E) { return E.Depuis > 1.0; } });
		AjouterDerive(Etapes, TEXT("1"));
		Etapes.Add({ TEXT("R"), nullptr, [](FEssai& E)
		{
			UDVKDriftScoreComponent* D = E.Derive();
			if (!E.Verifier(D != nullptr, TEXT("le score de dérive du plugin est sur la voiture")))
			{
				return true;
			}
			if (E.M(TEXT("r")) == 0.0)
			{
				E.M(TEXT("r")) = 1.0;
				E.M(TEXT("total")) = D->GetTotalScore();
				E.M(TEXT("serie")) = D->GetChainScore();
				// ce que fait la touche R (UHotPointTourEssai::Retour) : la voiture reposée au départ
				E.Commander(0.f, 0.f, 0.f, false);
				E.V()->Teleporter(FTransform(FRotator::ZeroRotator, Depart), 0.f);
				E.Ecrire(FString::Printf(TEXT("R : série de %.0f points en cours, total %.0f avant ; juste après : série %.0f, en dérive %d, total %.0f"), E.M(TEXT("serie")), E.M(TEXT("total")),
					D->GetChainScore(), D->IsDrifting(), D->GetTotalScore()));
				E.Verifier(D->GetTotalScore() == E.M(TEXT("total")) && D->GetChainScore() == 0.f && !D->IsDrifting(),
					TEXT("R : la série en cours est perdue, rien n'est encaissé (LoseChain)"));
				return false;
			}
			if (E.Depuis < 1.0)
			{
				return false;
			}
			const int32 Tableau = E.V()->GetTableau().DeriveTotale;
			E.Ecrire(FString::Printf(TEXT("R : 1 s après, total du plugin %.0f, au tableau de bord %d"), D->GetTotalScore(), Tableau));
			E.Verifier(D->GetTotalScore() == E.M(TEXT("total")) && Tableau == FMath::RoundToInt(E.M(TEXT("total"))), TEXT("R : le total de dérive (plugin et tableau de bord) n'a pas bougé"));
			return true;
		} });
		AjouterDerive(Etapes, TEXT("2"));
		Etapes.Add({ TEXT("F7"), nullptr, [](FEssai& E)
		{
			UDVKDriftScoreComponent* D = E.Derive();
			if (!D)
			{
				return true;
			}
			const float Total = D->GetTotalScore();
			const float Serie = D->GetChainScore();
			E.V()->DefinirModeConduite(EHotPointModeConduite::Poursuite);
			E.Ecrire(FString::Printf(TEXT("F7 : série de %.0f points en cours, total %.0f ; après le passage à la conduite neuve : série %.0f, total %.0f"), Serie, Total, D->GetChainScore(), D->GetTotalScore()));
			E.Verifier(E.V()->GetModeConduite() == EHotPointModeConduite::Poursuite, TEXT("F7 : la conduite neuve est en service"));
			E.Verifier(D->GetTotalScore() == Total && D->GetChainScore() == 0.f && !D->IsDrifting(), TEXT("F7 : la série en cours est perdue, rien n'est encaissé (LoseChain)"));
			E.V()->DefinirModeConduite(EHotPointModeConduite::Pack);
			E.Commander(0.f, 1.f, 0.f, false);
			return true;
		} });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02sDeriveTest, "HotPoint.T02s.Derive", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02sDeriveTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02s;
	UWorld* Monde = CreerMonde(this, false);
	FBanc Banc;
	if (!Monde || !Banc.Ouvrir(this, Monde))
	{
		return false;
	}
	// sans physique : une glisse de l'arrière tenue ; le score de dérive du plugin la compte (son pas appelé par l'essai, après chaque pas)
	UDVKVehicleComponent* C = Banc.Creer(VoitureDepart, TEXT("Derive"));
	UDVKDriftScoreComponent* D = C ? NewObject<UDVKDriftScoreComponent>(Banc.Acteur, TEXT("ScoreDerive")) : nullptr;
	if (D)
	{
		D->PrimaryComponentTick.bStartWithTickEnabled = false;
		D->Vehicle = C;
		D->RegisterComponent();
		D->SetComponentTickEnabled(false);
		FCorps Corps = FBanc::CorpsAuSol(C);
		C->SetInitialSpeedKph(54.f);
		auto Glisser = [&](double Secondes)
		{
			FBanc::Survirage(Corps, C, 1500.f, 400.f);
			for (int32 I = 0; I < FMath::RoundToInt(Secondes / Pas); ++I)
			{
				Corps.Vider();
				C->SimulateStep(Pas, Corps, false);
				D->TickComponent(Pas, LEVELTICK_All, nullptr);
			}
		};
		Glisser(2.0);
		const float Serie1 = D->GetChainScore();
		const bool bEnDerive1 = D->IsDrifting();
		const float Total0 = D->GetTotalScore();
		D->LoseChain();
		const float TotalPerdu = D->GetTotalScore();
		Banc.Ecrire(FString::Printf(TEXT("dérive (sans physique) : angle de l'essieu arrière %.0f °, %.0f km/h : série %.0f points (en dérive %d), total %.0f ; LoseChain → série %.0f, en dérive %d, total %.0f"),
			C->GetTelemetry().RearAxleDriftAngleDeg, C->GetTelemetry().SpeedKph, Serie1, bEnDerive1, Total0, D->GetChainScore(), D->IsDrifting(), TotalPerdu));
		TestTrue(TEXT("Dérive : la glisse de l'arrière tenue 2 s fait une série de dérive"), bEnDerive1 && Serie1 > 0.f);
		TestTrue(TEXT("Dérive : LoseChain jette la série (à 0, plus en dérive) sans rien encaisser"), D->GetChainScore() == 0.f && !D->IsDrifting() && TotalPerdu == Total0);
		Glisser(2.0);
		const float Serie2 = D->GetChainScore();
		D->BreakChain();
		Banc.Ecrire(FString::Printf(TEXT("dérive (sans physique) : nouvelle série %.0f points ; BreakChain → total %.0f (l'essai voit la différence)"), Serie2, D->GetTotalScore()));
		TestTrue(TEXT("Dérive : à côté, BreakChain encaisse la série (le total monte de la série arrondie)"), Serie2 > 0.f && D->GetTotalScore() == Total0 + FMath::RoundToFloat(Serie2));
	}
	TestNotNull(TEXT("Dérive : le banc a son score de dérive"), D);
	EcrireBilan(TEXT("derive_banc"), Banc.Bilan);
	Banc.Fermer();

	// dans une partie (conduite du pack) : une vraie dérive, puis R ; une autre, puis F7
	AHotPointVoiture::ForcerModePourEssai(true);
	LancerSolo(this, TEXT("derive"), &PreparerVoiture, &HotPointT02sDerive::Construire);
	return true;
}

// ============================================================================================================
// HotPoint.T02s.Turbo
// ============================================================================================================

namespace HotPointT02sTurbo
{
	using namespace HotPointT02s;

	/** Chaque course part de cette vitesse (la T40 en 4e : la nitro y pousse vraiment, T02z) [km/h] ; la mesure, après Calme, dure Duree [s] */
	constexpr float ElanKmh = 190.f;
	constexpr double CalmeS = 0.25, DureeS = 2.0;
	/** Avec la nitro à pédale à fond, au moins ce gain de vitesse sur la même course sans la touche [km/h] */
	constexpr double GainPleinKmh = 1.0;

	struct FCas
	{
		const TCHAR* Nom;
		float Reserve;
		float Pedale;
		bool bTouche;
		bool bCasse;
		bool bAttendu;
		/** La course sans la touche à comparer (vrai attendu : la voiture accélère plus fort), -1 : aucune */
		int32 Comparer;
	};
	static const FCas Cas[] = {
		{ TEXT("réserve 5 %, touche, pédale à fond"), 5.f, 1.f, true, false, false, -1 },
		{ TEXT("réserve 50 %, touche, pédale 0"), 50.f, 0.f, true, false, false, -1 },
		{ TEXT("réserve 50 %, sans la touche, pédale 0,05"), 50.f, 0.05f, false, false, false, -1 },
		{ TEXT("réserve 50 %, touche, pédale 0,05"), 50.f, 0.05f, true, false, true, 2 },
		{ TEXT("réserve 50 %, sans la touche, pédale à fond"), 50.f, 1.f, false, false, false, -1 },
		{ TEXT("réserve 50 %, touche, pédale à fond"), 50.f, 1.f, true, false, true, 4 },
		{ TEXT("moteur cassé, réserve 50 %, touche, pédale à fond"), 50.f, 1.f, true, true, false, -1 },
	};

	static FString Cle(int32 Index, const TCHAR* Quoi)
	{
		return FString::Printf(TEXT("%d_%s"), Index, Quoi);
	}

	static void Construire(TArray<FEtape>& Etapes)
	{
		Etapes.Add({ TEXT("posée"), nullptr, [](FEssai& E) { return E.Depuis > 1.0; } });
		for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Cas)); ++Index)
		{
			Etapes.Add({ Cas[Index].Nom,
				[Index](FEssai& E)
				{
					const FCas& Un = Cas[Index];
					AHotPointVoiture* V = E.V();
					UDVKVehicleComponent* C = V->GetConduite();
					// comme neuve (moteur, nitro pleine, pneus chauds), lancée à ElanKmh, puis la réserve voulue
					C->ApplyVehicleDataToBody();
					C->SetTireTemperatureC(85.f);
					V->Teleporter(FTransform(FRotator::ZeroRotator, Depart), ElanKmh / 0.036f);
					C->AddNitroPercent(Un.Reserve - 100.f);
					V->DefinirMoteurCasse(Un.bCasse);
					E.Commander(Un.Pedale, 0.f, 0.f, false, Un.bTouche);
					E.M(*Cle(Index, TEXT("vrai"))) = 0.0;
					E.M(*Cle(Index, TEXT("faux"))) = 0.0;
					E.M(*Cle(Index, TEXT("hors_regle"))) = 0.0;
					E.M(*Cle(Index, TEXT("v0"))) = -1.0;
					E.M(*Cle(Index, TEXT("reserve_min"))) = 1.0;
					E.M(*Cle(Index, TEXT("reserve_max"))) = 0.0;
				},
				[Index](FEssai& E)
				{
					const FCas& Un = Cas[Index];
					AHotPointVoiture* V = E.V();
					E.Commander(Un.Pedale, 0.f, 0.f, false, Un.bTouche);
					if (E.Depuis < CalmeS)
					{
						return false;
					}
					if (E.M(*Cle(Index, TEXT("v0"))) < 0.0)
					{
						E.M(*Cle(Index, TEXT("v0"))) = V->GetVitesseKmh();
					}
					const FDVKTelemetry& T = V->GetConduite()->GetTelemetry();
					const bool bTurbo = V->GetTableau().bTurbo;
					E.M(*Cle(Index, bTurbo ? TEXT("vrai") : TEXT("faux"))) += 1.0;
					// la règle elle-même, à chaque image (une réserve à 10 % tout juste est laissée de côté : l'arrondi ne dit pas de quel côté elle est)
					const bool bRegle = !V->EstMoteurCasse() && Un.bTouche && T.NitroRemaining >= 0.1f && Un.Pedale > 0.f;
					if (FMath::Abs(T.NitroRemaining - 0.1f) > 0.002f && bTurbo != bRegle)
					{
						E.M(*Cle(Index, TEXT("hors_regle"))) += 1.0;
					}
					E.M(*Cle(Index, TEXT("reserve_min"))) = FMath::Min(E.M(*Cle(Index, TEXT("reserve_min"))), static_cast<double>(T.NitroRemaining));
					E.M(*Cle(Index, TEXT("reserve_max"))) = FMath::Max(E.M(*Cle(Index, TEXT("reserve_max"))), static_cast<double>(T.NitroRemaining));
					if (E.Depuis < CalmeS + DureeS)
					{
						return false;
					}
					const double Gain = V->GetVitesseKmh() - E.M(*Cle(Index, TEXT("v0")));
					E.M(*Cle(Index, TEXT("gain"))) = Gain;
					const int32 Vrai = FMath::RoundToInt(E.M(*Cle(Index, TEXT("vrai"))));
					const int32 Faux = FMath::RoundToInt(E.M(*Cle(Index, TEXT("faux"))));
					E.Ecrire(FString::Printf(TEXT("%s : bTurbo vrai %d image(s), faux %d ; hors de la règle %.0f ; réserve %.3f à %.3f ; de %.1f à %.1f km/h en %.1f s (%+.2f km/h), rapport %d"), Un.Nom, Vrai, Faux,
						E.M(*Cle(Index, TEXT("hors_regle"))), E.M(*Cle(Index, TEXT("reserve_min"))), E.M(*Cle(Index, TEXT("reserve_max"))), E.M(*Cle(Index, TEXT("v0"))), V->GetVitesseKmh(), DureeS,
						Gain, T.Gear));
					E.Verifier(Un.bAttendu ? Faux == 0 && Vrai > 0 : Vrai == 0 && Faux > 0,
						FString::Printf(TEXT("%s : bTurbo %s à chaque image (vrai %d, faux %d)"), Un.Nom, Un.bAttendu ? TEXT("vrai") : TEXT("faux"), Vrai, Faux));
					E.Verifier(E.M(*Cle(Index, TEXT("hors_regle"))) == 0.0, FString::Printf(TEXT("%s : bTurbo suit la règle de la nouvelle nitro à chaque image"), Un.Nom));
					if (Un.Comparer >= 0)
					{
						const double Sans = E.M(*Cle(Un.Comparer, TEXT("gain")));
						const double Marge = Un.Pedale >= 1.f ? GainPleinKmh : 0.0;
						E.Ecrire(FString::Printf(TEXT("%s : %+.2f km/h, sans la touche %+.2f km/h (écart %+.2f km/h)"), Un.Nom, Gain, Sans, Gain - Sans));
						E.Verifier(Gain > Sans + Marge, FString::Printf(TEXT("%s : bTurbo vrai et la voiture accélère plus fort qu'avec la touche relâchée (%+.2f contre %+.2f km/h)"), Un.Nom, Gain, Sans));
					}
					V->DefinirMoteurCasse(false);
					return true;
				} });
		}
		Etapes.Add({ TEXT("fin"), [](FEssai& E) { E.Commander(0.f, 1.f, 0.f, false); }, [](FEssai& E) { return true; } });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02sTurboTest, "HotPoint.T02s.Turbo", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02sTurboTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02s;
	if (!CreerMonde(this, false))
	{
		return false;
	}
	AHotPointVoiture::ForcerModePourEssai(true);
	LancerSolo(this, TEXT("turbo"), &PreparerVoiture, &HotPointT02sTurbo::Construire);
	return true;
}

// ============================================================================================================
// HotPoint.T02t.Turbo.Ecran (T02t, fiche TASKS/T02t-turbo-reseau.md) : le joueur au volant, le turbo qui pousse puis s'arrête ; le
// modificateur UHotPointTurboEcran de son contrôleur suit Tableau.bTurbo (tremblement plein et lignes, puis plus rien) ; le tremblement
// reste dans les bornes de Data/Effets.csv. Écrit ici pour reprendre la partie solo des essais T02s (LancerSolo, FEssai).
// ============================================================================================================

namespace HotPointT02tTurboEcran
{
	using namespace HotPointT02s;

	constexpr float ElanKmh = 190.f;
	/** Le turbo pousse pendant Pousse [s] ; puis touche relâchée pendant Arret [s] (plus long que turbo_retombee_s et la sortie du tremblement) */
	constexpr double PousseS = 1.0, ArretS = 1.0;

	static void Construire(TArray<FEtape>& Etapes)
	{
		Etapes.Add({ TEXT("monter"),
			[](FEssai& E) { E.Verifier(E.P()->MonterDans(E.V()), TEXT("monter : le joueur monte dans la voiture")); },
			[](FEssai& E) { return E.Depuis > 1.0; } });

		Etapes.Add({ TEXT("turbo"),
			[](FEssai& E)
			{
				AHotPointVoiture* V = E.V();
				UDVKVehicleComponent* C = V->GetConduite();
				C->ApplyVehicleDataToBody();
				C->SetTireTemperatureC(85.f);
				V->Teleporter(FTransform(FRotator::ZeroRotator, Depart), ElanKmh / 0.036f);
				E.Commander(1.f, 0.f, 0.f, false, true);
				E.M(TEXT("place_max")) = 0.0;
				E.M(TEXT("angle_max")) = 0.0;
				E.M(TEXT("avant_max")) = 0.0;
				E.M(TEXT("images_turbo")) = 0.0;
			},
			[](FEssai& E)
			{
				AHotPointVoiture* V = E.V();
				E.Commander(1.f, 0.f, 0.f, false, true);
				const UHotPointTurboEcran* Ecran = UHotPointTurboEcran::Trouver(Cast<APlayerController>(V->GetController()));
				if (!Ecran)
				{
					E.Verifier(false, TEXT("turbo : le modificateur du turbo à l'écran est posé sur le contrôleur du joueur"));
					return true;
				}
				if (V->GetTableau().bTurbo)
				{
					E.M(TEXT("images_turbo")) += 1.0;
				}
				const FVector& D = Ecran->GetDernierDecalageCm();
				const FRotator& R = Ecran->GetDerniereRotation();
				E.M(TEXT("place_max")) = FMath::Max(E.M(TEXT("place_max")), FMath::Max(FMath::Abs(D.Y), FMath::Abs(D.Z)));
				E.M(TEXT("avant_max")) = FMath::Max(E.M(TEXT("avant_max")), FMath::Abs(D.X) + FMath::Abs(R.Roll));
				E.M(TEXT("angle_max")) = FMath::Max(E.M(TEXT("angle_max")), FMath::Max(FMath::Abs(R.Pitch), FMath::Abs(R.Yaw)));
				if (E.Depuis < PousseS)
				{
					return false;
				}
				const FHotPointLigneEffets& Re = V->GetEffets()->GetReglages();
				E.Ecrire(FString::Printf(TEXT("turbo : bTurbo %.0f image(s) ; tremblement %.3f, lignes %.3f (%d) ; au plus %.3f cm et %.4f° (avant-arrière et roulis %.4f) ; lignes à l'écran : %s"),
					E.M(TEXT("images_turbo")), Ecran->GetNiveauTremblement(), Ecran->GetNiveauLignes(), Ecran->GetNombreLignes(), E.M(TEXT("place_max")), E.M(TEXT("angle_max")),
					E.M(TEXT("avant_max")), Ecran->LignesALEcran() ? TEXT("oui") : TEXT("non (pas d'écran)")));
				E.Verifier(V->GetTableau().bTurbo, TEXT("turbo : Tableau.bTurbo vrai (gaz à fond, touche, réserve pleine)"));
				E.Verifier(Ecran->GetNiveauTremblement() >= 0.999f && Ecran->GetNiveauLignes() >= 0.999f, TEXT("turbo : tremblement et lignes pleins après 1 s"));
				E.Verifier(Ecran->GetNombreLignes() == FMath::RoundToInt(Re.turbo_lignes_nombre), TEXT("turbo : toutes les lignes de Data/Effets.csv sont dessinées"));
				E.Verifier(E.M(TEXT("place_max")) > 0.05 * Re.turbo_tremblement_position_cm && E.M(TEXT("place_max")) <= Re.turbo_tremblement_position_cm + 1e-3,
					TEXT("turbo : la caméra tremble (côté, haut-bas), au plus turbo_tremblement_position_cm"));
				E.Verifier(E.M(TEXT("angle_max")) > 0.05 * Re.turbo_tremblement_rotation_deg && E.M(TEXT("angle_max")) <= Re.turbo_tremblement_rotation_deg + 1e-4,
					TEXT("turbo : tangage et lacet tremblent, au plus turbo_tremblement_rotation_deg"));
				E.Verifier(E.M(TEXT("avant_max")) == 0.0, TEXT("turbo : ni avant-arrière ni roulis"));
				return true;
			} });

		Etapes.Add({ TEXT("touche relâchée"),
			[](FEssai& E) { E.Commander(1.f, 0.f, 0.f, false, false); },
			[](FEssai& E)
			{
				AHotPointVoiture* V = E.V();
				E.Commander(1.f, 0.f, 0.f, false, false);
				if (E.Depuis < ArretS)
				{
					return false;
				}
				const UHotPointTurboEcran* Ecran = UHotPointTurboEcran::Trouver(Cast<APlayerController>(V->GetController()));
				E.Ecrire(FString::Printf(TEXT("touche relâchée : bTurbo %s ; tremblement %.3f, lignes %.3f (%d)"), V->GetTableau().bTurbo ? TEXT("vrai") : TEXT("faux"),
					Ecran ? Ecran->GetNiveauTremblement() : -1.f, Ecran ? Ecran->GetNiveauLignes() : -1.f, Ecran ? Ecran->GetNombreLignes() : -1));
				E.Verifier(!V->GetTableau().bTurbo, TEXT("touche relâchée : Tableau.bTurbo faux"));
				E.Verifier(Ecran && Ecran->GetNiveauTremblement() == 0.f && Ecran->GetNiveauLignes() == 0.f && Ecran->GetNombreLignes() == 0
					&& Ecran->GetDernierDecalageCm().IsZero() && !Ecran->LignesALEcran(), TEXT("touche relâchée : plus de tremblement ni de lignes après 1 s"));
				return true;
			} });

		Etapes.Add({ TEXT("fin"), [](FEssai& E) { E.Commander(0.f, 1.f, 0.f, false); }, [](FEssai& E) { return true; } });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02tTurboEcranTest, "HotPoint.T02t.Turbo.Ecran", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02tTurboEcranTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02s;
	if (!CreerMonde(this, false))
	{
		return false;
	}
	AHotPointVoiture::ForcerModePourEssai(true);
	LancerSolo(this, TEXT("turbo_ecran"), &PreparerVoiture, &HotPointT02tTurboEcran::Construire);
	return true;
}

// ============================================================================================================
// HotPoint.T02s.Presentation
// ============================================================================================================

namespace HotPointT02sPresentation
{
	using namespace HotPointT02s;

	/** 06/12 : l'ancienne ville (L_Ville) retirée : le sol plat de l'essai (CreerMonde), le tour d'essai en lieu libre au départ */
	static const TCHAR* const LieuTour = TEXT("-90000,0,0,0");
	/** La 20/20 de T02z.Plat.60 : 525 ± 15 cm derrière l'arrière, 205 ± 15 cm au-dessus du sol, champ 72 ± 1°, regard 4 ± 1° vers le bas */
	constexpr double VingtReculCm = 525.0, VingtHauteurCm = 205.0, VingtToleranceCm = 15.0, VingtToleranceDeg = 1.0;
	/** Retour à la 20/20 après les 10 vues du rig : la même vue qu'avant K, voiture arrêtée [cm, degrés] */
	constexpr double RetourPlaceCm = 0.5, RetourAngleDeg = 0.05;
	/** Une touche tenue 0,1 s ; son effet dans les 0,5 s ; la mesure 3 images après [s, images] */
	constexpr double ToucheTenueS = 0.1, ToucheDelaiS = 0.5;
	constexpr int32 ImagesAvantMesure = 3;
	/** La vue posée par le rig : celle de son calcul, à 1 cm et 0,01° près */
	constexpr double RigPlaceCm = 1.0, RigChampDeg = 0.01;
	/** Les 10 vues de K, dans l'ordre de la fiche, écrites ici (pas lues dans le code du jeu) */
	static const EDVKCameraMode VuesK[] = {
		EDVKCameraMode::Back, EDVKCameraMode::BackStatic, EDVKCameraMode::FarBack, EDVKCameraMode::GoPro, EDVKCameraMode::Eyes,
		EDVKCameraMode::Dashboard, EDVKCameraMode::Hood, EDVKCameraMode::Bumper, EDVKCameraMode::Roof, EDVKCameraMode::SideSkirt };
	constexpr int32 NombreVuesK = UE_ARRAY_COUNT(VuesK);

	/**
	 * Compte, par niveau, les lignes de LogHotPoint qui contiennent un texte, pendant tout un essai réseau (toutes les machines de la
	 * partie vivent dans ce processus). Il sert à exiger « au moins un avertissement, aucune erreur » pour un fichier absent :
	 * AddExpectedMessagePlain ne le peut pas, car un message attendu au niveau Warning prend aussi les erreurs et les rend muettes
	 * (AutomationTest.h:1775 ; AutomationTest.cpp:2700-2706 et 294-296).
	 */
	class FCompteJournal : public FOutputDevice
	{
	public:
		explicit FCompteJournal(const FString& InTexte) : Texte(InTexte), Categorie(LogHotPoint.GetCategoryName()) {}
		virtual ~FCompteJournal() override { Retirer(); }

		void Brancher()
		{
			if (GLog && !bBranche)
			{
				// bBranche reste faux pendant l'appel : les lignes d'avant, si le moteur les rejoue, ne comptent pas
				GLog->AddOutputDevice(this);
				bBranche = true;
			}
		}

		void Retirer()
		{
			if (bBranche)
			{
				if (GLog)
				{
					GLog->FlushThreadedLogs();
					GLog->RemoveOutputDevice(this);
				}
				bBranche = false;
			}
		}

		virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			if (!bBranche || !V || Category != Categorie || !FCString::Strstr(V, *Texte))
			{
				return;
			}
			const ELogVerbosity::Type Niveau = static_cast<ELogVerbosity::Type>(Verbosity & ELogVerbosity::VerbosityMask);
			if (Niveau == ELogVerbosity::Warning)
			{
				++Avertissements;
			}
			else if (Niveau == ELogVerbosity::Error || Niveau == ELogVerbosity::Fatal)
			{
				++Erreurs;
			}
			else
			{
				++Autres;
			}
		}

		const FString Texte;
		int32 Avertissements = 0;
		int32 Erreurs = 0;
		int32 Autres = 0;

	private:
		const FName Categorie;
		bool bBranche = false;
	};

	/** Les composants et acteurs du plugin qui ne doivent exister nulle part (son, voiture 3D, gyrophares, flash) */
	static int32 Interdits(UWorld* Monde, FString& Detail)
	{
		int32 Nombre = 0;
		if (!Monde)
		{
			return 0;
		}
		for (TActorIterator<AActor> It(Monde); It; ++It)
		{
			// 03/12 : notre voiture 3D (UHotPointVisuel3D, TC1, 11/11) dérive du composant visuel du plugin et porte ses feux de police :
			// voulue ; seule une pièce du plugin posée telle quelle est interdite
			const bool bNotre3D = It->FindComponentByClass<UHotPointVisuel3D>() != nullptr;
			for (UClass* Classe : { UDVKVehicleAudioComponent::StaticClass(), UDVKCarVisualComponent::StaticClass(), UDVKEmergencyLightsComponent::StaticClass(), UDVKPoliceFlashComponent::StaticClass() })
			{
				if (bNotre3D && (Classe == UDVKCarVisualComponent::StaticClass() || Classe == UDVKEmergencyLightsComponent::StaticClass()))
				{
					continue;
				}
				if (It->FindComponentByClass(Classe))
				{
					++Nombre;
					Detail += FString::Printf(TEXT("%s sur %s ; "), *Classe->GetName(), *It->GetName());
				}
			}
			if (It->IsA<ADVKCarPreviewActor>())
			{
				++Nombre;
				Detail += FString::Printf(TEXT("%s ; "), *It->GetName());
			}
		}
		return Nombre;
	}

	/** Combien de composants de présentation, de vibrations et de rigs dans ce monde, et sur quelles voitures */
	struct FCompte
	{
		int32 Presentations = 0;
		int32 Retours = 0;
		int32 Rigs = 0;
		int32 RigsActifs = 0;
		TSet<const AActor*> Porteurs;

		static FCompte De(UWorld* Monde)
		{
			FCompte C;
			for (TActorIterator<AActor> It(Monde); It; ++It)
			{
				const int32 P = TInlineComponentArray<UHotPointPresentationDVK*>(*It).Num();
				const int32 R = TInlineComponentArray<UDVKForceFeedbackComponent*>(*It).Num();
				TInlineComponentArray<UDVKCameraRig*> ListeRigs(*It);
				C.Presentations += P;
				C.Retours += R;
				C.Rigs += ListeRigs.Num();
				for (const UDVKCameraRig* Rig : ListeRigs)
				{
					C.RigsActifs += Rig->IsActive() ? 1 : 0;
				}
				if (P + R + ListeRigs.Num() > 0)
				{
					C.Porteurs.Add(*It);
				}
			}
			return C;
		}

		FString Texte() const
		{
			return FString::Printf(TEXT("%d présentation(s), %d vibrations, %d rig(s) dont %d actif(s), sur %d acteur(s)"), Presentations, Retours, Rigs, RigsActifs, Porteurs.Num());
		}
	};

	/** Le repère de la voiture comme la 20/20 le prend : origine au sol sous son centre, axes de la voiture */
	static FTransform Repere(const AHotPointVoiture* V)
	{
		return FTransform(V->GetActorQuat(), V->GetActorTransform().TransformPositionNoScale(V->GetSolSousCentreLocal()));
	}

	static bool EstLaVingtSurVingt(const AHotPointVoiture* V, const FMinimalViewInfo& Vue, FString& Detail)
	{
		const FVector Local = Repere(V).InverseTransformPositionNoScale(Vue.Location);
		const double Recul = -Local.X - V->GetDemiLongueurCm();
		Detail = FString::Printf(TEXT("%.1f cm derrière l'arrière, %.1f cm au-dessus du sol, %.1f cm de côté, tangage %.2f°, champ %.2f°"), Recul, Local.Z, Local.Y, Vue.Rotation.Pitch, Vue.FOV);
		return FMath::Abs(Recul - VingtReculCm) < VingtToleranceCm && FMath::Abs(Local.Z - VingtHauteurCm) < VingtToleranceCm && FMath::Abs(Local.Y) < VingtToleranceCm
			&& FMath::Abs(Vue.FOV - HotPointCameraVoitureCalcul::ChampArretDeg) < VingtToleranceDeg && FMath::Abs(Vue.Rotation.Pitch + HotPointCameraVoitureCalcul::PlongeeDeg) < VingtToleranceDeg;
	}

	static const FMinimalViewInfo& Vue(const FEssai& E)
	{
		return E.C()->PlayerCameraManager->GetCameraCacheView();
	}

	static UHotPointTourEssai* Tour(const FEssai& E)
	{
		return E.Monde ? E.Monde->GetSubsystem<UHotPointTourEssai>() : nullptr;
	}

	/** Un appui sur une vraie touche (tenue 0,1 s) ; Fait : vrai quand son effet est là (dans les 0,5 s), puis Mesure 3 images après */
	static void AjouterAppui(TArray<FEtape>& Etapes, const FString& Nom, const FKey& Touche, TFunction<bool(FEssai&)> Fait, TFunction<void(FEssai&)> Mesure)
	{
		Etapes.Add({ Nom,
			[Touche](FEssai& E)
			{
				E.M(TEXT("relachee")) = 0.0;
				E.M(TEXT("image_fait")) = -1.0;
				E.Appuyer(Touche, true);
			},
			[Nom, Touche, Fait, Mesure](FEssai& E)
			{
				if (E.M(TEXT("relachee")) == 0.0 && E.Depuis >= ToucheTenueS)
				{
					E.Appuyer(Touche, false);
					E.M(TEXT("relachee")) = 1.0;
				}
				if (E.M(TEXT("image_fait")) < 0.0 && Fait(E))
				{
					E.M(TEXT("image_fait")) = E.Images;
				}
				if (E.M(TEXT("image_fait")) < 0.0)
				{
					if (E.Depuis > ToucheTenueS + ToucheDelaiS)
					{
						E.Verifier(false, FString::Printf(TEXT("%s : la touche %s fait son effet dans les %.1f s"), *Nom, *Touche.ToString(), ToucheTenueS + ToucheDelaiS));
						E.Appuyer(Touche, false);
						return true;
					}
					return false;
				}
				if (E.M(TEXT("relachee")) == 0.0 || E.Images - E.M(TEXT("image_fait")) < ImagesAvantMesure)
				{
					return false;
				}
				Mesure(E);
				return true;
			} });
	}

	/** Solo, sur le sol plat avec l'outil d'essai en lieu libre (vraies touches K et J), conduite neuve (celle du départ du jeu) */
	static void ConstruireSolo(TArray<FEtape>& Etapes)
	{
		Etapes.Add({ TEXT("à pied"), nullptr, [](FEssai& E)
		{
			const FCompte Compte = FCompte::De(E.Monde);
			E.Ecrire(FString::Printf(TEXT("à pied, avant de monter : %s"), *Compte.Texte()));
			E.Verifier(Compte.Presentations == 0 && Compte.Retours == 0 && Compte.Rigs == 0, TEXT("à pied : aucune présentation, aucune vibration, aucun rig (personne ne conduit)"));
			return true;
		} });

		Etapes.Add({ TEXT("monter"),
			[](FEssai& E) { E.Verifier(E.P()->MonterDans(E.V()), TEXT("monter : le joueur monte dans la voiture du tour (E)")); },
			[](FEssai& E)
			{
				if (E.Depuis < 1.0)
				{
					return false;
				}
				const UHotPointPresentationDVK* P = E.V()->GetPresentationDVK();
				const UDVKForceFeedbackComponent* R = P ? P->GetRetour() : nullptr;
				const FCompte Compte = FCompte::De(E.Monde);
				E.Ecrire(FString::Printf(TEXT("au volant : présentation %s, vibrations %s (force %.2f, tick %s, volant %s), rig %s ; dans le monde : %s"), P ? TEXT("créée") : TEXT("ABSENTE"),
					R ? TEXT("créées") : TEXT("ABSENTES"), R ? R->PadStrength : -1.f, R && R->IsComponentTickEnabled() ? TEXT("EN MARCHE") : TEXT("coupé"),
					R && R->bWheelForce ? TEXT("OUI") : TEXT("non"), P && P->GetRig() ? TEXT("CRÉÉ") : TEXT("pas encore"), *Compte.Texte()));
				E.Verifier(E.C()->GetPawn() == E.V(), TEXT("au volant : le joueur conduit"));
				E.Verifier(P && R && P->GetReglages().bRetourManette, TEXT("au volant : la présentation et les vibrations sont créées pour la voiture conduite (retour_manette = 1)"));
				E.Verifier(R && !R->IsComponentTickEnabled() && !R->bWheelForce && R->bPadRumble, TEXT("au volant : vibrations sans tick à elles, sans force du volant"));
				E.Verifier(P && !P->GetRig(), TEXT("au volant : le rig n'existe pas avant K"));
				E.Verifier(Compte.Presentations == 1 && Compte.Retours == 1 && Compte.Porteurs.Num() == 1 && Compte.Porteurs.Contains(E.V()),
					TEXT("au volant : une seule présentation et une seule vibration, sur la voiture conduite (aucune sur les autres voitures)"));
				return true;
			} });

		Etapes.Add({ TEXT("arrêt"), [](FEssai& E) { E.M(TEXT("calme")) = -1.0; }, [](FEssai& E)
		{
			const double Kmh = E.V()->GetVelocity().Size() * 0.036;
			if (Kmh < 0.5 && E.V()->GetRouesAuSol() == 4)
			{
				E.M(TEXT("calme")) = E.M(TEXT("calme")) < 0.0 ? E.Depuis : E.M(TEXT("calme"));
			}
			else
			{
				E.M(TEXT("calme")) = -1.0;
			}
			if (E.M(TEXT("calme")) < 0.0 || E.Depuis - E.M(TEXT("calme")) < 1.0)
			{
				if (E.Depuis > 15.0)
				{
					E.Verifier(false, TEXT("arrêt : la voiture s'arrête sur ses 4 roues en 15 s"));
					return true;
				}
				return false;
			}
			FString Detail;
			const bool bVingt = EstLaVingtSurVingt(E.V(), Vue(E), Detail);
			const FVector Local = Repere(E.V()).InverseTransformPositionNoScale(Vue(E).Location);
			E.M(TEXT("x0")) = Local.X;
			E.M(TEXT("y0")) = Local.Y;
			E.M(TEXT("z0")) = Local.Z;
			E.M(TEXT("tangage0")) = Vue(E).Rotation.Pitch;
			E.M(TEXT("champ0")) = Vue(E).FOV;
			E.Ecrire(FString::Printf(TEXT("arrêt, K à l'arrêt : %s"), *Detail));
			E.Verifier(bVingt, FString::Printf(TEXT("K à l'arrêt : la vue est la 20/20 de T02z.Plat.60 (525 ± 15 cm, 205 ± 15 cm, 72 ± 1°, -4 ± 1° : %s)"), *Detail));
			if (FApp::CanEverRender())
			{
				E.Verifier(E.V()->TableauBordAffiche(), TEXT("avant J : notre tableau de bord est affiché"));
			}
			return true;
		} });

		// K : les 10 vues du rig, dans l'ordre de la fiche (VuesK, écrite dans l'essai) ; le 11e appui revient à l'arrêt
		Etapes.Add({ TEXT("K : 10 vues"), nullptr, [](FEssai& E)
		{
			E.Verifier(UHotPointCameraRigDVK::NombreModes() == NombreVuesK, FString::Printf(TEXT("K : le jeu a %d vues, la fiche en veut %d"), UHotPointCameraRigDVK::NombreModes(), NombreVuesK));
			return true;
		} });
		for (int32 Appui = 0; Appui <= NombreVuesK; ++Appui)
		{
			const bool bArret = Appui == NombreVuesK;
			const FString Nom = FString::Printf(TEXT("K n° %d"), Appui + 1);
			AjouterAppui(Etapes, Nom, EKeys::K,
				[Appui, bArret](FEssai& E)
				{
					const UHotPointCameraRigDVK* Rig = Tour(E) ? Tour(E)->GetCameraRigDVK() : nullptr;
					return Rig && Rig->GetCoupures() == Appui + 1 && (bArret ? !Rig->EstEnService() : Rig->EstEnService() && Rig->GetMode() == VuesK[Appui]);
				},
				[Nom, Appui, bArret](FEssai& E)
				{
					const UHotPointCameraRigDVK* Modif = Tour(E)->GetCameraRigDVK();
					const UHotPointPresentationDVK* P = E.V()->GetPresentationDVK();
					const UDVKCameraRig* Rig = P ? P->GetRig() : nullptr;
					const FMinimalViewInfo& Pov = Vue(E);
					if (bArret)
					{
						FString Detail;
						const bool bVingt = EstLaVingtSurVingt(E.V(), Pov, Detail);
						const FVector Local = Repere(E.V()).InverseTransformPositionNoScale(Pov.Location);
						const double Ecart = FVector::Dist(Local, FVector(E.M(TEXT("x0")), E.M(TEXT("y0")), E.M(TEXT("z0"))));
						E.Ecrire(FString::Printf(TEXT("%s : rig à l'arrêt (%s), vue posée par le rig %s ; %s ; écart à la vue d'avant K %.2f cm, tangage %.3f°, champ %.3f° ; rig %s"), *Nom, Modif->GetNomMode(),
							Modif->VuePosee() ? TEXT("OUI") : TEXT("non"), *Detail, Ecart, Pov.Rotation.Pitch - E.M(TEXT("tangage0")), Pov.FOV - E.M(TEXT("champ0")),
							Rig ? (Rig->IsActive() ? TEXT("ACTIF") : TEXT("non actif")) : TEXT("absent")));
						E.Verifier(!Modif->EstEnService() && !Modif->VuePosee() && Modif->GetCoupures() == Appui + 1, FString::Printf(TEXT("%s : le 11e appui revient à l'arrêt (une coupure par appui)"), *Nom));
						E.Verifier(bVingt, FString::Printf(TEXT("%s : de nouveau la 20/20 de T02z.Plat.60 (%s)"), *Nom, *Detail));
						E.Verifier(Ecart <= RetourPlaceCm && FMath::Abs(Pov.Rotation.Pitch - E.M(TEXT("tangage0"))) <= RetourAngleDeg && FMath::Abs(Pov.FOV - E.M(TEXT("champ0"))) <= RetourAngleDeg,
							FString::Printf(TEXT("%s : exactement la vue d'avant K (%.2f cm)"), *Nom, Ecart));
						E.Verifier(Rig && !Rig->IsActive(), FString::Printf(TEXT("%s : le rig existe et n'est jamais actif (la vue de base ne change pas)"), *Nom));
						return;
					}
					const double Ecart = Rig ? FVector::Dist(Pov.Location, Rig->GetRigTransform().GetLocation()) : 1.e9;
					const double EcartChamp = Rig ? FMath::Abs(Pov.FOV - Rig->FieldOfView) : 1.e9;
					FString Detail;
					const bool bVingt = EstLaVingtSurVingt(E.V(), Pov, Detail);
					E.Ecrire(FString::Printf(TEXT("%s : vue du rig « %s » ; vue posée %s ; à %.2f cm de la pose du rig, champ %.2f° (rig %.2f°) ; %s ; rig %s, supports %s (%s)"), *Nom, Modif->GetNomMode(),
						Modif->VuePosee() ? TEXT("oui") : TEXT("NON"), Ecart, Pov.FOV, Rig ? Rig->FieldOfView : -1.f, *Detail, Rig ? (Rig->IsActive() ? TEXT("ACTIF") : TEXT("non actif")) : TEXT("ABSENT"),
						P && P->LigneRigTrouvee() ? TEXT("de sa ligne") : TEXT("par défaut"), P ? *P->GetLigneRig().ToString() : TEXT("?")));
					E.Verifier(Modif->VuePosee() && Rig && Ecart <= RigPlaceCm && EcartChamp <= RigChampDeg,
						FString::Printf(TEXT("%s : la vue « %s » est celle du rig (à %.2f cm de sa pose)"), *Nom, Modif->GetNomMode(), Ecart));
					E.Verifier(!bVingt, FString::Printf(TEXT("%s : ce n'est plus la 20/20"), *Nom));
					E.Verifier(Rig && !Rig->IsActive(), FString::Printf(TEXT("%s : le rig n'est pas actif (bAutoActivate faux avant l'enregistrement)"), *Nom));
					if (Appui == 0)
					{
						E.Verifier(P && P->LigneRigTrouvee() && P->GetLigneRig() == HotPointVoitureDVK::VoitureDepart(),
							TEXT("K : les supports de caméra de la voiture du départ viennent de sa ligne de Data/DVK/cameras_datatable.csv"));
					}
				});
		}

		// J : l'écran du pack, puis l'écran d'avant ; J puis sortir de la voiture : l'écran d'avant aussi
		Etapes.Add({ TEXT("écran d'avant"), nullptr, [](FEssai& E)
		{
			const AHUD* Ecran = E.C()->GetHUD();
			E.Ecrire(FString::Printf(TEXT("écran avant J : %s"), Ecran ? *Ecran->GetClass()->GetName() : TEXT("aucun")));
			return true;
		} });
		AjouterAppui(Etapes, TEXT("J n° 1"), EKeys::J, [](FEssai& E) { return UHotPointPresentationDVK::EcranDVKActif(E.C()); }, [](FEssai& E)
		{
			const ADVKHud* Ecran = Cast<ADVKHud>(E.C()->GetHUD());
			const TArray<FString> Lignes = Ecran ? Ecran->GetTextLines() : TArray<FString>();
			E.Ecrire(FString::Printf(TEXT("J n° 1 : écran du pack posé (demandé %d), touches du paquet %s, %d ligne(s) : « %s » ; notre tableau de bord %s"), Tour(E)->EcranDVKDemande(),
				Ecran && Ecran->bShowKeys ? TEXT("AFFICHÉES") : TEXT("cachées"), Lignes.Num(), *FString::Join(Lignes, TEXT(" / ")), E.V()->TableauBordAffiche() ? TEXT("AFFICHÉ") : TEXT("caché")));
			E.Verifier(Ecran && Tour(E)->EcranDVKDemande(), TEXT("J : l'écran du pack (ADVKHud) est posé"));
			E.Verifier(Ecran && !Ecran->bShowKeys && Lignes.Num() > 0, TEXT("J : l'écran du pack est rempli par notre voiture, sans la liste de touches QWERTY"));
			E.Verifier(!E.V()->TableauBordAffiche(), TEXT("J : notre tableau de bord est caché pendant ce temps"));
		});
		AjouterAppui(Etapes, TEXT("J n° 2"), EKeys::J, [](FEssai& E) { return !UHotPointPresentationDVK::EcranDVKActif(E.C()); }, [](FEssai& E)
		{
			const AHUD* Ecran = E.C()->GetHUD();
			E.Ecrire(FString::Printf(TEXT("J n° 2 : écran %s, demandé %d ; notre tableau de bord %s"), Ecran ? *Ecran->GetClass()->GetName() : TEXT("aucun"), Tour(E)->EcranDVKDemande(),
				E.V()->TableauBordAffiche() ? TEXT("affiché") : TEXT("caché")));
			E.Verifier(Ecran && !Ecran->IsA<ADVKHud>() && !Tour(E)->EcranDVKDemande(), TEXT("J de nouveau : l'écran d'avant est rendu"));
			if (FApp::CanEverRender())
			{
				E.Verifier(E.V()->TableauBordAffiche(), TEXT("J de nouveau : notre tableau de bord revient"));
			}
		});
		AjouterAppui(Etapes, TEXT("J n° 3"), EKeys::J, [](FEssai& E) { return UHotPointPresentationDVK::EcranDVKActif(E.C()); }, [](FEssai& E)
		{
			E.Ecrire(TEXT("J n° 3 : écran du pack posé de nouveau"));
		});
		Etapes.Add({ TEXT("descendre"),
			[](FEssai& E) { E.P()->QuitterVoiture(); },
			[](FEssai& E)
			{
				if (E.Depuis < 1.0)
				{
					return false;
				}
				const AHUD* Ecran = E.C()->GetHUD();
				const UHotPointPresentationDVK* P = E.V()->GetPresentationDVK();
				E.Ecrire(FString::Printf(TEXT("descendu : pion %s, écran %s (toujours demandé : %d)"), E.C()->GetPawn() == E.P() ? TEXT("à pied") : TEXT("PAS À PIED"),
					Ecran ? *Ecran->GetClass()->GetName() : TEXT("aucun"), Tour(E)->EcranDVKDemande()));
				E.Verifier(E.C()->GetPawn() == E.P(), TEXT("descendre : le joueur est à pied"));
				E.Verifier(Ecran && !Ecran->IsA<ADVKHud>(), TEXT("descendre : sortir de la voiture rend l'écran d'avant"));
				E.Verifier(P && !UHotPointPresentationDVK::EstConduiteIci(E.V()), TEXT("descendre : la présentation reste sur la voiture, qui n'est plus conduite ici (elle ne fait plus rien)"));
				FString Detail;
				const int32 Nombre = Interdits(E.Monde, Detail);
				E.Ecrire(FString::Printf(TEXT("son, voiture 3D, gyrophares, flash du plugin : %d (%s)"), Nombre, *Detail));
				E.Verifier(Nombre == 0, TEXT("aucun son, aucune voiture 3D, aucun gyrophare ni flash du plugin sur aucun acteur"));
				return true;
			} });
		AjouterAppui(Etapes, TEXT("J n° 4"), EKeys::J, [](FEssai& E) { return Tour(E) && !Tour(E)->EcranDVKDemande(); }, [](FEssai& E) {});
	}
}

/** Réseau : hôte + invité (Hote, conduite du pack) ou serveur dédié + invité (Dedie, conduite neuve) */
class FHotPointT02sPresentationReseau : public IAutomationLatentCommand
{
public:
	FHotPointT02sPresentationReseau(FAutomationTestBase* InTest, bool bInDedie) : Test(InTest), bDedie(bInDedie) {}

	virtual bool Update() override
	{
		using namespace HotPointT02sPresentation;
		const double Horloge = FPlatformTime::Seconds();
		if (!bPret)
		{
			if (Horloge - DebutReel > 180.0)
			{
				return Echouer(TEXT("la partie à deux n'est pas prête après 180 s"));
			}
			Preparer();
			return bEchec;
		}
		UWorld* MS = MondeS.Get();
		UWorld* MI = MondeI.Get();
		AHotPointVoiture* VIS = VoitureInviteS.Get();
		if (!MS || !MI || !VIS)
		{
			return Echouer(TEXT("une partie ou la voiture de l'invité a disparu"));
		}
		if (Horloge - DebutEssai > 120.0)
		{
			return Echouer(FString::Printf(TEXT("essai pas fini après 120 s (étape %d)"), Etape));
		}
		const double T = Horloge - DebutEtape;
		AHotPointVoiture* VII = CopieInvite.Get();
		APlayerController* PCI = ControleurLocal(MI);
		switch (Etape)
		{
		case 0:
		{
			// chez l'invité : sa voiture (conduite par lui), les copies des autres
			for (TActorIterator<AHotPointVoiture> It(MI); It; ++It)
			{
				if (It->IsLocallyControlled())
				{
					CopieInvite = *It;
				}
			}
			VII = CopieInvite.Get();
			if (VII && VII->GetPresentationDVK() && VII->GetPresentationDVK()->GetRetour() && T > 2.0)
			{
				Ecrire(TEXT("l'invité est au volant de sa copie, sa présentation est créée"));
				Passer(1);
			}
			else if (T > 20.0)
			{
				return Echouer(FString::Printf(TEXT("chez l'invité : voiture conduite %s, présentation %s, après 20 s"), VII ? TEXT("trouvée") : TEXT("ABSENTE"),
					VII && VII->GetPresentationDVK() ? TEXT("créée") : TEXT("ABSENTE")));
			}
			break;
		}
		case 1:
		{
			// l'invité accélère 2,5 s : ses touches partent au serveur, qui décide
			FHotPointEntreesVoiture Touches;
			Touches.Gaz = T < 2.5 ? 1.f : 0.f;
			Touches.Frein = T < 2.5 ? 0.f : 1.f;
			if (VII)
			{
				VII->DefinirEntrees(Touches);
				RegimeMaxI = FMath::Max(RegimeMaxI, static_cast<int32>(VII->GetTableau().Regime));
				TelemetrieMaxI = FMath::Max(TelemetrieMaxI, VII->GetConduite() ? VII->GetConduite()->GetTelemetry().EngineRpm : 0.f);
			}
			TelemetrieMaxS = FMath::Max(TelemetrieMaxS, VIS->GetConduite() ? VIS->GetConduite()->GetTelemetry().EngineRpm : 0.f);
			if (T < 2.5)
			{
				break;
			}
			VerifierRepartition();
			Passer(2);
			break;
		}
		case 2:
		{
			// le rig de l'invité (sans l'outil d'essai, qui ne vit que chez l'hôte : son modificateur, par le code)
			UHotPointCameraRigDVK* Modif = PCI ? UHotPointCameraRigDVK::Assurer(PCI) : nullptr;
			if (!bRigLance)
			{
				bRigLance = true;
				if (Modif)
				{
					Modif->ModeSuivant();
				}
				break;
			}
			if (T < 0.5)
			{
				break;
			}
			const UHotPointPresentationDVK* P = VII ? VII->GetPresentationDVK() : nullptr;
			const UDVKCameraRig* Rig = P ? P->GetRig() : nullptr;
			const FCompte CS = FCompte::De(MS);
			Ecrire(FString::Printf(TEXT("rig de l'invité (« %s ») : %s, vue posée %s, supports %s ; chez le serveur : %s"), Modif ? Modif->GetNomMode() : TEXT("?"),
				Rig ? (Rig->IsActive() ? TEXT("ACTIF") : TEXT("créé, non actif")) : TEXT("ABSENT"), Modif && Modif->VuePosee() ? TEXT("oui") : TEXT("NON"),
				P && P->LigneRigTrouvee() ? TEXT("de sa ligne") : TEXT("par défaut du plugin"), *CS.Texte()));
			Test->TestTrue(Nom(TEXT("le rig de l'invité est créé chez lui, jamais actif, et pose sa vue")), Modif && Modif->VuePosee() && Rig && !Rig->IsActive());
			Test->TestTrue(Nom(TEXT("aucun rig chez le serveur")), CS.Rigs == 0);
			if (bDedie)
			{
				const UDVKForceFeedbackComponent* Retour = P ? P->GetRetour() : nullptr;
				Ecrire(FString::Printf(TEXT("réglages forcés par l'essai : force des vibrations %.2f (composant %.2f), table %s"), P ? P->GetReglages().ForceManette : -1.f,
					Retour ? Retour->PadStrength : -1.f, P ? *P->GetReglages().TableCameras : TEXT("?")));
				Test->TestTrue(Nom(TEXT("les réglages de l'essai sont lus (force 0,5) ; la table du rig absente : supports par défaut du plugin (un avertissement, pas d'erreur)")),
					P && Retour && P->GetReglages().ForceManette == 0.5f && Retour->PadStrength == 0.5f && !P->LigneRigTrouvee());
			}
			else
			{
				Test->TestTrue(Nom(TEXT("Data/PresentationDVK.csv absent : réglages par défaut chez l'invité ; la table du rig par défaut se lit")),
					P && P->GetReglages().bRetourManette && P->GetReglages().ForceManette == 1.f && P->LigneRigTrouvee());
			}
			if (Modif)
			{
				Modif->Arreter();
			}
			Passer(3);
			break;
		}
		case 3:
		{
			// l'écran du pack chez l'invité (ClientSetHUD sur sa machine), puis l'écran d'avant
			if (!PCI)
			{
				return Echouer(TEXT("le contrôleur de l'invité chez lui a disparu"));
			}
			if (!bEcranLance)
			{
				bEcranLance = true;
				const AHUD* Avant = PCI->GetHUD();
				ClasseAvant = Avant ? Avant->GetClass() : AHUD::StaticClass();
				PCI->ClientSetHUD(ADVKHud::StaticClass());
				break;
			}
			if (!bEcranVu)
			{
				if (T < 0.5)
				{
					break;
				}
				bEcranVu = true;
				const ADVKHud* Ecran = Cast<ADVKHud>(PCI->GetHUD());
				const TArray<FString> Lignes = Ecran ? Ecran->GetTextLines() : TArray<FString>();
				Ecrire(FString::Printf(TEXT("écran du pack chez l'invité : %s, %d ligne(s) « %s », touches %s"), Ecran ? TEXT("posé") : TEXT("ABSENT"), Lignes.Num(), *FString::Join(Lignes, TEXT(" / ")),
					Ecran && Ecran->bShowKeys ? TEXT("AFFICHÉES") : TEXT("cachées")));
				Test->TestTrue(Nom(TEXT("l'écran du pack chez l'invité est rempli par sa voiture (état répliqué), sans les touches QWERTY")), Ecran && !Ecran->bShowKeys && Lignes.Num() > 0);
				PCI->ClientSetHUD(ClasseAvant);
				DebutEtape = Horloge;
				break;
			}
			if (T < 0.5)
			{
				break;
			}
			const AHUD* Ecran = PCI->GetHUD();
			Ecrire(FString::Printf(TEXT("écran rendu chez l'invité : %s (avant : %s)"), Ecran ? *Ecran->GetClass()->GetName() : TEXT("aucun"), *ClasseAvant->GetName()));
			Test->TestTrue(Nom(TEXT("l'écran d'avant est rendu chez l'invité")), Ecran && Ecran->GetClass() == ClasseAvant.Get());
			Passer(4);
			break;
		}
		default:
		{
			FString DetailS, DetailI;
			const int32 NS = Interdits(MS, DetailS);
			const int32 NI = Interdits(MI, DetailI);
			Ecrire(FString::Printf(TEXT("son, voiture 3D, gyrophares, flash du plugin : %d chez le serveur (%s), %d chez l'invité (%s)"), NS, *DetailS, NI, *DetailI));
			Test->TestTrue(Nom(TEXT("aucun son, aucune voiture 3D, aucun gyrophare ni flash du plugin, sur aucune machine")), NS == 0 && NI == 0);
			HotPointT02s::EcrireBilan(bDedie ? TEXT("presentation_dedie") : TEXT("presentation_hote"), Bilan);
			return true;
		}
		}
		return false;
	}

private:
	FString Nom(const TCHAR* Texte) const
	{
		return FString::Printf(TEXT("Présentation %s : %s"), bDedie ? TEXT("(serveur dédié + invité)") : TEXT("(hôte + invité)"), Texte);
	}

	bool Echouer(const FString& Message)
	{
		Test->AddError(Nom(*Message));
		bEchec = true;
		return true;
	}

	void Ecrire(const FString& Texte)
	{
		HotPointT02s::Ecrire(FString::Printf(TEXT("présentation %s : %s"), bDedie ? TEXT("dédié") : TEXT("hôte"), *Texte));
		Test->AddInfo(Texte);
		Bilan.Add(Texte);
	}

	void Passer(int32 Suivante)
	{
		Etape = Suivante;
		DebutEtape = FPlatformTime::Seconds();
	}

	static APlayerController* ControleurLocal(UWorld* Monde)
	{
		for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
		{
			if (APlayerController* PC = It->Get(); PC && PC->IsLocalController())
			{
				return PC;
			}
		}
		return nullptr;
	}

	/** Qui a quoi, sur chaque machine, après 2,5 s de conduite de l'invité */
	void VerifierRepartition()
	{
		using namespace HotPointT02sPresentation;
		UWorld* MS = MondeS.Get();
		UWorld* MI = MondeI.Get();
		const FCompte CS = FCompte::De(MS);
		const FCompte CI = FCompte::De(MI);
		AHotPointVoiture* VII = CopieInvite.Get();
		Ecrire(FString::Printf(TEXT("chez le serveur (%s) : %s ; chez l'invité : %s"), bDedie ? TEXT("dédié") : TEXT("hôte qui conduit"), *CS.Texte(), *CI.Texte()));
		if (bDedie)
		{
			Test->TestTrue(Nom(TEXT("serveur dédié : aucune présentation, aucune vibration, aucun rig")), CS.Presentations == 0 && CS.Retours == 0 && CS.Rigs == 0);
		}
		else
		{
			const AHotPointVoiture* VH = VoitureHote.Get();
			Test->TestTrue(Nom(TEXT("chez l'hôte : une présentation et des vibrations, sur la voiture qu'il conduit seulement")),
				CS.Presentations == 1 && CS.Retours == 1 && VH && CS.Porteurs.Num() == 1 && CS.Porteurs.Contains(VH));
		}
		Test->TestTrue(Nom(TEXT("chez l'invité : une présentation et des vibrations, sur sa voiture seulement (aucune sur les copies des autres)")),
			CI.Presentations == 1 && CI.Retours == 1 && VII && CI.Porteurs.Num() == 1 && CI.Porteurs.Contains(VII));
		Test->TestTrue(Nom(TEXT("le serveur décide : la voiture de l'invité n'a d'autorité que chez le serveur")), VII && !VII->HasAuthority() && VoitureInviteS->HasAuthority());
		Ecrire(FString::Printf(TEXT("conduite de l'invité : régime reçu au tableau de bord %d tr/min au plus ; télémétrie du moteur du plugin : %.0f tr/min chez le serveur, %.0f chez l'invité"),
			RegimeMaxI, TelemetrieMaxS, TelemetrieMaxI));
		Test->TestTrue(Nom(TEXT("l'invité reçoit le tableau de bord calculé par le serveur (régime)")), RegimeMaxI > 1000);
		if (!bDedie)
		{
			// conduite du pack : le serveur fait le pas complet ; la copie de l'invité ses ressorts seuls (fusion du plugin, T02s.Fusion), sauf
			// s'il prédit sa voiture (T02t, hp.Voiture.Prediction 1) : il fait alors aussi le pas complet, recalé sur le serveur
			if (VII && VII->EstPredite())
			{
				Test->TestTrue(Nom(TEXT("conduite du pack, invité qui prédit sa voiture (T02t) : le serveur et l'invité font le pas complet du plugin (télémétrie du moteur des deux côtés)")),
					TelemetrieMaxS > 1000.f && TelemetrieMaxI > 1000.f);
			}
			else
			{
				Test->TestTrue(Nom(TEXT("conduite du pack : le serveur fait le pas complet du plugin, la copie de l'invité ses ressorts seuls (télémétrie du moteur vide chez lui)")),
					TelemetrieMaxS > 1000.f && TelemetrieMaxI == 0.f);
			}
		}
	}

	/** Les deux parties ; sur le serveur : la voiture de l'invité (il y monte), celle de l'hôte (il y monte, hôte seulement), une voiture libre */
	void Preparer()
	{
		using namespace HotPointT02s;
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType != EWorldType::PIE || !W)
			{
				continue;
			}
			if (W->GetNetMode() == (bDedie ? NM_DedicatedServer : NM_ListenServer))
			{
				MondeS = W;
			}
			else if (W->GetNetMode() == NM_Client)
			{
				MondeI = W;
			}
		}
		UWorld* MS = MondeS.Get();
		if (!MS || !MondeI.IsValid())
		{
			return;
		}
		AHotPointPersonnage* Hote = nullptr;
		AHotPointPersonnage* Invite = nullptr;
		for (FConstPlayerControllerIterator It = MS->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			AHotPointPersonnage* Perso = PC ? Cast<AHotPointPersonnage>(PC->GetPawn()) : nullptr;
			if (!Perso)
			{
				continue;
			}
			(PC->IsLocalController() ? Hote : Invite) = Perso;
		}
		if (!Invite || (!bDedie && !Hote) || MS->GetTimeSeconds() < 3.0)
		{
			return;
		}
		const FVector PlaceInvite = Depart + FVector(0.f, 3000.f, 0.f);
		AHotPointVoiture* VI = PoserVoiture(MS, PlaceInvite);
		AHotPointVoiture* Libre = PoserVoiture(MS, Depart + FVector(0.f, -3000.f, 0.f));
		if (!VI || !Libre)
		{
			Echouer(TEXT("voitures non posées sur le serveur"));
			return;
		}
		Invite->SetActorLocation(PlaceInvite - FVector(0.f, 300.f, 0.f));
		if (!Invite->MonterDans(VI))
		{
			Echouer(TEXT("l'invité ne monte pas dans sa voiture (serveur)"));
			return;
		}
		if (!bDedie)
		{
			AHotPointVoiture* VH = PoserVoiture(MS, Depart);
			Hote->SetActorLocation(Depart - FVector(0.f, 300.f, 0.f));
			if (!VH || !Hote->MonterDans(VH))
			{
				Echouer(TEXT("l'hôte ne monte pas dans sa voiture"));
				return;
			}
			VoitureHote = VH;
		}
		VoitureInviteS = VI;
		bPret = true;
		DebutEssai = FPlatformTime::Seconds();
		DebutEtape = DebutEssai;
		Ecrire(FString::Printf(TEXT("préparé : l'invité au volant d'une voiture%s, une voiture libre ; conduite %s"), bDedie ? TEXT("") : TEXT(", l'hôte au volant d'une autre"),
			VI->GetModeConduite() == EHotPointModeConduite::Pack ? TEXT("du pack") : TEXT("neuve")));
	}

	FAutomationTestBase* Test;
	bool bDedie = false;
	TWeakObjectPtr<UWorld> MondeS;
	TWeakObjectPtr<UWorld> MondeI;
	TWeakObjectPtr<AHotPointVoiture> VoitureInviteS;
	TWeakObjectPtr<AHotPointVoiture> VoitureHote;
	TWeakObjectPtr<AHotPointVoiture> CopieInvite;
	bool bPret = false;
	bool bEchec = false;
	int32 Etape = 0;
	double DebutReel = FPlatformTime::Seconds();
	double DebutEssai = 0.0;
	double DebutEtape = 0.0;
	int32 RegimeMaxI = 0;
	float TelemetrieMaxS = 0.f;
	float TelemetrieMaxI = 0.f;
	bool bRigLance = false;
	bool bEcranLance = false;
	bool bEcranVu = false;
	TSubclassOf<AHUD> ClasseAvant;
	TArray<FString> Bilan;
};

/** Fin d'un essai réseau, partie arrêtée : le compteur du journal est retiré, puis « au moins un avertissement, aucune erreur » est exigé */
class FHotPointT02sVerifierJournal : public IAutomationLatentCommand
{
public:
	FHotPointT02sVerifierJournal(FAutomationTestBase* InTest, const TSharedPtr<HotPointT02sPresentation::FCompteJournal>& InJournal, bool bInDedie)
		: Test(InTest), Journal(InJournal), bDedie(bInDedie) {}

	virtual bool Update() override
	{
		Journal->Retirer();
		const FString Detail = FString::Printf(TEXT("« %s » au journal : %d avertissement(s), %d erreur(s), %d autre(s)"), *Journal->Texte, Journal->Avertissements, Journal->Erreurs, Journal->Autres);
		HotPointT02s::Ecrire(FString::Printf(TEXT("présentation %s : %s"), bDedie ? TEXT("dédié") : TEXT("hôte"), *Detail));
		Test->AddInfo(Detail);
		// au bout du bilan de l'essai (écrit juste avant, à la fin de la partie)
		FFileHelper::SaveStringToFile(Detail + LINE_TERMINATOR, *(HotPointT02s::Dossier() / (bDedie ? TEXT("presentation_dedie.txt") : TEXT("presentation_hote.txt"))),
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
		Test->TestTrue(FString::Printf(TEXT("Présentation %s : %s : au moins un avertissement et aucune erreur (%s)"), bDedie ? TEXT("(serveur dédié + invité)") : TEXT("(hôte + invité)"),
			bDedie ? TEXT("table du rig absente") : TEXT("Data/PresentationDVK.csv absent"), *Detail), Journal->Avertissements >= 1 && Journal->Erreurs == 0);
		return true;
	}

private:
	FAutomationTestBase* Test;
	TSharedPtr<HotPointT02sPresentation::FCompteJournal> Journal;
	bool bDedie = false;
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FHotPointT02sPresentationTest, "HotPoint.T02s.Presentation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
void FHotPointT02sPresentationTest::GetTests(TArray<FString>& OutBeautifiedNames, TArray<FString>& OutTestCommands) const
{
	for (const TCHAR* Variante : { TEXT("Solo"), TEXT("Hote"), TEXT("Dedie") })
	{
		OutBeautifiedNames.Add(Variante);
		OutTestCommands.Add(Variante);
	}
}

bool FHotPointT02sPresentationTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02sPresentation;
	UHotPointPresentationDVK::ForcerReglagesPourEssai(FString());
	if (Parameters == TEXT("Solo"))
	{
		// le sol plat de l'essai avec l'outil d'essai en lieu libre (il prend les touches K et J), la conduite neuve (celle du départ du
		// jeu) ; vrais fichiers de réglages
		UHotPointTourEssai::ForcerPourEssai(true);
		UHotPointTourEssai::ForcerLieuPourEssai(LieuTour);
		AHotPointVoiture::ForcerModePourEssai(true, EHotPointModeConduite::Poursuite);
		if (!CreerMonde(this, false))
		{
			UHotPointTourEssai::ForcerPourEssai(false);
			UHotPointTourEssai::ForcerLieuPourEssai(FString());
			AHotPointVoiture::ForcerModePourEssai(false);
			return false;
		}
		UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		AWorldSettings* Reglages = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
		if (!TestNotNull(TEXT("Réglages de la carte ouverte"), Reglages))
		{
			UHotPointTourEssai::ForcerPourEssai(false);
			UHotPointTourEssai::ForcerLieuPourEssai(FString());
			AHotPointVoiture::ForcerModePourEssai(false);
			return false;
		}
		const TSubclassOf<AGameModeBase> ModeAvant = Reglages->DefaultGameMode;
		Reglages->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
		auto Preparer = [](FEssai& E)
		{
			const UHotPointTourEssai* TourEssai = E.Monde->GetSubsystem<UHotPointTourEssai>();
			if (TourEssai && TourEssai->GetVoiture() && E.Monde->GetTimeSeconds() > 3.0)
			{
				E.Voiture = TourEssai->GetVoiture();
				return true;
			}
			return false;
		};
		LancerSolo(this, TEXT("presentation_solo"), Preparer, &ConstruireSolo, Reglages, ModeAvant, 600.0);
		return true;
	}

	const bool bDedie = Parameters == TEXT("Dedie");
	if (!CreerMonde(this, true))
	{
		return false;
	}
	// le message du fichier absent, compté au journal de la mise en place de la partie jusqu'à sa fin (FHotPointT02sVerifierJournal)
	const TSharedPtr<FCompteJournal> Journal = MakeShared<FCompteJournal>(bDedie ? TEXT("ne se lit pas : supports de caméra par défaut") : TEXT("ne se lit pas : réglages par défaut"));
	Journal->Brancher();
	if (bDedie)
	{
		// des réglages lisibles qui mènent à une table du rig absente : supports par défaut du plugin, un avertissement
		const FString Absente = Dossier() / TEXT("table_absente.csv");
		IFileManager::Get().Delete(*Absente, false, true, true);
		const FString CheminReglages = Dossier() / TEXT("presentation_sans_table.csv");
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Dossier());
		FFileHelper::SaveStringToFile(FString::Printf(TEXT("Cle,Valeur,Explication\nretour_manette,1,essai\nforce_manette,0.5,essai\nrig_mouvement_dynamique,1,essai\nrig_secousses,1,essai\ntable_cameras,%s,essai\n"), *Absente),
			*CheminReglages, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		UHotPointPresentationDVK::ForcerReglagesPourEssai(CheminReglages);
		AHotPointVoiture::ForcerModePourEssai(true, EHotPointModeConduite::Poursuite);
	}
	else
	{
		// Data/PresentationDVK.csv absent : réglages par défaut, un avertissement par machine
		UHotPointPresentationDVK::ForcerReglagesPourEssai(Dossier() / TEXT("reglages_absents.csv"));
		IFileManager::Get().Delete(*(Dossier() / TEXT("reglages_absents.csv")), false, true, true);
		AHotPointVoiture::ForcerModePourEssai(true, EHotPointModeConduite::Pack);
	}
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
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
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02sTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02sPresentationReseau(this, bDedie));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02sVerifierJournal(this, Journal, bDedie));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02sRemettre(TWeakObjectPtr<AWorldSettings>(), TSubclassOf<AGameModeBase>()));
	return true;
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
