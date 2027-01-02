// LA voiture de POINT CHAUD : voir HotPointVoiture.h

#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Vehicles/Voiture/HotPointProfilPoursuite.h"
#include "Vehicles/Degats/HotPointDegatsVoiture.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/GameStateBase.h"
#include "UI/HotPointOptionsTC4.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PBDRigidsSolver.h"
#include "Physics/Experimental/PhysScene_Chaos.h"
#include "PhysicsReplicationInterface.h"
#include "CoreGlobals.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Core/HotPointEvenements.h"
#include "HotPoint.h"
#include "DVKDriftScoreComponent.h"
#include "DVKVehicleComponent.h"
#include "DVKVehicleDataAsset.h"
#include "Vehicles/Voiture/HotPointSonVoiture.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Vehicles/Habillage/HotPointVisuel3D.h"
#include "Vehicles/Habillage/HotPointGestesVoiture.h"
#include "Core/HotPointEtatJoueur.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"
#include "VilleNeuve/HotPointCiel.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "Vehicles/Effets/HotPointEffetsVoiture.h"
#include "Vehicles/DVK/HotPointPresentationDVK.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/DrawElements.h"
#include "Player/HotPointJoueurPack.h"
#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/InputComponent.h"
#include "Player/HotPointTouches.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ScopeLock.h"
#include "Net/UnrealNetwork.h"
#include "Physics/GenericPhysicsInterface.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsProxy/SingleParticlePhysicsProxy.h"
#include "UObject/ConstructorHelpers.h"

// (p) levier 1 (fiche 08) : 1 = une voiture immobile, sans conducteur et inchangée depuis 2 s s'endort pour le réseau ; 0 = comme avant
static TAutoConsoleVariable<int32> CVarHotPointSommeilVoitures(TEXT("HotPoint.Reseau.SommeilVoitures"), 1,
	TEXT("1 : les voitures immobiles sans conducteur s'endorment pour le réseau (fiche 08 (p)) ; 0 : comme avant"), ECVF_Default);
static TAutoConsoleVariable<int32> CVarHotPointSommeilPhysique(TEXT("HotPoint.Serveur.SommeilPhysique"), 1,
	TEXT("1 : sur le serveur, une voiture endormie pour le réseau dort aussi pour la physique (plus de rayons de roues) ; 0 : comme avant"), ECVF_Default);

namespace HotPointVoitureForme
{
	// ---- La forme : celle du pion du projet de démonstration du pack (PACK_CONDUITE\DVKGame_Host\Source\DVKGameHost\DVKVehiclePawn.cpp,
	// SetupCar) : une boîte de (empattement + 160 cm) × (voie + 10 cm) × 60 cm, son centre à 55 cm au-dessus du sol ----

	constexpr float CentreBoiteCm = 55.f;
	constexpr double LongueurEnPlusCm = 160.0;
	constexpr double LargeurEnPlusCm = 10.0;
	constexpr double DemiHauteurCm = 30.0;
	/** La boîte avant la construction de la voiture (celle du constructeur du pion de démonstration) [cm] */
	const FVector DemiBoiteDepart(240.0, 90.0, 30.0);
	/** Les formes de base du moteur (pas de carrosserie : T02z-MANQUANT.md) : un cube et un cylindre de 100 cm */
	const TCHAR* const Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const Cylindre = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	constexpr double TailleForme = 100.0;

	// ---- Comme le pion de démonstration ----

	/** Le volant au clavier suit la touche d'au plus 0,5 par pas, 12 pas par seconde (DVKVehiclePawn : PadSteeringStep, « gamepadSensivity ») */
	constexpr float PasVolant = 0.5f;
	/** Pneus chauds au départ [°C] (DVKVehiclePawn::BeginPlay) */
	constexpr float PneusChaudsC = 85.f;

	/** Envoi des touches au serveur [par seconde] */
	constexpr float EnvoisParSeconde = 30.f;

	/** Le son d'une voiture s'arrête au-delà de cette distance de celui qui écoute [cm] (il s'éteint déjà vers 90 m) */
	constexpr float SonPorteeCm = 12000.f;
	/** Les roues à l'écran suivent la place de leur ressort à cette vitesse [par seconde] */
	constexpr float SuiviRoueParS = 25.f;

	// ---- Les deux conduites (T02p) ----

	/** Dans l'éditeur, Data/ConduitePoursuite.csv est relu toutes les 0,5 s [s] (fiche T02p) */
	constexpr double RelectureS = 0.5;
	/**
	 * Après une téléportation, la conduite neuve est remise à zéro au premier pas de la physique où la voiture est à moins de cette
	 * distance de sa nouvelle place [cm] (la place passe à la physique avec un pas de retard) ; au plus tard après ce nombre de pas
	 */
	constexpr double RemiseToleranceCm = 5.0;
	constexpr int32 RemisePasMax = 30;
	/** Sur le toit, arrêtée : reposée à plat, même cap, à cette hauteur au-dessus de sa place [cm] (fiche T02p) */
	constexpr double RemiseSurRouesHauteurCm = 60.0;
	/** Le nom de la conduite neuve à l'écran ; ses kilowatts en chevaux (fiche à l'écran) */
	const TCHAR* const NomPoursuite = TEXT("Conduite poursuite");
	constexpr float ChevauxParKw = 1.f / 0.7355f;

	// ---- Pour les poursuites (T02p, tâche 7) ----

	/** Au plus un choc diffusé (OnChoc) par autre acteur toutes les 0,25 s [s] (fiche T02p) */
	constexpr double IntervalleChocS = 0.25;
	/**
	 * La vitesse d'avant un choc : la plus grande vitesse de rapprochement des deux corps parmi les vitesses notées à chaque image depuis
	 * 0,15 s (le coup arrive au fil du jeu avec la physique qui l'a déjà résolu : la vitesse du moment est celle d'après) [s] ; au plus
	 * tant d'images notées
	 */
	constexpr double FenetreChocS = 0.15;
	constexpr int32 VitessesNoteesMax = 32;
	/** Le type de voiture d'une police, d'un bandit (le début de sa ligne de Data/Vehicules.csv) */
	const TCHAR* const PrefixePolice = TEXT("POLICE");
	const TCHAR* const PrefixeBandit = TEXT("BANDIT");
	/** La teinte de la boîte (paramètre Color de la matière des formes de base du moteur) : police bleue, bandit rouge, les autres grises */
	const TCHAR* const MatiereFormes = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
	const FLinearColor TeintePolice(0.05f, 0.18f, 0.85f);
	const FLinearColor TeinteBandit(0.85f, 0.08f, 0.05f);
	const FLinearColor TeinteAutre(0.45f, 0.45f, 0.48f);

	// ---- Les effets du pack (T02q, tâche 4 ; nitro du PluginPackage, T02s) ----

	/**
	 * La nitro du plugin pousse avec la touche et au moins 10 % de réserve (sa règle depuis le PluginPackage du 01/11 :
	 * DVKVehicleComponent.cpp, « bNitroInput && NitroPercent >= 10.f »), sa force multipliée par la pédale (« EffectiveThrottle * (… +
	 * NitroPower) ») : elle ne pousse donc qu'avec une pédale au-dessus de 0
	 */
	constexpr float ReserveNitroPlugin = 0.1f;
}

namespace HotPointVoitureMode
{
	/** La conduite de départ imposée par un essai (AHotPointVoiture::ForcerModePourEssai) */
	bool bForce = false;
	EHotPointModeConduite Force = EHotPointModeConduite::Pack;
}

namespace
{
	FVector EnVecteur(const Chaos::FVec3& V)
	{
		return FVector(V[0], V[1], V[2]);
	}

	Chaos::FVec3 EnVec3(const FVector& V)
	{
		return Chaos::FVec3(V.X, V.Y, V.Z);
	}

	/**
	 * La voiture pendant le pas de la physique, telle que le pas du plugin la voit (FDVKBodyAccess) : là, seule la poignée
	 * « AsyncPhysicsTick » est permise (pas les fonctions du composant) ; le rayon de chaque roue passe par la requête de la physique,
	 * sur le canal du plugin (Visibility), la voiture elle-même ignorée. bMuet : les forces demandées sont jetées (un pas du plugin qui
	 * ne fait que recaler sa mémoire des ressorts).
	 */
	struct FCorpsPhysique final : FDVKBodyAccess
	{
		FBodyInstanceAsyncPhysicsTickHandle& Poignee;
		const UWorld* Monde = nullptr;
		FTransform Transform;
		FVector Vitesse = FVector::ZeroVector;
		FVector VitesseAngulaire = FVector::ZeroVector;
		FVector Centre = FVector::ZeroVector;
		bool bMuet = false;

		FCorpsPhysique(FBodyInstanceAsyncPhysicsTickHandle& InPoignee, const UWorld* InMonde)
			: Poignee(InPoignee), Monde(InMonde)
		{
			const Chaos::FRotation3 R = Poignee->R();
			const FQuat Rotation(R.X, R.Y, R.Z, R.W);
			Transform = FTransform(Rotation, EnVecteur(Poignee->X()));
			Vitesse = EnVecteur(Poignee->V());
			VitesseAngulaire = EnVecteur(Poignee->W());
			Centre = Transform.GetLocation() + Rotation.RotateVector(EnVecteur(Poignee->CenterOfMass()));
		}

		virtual FTransform GetComponentTransform() const override { return Transform; }
		virtual FVector GetPhysicsLinearVelocity() const override { return Vitesse; }
		virtual FVector GetPhysicsAngularVelocityInRadians() const override { return VitesseAngulaire; }
		virtual FVector GetPhysicsLinearVelocityAtPoint(const FVector& Point) const override
		{
			return Vitesse + FVector::CrossProduct(VitesseAngulaire, Point - Centre);
		}
		virtual void AddForce(const FVector& Force) override
		{
			if (!bMuet)
			{
				Poignee->AddForce(EnVec3(Force));
			}
		}
		virtual void AddForceAtLocation(const FVector& Force, const FVector& Point) override
		{
			if (!bMuet)
			{
				Poignee->AddForce(EnVec3(Force));
				Poignee->AddTorque(EnVec3(FVector::CrossProduct(Point - Centre, Force)));
			}
		}
		virtual void AddTorqueInRadians(const FVector& Couple) override
		{
			if (!bMuet)
			{
				Poignee->AddTorque(EnVec3(Couple));
			}
		}
		virtual bool TraceSuspension(FHitResult& Touche, const FVector& Debut, const FVector& Fin, ECollisionChannel Canal, const FCollisionQueryParams& Requete) const override
		{
			// rayon (sphère de rayon nul) sur le canal du plugin, comme son LineTraceSingleByChannel : les coups sont triés, le bloquant
			// (s'il y en a un) est le dernier ; une zone qui ne fait que chevaucher n'est pas un sol
			TArray<FHitResult> Touches;
			Chaos::Private::FGenericPhysicsInterface_Internal::SpherecastMulti(Monde, 0.f, Touches, Debut, Fin, Canal, Requete,
				FCollisionResponseParams::DefaultResponseParam);
			if (Touches.Num() == 0 || !Touches.Last().bBlockingHit)
			{
				return false;
			}
			Touche = Touches.Last();
			return true;
		}
	};

	/**
	 * Un pas de la conduite neuve sur le corps (fil de la physique) : l'état du corps, 4 sondes de sol, le pas du calcul, sa force et son
	 * couple appliqués au centre de masse (ils sont déjà dans les unités de Chaos). Chaque sonde est une sphère de RayonSondeCm lancée de
	 * l'attache de sa roue vers le bas de la voiture, sur LongueurSondeCm, par la requête de la physique (comme les rayons du plugin :
	 * canal Visibility, la voiture ignorée, le coup bloquant le dernier) : un volume, pas un rayon fin, pour passer les bordures sans à-coups.
	 */
	FHotPointCommandePoursuite PasPoursuite(FHotPointConduitePoursuite& Calcul, FCorpsPhysique& Acces, const AActor* Voiture, const FHotPointEntreesVoiture& Touches,
		float Dt, bool bSuspensionSeule)
	{
		FHotPointCorpsPoursuite Etat;
		Etat.Transform = Acces.Transform;
		Etat.VitesseCmS = Acces.Vitesse;
		Etat.VitesseAngulaireRadS = Acces.VitesseAngulaire;
		Etat.CentreMasseMonde = Acces.Centre;
		Etat.MasseKg = static_cast<float>(Acces.Poignee->M());
		// l'inertie sur les axes du corps [kg·cm²] (celle de la boîte, × echelle_inertie : PoserCorpsPoursuite)
		const Chaos::TVec3<Chaos::FRealSingle> Inertie = Acces.Poignee->I();
		Etat.InertieLocaleKgCm2 = FVector(Inertie[0], Inertie[1], Inertie[2]);

		FCollisionQueryParams Requete(SCENE_QUERY_STAT(HotPointSondePoursuite), false, Voiture);
		const FVector Bas = -Etat.Transform.GetUnitAxis(EAxis::Z);
		FHotPointSolRoue Sols[4];
		TArray<FHitResult> Coups;
		for (int32 Roue = 0; Roue < 4; ++Roue)
		{
			const FVector Debut = Etat.Transform.TransformPosition(Calcul.AttacheLocale(Roue));
			const FVector Fin = Debut + Bas * Calcul.LongueurSondeCm();
			Coups.Reset();
			Chaos::Private::FGenericPhysicsInterface_Internal::SpherecastMulti(Acces.Monde, Calcul.RayonSondeCm(), Coups, Debut, Fin, ECC_Visibility, Requete,
				FCollisionResponseParams::DefaultResponseParam);
			if (Coups.Num() > 0 && Coups.Last().bBlockingHit)
			{
				const FHitResult& Coup = Coups.Last();
				Sols[Roue].bTouche = true;
				Sols[Roue].DistanceCm = static_cast<float>(Coup.Distance);
				Sols[Roue].NormaleMonde = Coup.ImpactNormal;
				Sols[Roue].PointMonde = Coup.ImpactPoint;
			}
		}
		const FHotPointCommandePoursuite Commande = Calcul.Pas(Etat, Touches, Sols, Dt, bSuspensionSeule);
		Acces.AddForce(Commande.Force);
		Acces.AddTorqueInRadians(Commande.Couple);
		return Commande;
	}

	UStaticMesh* Maillage(const TCHAR* Chemin)
	{
		ConstructorHelpers::FObjectFinder<UStaticMesh> Trouve(Chemin);
		return Trouve.Object;
	}

	UStaticMeshComponent* CreerMorceau(AActor* Voiture, const TCHAR* Nom, USceneComponent* Parent, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Morceau = Voiture->CreateDefaultSubobject<UStaticMeshComponent>(Nom);
		Morceau->SetupAttachment(Parent);
		Morceau->SetStaticMesh(Mesh);
		Morceau->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Morceau->SetGenerateOverlapEvents(false);
		Morceau->SetCanEverAffectNavigation(false);
		return Morceau;
	}
}

// T02t : la voiture en réseau sans retard (HotPointPredictionVoiture.h)
namespace HotPointVoitureReseau
{
	static TAutoConsoleVariable<int32> CVarPrediction(TEXT("hp.Voiture.Prediction"), 1,
		TEXT("1 : le joueur invité calcule sa voiture chez lui (touches datées, recalée sur le serveur) ; 0 : il suit l'état du serveur (avant T02t)"));
	static TAutoConsoleVariable<int32> CVarDecalagePas(TEXT("hp.Voiture.PredictionDecalagePas"), 0,
		TEXT("Pas ajoutés à la date d'un état du serveur avant de le comparer à l'historique du joueur (réglage de l'horloge, essais)"));

	bool PredictionVoulue()
	{
		return CVarPrediction.GetValueOnAnyThread() != 0;
	}

	/** Le numéro du pas de la physique en cours (fil de la physique), celui de l'horloge du moteur (GetPhysicsTimestamp().LocalFrame) */
	int32 PasPhysique(UWorld* Monde)
	{
		FPhysScene* Scene = Monde ? Monde->GetPhysicsScene() : nullptr;
		Chaos::FPBDRigidsSolver* Solveur = Scene ? Scene->GetSolver() : nullptr;
		return Solveur ? Solveur->GetCurrentFrame() : INDEX_NONE;
	}

	FHotPointEtatCorps LireEtat(FBodyInstanceAsyncPhysicsTickHandle& Poignee, int32 Pas)
	{
		FHotPointEtatCorps Etat;
		Etat.Pas = Pas;
		Etat.Place = EnVecteur(Poignee->X());
		const Chaos::FRotation3 R = Poignee->R();
		Etat.Rotation = FQuat(R.X, R.Y, R.Z, R.W);
		Etat.Vitesse = EnVecteur(Poignee->V());
		Etat.VitesseAngulaire = EnVecteur(Poignee->W());
		return Etat;
	}

	/** Une touche commande la voiture (gaz, frein, volant, frein à main, nitro) */
	bool ToucheActive(const FHotPointEntreesVoiture& Touches)
	{
		return Touches.Gaz > 0.f || Touches.Frein > 0.f || Touches.Volant != 0.f || Touches.bFreinMain || Touches.bNitro;
	}

	/** (p) Une touche qui fait bouger la voiture : le frein à main seul (serré sur toute voiture garée) ne réveille pas un corps endormi */
	bool ToucheQuiBouge(const FHotPointEntreesVoiture& Touches)
	{
		return Touches.Gaz > 0.f || Touches.Frein > 0.f || Touches.Volant != 0.f || Touches.bNitro;
	}

	/** Arrêtée sur le serveur, presque arrêtée chez le joueur [cm/s] ; part de l'écart rattrapée à chaque pas ; écarts négligés [cm, degrés] */
	constexpr double ReposServeurCmS = 5.0, ReposJoueurCmS = 50.0, ReposPartParPas = 0.2, ReposPlaceCm = 0.2, ReposAngleDeg = 0.02;

	/** La voiture du joueur rejoint doucement la place où le serveur l'a arrêtée ; vrai si Actuel a changé */
	bool RejoindreRepos(const FHotPointEtatCorps& Serveur, const FHotPointEntreesVoiture& Touches, FHotPointEtatCorps& Actuel)
	{
		if (Serveur.Vitesse.Size() >= ReposServeurCmS || Actuel.Vitesse.Size() >= ReposJoueurCmS || Touches.Gaz > 0.f || Touches.Frein > 0.f)
		{
			return false;
		}
		const double Angle = FMath::RadiansToDegrees(Actuel.Rotation.AngularDistance(Serveur.Rotation));
		if (FVector::Dist(Actuel.Place, Serveur.Place) < ReposPlaceCm && Angle < ReposAngleDeg)
		{
			return false;
		}
		Actuel.Place = FMath::Lerp(Actuel.Place, Serveur.Place, ReposPartParPas);
		Actuel.Rotation = FQuat::Slerp(Actuel.Rotation, Serveur.Rotation, ReposPartParPas).GetNormalized();
		Actuel.Vitesse *= 1.0 - ReposPartParPas;
		Actuel.VitesseAngulaire *= 1.0 - ReposPartParPas;
		return true;
	}

	void EcrireEtat(FBodyInstanceAsyncPhysicsTickHandle& Poignee, const FHotPointEtatCorps& Etat)
	{
		Poignee->SetX(EnVec3(Etat.Place));
		Poignee->SetR(Chaos::FRotation3(Etat.Rotation));
		Poignee->SetV(EnVec3(Etat.Vitesse));
		Poignee->SetW(EnVec3(Etat.VitesseAngulaire));
	}
}

AHotPointVoiture::AHotPointVoiture()
{
	using namespace HotPointVoitureForme;

	PrimaryActorTick.bCanEverTick = true;
	bAsyncPhysicsTickEnabled = true;

	// une voiture posée n'a ni conducteur ni contrôleur d'IA : personne n'y monte tout seul
	AutoPossessPlayer = EAutoReceiveInput::Disabled;
	AutoPossessAI = EAutoPossessAI::Disabled;

	// Réseau : le serveur décide ; les autres reçoivent le mouvement
	bReplicates = true;
	SetReplicatingMovement(true);
	// les copies des joueurs suivent l'état du serveur en corrigeant leur vitesse (pas par sauts de position)
	SetPhysicsReplicationMode(EPhysicsReplicationMode::PredictiveInterpolation);
	SetNetCullDistanceSquared(FMath::Square(100000.0));
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	DemiBoiteCm = DemiBoiteDepart;

	Corps = CreateDefaultSubobject<UBoxComponent>(TEXT("Corps"));
	SetRootComponent(Corps);
	Corps->SetBoxExtent(DemiBoiteDepart);
	Corps->SetCollisionProfileName(TEXT("Vehicle"));
	Corps->SetSimulatePhysics(true);
	Corps->SetEnableGravity(true);
	Corps->SetCanEverAffectNavigation(false);
	// réglages directs du corps (les fonctions Set… appelées pendant la construction du modèle de classe écrivent des erreurs) ; la
	// masse, le centre de gravité, l'inertie et les amortissements de la voiture sont posés par le plugin au début de la partie
	Corps->BodyInstance.bNotifyRigidBodyCollision = true;
	Corps->BodyInstance.bUseCCD = true;
	Corps->BodyInstance.bOverrideMass = true;
	Corps->BodyInstance.SetMassOverride(1200.f);

	// la conduite du plugin : son pas est appelé par la voiture à chaque pas de la physique (AsyncPhysicsTickActor), jamais par son tick
	Conduite = CreateDefaultSubobject<UDVKVehicleComponent>(TEXT("Conduite"));
	Conduite->PrimaryComponentTick.bStartWithTickEnabled = false;
	// une voiture garée que personne n'a encore prise a son frein à main serré (elle ne descend pas une pente toute seule)
	Entrees.bFreinMain = true;

	// le score de dérive du plugin (il lit la conduite ; serveur seulement, voir BeginPlay)
	Derive = CreateDefaultSubobject<UDVKDriftScoreComponent>(TEXT("Derive"));
	Derive->Vehicle = Conduite;

	// le son de la voiture, calculé par notre code
	Son = CreateDefaultSubobject<UHotPointSonVoiture>(TEXT("Son"));
	Son->SetupAttachment(Corps);

	Carrosserie = CreerMorceau(this, TEXT("Carrosserie"), Corps, Maillage(Cube));
	Carrosserie->SetRelativeScale3D(DemiBoiteDepart * 2.0 / TailleForme);
	// la carrosserie 3D : son maillage est posé par PoserCaisse3D (d'après la voiture du paquet)
	Caisse3D = CreerMorceau(this, TEXT("Caisse3D"), Corps, nullptr);
	Caisse3D->SetVisibility(false);

	UStaticMesh* MaillageRoue = Maillage(Cylindre);
	for (int32 Index = 0; Index < 4; ++Index)
	{
		UStaticMeshComponent* Roue = CreerMorceau(this, *FString::Printf(TEXT("Roue%d"), Index), Corps, MaillageRoue);
		Roues.Add(Roue);
	}
}

// ============================================================================================================
// Mise en place
// ============================================================================================================

bool AHotPointVoiture::RechargerVoiture()
{
	const FName Ligne = NomVoiture.IsEmpty() ? HotPointVoitureDVK::VoitureDepart() : FName(*NomVoiture);
	FHotPointVoitureDVKInfo Lue;
	FString Erreur;
	UDVKVehicleDataAsset* Donnees = HotPointVoitureDVK::Construire(Ligne, HotPointVoitureForme::CentreBoiteCm, Lue, Erreur);
	if (!Donnees)
	{
		UE_LOG(LogHotPoint, Error, TEXT("Voiture '%s' : %s ; elle ne roulera pas"), *GetName(), *Erreur);
		return false;
	}
	Donnees->Aids.bGameEsc = bAntiDerapage;
	// gardée par le composant (sa propriété VehicleData)
	Conduite->VehicleData = Donnees;
	// T02s : les options du joueur du plugin (ABS, TCS, aide de direction, clavier) et l'adhérence d'un sol sans matériau ou inconnu
	// (DefaultPhysicalMaterial n'est pas dans la table du plugin : il la prend aussi), lues dans Data/VoitureDVK.csv ; posées sur toutes
	// les machines, lues seulement par le pas complet (serveur). SetPlayerOptions réécrit bSteeringWheelInput : SimulerPas le repose à
	// chaque pas (le pilote automatique garde son volant direct).
	FDVKPlayerOptions Options = HotPointVoitureDVK::OptionsJoueur();
	Options.bESC = bAntiDerapage;
	Conduite->SetPlayerOptions(Options);
	Conduite->UnknownMaterialGrip = HotPointVoitureDVK::AdherenceSolSansMatiere();
	Info = Lue;
	bVoitureValide = true;
	if (!HasActorBegunPlay() || !ActualiserProfilPoursuite()) PoserCaisse3D();
	return true;
}

bool AHotPointVoiture::ChoisirVoiture(const FString& Nom)
{
	if (!HasAuthority())
	{
		return false;
	}
	const FString Avant = NomVoiture;
	NomVoiture = Nom;
	if (!RechargerVoiture())
	{
		NomVoiture = Avant;
		RechargerVoiture();
		return false;
	}
	// En poursuite le profil a déjà été mis à jour par RechargerVoiture.
	if (ModeConduite != EHotPointModeConduite::Pack)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Voiture '%s' : profil de poursuite actualisé pour %s"), *GetName(), *Info.Nom);
		return true;
	}
	PoserVoiture();
	PreparerCorps();
	// posée sur place, à plat, arrêtée, un peu au-dessus du sol (la nouvelle forme n'a pas la même hauteur)
	FRotator Cap = GetActorRotation();
	Cap.Pitch = 0.0;
	Cap.Roll = 0.0;
	Teleporter(FTransform(Cap, GetActorLocation() + FVector(0.0, 0.0, 40.0)), 0.f);
	UE_LOG(LogHotPoint, Display, TEXT("Voiture '%s' : devient %s (%s)"), *GetName(), *Info.Nom, *Info.Ligne.ToString());
	return true;
}

void AHotPointVoiture::DefinirAntiDerapage(bool bEnService)
{
	bAntiDerapage = bEnService;
	if (UDVKVehicleDataAsset* Donnees = Conduite->VehicleData)
	{
		Donnees->Aids.bGameEsc = bEnService;
	}
	// l'option ESC du joueur du plugin suit (lue par personne dans le plugin, gardée d'accord avec F6)
	FDVKPlayerOptions Options = Conduite->PlayerOptions;
	Options.bESC = bEnService;
	Conduite->SetPlayerOptions(Options);
	UE_LOG(LogHotPoint, Display, TEXT("Voiture '%s' : anti-dérapage du jeu %s"), *GetName(), bEnService ? TEXT("en service") : TEXT("coupé (plugin tel quel)"));
}

void AHotPointVoiture::OnRep_NomVoiture()
{
	// la voiture du pack ne prend le corps que si sa conduite est en service (sinon elle attend F7)
	if (RechargerVoiture() && ModeConduite == EHotPointModeConduite::Pack)
	{
		PoserVoiture();
		if (HasActorBegunPlay())
		{
			PreparerCorps();
		}
	}
}

void AHotPointVoiture::PoserVoiture()
{
	using namespace HotPointVoitureForme;
	const UDVKVehicleDataAsset* D = Conduite->VehicleData;
	if (!D)
	{
		return;
	}
	// la boîte du pion de démonstration, à la taille de la voiture (DVKVehiclePawn::SetupCar)
	const double Empattement = D->FrontLeft.Location.X - D->RearLeft.Location.X;
	const double Voie = FMath::Abs(D->FrontRight.Location.Y - D->FrontLeft.Location.Y);
	DemiBoiteCm = FVector((Empattement + LongueurEnPlusCm) * 0.5, (Voie + LargeurEnPlusCm) * 0.5, DemiHauteurCm);
	Corps->SetBoxExtent(DemiBoiteCm);
	Carrosserie->SetRelativeScale3D(DemiBoiteCm * 2.0 / TailleForme);

	// le son : le moteur de cette voiture (cylindres du pack, ralenti et limiteur de son tableau)
	Son->DefinirMoteur(Info.Cylindres, D->Engine.IdleRpm, D->Engine.LimitRpm);

	// le cylindre du moteur (axe Z, 100 cm) au diamètre et à la largeur de chaque roue ; posé au bout de sa course pour commencer
	for (int32 Index = 0; Index < 4 && Roues.IsValidIndex(Index); ++Index)
	{
		const FDVKWheelSetup& Roue = D->GetWheel(Index);
		DistanceAffichee[Index] = D->GetSuspensionForWheel(Index).TravelCm + Roue.RadiusCm;
		Roues[Index]->SetRelativeScale3D(FVector(Roue.RadiusCm * 2.0, Roue.RadiusCm * 2.0, Roue.WidthCm) / TailleForme);
	}
	PoserCaisse3D();
}

void AHotPointVoiture::PoserCaisse3D()
{
	using namespace HotPointVoitureForme;
	if (!Caisse3D || !Carrosserie)
	{
		return;
	}
	const bool bPoursuite = ModeConduite == EHotPointModeConduite::Poursuite && bPoursuiteValide;
	// la conduite neuve met n'importe quelle carrosserie à l'échelle de ses roues : une police y prend un dessin de police, un bandit un
	// dessin de bandit (seule la boîte teintée les distinguait). La conduite du paquet garde celle de sa voiture (faite sur ses roues).
	FHotPointCarrosserie C;
	const bool bAvecCarrosserie = CarrosserieEnService(C);
	NomCarrosserie = bAvecCarrosserie ? C.Nom : FString();
	// TC1 : le serveur tire l'habillage de chaque nouvelle carrosserie (peinture, version) ; les copies le reçoivent
	if (HasAuthority() && NomCarrosserie != NomHabille)
	{
		TirerHabillage();
	}
	// la place de la carrosserie sur les roues. Conduite du paquet : son repère est celui de ses roues (essieux en X, leur sol à
	// CentreBoiteCm sous la boîte). Conduite neuve (Data/ConduitePoursuite.csv) : attaches à ±demi_empattement_cm, centre_masse_bas_cm
	// sous la boîte ; au repos le ressort est enfoncé du poids (masse × g / 4 roues / raideur) et le centre de la roue est à
	// rayon_roue_cm - rayon_sonde_cm sous le bout du ressort (comme MettreAJourVisuel)
	FVector Lieu(0.0, 0.0, -CentreBoiteCm);
	FVector Echelle = FVector::OneVector;
	if (bAvecCarrosserie && bPoursuite)
	{
		const FHotPointLigneConduitePoursuite& R = ReglagesPoursuite;
		const double EnfonceCm = R.raideur_n_m > 0.f ? FMath::Clamp(R.masse_kg * 9.81 / (4.0 * R.raideur_n_m) * 100.0, 0.0, (double)R.longueur_ressort_cm) : 0.0;
		const double CentreRoueRepos = -R.centre_masse_bas_cm - (R.longueur_ressort_cm - EnfonceCm) + (R.rayon_roue_cm - R.rayon_sonde_cm);
		FVector LieuP, EchelleP;
		if (!C.TypeGaree.IsNone())
		{
			// Le passage décor → voiture ne doit changer ni longueur, ni largeur, ni hauteur du modèle.
			// 27/12 : à la taille des voitures de rue (Data/VoituresDeRue.csv)
			Lieu.Z = CentreRoueRepos - R.rayon_roue_cm;
			Echelle = FVector(HotPointCarrosserie::ReglageRue(TEXT("echelle"), 1.f));
		}
		else if (HotPointCarrosserie::PlacementPoursuite(C, R.demi_empattement_cm, R.demi_voie_cm, CentreRoueRepos, LieuP, EchelleP))
		{
			Lieu = LieuP;
			Echelle = EchelleP;
		}
	}
	if (C.TypeGaree.IsNone() && !RouesRue.IsEmpty())
	{
		for (UStaticMeshComponent* Roue : RouesRue)
		{
			Roue->DestroyComponent();
		}
		RouesRue.Reset();
	}
	// TC1 : la voiture détaillée de MODELES_3D (morceaux, roues, vitres, police) à la place de la carrosserie simple et des cylindres
	if (bAvecCarrosserie && PoserVisuel3D(C, Lieu, Echelle))
	{
		Caisse3D->SetVisibility(false);
		Carrosserie->SetVisibility(false);
		for (UStaticMeshComponent* Roue : Roues)
		{
			Roue->SetVisibility(false);
		}
		return;
	}
	if (Visuel3D)
	{
		Visuel3D->DestroyComponent();
		Visuel3D = nullptr;
	}
	UStaticMesh* Mesh = nullptr;
	// un serveur dédié ne dessine rien : la boîte lui suffit, le maillage n'est pas chargé
	// une voiture rare (Data/CarrosseriesRares.csv) n'a que sa voiture détaillée : sans elle, la boîte, sans avertissement
	if (GetNetMode() != NM_DedicatedServer && bAvecCarrosserie && !C.Maillage.IsNull())
	{
		Mesh = Cast<UStaticMesh>(C.Maillage.TryLoad());
		if (!Mesh)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Voiture '%s' : carrosserie %s introuvable, la boîte reste"), *GetName(), *C.Maillage.ToString());
		}
	}
	if (Caisse3D->GetStaticMesh() != Mesh)
	{
		Caisse3D->SetStaticMesh(Mesh);
	}
	Caisse3D->SetVisibility(Mesh != nullptr);
	Carrosserie->SetVisibility(Mesh == nullptr);
	if (Mesh)
	{
		Caisse3D->SetRelativeLocation(Lieu);
		Caisse3D->SetRelativeScale3D(Echelle);
		// Reprendre la même couleur que le trafic ou la place de rue. Ne jamais confondre opacité et poussière.
		const FLinearColor Laque = !C.TypeGaree.IsNone() && TeinteRue.A > 0.f ? TeinteRue : C.LaqueRue;
		Caisse3D->SetCustomPrimitiveDataVector4(0, FVector4(Laque.R, Laque.G, Laque.B, Laque.A > 0.f ? 1.f - Laque.A : 0.f));
	}
	if (!C.TypeGaree.IsNone() && Mesh)
	{
		PoserRouesRue(C);
	}
	for (UStaticMeshComponent* Roue : Roues)
	{
		Roue->SetVisibility(RouesRue.IsEmpty());
	}
}

void AHotPointVoiture::PoserRouesRue(const FHotPointCarrosserie& C)
{
	UStaticMesh* Mesh = Cast<UStaticMesh>(C.MaillageRoue.TryLoad());
	if (!Mesh)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Voiture de rue %s : roue absente"), *C.Nom);
		return;
	}
	RayonRueCm = C.CentreRoueZCm;
	for (int32 I = 0; I < 4; ++I)
	{
		if (!RouesRue.IsValidIndex(I))
		{
			UStaticMeshComponent* R = NewObject<UStaticMeshComponent>(this);
			R->SetupAttachment(Caisse3D);
			R->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			R->SetGenerateOverlapEvents(false);
			R->SetCanEverAffectNavigation(false);
			R->SetCastShadow(false);
			R->RegisterComponent();
			RouesRue.Add(R);
		}
		const bool bDroite = I % 2 == 1;
		RouesRue[I]->SetStaticMesh(Mesh);
		RouesRue[I]->SetRelativeLocationAndRotation(
			FVector(I < 2 ? C.EssieuAvantCm : C.EssieuArriereCm, (bDroite ? 0.5 : -0.5) * C.VoieAvantCm, RayonRueCm),
			FRotator(0.0, bDroite ? 180.0 : 0.0, 0.0));
	}
}

void AHotPointVoiture::TournerRouesRue(const FVector Centres[4], double VitesseCmS, float Delta)
{
	if (RouesRue.Num() != 4 || RayonRueCm <= 0.0)
	{
		return;
	}
	// les roues sont dans le repère de la caisse, agrandie avec elles
	const double K = FMath::Max(Caisse3D->GetRelativeScale3D().Z, 0.01);
	TourRueDeg = FMath::Fmod(TourRueDeg + FMath::RadiansToDegrees(VitesseCmS * Delta / (RayonRueCm * K)), 360.0);
	for (int32 I = 0; I < 4; ++I)
	{
		// Conserver la voie et les passages de roue du modèle. La hauteur suit le bas du pneu simulé.
		const double RayonPhysique = ModeConduite == EHotPointModeConduite::Poursuite
			? ReglagesPoursuite.rayon_roue_cm : Conduite->VehicleData->GetWheel(I).RadiusCm;
		FVector Lieu = RouesRue[I]->GetRelativeLocation();
		Lieu.Z = (Centres[I].Z - RayonPhysique - Caisse3D->GetRelativeLocation().Z) / K + RayonRueCm;
		const bool bDroite = I % 2 == 1;
		const double Cap = (I < 2 ? BraquageAffiche : 0.0) + (bDroite ? 180.0 : 0.0);
		RouesRue[I]->SetRelativeLocationAndRotation(Lieu, FRotator(bDroite ? TourRueDeg : -TourRueDeg, Cap, 0.0));
	}
}

bool AHotPointVoiture::CarrosserieEnService(FHotPointCarrosserie& Out) const
{
	const FName Ligne = NomVoiture.IsEmpty() ? HotPointVoitureDVK::VoitureDepart() : FName(*NomVoiture);
	const bool bPoursuite = ModeConduite == EHotPointModeConduite::Poursuite && bPoursuiteValide;
	const FString Camp = !bPoursuite ? FString()
		: (EstPolice() ? TEXT("police") : (TypeVoiture.ToString().StartsWith(HotPointVoitureForme::PrefixeBandit) ? TEXT("bandit") : TEXT("")));
	if (bModeleDeRue && Camp.IsEmpty() && !EstPolice())
	{
		if (const FHotPointCarrosserie* Rue = HotPointCarrosserie::Legeres().Find(Ligne))
		{
			Out = *Rue;
			return true;
		}
	}
	return HotPointCarrosserie::Pour(Ligne, Camp, Out);
}

bool AHotPointVoiture::PoserVisuel3D(const FHotPointCarrosserie& C, const FVector& Lieu, const FVector& Echelle)
{
	// un serveur dédié ne charge ni maillage ni texture ni son (fiche TC1 E16) ; l'interrupteur -HotPointSansCarrosserie (T02r) non plus
	if (GetNetMode() == NM_DedicatedServer || C.Modele3D.IsNull() || FParse::Param(FCommandLine::Get(), TEXT("HotPointSansCarrosserie")))
	{
		return false;
	}
	UDVKCarVisualSet* Ensemble = Cast<UDVKCarVisualSet>(C.Modele3D.TryLoad());
	if (!Ensemble)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Voiture '%s' : voiture détaillée %s introuvable, la carrosserie simple reste"), *GetName(), *C.Modele3D.ToString());
		return false;
	}
	if (!Visuel3D)
	{
		Visuel3D = NewObject<UHotPointVisuel3D>(this, TEXT("Visuel3D"));
		Visuel3D->SetupAttachment(Corps);
		Visuel3D->RegisterComponent();
	}
	if (Visuel3D->GetEnsemble() != Ensemble)
	{
		FHotPointEquipementPolice Police;
		const bool bPolice = HotPointHabillage::Police(C.Nom, Police);
		if (!Visuel3D->Monter(Ensemble, bPolice ? &Police : nullptr))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Voiture '%s' : voiture détaillée %s incomplète, la carrosserie simple reste"), *GetName(), *C.Modele3D.ToString());
			return false;
		}
		UE_LOG(LogHotPoint, Display, TEXT("Voiture '%s' : voiture détaillée %s (%d morceaux)"), *GetName(), *C.Nom, Visuel3D->GetMeshCount());
	}
	Visuel3D->SetRelativeLocation(Lieu);
	Visuel3D->SetRelativeScale3D(Echelle);
	AppliquerHabillage();
	return true;
}

// ============================================================================================================
// L'habillage (fiche TC1, S2 du 11/11) : le serveur décide de la peinture, de la version et des feux de police ; les copies les posent
// ============================================================================================================

void AHotPointVoiture::TirerHabillage()
{
	if (!HasAuthority())
	{
		return;
	}
	NomHabille = NomCarrosserie;
	FHotPointCarrosserie C;
	const bool bBandit = CarrosserieEnService(C) && C.Camp == TEXT("bandit");
	const TArray<FHotPointPeinture> Peintures = HotPointHabillage::Peintures(NomCarrosserie);
	FHotPointHabillageVoiture Neuf;
	// une peinture d'usine au hasard (la livrée de la police est la première de ses lignes) ; une voiture de bandit sur deux est
	// préparée (planche B, Q1 C du créateur : « les deux, le serveur tire l'une ou l'autre »)
	if (Peintures.Num() > 0 && !Peintures[0].bLivree)
	{
		Neuf.Couleur = static_cast<uint8>(FMath::RandRange(0, FMath::Min(Peintures.Num(), 255) - 1));
	}
	Neuf.Definir(bBandit && FMath::RandBool());
	Habillage = Neuf;
	AppliquerHabillage();
}

bool AHotPointVoiture::DefinirHabillage(uint8 Couleur, bool bPreparee)
{
	if (!HasAuthority())
	{
		return false;
	}
	const int32 Nb = HotPointHabillage::Peintures(NomCarrosserie).Num();
	FHotPointCarrosserie C;
	const bool bBandit = CarrosserieEnService(C) && C.Camp == TEXT("bandit");
	if (Couleur >= FMath::Max(Nb, 1) || (bPreparee && !bBandit))
	{
		return false;
	}
	NomHabille = NomCarrosserie;
	Habillage.Couleur = Couleur;
	Habillage.Definir(bPreparee);
	AppliquerHabillage();
	return true;
}

void AHotPointVoiture::ServeurDemanderHabillage_Implementation(uint8 Couleur, bool bPreparee)
{
	// la peinture et la version sont tirées par le serveur à l'apparition de la voiture : aucune demande d'un client n'est prise
	++RefusHabillage;
	UE_LOG(LogHotPoint, Warning, TEXT("Voiture '%s' : demande de peinture %d (préparée %d) d'un client refusée : le serveur décide"), *GetName(), Couleur, bPreparee ? 1 : 0);
}

void AHotPointVoiture::OnRep_Habillage()
{
	AppliquerHabillage();
}

void AHotPointVoiture::AppliquerHabillage()
{
	if (!Visuel3D || !Visuel3D->GetEnsemble())
	{
		return;
	}
	const TArray<FHotPointPeinture> Peintures = HotPointHabillage::Peintures(NomCarrosserie);
	FHotPointPeinture Caisse;
	if (Peintures.Num() > 0)
	{
		Caisse = Peintures[FMath::Min<int32>(Habillage.Couleur, Peintures.Num() - 1)];
	}
	FHotPointEquipementPolice Police;
	// la livrée ne se porte qu'en service (une voiture de police du jeu) : le même modèle conduit par un bandit ou pris au départ d'un essai
	// prend sa première peinture d'usine (12/11 soir : la Kestrane Verdict du lanceur Essayer_poursuite est rouge, pas noire)
	const bool bPolice = HotPointHabillage::Police(NomCarrosserie, Police) && EstPolice();
	if (!bPolice && Caisse.bLivree)
	{
		if (const FHotPointPeinture* Usine = Peintures.FindByPredicate([](const FHotPointPeinture& P) { return !P.bLivree; }))
		{
			Caisse = *Usine;
		}
	}
	// livrée de service : caisse noire, portes blanches (2e peinture de la livrée), sauf la banalisée
	const FHotPointPeinture* Portes = bPolice && Police.PortesBlanches() && Peintures.Num() > 1 ? &Peintures[1] : nullptr;
	Visuel3D->Peindre(Caisse, Portes);
	Visuel3D->DefinirService(bPolice);   // rampe et inscriptions « POLICE » : seulement sur une voiture de police en service
	Visuel3D->DefinirVersion(Habillage.EstPreparee());
	Visuel3D->DefinirFeux(GyropharesVoulus(), false);
}

bool AHotPointVoiture::DefinirFeuxPolice(bool bGyrophares, bool bSirene)
{
	// un seul état de sirène, celui de S1 (décision de la coordinatrice du 11/11) : rien n'est gardé ici, les gyrophares le relisent
	if (!EstPolice())
	{
		return false;
	}
	if (Visuel3D)
	{
		Visuel3D->DefinirFeux(GyropharesVoulus(), false);
	}
	return true;
}

bool AHotPointVoiture::GyropharesVoulus() const
{
	// la sirène de S1 (UHotPointSonVoiture : état répliqué, décidé par le serveur ; seul un policier au volant l'allume)
	return EstPolice() && Son && Son->GetSirene() != EHotPointSirene::Eteinte;
}

void AHotPointVoiture::PreparerCorps()
{
	Conduite->ApplyVehicleDataToBody();
	Conduite->SetGear(1);
	Conduite->SetTireTemperatureC(HotPointVoitureForme::PneusChaudsC);
	VolantLisse = 0.f;
}

// ============================================================================================================
// Les deux conduites (T02p) : le mode, sa bascule, les réglages de la conduite neuve
// ============================================================================================================

void AHotPointVoiture::ForcerModePourEssai(bool bForcer, EHotPointModeConduite Mode)
{
	HotPointVoitureMode::bForce = bForcer;
	HotPointVoitureMode::Force = Mode;
}

EHotPointModeConduite AHotPointVoiture::ModeDepart() const
{
	if (HotPointVoitureMode::bForce)
	{
		return HotPointVoitureMode::Force;
	}
	EHotPointModeConduite Mode = FParse::Param(FCommandLine::Get(), TEXT("HotPointConduitePack")) || ReglagesPoursuite.mode_pack_au_depart
		? EHotPointModeConduite::Pack : EHotPointModeConduite::Poursuite;
	// une conduite sans ses réglages ne roule pas : l'autre, si elle les a
	if (Mode == EHotPointModeConduite::Poursuite && !bPoursuiteValide && bVoitureValide)
	{
		Mode = EHotPointModeConduite::Pack;
	}
	else if (Mode == EHotPointModeConduite::Pack && !bVoitureValide && bPoursuiteValide)
	{
		Mode = EHotPointModeConduite::Poursuite;
	}
	return Mode;
}

bool AHotPointVoiture::ActualiserProfilPoursuite()
{
	if (!LireReglagesPoursuite() || !bModePose || ModePose != EHotPointModeConduite::Poursuite) return false;
	PoserCorpsPoursuite();
	return true;
}

bool AHotPointVoiture::LireReglagesPoursuite()
{
	using namespace HotPointVoitureForme;
	FHotPointLigneConduitePoursuite Lue;
	// 29/11 : la ligne en service (F12 : la conduite d'avant la reprise, pour comparer)
	const FName Ligne = bConduiteAvant ? HotPointTableConduitePoursuite::NomLigneAvant() : HotPointTableConduitePoursuite::NomLigne();
	if (!HotPointTableConduitePoursuite::Trouver(Ligne, Lue))
	{
		// la table l'a écrit au journal ; la conduite neuve garde sa ligne d'avant (ou ne roule pas, si elle n'en a jamais eu)
		return false;
	}
	FHotPointCarrosserie C;
	const FString Camp = EstPolice() ? TEXT("police") : (TypeVoiture.ToString().StartsWith(PrefixeBandit) ? TEXT("bandit") : TEXT(""));
	const auto* Rue = bModeleDeRue && Camp.IsEmpty() ? HotPointCarrosserie::Legeres().Find(Info.Ligne) : nullptr;
	if (Rue) C = *Rue;
	else HotPointCarrosserie::Pour(Info.Ligne, Camp, C);
	const auto* Profil = bConduiteAvant || C.Nom.IsEmpty() ? nullptr : FHotPointProfilPoursuite::Catalogue().Find(FName(*C.Nom));
	if (Profil)
	{
		Profil->Appliquer(Lue);
		Lue.cylindres = Info.Cylindres;
	}
	if (bPoursuiteValide && FHotPointLigneConduitePoursuite::StaticStruct()->CompareScriptStruct(&Lue, &ReglagesPoursuite, PPF_None))
	{
		return false;
	}
	const bool bRelue = bPoursuiteValide;
	ReglagesPoursuite = Lue;
	bPoursuiteValide = true;
	InfoPoursuite.Ligne = Ligne;
	InfoPoursuite.Nom = Profil ? C.Nom.Replace(TEXT("_"), TEXT(" ")) : FString(NomPoursuite);
	InfoPoursuite.Chevaux = Lue.puissance_kw * ChevauxParKw;
	InfoPoursuite.VitesseKmh = Lue.vitesse_max_kmh;
	InfoPoursuite.MasseKg = Lue.masse_kg;
	InfoPoursuite.Cylindres = Lue.cylindres;
	// le pas de la physique ne lit jamais une table : il reçoit une copie de la ligne
	{
		FScopeLock Verrou(&VerrouPas);
		ReglagesAPasser = Lue;
		bReglagesAPasser = true;
	}
	if (bRelue)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Voiture '%s' : Data/ConduitePoursuite.csv relu (réglages de la conduite neuve changés)"), *GetName());
	}
	return true;
}

void AHotPointVoiture::DemanderRemiseAZero(const FVector& Cible, bool bAvecCible)
{
	FScopeLock Verrou(&VerrouPas);
	bRemiseAPasser = true;
	bRemiseAvecCible = bAvecCible;
	RemiseCible = Cible;
	RemisePasAttendus = 0;
	bRemettreSurRouesDemande = false;
}

void AHotPointVoiture::PoserCorpsPoursuite()
{
	using namespace HotPointVoitureForme;
	const FHotPointLigneConduitePoursuite& R = ReglagesPoursuite;
	// la boîte du CSV, toujours centrée à 55 cm du sol (caméra 20/20)
	DemiBoiteCm = FVector(R.demi_longueur_cm, R.demi_largeur_cm, R.demi_hauteur_cm);
	Corps->SetBoxExtent(DemiBoiteCm);
	Carrosserie->SetRelativeScale3D(DemiBoiteCm * 2.0 / TailleForme);
	// la masse du CSV, le centre de masse abaissé de centre_masse_bas_cm (sinon la hauteur au repos change : les attaches des roues sont
	// à sa hauteur), l'inertie de la boîte × echelle_inertie ; aucun amortissement du corps (la traînée et la rotation sont dans le calcul)
	Corps->SetMassOverrideInKg(NAME_None, R.masse_kg, true);
	Corps->SetCenterOfMass(FVector(0.0, 0.0, -R.centre_masse_bas_cm));
	Corps->BodyInstance.InertiaTensorScale = FVector(R.echelle_inertie);
	Corps->BodyInstance.UpdateMassProperties();
	Corps->SetLinearDamping(0.f);
	Corps->SetAngularDamping(0.f);
	// le son : le moteur du CSV
	Son->DefinirMoteur(R.cylindres, R.regime_ralenti_rpm, R.regime_max_rpm);
	// les roues à l'écran : des cylindres du rayon de roue, de la voie jusqu'au bord de la boîte ; au bout de leur ressort pour commencer
	const double LargeurRoue = FMath::Max(2.0 * (R.demi_largeur_cm - R.demi_voie_cm), 1.0);
	for (int32 Index = 0; Index < 4 && Roues.IsValidIndex(Index); ++Index)
	{
		DistanceAffichee[Index] = R.longueur_ressort_cm;
		Roues[Index]->SetRelativeScale3D(FVector(R.rayon_roue_cm * 2.0, R.rayon_roue_cm * 2.0, LargeurRoue) / TailleForme);
	}
	PoserCaisse3D();
}

void AHotPointVoiture::PoserModeConduite()
{
	if (bModePose && ModePose == ModeConduite)
	{
		return;
	}
	bModePose = true;
	ModePose = ModeConduite;
	const bool bPack = ModeConduite == EHotPointModeConduite::Pack;

	// la vitesse est gardée : le corps change de forme, de masse et d'inertie sous elle
	const FVector Vitesse = Corps->GetPhysicsLinearVelocity();
	const FVector Rotation = Corps->GetPhysicsAngularVelocityInRadians();
	if (bPack && bVoitureValide)
	{
		// la voiture du pack comme à son départ (masse, inertie, moteur, nitro, pneus chauds), ses roues lancées à la vitesse de la voiture,
		// le rapport qui va avec
		PoserVoiture();
		PreparerCorps();
		Conduite->SetInitialSpeedKph(GetVitesseKmh());
	}
	else if (!bPack && bPoursuiteValide)
	{
		PoserCorpsPoursuite();
	}
	Corps->SetPhysicsLinearVelocity(Vitesse);
	Corps->SetPhysicsAngularVelocityInRadians(Rotation);
	VolantLisse = 0.f;

	// le pas de la physique : la conduite en service ; la conduite neuve repart de zéro (quittée ou reprise), les ressorts du plugin
	// sont recalés sur le sol à son premier pas
	{
		FScopeLock Verrou(&VerrouPas);
		ModeVoulu = ModeConduite;
	}
	DemanderRemiseAZero(FVector::ZeroVector, false);

	// le score de dérive du plugin ne compte qu'avec sa conduite, sur le serveur ; la dérive en cours est perdue, rien n'est encaissé
	// (LoseChain, ajoutée au plugin : BreakChain encaisse depuis le PluginPackage du 01/11)
	Derive->SetComponentTickEnabled(HasAuthority() && bPack);
	if (HasAuthority())
	{
		Derive->LoseChain();
	}
}

void AHotPointVoiture::DefinirModeConduite(EHotPointModeConduite Mode)
{
	if (!HasAuthority() || Mode == ModeConduite)
	{
		return;
	}
	const bool bPack = Mode == EHotPointModeConduite::Pack;
	if (bPack ? !bVoitureValide : !bPoursuiteValide)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Voiture '%s' : la conduite %s n'a pas ses réglages ; la conduite en service reste"), *GetName(),
			bPack ? TEXT("du pack") : TEXT("neuve"));
		return;
	}
	const float Kmh = GetVitesseKmh();
	ModeConduite = Mode;
	PoserModeConduite();
	UE_LOG(LogHotPoint, Display, TEXT("Voiture '%s' : conduite %s, à %.0f km/h (vitesse gardée)"), *GetName(), bPack ? TEXT("du pack") : TEXT("neuve (poursuite)"), Kmh);
}

void AHotPointVoiture::OnRep_ModeConduite()
{
	// une copie qui n'a pas commencé sa partie pose sa conduite dans BeginPlay
	if (HasActorBegunPlay())
	{
		PoserModeConduite();
	}
}

void AHotPointVoiture::DefinirEntreeGlisseAncienne(bool bAncienne)
{
	if (!HasAuthority() || bAncienne == bEntreeGlisseAncienne)
	{
		return;
	}
	bEntreeGlisseAncienne = bAncienne;
	{
		FScopeLock Verrou(&VerrouPas);
		bEntreeGlisseAnciennePas = bAncienne;
	}
	UE_LOG(LogHotPoint, Display, TEXT("Voiture '%s' : entrée en glisse %s"), *GetName(), bAncienne ? TEXT("d'avant T02u (frein à main d'un coup)") : TEXT("progressive (T02u)"));
}

void AHotPointVoiture::DefinirConduiteAvant(bool bAvant)
{
	if (!HasAuthority() || bAvant == bConduiteAvant)
	{
		return;
	}
	FHotPointLigneConduitePoursuite Verifiee;
	if (!HotPointTableConduitePoursuite::Trouver(bAvant ? HotPointTableConduitePoursuite::NomLigneAvant() : HotPointTableConduitePoursuite::NomLigne(), Verifiee))
	{
		// la ligne manque (la table l'a écrit au journal) : la conduite en service reste
		return;
	}
	bConduiteAvant = bAvant;
	ActualiserProfilPoursuite();
	UE_LOG(LogHotPoint, Display, TEXT("Voiture '%s' : conduite %s (pointe %.0f km/h)"), *GetName(), bAvant ? TEXT("D'AVANT (20/20 du 13/11)") : TEXT("NOUVELLE (29/11)"),
		ReglagesPoursuite.vitesse_max_kmh);
}

void AHotPointVoiture::OnRep_ConduiteAvant()
{
	// L'invité reprend aussi la masse et les ressorts du serveur.
	ActualiserProfilPoursuite();
}

void AHotPointVoiture::ToucheConduiteAvant()
{
	if (HasAuthority())
	{
		DefinirConduiteAvant(!bConduiteAvant);
	}
	else
	{
		ServeurBasculerConduiteAvant();
	}
}

void AHotPointVoiture::ServeurBasculerConduiteAvant_Implementation()
{
	// seulement son conducteur (le RPC n'arrive que du propriétaire de la voiture)
	DefinirConduiteAvant(!bConduiteAvant);
}

void AHotPointVoiture::OnRep_EntreeGlisseAncienne()
{
	// l'invité prédit sa voiture avec la même entrée en glisse que le serveur
	FScopeLock Verrou(&VerrouPas);
	bEntreeGlisseAnciennePas = bEntreeGlisseAncienne;
}

void AHotPointVoiture::BeginPlay()
{
	// la voiture du départ et son anti-dérapage sont ceux du serveur (Data/VoitureDVK.csv chez lui), la voiture la même pour tous les joueurs
	if (HasAuthority())
	{
		// 08.5 : sa vie, tenue par le serveur seul
		if (!UHotPointDegatsVoiture::De(this))
		{
			UHotPointDegatsVoiture* D = NewObject<UHotPointDegatsVoiture>(this, TEXT("HotPointDegatsVoiture"));
			AddInstanceComponent(D);
			D->RegisterComponent();
		}
		if (NomVoiture.IsEmpty())
		{
			// Six voitures de démonstration enregistrées dans la carte sans modèle.
			// Ne pas attribuer le véhicule de police par défaut aux places civiles.
			if (IsNetStartupActor() && bGaree && !EstPolice() && GetWorld()->GetMapName().EndsWith(TEXT("L_VilleNeuve")))
			{
				TArray<FName> Rue;
				HotPointCarrosserie::Legeres().GenerateKeyArray(Rue);
				Rue.Sort(FNameLexicalLess());
				if (!Rue.IsEmpty())
				{
					// Numéro le long de la file, espacement des places de construire.py.
					const int32 Place = FMath::RoundToInt(GetActorLocation().Size2D() / 900.0);
					NomVoiture = Rue[Place % Rue.Num()].ToString();
					bModeleDeRue = true;
				}
			}
			if (NomVoiture.IsEmpty())
			{
				NomVoiture = HotPointVoitureDVK::VoitureDepart().ToString();
			}
		}
		bAntiDerapage = HotPointVoitureDVK::AntiDerapageAuDepart();
	}
	// la voiture du pack d'abord : son composant de conduite pose la masse, le centre de gravité et l'inertie au début de sa partie
	if (RechargerVoiture())
	{
		PoserVoiture();
	}
	// la conduite neuve : sa ligne de réglages (toutes les machines : les copies en font les ressorts) ; la conduite de départ est décidée
	// par le serveur (les copies ont reçu la sienne)
	LireReglagesPoursuite();
	if (HasAuthority())
	{
		ModeConduite = ModeDepart();
	}
	Super::BeginPlay();
	if (bVoitureValide)
	{
		Conduite->SetTireTemperatureC(HotPointVoitureForme::PneusChaudsC);
	}
	// le corps de la conduite en service ; le score de dérive : le serveur décide, avec la conduite du pack (les copies reçoivent le
	// tableau de bord)
	PoserModeConduite();
	MettreAJourVisuel(0.f);
	// les chocs du corps (le serveur les mesure : SurCoup) ; la boîte teintée d'après le type de voiture (toutes les machines)
	Corps->OnComponentHit.AddUniqueDynamic(this, &AHotPointVoiture::SurCoup);
	Peindre();
	// les effets du pack (T02q) : sur les machines qui ont un écran seulement
	if (GetNetMode() != NM_DedicatedServer && !Effets)
	{
		Effets = NewObject<UHotPointEffetsVoiture>(this, TEXT("Effets"));
		Effets->RegisterComponent();
	}
}

void AHotPointVoiture::EndPlay(const EEndPlayReason::Type Raison)
{
	MettreAJourEcran(false);
	Super::EndPlay(Raison);
}

// ============================================================================================================
// Conducteur, touches, réseau
// ============================================================================================================

void AHotPointVoiture::ActualiserToucheAction()
{
	if (InputComponent && IndexInteraction != INDEX_NONE && InputComponent->KeyBindings.IsValidIndex(IndexInteraction))
	{
		const FKey Agir = HotPointTouches::Touche(TEXT("Agir"));
		InputComponent->KeyBindings[IndexInteraction].Chord.Key = Agir;
	}
}

void AHotPointVoiture::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	// la conduite est lue au clavier à chaque image (LireClavier) ; E, au volant : descendre
	IndexInteraction = PlayerInputComponent->KeyBindings.Num();
	PlayerInputComponent->BindKey(HotPointTouches::Touche(TEXT("Agir")), IE_Pressed, this, &AHotPointVoiture::EntreeDescendre);
	// 29/11 : F12, la conduite d'avant la reprise ou la nouvelle, pour comparer (F1-F5, F9 et F11 sont pris par Unreal ; F6-F8 ailleurs)
	PlayerInputComponent->BindKey(EKeys::F12, IE_Pressed, this, &AHotPointVoiture::ToucheConduiteAvant);
}

void AHotPointVoiture::PossessedBy(AController* NouveauControleur)
{
	Super::PossessedBy(NouveauControleur);
	StyleTC4 = {};
	Tableau.DebutSiege = -1.;
	HeureGazTC4 = HeureFreinTC4 = AmorceTC4 = -10.;
	// un nouveau conducteur part de zéro, au clavier
	Entrees = FHotPointEntreesVoiture();
	bPiloteAuto = false;
	// T02t : ses touches datées repartent de zéro
	FScopeLock Verrou(&VerrouPas);
	Prediction.Reinitialiser();
}

void AHotPointVoiture::UnPossessed()
{
	Super::UnPossessed();
	Tableau.DebutSiege = -1.;
	StyleTC4 = {};
	// personne au volant : plus d'accélérateur ; à l'arrêt ou presque, le frein à main est serré ; sinon elle continue sur sa lancée
	// (08.15 : le policier IA descendu, elle n'est plus pilotée : sirène et moteur s'éteignent)
	RendreLeClavier();
	Entrees = FHotPointEntreesVoiture();
	Entrees.bFreinMain = GetVitesseSolKmh() < 20.f;
	// T02t : plus de touches datées, le pas reprend Entrees
	FScopeLock Verrou(&VerrouPas);
	Prediction.Reinitialiser();
	AccesGazTC4 = 1.f;
	bCouperTC4 = true;
}

#if !UE_BUILD_SHIPPING
static TAutoConsoleVariable<int32> CVarTC4Trace(TEXT("HotPoint.TC4.Trace"), 0, TEXT("Télémétrie du véhicule local sur 20 s."));
static FAutoConsoleCommandWithWorld ExportTC4(TEXT("HotPoint.TC4.Export"), TEXT("Exporte les 20 dernières secondes du véhicule local."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
	{
		auto* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
		if (auto* V = PC ? Cast<AHotPointVoiture>(PC->GetPawn()) : nullptr) V->ExporterTC4();
	}));
#endif

void AHotPointVoiture::ExporterTC4()
{
#if !UE_BUILD_SHIPPING
	TArray<FTraceTC4> Lignes;
	{
		FScopeLock Verrou(&VerrouPas);
		for (int32 I = 0; I < TracesTC4.Num(); ++I)
		{
			const auto& L = TracesTC4[(IndexTC4 + I) % TracesTC4.Num()];
			if (HorlogeTC4 - L.Temps <= 20.) Lignes.Add(L);
		}
	}
	if (Lignes.IsEmpty()) return;
	FString CSV(TEXT("temps_s,dt_s,cap_deg,trajectoire_deg,gaz,volant,frein,gaz_autorise,acces_siege,champ_deg,corrections,kmh,derive_deg,cible_deg,lacet_deg_s,poussee_N,frein_N,pivot_deg,contact_ag,N_ag,cm_ag,contact_ad,N_ad,cm_ad,contact_rg,N_rg,cm_rg,contact_rd,N_rd,cm_rd,frein_main,nitro,frein_main_autorise,nitro_autorise\n"));
	for (const auto& L : Lignes)
	{
		const auto& M = L.Mesure;
		CSV += FString::Printf(TEXT("%.5f,%.5f,%.2f,%.2f,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%d,%.3f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f"),
			L.Temps, L.Dt, L.Cap, L.Trajectoire, L.Gaz, L.Volant, L.Frein, L.GazApplique, L.Acces, L.Champ, L.Corrections,
			M.VitesseSolKmh, M.GlisseDeg, M.DriftAngleViseDeg, M.LacetDegS, M.PousseeN, M.FreinN, M.RotationPivotDeg);
		for (int32 R = 0; R < 4; ++R)
			CSV += FString::Printf(TEXT(",%d,%.1f,%.3f"), int32(M.bContact[R]), M.ChargeRoueN[R], M.CompressionCm[R]);
		CSV += FString::Printf(TEXT(",%d,%d,%d,%d"), int32(L.bFreinMain), int32(L.bNitro),
			int32(L.bFreinMainApplique), int32(L.bNitroApplique));
		CSV += LINE_TERMINATOR;
	}
	const FString Dossier = FPaths::ProjectSavedDir() / TEXT("Claude/TC4/traces");
	IFileManager::Get().MakeDirectory(*Dossier, true);
	const FString Fichier = Dossier / (FPaths::MakeValidFileName(GetInfoVoiture().Nom) + TEXT("_") + FDateTime::Now().ToString() + TEXT(".csv"));
	if (FFileHelper::SaveStringToFile(CSV, *Fichier, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		UE_LOG(LogHotPoint, Display, TEXT("TC4 %d pas : %s"), Lignes.Num(), *Fichier);
#endif
}

void AHotPointVoiture::DebutInstallationTC4()
{
	if (!HasAuthority() || !IsPlayerControlled()) return;
	Tableau.DebutSiege = GetWorld()->GetTimeSeconds();
	FScopeLock Verrou(&VerrouPas);
	AccesGazTC4 = 0.f;
}

void AHotPointVoiture::ActualiserSiegeTC4()
{
	const AGameStateBase* GS = GetWorld()->GetGameState();
	const double Heure = GS ? GS->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	// Repère partagé au début de la fermeture (59 % de la séquence de 1,6 s lue à 1,45).
	const float Acces = Tableau.DebutSiege < 0. ? 1.f :
		FMath::SmoothStep(0.65f, 0.85f, float(Heure - Tableau.DebutSiege));
	FScopeLock Verrou(&VerrouPas);
	AccesGazTC4 = Acces;
}

float AHotPointVoiture::ImpactTC4(float& Sens) const
{
	Sens = SensChocTC4;
	return ForceChocTC4 * FMath::Max(0.f, 1.f - float(GetWorld()->GetTimeSeconds() - HeureChocTC4) / 0.32f);
}

float AHotPointVoiture::ChargePneuTC4(int32 Roue) const
{
	if (ModeConduite != EHotPointModeConduite::Poursuite || Roue < 0 || Roue >= 4) return 1.f;
	const auto& M = PoursuiteJeu.Mesures();
	if (M.NombrePas == 0) return 1.f;
	const float Poids = FMath::Max(1.f, float(ReglagesPoursuite.masse_kg) * 2.4525f);
	return FMath::Clamp(M.ChargeRoueN[Roue] / Poids, 0.f, 1.4f);
}

void AHotPointVoiture::LireClavier()
{
	const APlayerController* Joueur = Cast<APlayerController>(GetController());
	if (!Joueur)
	{
		return;
	}
	// les touches arrivent déjà ramenées à leur place sur un clavier QWERTY (FHotPointClavier) : sur un AZERTY, Z arrive en W, Q en A
	auto Bas = [Joueur](const FKey& A, const FKey& B) { return Joueur->IsInputKeyDown(A) || Joueur->IsInputKeyDown(B); };
	FHotPointEntreesVoiture Lues;
	Lues.Gaz = Bas(EKeys::W, EKeys::Up) ? 1.f : 0.f;
	Lues.Frein = Bas(EKeys::S, EKeys::Down) ? 1.f : 0.f;
	Lues.Volant = (Bas(EKeys::D, EKeys::Right) ? 1.f : 0.f) - (Bas(EKeys::A, EKeys::Left) ? 1.f : 0.f);
	Lues.bFreinMain = Joueur->IsInputKeyDown(EKeys::SpaceBar);
	// nitro : Maj ou Ctrl de gauche (Ctrl : la touche du jeu d'origine, TOUCHES.md du pack)
	Lues.bNitro = Bas(EKeys::LeftShift, EKeys::LeftControl);
	// La manette et le clavier émettent le même format borné vers le serveur.
	// Les axes traités ont déjà la zone morte commune du jeu. Lire les valeurs
	// brutes applique les préférences de conduite une fois, seulement en voiture.
	if (const UPlayerInput* Manette = Joueur->PlayerInput)
	{
		if (Lues.Volant == 0.f)
			Lues.Volant = HotPointOptionsTC4::DirectionManette(Manette->GetRawKeyValue(EKeys::Gamepad_LeftX));
		Lues.Gaz = FMath::Max(Lues.Gaz, HotPointOptionsTC4::PedaleManette(Manette->GetRawKeyValue(EKeys::Gamepad_RightTriggerAxis)));
		Lues.Frein = FMath::Max(Lues.Frein, HotPointOptionsTC4::PedaleManette(Manette->GetRawKeyValue(EKeys::Gamepad_LeftTriggerAxis)));
	}
	Lues.bFreinMain |= Joueur->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom);
	Lues.bNitro |= Joueur->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
	const double T = GetWorld()->GetTimeSeconds();
	const bool bCourbe = FMath::Abs(Lues.Volant) > 0.55f && GetVitesseKmh() > 30.f;
	if (Lues.Gaz > 0.6f && Entrees.Gaz <= 0.6f)
	{
		if (bCourbe && HotPointOptionsTC4::DoubleGaz() && T - HeureGazTC4 < 0.32) AmorceTC4 = T;
		HeureGazTC4 = T;
	}
	if (Lues.Frein > 0.5f && Entrees.Frein <= 0.5f) HeureFreinTC4 = T;
	if (bCourbe && HotPointOptionsTC4::FreinDerive() && Entrees.Frein > 0.5f && Lues.Frein <= 0.5f && T - HeureFreinTC4 < 0.20)
		AmorceTC4 = T;
	if (bCourbe && T - AmorceTC4 < 0.18) Lues.bFreinMain = true;
	Entrees = Lues;
}

void AHotPointVoiture::BornerEntrees(FHotPointEntreesVoiture& E)
{
	const FHotPointEntreesVoiture Recu = E;
	E.Gaz = FMath::Clamp(E.Gaz, 0.f, 1.f);
	E.Frein = FMath::Clamp(E.Frein, 0.f, 1.f);
	E.Volant = FMath::Clamp(E.Volant, -1.f, 1.f);
	// NaN : Clamp le laisse passer ; une touche illisible vaut « relâchée »
	E.Gaz = FMath::IsFinite(E.Gaz) ? E.Gaz : 0.f;
	E.Frein = FMath::IsFinite(E.Frein) ? E.Frein : 0.f;
	E.Volant = FMath::IsFinite(E.Volant) ? E.Volant : 0.f;
	if (E.Gaz != Recu.Gaz || E.Frein != Recu.Frein || E.Volant != Recu.Volant)
	{
		++NbEntreesHorsBornes;
		const double Maintenant = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		if (Maintenant - JournalHorsBornes >= 1.0)
		{
			JournalHorsBornes = Maintenant;
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 VOITURE TRICHE REFUSEE : touches hors bornes pour %s (de %s) : gaz %.2f frein %.2f volant %.2f, ramenees a %.2f %.2f %.2f ; %d en tout"),
				*GetName(), GetController() ? *GetController()->GetName() : TEXT("personne"), Recu.Gaz, Recu.Frein, Recu.Volant, E.Gaz, E.Frein, E.Volant, NbEntreesHorsBornes);
		}
	}
}

void AHotPointVoiture::EssaiTricheEntrees(float Gaz, float Volant)
{
	TricheEnAttente = Entrees;
	TricheEnAttente.Gaz = Gaz;
	TricheEnAttente.Volant = Volant;
	bTricheEnAttente = true;
}

void AHotPointVoiture::ServeurEntrees_Implementation(FHotPointEntreesVoiture NouvellesEntrees)
{
	BornerEntrees(NouvellesEntrees);
	if (GetController())
	{
		FScopeLock Verrou(&VerrouPas);
		Entrees = NouvellesEntrees;
		Prediction.Recevoir(NouvellesEntrees);
	}
}

void AHotPointVoiture::EnvoyerEntrees(float Delta)
{
	// 08.21 : l'essai du client tricheur part ici, à l'image qui suit sa commande, par les deux chemins
	if (bTricheEnAttente)
	{
		bTricheEnAttente = false;
		ServeurEntrees(TricheEnAttente);
		const APlayerController* JoueurTriche = Cast<APlayerController>(GetController());
		ServeurEntreesDatees(TricheEnAttente, HotPointVoitureReseau::PasPhysique(GetWorld()) + (JoueurTriche ? JoueurTriche->GetNetworkPhysicsTickOffset() : 0));
	}
	// T02t : l'horloge des pas prête (moteur : APlayerController::GetPhysicsTimestamp) et la prédiction en service : les touches datées
	// du pas du serveur, à chaque image, et gardées ici pour le même pas (la voiture les applique chez le joueur au même pas que le serveur)
	APlayerController* Joueur = Cast<APlayerController>(GetController());
	if (HotPointVoitureReseau::PredictionVoulue() && Joueur && Joueur->GetNetworkPhysicsTickOffsetAssigned())
	{
		// les touches s'appliquent ici au pas qui suit (sans attendre) ; le pas de la physique note celui où elles ont changé, envoyé au
		// serveur à chaque image (renvoyé tant qu'il n'y a pas d'autre changement : une perte est rattrapée à l'image suivante)
		int32 PasChangement = INDEX_NONE;
		FHotPointEntreesVoiture EntreeChangement;
		{
			FScopeLock Verrou(&VerrouPas);
			if (!bPreditPas)
			{
				Prediction.Reinitialiser();
				bEtatServeurAttente = false;
				bEtatServeurDernier = false;
				PasChangementEntrees = INDEX_NONE;
			}
			DecalagePasServeur = Joueur->GetNetworkPhysicsTickOffset();
			bPreditPas = true;
			PasChangement = PasChangementEntrees;
			EntreeChangement = EntreesChangement;
		}
		if (PasChangement != INDEX_NONE)
		{
			ServeurEntreesDatees(EntreeChangement, PasChangement + Joueur->GetNetworkPhysicsTickOffset());
		}
		return;
	}
	// sinon comme avant : 30 envois par seconde, et tout de suite quand une touche change
	ArreterPrediction();
	EnvoiRestant -= Delta;
	if (EnvoiRestant <= 0.f || !(Entrees == EntreesEnvoyees))
	{
		ServeurEntrees(Entrees);
		EntreesEnvoyees = Entrees;
		EnvoiRestant = 1.f / HotPointVoitureForme::EnvoisParSeconde;
	}
}

void AHotPointVoiture::ArreterPrediction()
{
	FScopeLock Verrou(&VerrouPas);
	if (bPreditPas)
	{
		bPreditPas = false;
		bEtatServeurAttente = false;
		bEtatServeurDernier = false;
		Prediction.Reinitialiser();
	}
}

void AHotPointVoiture::PostNetReceivePhysicState()
{
	// T02t : la voiture que ce joueur prédit : l'état du serveur, daté de son pas, attend le prochain pas pour la recaler ; elle n'est
	// plus tirée vers lui par la réplication de la physique (qui la mettrait un aller-retour en arrière)
	if (!HasAuthority() && IsLocallyControlled())
	{
		const FRepMovement& Mouvement = GetReplicatedMovement();
		FScopeLock Verrou(&VerrouPas);
		if (bPreditPas && Mouvement.bRepPhysics && Mouvement.ServerFrame > 0)
		{
			EtatServeurAttente.Pas = Mouvement.ServerFrame - DecalagePasServeur + HotPointVoitureReseau::CVarDecalagePas.GetValueOnGameThread();
			EtatServeurAttente.Place = Mouvement.Location;
			EtatServeurAttente.Rotation = Mouvement.Rotation.Quaternion();
			EtatServeurAttente.Vitesse = Mouvement.LinearVelocity;
			// FRepMovement : degrés par seconde (PhysicsReplicationCache.cpp, RadiansToDegrees)
			EtatServeurAttente.VitesseAngulaire = FMath::DegreesToRadians(Mouvement.AngularVelocity);
			bEtatServeurAttente = true;
			if (UWorld* Monde = GetWorld())
			{
				if (FPhysScene* Scene = Monde->GetPhysicsScene())
				{
					if (IPhysicsReplication* Replication = Scene->GetPhysicsReplication())
					{
						Replication->RemoveReplicatedTarget(Corps);
					}
				}
			}
			return;
		}
	}
	Super::PostNetReceivePhysicState();
}

bool AHotPointVoiture::EstPredite() const
{
	FScopeLock Verrou(&const_cast<AHotPointVoiture*>(this)->VerrouPas);
	return bPreditPas;
}

FHotPointMesuresRecalage AHotPointVoiture::GetMesuresRecalage() const
{
	FScopeLock Verrou(&const_cast<AHotPointVoiture*>(this)->VerrouPas);
	return MesuresRecalage;
}

void AHotPointVoiture::ServeurEntreesDatees_Implementation(FHotPointEntreesVoiture NouvellesEntrees, int32 PasServeur)
{
	BornerEntrees(NouvellesEntrees);
	if (!GetController())
	{
		return;
	}
	// le fil du jeu lit Entrees (tableau de bord, télémétrie) : la dernière reçue ; le pas de la physique prend celle de son pas
	Entrees = NouvellesEntrees;
	FScopeLock Verrou(&VerrouPas);
	Prediction.Recevoir(NouvellesEntrees, PasServeur);
}

void AHotPointVoiture::EntreeDescendre()
{
	if (Conducteur || !HasAuthority())
	{
		ServeurDescendre();
	}
}

void AHotPointVoiture::ServeurDescendre_Implementation()
{
	if (Conducteur)
	{
		Conducteur->QuitterVoiture();
	}
}

void AHotPointVoiture::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointVoiture, bGaree);
	DOREPLIFETIME(AHotPointVoiture, bDepartFerme);
	DOREPLIFETIME(AHotPointVoiture, Conducteur);
	DOREPLIFETIME(AHotPointVoiture, Saisie);
	DOREPLIFETIME(AHotPointVoiture, NomVoiture);
	DOREPLIFETIME(AHotPointVoiture, Tableau);
	DOREPLIFETIME(AHotPointVoiture, ModeConduite);
	DOREPLIFETIME(AHotPointVoiture, bMoteurCasse);
	DOREPLIFETIME(AHotPointVoiture, DegatsVisibles);
	DOREPLIFETIME(AHotPointVoiture, bEntreeGlisseAncienne);
	DOREPLIFETIME(AHotPointVoiture, bConduiteAvant);
	DOREPLIFETIME(AHotPointVoiture, TypeVoiture);
	DOREPLIFETIME(AHotPointVoiture, bModeleDeRue);
	DOREPLIFETIME(AHotPointVoiture, TeinteRue);
	DOREPLIFETIME(AHotPointVoiture, bDuPasseur);
	DOREPLIFETIME(AHotPointVoiture, Habillage);
}

void AHotPointVoiture::ServeurDonnerCles(const TArray<APlayerState*>& Joueurs)
{
	if (!HasAuthority() || GetController() || Conducteur || Joueurs.IsEmpty()) return;
	FlushNetDormancy();
	bDepartFerme = true;
	RetirerCles();
	for (APlayerState* J : Joueurs)
	{
		if (UHotPointSalon* Salon = UHotPointSalon::De(J))
		{
			ClesDepart.AddUnique(J);
			Salon->ClesGarage.AddUnique(this);
			J->ForceNetUpdate();
		}
	}
	ForceNetUpdate();
}

bool AHotPointVoiture::ALesCles(const APawn* Joueur) const
{
	const UHotPointSalon* Salon = bDepartFerme ? UHotPointSalon::De(Joueur) : nullptr;
	return Salon && Salon->ClesGarage.Contains(this);
}

void AHotPointVoiture::RetirerCles()
{
	for (const TWeakObjectPtr<APlayerState>& J : ClesDepart)
	{
		if (UHotPointSalon* Salon = UHotPointSalon::De(J.Get()))
		{
			Salon->ClesGarage.Remove(this);
			J->ForceNetUpdate();
		}
	}
	ClesDepart.Reset();
}

bool AHotPointVoiture::DoitForcer(const APawn* Joueur) const
{
	if (bDepartFerme) return !ALesCles(Joueur);
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Joueur);
	if (EstPolice()) return !Etat || Etat->GetEquipe() != EHotPointEquipe::Police;
	return bGaree;
}

float AHotPointVoiture::DureeMontee(const APawn* Joueur, float VolS) const
{
	if (DoitForcer(Joueur)) return VolS;
	return ALesCles(Joueur) ? HotPointBoutique::Reglage(TEXT("voiture_cles_s"), 0.5f) : 0.f;
}

void AHotPointVoiture::ServeurOuvrir()
{
	if (!HasAuthority()) return;
	FlushNetDormancy();
	bGaree = false;
	bDepartFerme = false;
	RetirerCles();
	ForceNetUpdate();
}

void AHotPointVoiture::DefinirConducteur(AHotPointPersonnage* NouveauConducteur)
{
	Conducteur = NouveauConducteur;
	if (NouveauConducteur)
	{
		ServeurOuvrir();
	}
}

bool AHotPointVoiture::PolicierSansVoitureDePolice(const AActor* Acteur) const
{
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
	return Etat && Etat->GetEquipe() == EHotPointEquipe::Police && !EstPolice();
}

FHotPointInfoInteraction AHotPointVoiture::DonnerInfoInteraction(const APawn* Pion) const
{
	const AHotPointPersonnage* Acteur = Cast<AHotPointPersonnage>(Pion);
	FHotPointInfoInteraction Reponse;
	if (bDuPasseur)
	{
		return Reponse;
	}
	// 08.7 : moteur cassé : personne n'y monte
	if (bMoteurCasse && !Conducteur && !GetController())
	{
		Reponse.Message = FText::FromString(TEXT("Moteur cassé"));
		return Reponse;
	}
	// une voiture conduite est fermée, sauf pour un adversaire quand elle est arrêtée : il sort le conducteur (TC1 E21, 12/11)
	if (Conducteur || GetController())
	{
		if (Acteur && HotPointGestesVoiture::PeutSortirConducteur(this, Acteur))
		{
			Reponse.bDisponible = true;
			Reponse.Message = FText::FromString(TEXT("E (maintenir) — Sortir le conducteur"));
			Reponse.DureeMaintienS = HotPointGestesVoiture::Reglages().DureeSortirS;
		}
		return Reponse;
	}
	// 03.21 et 08.35 (N4) : un policier ne prend que des voitures de police (comme UHotPointConduitePack::VerifierCamp du joueur du pack)
	if (PolicierSansVoitureDePolice(Acteur))
	{
		Reponse.Message = FText::FromString(TEXT("Un policier ne prend que des voitures de police"));
		return Reponse;
	}
	Reponse.bDisponible = true;
	Reponse.DureeMaintienS = DureeMontee(Acteur, Acteur ? Acteur->GetLigne().duree_vol_voiture_s : 2.f);
	if (DoitForcer(Acteur))
	{
		Reponse.Message = FText::FromString(TEXT("E (maintenir) — Voler la voiture"));
	}
	else if (ALesCles(Acteur))
	{
		Reponse.Message = FText::FromString(TEXT("E (maintenir) — Déverrouiller et monter"));
	}
	else
	{
		Reponse.Message = FText::FromString(TEXT("E — Monter"));
	}
	return Reponse;
}

void AHotPointVoiture::Interagir(APawn* Pion)
{
	AHotPointPersonnage* Acteur = Cast<AHotPointPersonnage>(Pion);
	if (!HasAuthority() || !Acteur)
	{
		return;
	}
	// conduite : sortir le conducteur (TC1 E21) ; le serveur revérifie tout
	if (Conducteur)
	{
		HotPointGestesVoiture::ServeurSortirConducteur(this, Acteur);
		return;
	}
	// 03.21 : le serveur revérifie (un client tricheur qui saute l'invite)
	if (PolicierSansVoitureDePolice(Acteur))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Voiture %s refusée à %s : un policier ne prend que des voitures de police"), *GetName(), *Acteur->GetName());
		return;
	}
	const bool bEtaitGaree = DoitForcer(Acteur);
	if (Acteur->MonterDans(this) && bEtaitGaree)
	{
		OnVolee.Broadcast(this, Acteur);
		if (UHotPointEvenements* Evenements = UHotPointEvenements::Get(this))
		{
			Evenements->DiffuserVoitureVolee(this, Acteur);
		}
	}
}

void AHotPointVoiture::DebutMaintien(APawn* Pion)
{
	AHotPointPersonnage* Acteur = Cast<AHotPointPersonnage>(Pion);
	HotPointGestesVoiture::ServeurDebutMaintien(this, Acteur);
}

void AHotPointVoiture::FinMaintien(APawn* Pion, bool bTermine)
{
	AHotPointPersonnage* Acteur = Cast<AHotPointPersonnage>(Pion);
	HotPointGestesVoiture::ServeurFinMaintien(this, Acteur, bTermine);
}

// ============================================================================================================
// Commandes (serveur)
// ============================================================================================================

void AHotPointVoiture::Teleporter(const FTransform& Cible, float VitesseAvantCmS)
{
	SetActorTransform(Cible, false, nullptr, ETeleportType::TeleportPhysics);
	Corps->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	Corps->SetPhysicsLinearVelocity(Cible.GetUnitAxis(EAxis::X) * VitesseAvantCmS);
	// les roues lancées à la même vitesse, le rapport qui va avec (le plugin)
	Conduite->SetInitialSpeedKph(VitesseAvantCmS * 0.036f);
	VolantLisse = 0.f;
	// la dérive en cours est perdue (touche R, changement de voiture) : rien n'est encaissé (LoseChain, ajoutée au plugin : BreakChain
	// encaisse depuis le PluginPackage du 01/11)
	Derive->LoseChain();
	// T02q : sur cette machine (hôte), les traces sont coupées et la fumée s'arrête tout de suite (les copies voient le saut)
	if (Effets)
	{
		Effets->Couper();
	}
	// les deux conduites remises à zéro dès que la voiture est à sa nouvelle place : la conduite neuve entière (volant, gaz, minuteries,
	// frein à main ; turbo plein), la mémoire des ressorts du plugin recalée sur le sol (sans quoi : petit bond)
	DemanderRemiseAZero(Cible.GetLocation(), true);
}

// ============================================================================================================
// Pour les poursuites (T02p, tâche 7) : moteur cassé, type de voiture, chocs
// ============================================================================================================

void AHotPointVoiture::DefinirMoteurCasse(bool bCasse)
{
	if (!HasAuthority() || bCasse == bMoteurCasse)
	{
		return;
	}
	bMoteurCasse = bCasse;
	ForceNetUpdate(); // (p) levier 1 : réveille une voiture endormie pour le réseau
	// le pas de la physique le reçoit sous le verrou (les deux conduites) ; la conduite neuve le garde à travers ses remises à zéro
	{
		FScopeLock Verrou(&VerrouPas);
		bMoteurCassePas = bCasse;
	}
	UE_LOG(LogHotPoint, Display, TEXT("Voiture '%s' : moteur %s"), *GetName(), bCasse ? TEXT("cassé (plus de gaz ni de turbo ; volant et freins gardés)") : TEXT("réparé"));
}

void AHotPointVoiture::ServeurEcrireDegatsVisibles(const FHotPointDegatsVisibles& Nouveaux)
{
	if (!HasAuthority() || Nouveaux == DegatsVisibles)
	{
		return;
	}
	DegatsVisibles = Nouveaux;
	OnRep_DegatsVisibles();
	// (p) levier 1 : une voiture endormie pour le réseau se réveille pour envoyer ses nouveaux dégâts (Actor.cpp:3028)
	ForceNetUpdate();
}

bool AHotPointVoiture::EstTurboCoupe() const
{
	const FHotPointLigneDegatsVoiture& L = UHotPointDegatsVoiture::Ligne();
	return DegatsVisibles.Etat != 0 || DegatsVisibles.Vie < FMath::RoundToInt(L.TurboCoupePct / 100.f * 255.f);
}

void AHotPointVoiture::OnRep_DegatsVisibles()
{
	// le pas de la physique (serveur et joueur qui prédit sa voiture) : turbo coupé sous 10 % ; moteur cassé chez le joueur aussi
	FScopeLock Verrou(&VerrouPas);
	bTurboCoupePas = EstTurboCoupe();
	if (!HasAuthority())
	{
		bMoteurCassePas = DegatsVisibles.Etat != 0;
	}
}

void AHotPointVoiture::RecevoirBalle(float PartDeViePct, AActor* Tireur, const FHitResult& Impact)
{
	if (UHotPointDegatsVoiture* D = UHotPointDegatsVoiture::De(this))
	{
		D->ServeurBalle(PartDeViePct, Tireur, Impact.ImpactNormal);
	}
	// 08.15 : tirer sur la voiture d'un policier IA, c'est l'attaquer (posture, renfort)
	if (AHotPointPolicierIA* Agent = Cast<AHotPointPolicierIA>(GetController()))
	{
		if (UHotPointPolice* Police = UHotPointPolice::Get(this))
		{
			Police->SurAgentTouche(Agent, Tireur);
		}
	}
}

bool AHotPointVoiture::EstFermeeA(const AActor* Acteur) const
{
	if (bDuPasseur)
	{
		return true;
	}
	if (!EstSaisie())
	{
		return false;
	}
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Acteur);
	return !(EstPolice() && E && E->GetEquipe() == EHotPointEquipe::Police);
}

void AHotPointVoiture::ServeurDefinirSaisie(uint8 Valeur)
{
	if (HasAuthority() && Saisie != Valeur)
	{
		Saisie = Valeur;
		if (Valeur == 0 || Valeur == 255)
		{
			// voiture vide endormie : l'état part quand même
			FlushNetDormancy();
			ForceNetUpdate();
		}
	}
}

bool AHotPointVoiture::EstPolice() const
{
	return TypeVoiture.ToString().StartsWith(HotPointVoitureForme::PrefixePolice);
}

void AHotPointVoiture::Peindre()
{
	using namespace HotPointVoitureForme;
	TypePeint = TypeVoiture;
	CouleurBoite = EstPolice() ? TeintePolice : (TypeVoiture.ToString().StartsWith(PrefixeBandit) ? TeinteBandit : TeinteAutre);
	// Le camp peut aussi sélectionner une autre carrosserie et sa mécanique.
	if (!ActualiserProfilPoursuite()) PoserCaisse3D();
	if (GetNetMode() == NM_DedicatedServer || !Carrosserie)
	{
		return;
	}
	if (!PeintureBoite)
	{
		UMaterialInterface* Matiere = LoadObject<UMaterialInterface>(nullptr, MatiereFormes);
		PeintureBoite = Matiere ? Carrosserie->CreateDynamicMaterialInstance(0, Matiere) : nullptr;
	}
	if (PeintureBoite)
	{
		PeintureBoite->SetVectorParameterValue(TEXT("Color"), CouleurBoite);
	}
}

bool AHotPointVoiture::VitesseNotee(uint64 Image, FHotPointVitesseNotee& Out) const
{
	for (const FHotPointVitesseNotee& Notee : VitessesNotees)
	{
		if (Notee.Image == Image)
		{
			Out = Notee;
			return true;
		}
	}
	return false;
}

void AHotPointVoiture::SurCoup(UPrimitiveComponent* Composant, AActor* Autre, UPrimitiveComponent* AutreComposant, FVector Impulsion, const FHitResult& Coup)
{
	using namespace HotPointVoitureForme;
	if (!HasAuthority() || !GetWorld())
	{
		return;
	}
	// au plus un choc par autre acteur toutes les 0,25 s (un appui qui dure envoie un coup à chaque pas de la physique)
	const double Maintenant = GetWorld()->GetTimeSeconds();
	const TWeakObjectPtr<AActor> Cle(Autre);
	if (const double* Dernier = DerniersChocs.Find(Cle))
	{
		if (Maintenant - *Dernier < IntervalleChocS)
		{
			return;
		}
	}
	// les autres acteurs disparus ou touchés il y a longtemps sont oubliés
	for (auto It = DerniersChocs.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || Maintenant - It.Value() >= IntervalleChocS)
		{
			It.RemoveCurrent();
		}
	}
	DerniersChocs.Add(Cle, Maintenant);

	// la normale tournée vers la voiture (du point touché vers son centre de masse), quel que soit le sens rendu par la physique
	const FVector Point = Coup.ImpactPoint;
	FVector Normale = Coup.ImpactNormal.GetSafeNormal();
	if (FVector::DotProduct(Normale, Corps->GetCenterOfMass() - Point) < 0.0)
	{
		Normale = -Normale;
	}
	// la vitesse de rapprochement au point touché, selon la normale, juste avant le choc : la plus grande parmi les images notées depuis
	// FenetreChocS, les deux corps pris à la même image (l'autre : une voiture du jeu, ou un corps qui bouge ; le décor est immobile)
	const AHotPointVoiture* AutreVoiture = Cast<AHotPointVoiture>(Autre);
	const bool bAutreBouge = !AutreVoiture && AutreComposant && AutreComposant->IsSimulatingPhysics();
	const FVector VitesseAutreMaintenant = bAutreBouge ? AutreComposant->GetPhysicsLinearVelocityAtPoint(Point) : FVector::ZeroVector;
	double Rapprochement = 0.0;
	bool bMesure = false;
	for (const FHotPointVitesseNotee& Notee : VitessesNotees)
	{
		if (Maintenant - Notee.Temps > FenetreChocS)
		{
			continue;
		}
		FVector VitesseAutre = VitesseAutreMaintenant;
		if (AutreVoiture)
		{
			FHotPointVitesseNotee DeLAutre;
			if (!AutreVoiture->VitesseNotee(Notee.Image, DeLAutre))
			{
				continue;
			}
			VitesseAutre = DeLAutre.AuPoint(Point);
		}
		Rapprochement = FMath::Max(Rapprochement, -FVector::DotProduct(Notee.AuPoint(Point) - VitesseAutre, Normale));
		bMesure = true;
	}
	if (!bMesure)
	{
		// rien de noté (voiture tout juste posée) : les vitesses du moment
		const FVector VitesseAutre = AutreVoiture ? AutreVoiture->GetCorps()->GetPhysicsLinearVelocityAtPoint(Point) : VitesseAutreMaintenant;
		Rapprochement = FMath::Max(0.0, -FVector::DotProduct(Corps->GetPhysicsLinearVelocityAtPoint(Point) - VitesseAutre, Normale));
	}
	if (Rapprochement * 0.036 >= 22.) StyleTC4.Choc();
	OnChoc.Broadcast(this, Autre, static_cast<float>(Rapprochement * 0.036), Point, Normale);
	// T02q : les étincelles chez tous les joueurs (sans garantie ; le choc reste celui du serveur)
	MulticastChoc(Point, Normale, static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Rapprochement * 0.036), 0, 255)));
}

void AHotPointVoiture::MulticastChoc_Implementation(FVector_NetQuantize Point, FVector_NetQuantizeNormal Normale, uint8 VitesseChocKmh)
{
	if (IsLocallyControlled() && IsPlayerControlled() && VitesseChocKmh > 8)
	{
		float Sens = 0.f;
		const float Force = FMath::SmoothStep(8.f, 85.f, float(VitesseChocKmh));
		if (Force >= ImpactTC4(Sens))
		{
			HeureChocTC4 = GetWorld()->GetTimeSeconds();
			ForceChocTC4 = Force;
			SensChocTC4 = float(FVector::DotProduct(Normale, GetActorRightVector()));
		}
	}
	// rien sur un serveur dédié (pas de composant d'effets)
	if (Effets)
	{
		Effets->Choc(Point, Normale, VitesseChocKmh);
	}
	// T02s : la vibration du choc, sur la machine du conducteur seulement (le composant oublie le choc ailleurs)
	if (PresentationDVK)
	{
		PresentationDVK->Choc(VitesseChocKmh);
	}
	// S1 sons-voitures : le bruit du choc (selon ce qui est touché) sur chaque machine qui a un écran
	if (Son && GetNetMode() != NM_DedicatedServer)
	{
		Son->Choc(Point, Normale, VitesseChocKmh);
	}
}

// ============================================================================================================
// Lecture
// ============================================================================================================

float AHotPointVoiture::GetVitesseAvantCmS() const
{
	return Corps ? static_cast<float>(FVector::DotProduct(Corps->GetPhysicsLinearVelocity(), GetActorForwardVector())) : 0.f;
}

float AHotPointVoiture::GetVitesseKmh() const
{
	return GetVitesseAvantCmS() * 0.036f;
}

float AHotPointVoiture::GetVitesseSolKmh() const
{
	return Corps ? static_cast<float>(Corps->GetPhysicsLinearVelocity().Size2D()) * 0.036f : 0.f;
}

// les lectures ont le même sens dans les deux conduites : la conduite neuve d'après la photo de son dernier pas, le pack d'après son plugin

float AHotPointVoiture::GetGlisseDeg() const
{
	return ModeConduite == EHotPointModeConduite::Poursuite ? PoursuiteJeu.Mesures().GlisseDeg : Conduite->GetTelemetry().DriftAngleDeg;
}

int32 AHotPointVoiture::GetRouesAuSol() const
{
	if (ModeConduite == EHotPointModeConduite::Poursuite)
	{
		return PoursuiteJeu.Mesures().RouesAuSol;
	}
	int32 AuSol = 0;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		AuSol += Conduite->GetWheelState(Index).bGrounded ? 1 : 0;
	}
	return AuSol;
}

float AHotPointVoiture::GetRegime() const
{
	return ModeConduite == EHotPointModeConduite::Poursuite ? PoursuiteJeu.Mesures().Regime : Conduite->GetTelemetry().EngineRpm;
}

int32 AHotPointVoiture::GetRapport() const
{
	return ModeConduite == EHotPointModeConduite::Poursuite ? PoursuiteJeu.Mesures().Rapport : Conduite->GetTelemetry().Gear;
}

float AHotPointVoiture::GetEsc() const
{
	// la conduite neuve n'a pas d'anti-dérapage : elle ne glisse que si on le demande
	return ModeConduite == EHotPointModeConduite::Poursuite ? 0.f : Conduite->GetTelemetry().GameEscActivity;
}

float AHotPointVoiture::GetTurbo01() const
{
	// une copie de joueur ne calcule pas la réserve : celle du tableau de bord du serveur
	if (!HasAuthority())
	{
		return Tableau.Nitro / 100.f;
	}
	return ModeConduite == EHotPointModeConduite::Poursuite ? PoursuiteJeu.Mesures().Turbo01 : FMath::Clamp(Conduite->GetTelemetry().NitroRemaining, 0.f, 1.f);
}

float AHotPointVoiture::GetLacetDegS() const
{
	return Corps ? static_cast<float>(FVector::DotProduct(Corps->GetPhysicsAngularVelocityInDegrees(), GetActorUpVector())) : 0.f;
}

FVector AHotPointVoiture::GetSolSousCentreLocal() const
{
	return FVector(0.0, 0.0, -HotPointVoitureForme::CentreBoiteCm);
}

bool AHotPointVoiture::GetContactRoue(int32 Index, FVector& PointOut, FVector& NormaleOut) const
{
	if (Index < 0 || Index >= 4 || !Roues.IsValidIndex(Index) || !Roues[Index] || !EstVoitureValide())
	{
		return false;
	}
	// au sol : la conduite neuve, son ressort écrasé ; le pack, sa roue posée (les deux calculés aussi sur les copies) ; le point : sous la
	// roue à l'écran (elle suit l'image, pas seulement les pas de la physique), d'un rayon de roue, selon le haut de la voiture ; en l'air
	// aussi (T02q [4.2] : la fumée qui se dissipe suit la roue, pas le dernier point au sol)
	float Rayon = 0.f;
	bool bAuSol = false;
	if (ModeConduite == EHotPointModeConduite::Poursuite)
	{
		bAuSol = PoursuiteJeu.Mesures().CompressionCm[Index] > 0.f;
		Rayon = ReglagesPoursuite.rayon_roue_cm;
	}
	else
	{
		const UDVKVehicleDataAsset* D = Conduite ? Conduite->VehicleData.Get() : nullptr;
		if (!D)
		{
			return false;
		}
		bAuSol = Conduite->GetWheelState(Index).bGrounded;
		Rayon = D->GetWheel(Index).RadiusCm;
	}
	NormaleOut = GetActorUpVector();
	PointOut = Roues[Index]->GetComponentLocation() - NormaleOut * Rayon;
	return bAuSol;
}

float AHotPointVoiture::GetRotationRoue(int32 Index) const
{
	if (Index < 0 || Index >= 4 || !Roues.IsValidIndex(Index) || !Roues[Index] || !Corps || !EstVoitureValide())
	{
		return 0.f;
	}
	float RayonCm = 0.f;
	if (ModeConduite == EHotPointModeConduite::Poursuite)
	{
		RayonCm = ReglagesPoursuite.rayon_roue_cm;
	}
	else
	{
		const UDVKVehicleDataAsset* D = Conduite ? Conduite->VehicleData.Get() : nullptr;
		if (!D)
		{
			return 0.f;
		}
		// le serveur fait le pas complet du plugin (pneus compris) : la vraie rotation de sa roue
		if (HasAuthority())
		{
			return Conduite->GetWheelState(Index).AngularVelocity;
		}
		RayonCm = D->GetWheel(Index).RadiusCm;
	}
	if (RayonCm <= 0.f)
	{
		return 0.f;
	}
	// une roue qui roule : la vitesse du corps en son centre, le long de son sens de roulement (les roues avant braquées), sur son rayon
	const FVector Centre = Roues[Index]->GetComponentLocation();
	const FVector Avant = Roues[Index]->GetForwardVector();
	return static_cast<float>(FVector::DotProduct(Corps->GetPhysicsLinearVelocityAtPoint(Centre), Avant)) / RayonCm;
}

// ============================================================================================================
// La physique (60 pas par seconde, pas fixe)
// ============================================================================================================

void AHotPointVoiture::AsyncPhysicsTickActor(float Delta, float TempsSim)
{
	Super::AsyncPhysicsTickActor(Delta, TempsSim);

	// chaque conduite vérifie qu'elle a ses réglages (SimulerPas)
	if (!Corps || !Corps->IsSimulatingPhysics())
	{
		return;
	}
	// pendant le pas de la physique, seule la poignée « AsyncPhysicsTick » est permise
	FBodyInstanceAsyncPhysicsTickHandle Poignee = Corps->GetBodyInstanceAsyncPhysicsTickHandle();
	if (!Poignee)
	{
		return;
	}
	SimulerPas(Poignee, FMath::Clamp(Delta, 0.001f, 0.05f));
}

void AHotPointVoiture::SimulerPas(FBodyInstanceAsyncPhysicsTickHandle& Poignee, float Dt)
{
	using namespace HotPointVoitureForme;
	if (Poignee->M() < 1.0)
	{
		return;
	}
	const bool bServeur = HasAuthority();

	// T02t : les touches de ce pas (datées : celles du joueur pour ce pas ; sinon Entrees, comme avant) ; chez le joueur qui prédit sa
	// voiture : le recalage sur le dernier état du serveur (avant de lire le corps), puis l'état du début de ce pas noté
	FHotPointEntreesVoiture TouchesPas = Entrees;
	bool bComplet = bServeur;
	{
		const int32 PasCourant = HotPointVoitureReseau::PasPhysique(GetWorld());
		FScopeLock Verrou(&VerrouPas);
		const bool bPredite = !bServeur && bPreditPas && PasCourant != INDEX_NONE;
		if (bServeur)
		{
			Prediction.LireCommandes(PasCourant, Dt, TouchesPas);
		}
		if (bPredite)
		{
			bComplet = true;
			// le joueur applique ses touches tout de suite ; le pas où elles changent part au serveur (EnvoyerEntrees)
			if (PasChangementEntrees == INDEX_NONE || !(TouchesPas == EntreesChangement))
			{
				PasChangementEntrees = PasCourant;
				EntreesChangement = TouchesPas;
			}
			FHotPointEtatCorps Actuel = HotPointVoitureReseau::LireEtat(Poignee, PasCourant);
			if (bEtatServeurAttente)
			{
				bEtatServeurAttente = false;
				EtatServeurDernier = EtatServeurAttente;
				bEtatServeurDernier = true;
				const FHotPointRecalage Recalage = Prediction.Recaler(EtatServeurAttente, Actuel);
				MesuresRecalage.Ajouter(Recalage);
				if (Recalage.bApplique)
				{
					HotPointVoitureReseau::EcrireEtat(Poignee, Actuel);
				}
			}
			// arrêtée sur le serveur (il n'envoie plus rien tant qu'elle ne bouge pas) et presque arrêtée ici, sans gaz ni frein : elle
			// rejoint doucement la place du serveur
			if (bEtatServeurDernier && HotPointVoitureReseau::RejoindreRepos(EtatServeurDernier, TouchesPas, Actuel))
			{
				HotPointVoitureReseau::EcrireEtat(Poignee, Actuel);
			}
			Prediction.Noter(Actuel);
		}
	}
#if !UE_BUILD_SHIPPING
	const FHotPointEntreesVoiture CommandeDatee = TouchesPas;
#endif
	// une voiture endormie par la physique ne reçoit pas les forces de la conduite : réveillée dès qu'une touche la commande
	if (bComplet && HotPointVoitureReseau::ToucheQuiBouge(TouchesPas) && Poignee->ObjectState() == Chaos::EObjectStateType::Sleeping)
	{
		Poignee->SetObjectState(Chaos::EObjectStateType::Dynamic);
	}

	FCorpsPhysique Acces(Poignee, GetWorld());

	// ce que le fil du jeu a passé : la conduite en service, la ligne de réglages de la conduite neuve, la remise à zéro (après une
	// téléportation : au premier pas où la voiture est arrivée à sa place, la place passant à la physique avec un pas de retard)
	EHotPointModeConduite Mode = EHotPointModeConduite::Poursuite;
	bool bRemise = false;
	bool bConfiguree = false;
	bool bCasse = false;
	bool bEntreeAncienne = false;
	bool bSommeil = false;
	{
		FScopeLock Verrou(&VerrouPas);
		if (bCouperTC4)
		{
			Poursuite.AnnulerCommandesTC4();
			bCouperTC4 = false;
		}
		TouchesPas.Gaz *= AccesGazTC4;
		if (AccesGazTC4 < 1.f)
		{
			TouchesPas.bNitro = false;
			// Au repos le frein commande aussi la marche arrière.
			if (AccesGazTC4 <= 0.f) { TouchesPas.Frein = 0.f; TouchesPas.bFreinMain = false; }
		}
		bSommeil = bSommeilPhysiquePas && !bRemiseAPasser && !bReglagesAPasser;
		Mode = ModeVoulu;
		bCasse = bMoteurCassePas;
		bEntreeAncienne = bEntreeGlisseAnciennePas;
		// 08.6 : sous 10 % de vie, le turbo ne répond plus (rien d'autre ne change dans la conduite)
		if (bTurboCoupePas)
		{
			TouchesPas.bNitro = false;
		}
		if (bReglagesAPasser)
		{
			Poursuite.Configurer(ReglagesAPasser);
			bReglagesAPasser = false;
			bPoursuitePrete = true;
			bConfiguree = true;
		}
		if (bRemiseAPasser && (!bRemiseAvecCible || ++RemisePasAttendus > RemisePasMax
			|| FVector::DistSquared(Acces.Transform.GetLocation(), RemiseCible) < FMath::Square(RemiseToleranceCm)))
		{
			bRemiseAPasser = false;
			bRemettreSurRouesDemande = false;
			bRemise = true;
		}
	}
	// (p) calcul du serveur (fiche 08, mesure stat dumpave du 06/12) : les ~90 voitures garées faisaient chacune 4 rayons de roues à chaque
	// pas (2,7 ms sur 19). Endormie pour le réseau (calme 2 s, sans conducteur), à l'endroit et sans touche : son corps est endormi
	// (EObjectStateType::Sleeping : ni gravité ni forces, la place ne bouge plus) et le pas s'arrête là. Un choc, un tir (impulsion) ou une
	// poussée la réveillent (Dynamic) : le pas reprend, le fil du jeu voit qu'elle bouge et la réveille pour le réseau.
	if (bServeur && bSommeil && !bRemise && !bConfiguree && !HotPointVoitureReseau::ToucheQuiBouge(TouchesPas)
		&& Acces.Transform.GetUnitAxis(EAxis::Z).Z > 0.5)
	{
		if (Poignee->ObjectState() == Chaos::EObjectStateType::Dynamic)
		{
			Poignee->SetObjectState(Chaos::EObjectStateType::Sleeping);
		}
		if (Poignee->ObjectState() == Chaos::EObjectStateType::Sleeping)
		{
			return;
		}
	}
	if (bRemise)
	{
		Poursuite.Reinitialiser();
	}
	// moteur cassé (T02p, tâche 7) : gardé à travers les remises à zéro de la conduite neuve
	Poursuite.DefinirMoteurCasse(bCasse);
	// l'entrée en glisse (T02u ; F6 : celle d'avant), même chez l'invité qui prédit
	Poursuite.DefinirEntreeAncienne(bEntreeAncienne);

	// ---- la conduite neuve : le pas complet sur le serveur (touches du conducteur), les ressorts seuls sur les copies ----
	if (Mode == EHotPointModeConduite::Poursuite)
	{
		if (!bPoursuitePrete)
		{
			return;
		}
		const FHotPointCommandePoursuite Commande = PasPoursuite(Poursuite, Acces, this, TouchesPas, Dt, !bComplet);
		// la photo du pas pour le fil du jeu ; sur le toit, arrêtée : la demande de remise sur roues (sauf si une remise à zéro attend)
		FScopeLock Verrou(&VerrouPas);
		PoursuitePhoto = Poursuite;
#if !UE_BUILD_SHIPPING
		if (bTraceTC4 && bComplet)
		{
			HorlogeTC4 += Dt;
			const float CapBrut = float(Acces.Transform.Rotator().Yaw);
			const int32 Precedent = IndexTC4 ? IndexTC4 - 1 : TracesTC4.Num() - 1;
			const float Cap = Precedent < 0 ? CapBrut : TracesTC4[Precedent].Cap +
				FMath::FindDeltaAngleDegrees(FRotator::NormalizeAxis(TracesTC4[Precedent].Cap), CapBrut);
			const float Direction = Acces.Vitesse.SizeSquared2D() > 1. ? float(Acces.Vitesse.Rotation().Yaw) : Cap;
			const FTraceTC4 L {HorlogeTC4, Dt, Cap, Direction, CommandeDatee.Gaz, CommandeDatee.Volant, CommandeDatee.Frein,
				TouchesPas.Gaz, AccesGazTC4, ChampTC4, MesuresRecalage.Appliques, Poursuite.Mesures(),
				CommandeDatee.bFreinMain, CommandeDatee.bNitro, TouchesPas.bFreinMain, TouchesPas.bNitro};
			if (TracesTC4.Num() < 4800) TracesTC4.Add(L);
			else { TracesTC4[IndexTC4] = L; IndexTC4 = (IndexTC4 + 1) % TracesTC4.Num(); }
		}
#endif
		if (Commande.bRemettreSurRoues && !bRemiseAPasser)
		{
			bRemettreSurRouesDemande = true;
		}
		return;
	}
	if (bRemise || bConfiguree)
	{
		FScopeLock Verrou(&VerrouPas);
		PoursuitePhoto = Poursuite;
	}

	// ---- la conduite du pack ----
	if (!bVoitureValide)
	{
		return;
	}
	// remise à zéro : la mémoire des ressorts du plugin (son amortisseur est calculé par différence d'un pas à l'autre) recalée sur le sol,
	// par un pas de ressorts seuls dont les forces sont jetées
	if (bRemise)
	{
		Acces.bMuet = true;
		Conduite->SimulateStep(Dt, Acces, true);
		Acces.bMuet = false;
	}

	// les copies des joueurs : les ressorts seuls (le serveur décide) ; le joueur qui prédit sa voiture fait le pas complet (T02t)
	if (!bComplet)
	{
		Conduite->SimulateStep(Dt, Acces, true);
		return;
	}

	// le serveur : les touches du conducteur, le volant lissé comme dans le pion de démonstration (DVKVehiclePawn::Tick), puis le pas
	// complet du plugin (pneus, moteur, boîte, freins, aides) ; le pilote du plugin donne un angle : ni lissage ni aide à la direction
	const FHotPointEntreesVoiture& Touches = TouchesPas;
	const bool bAngle = bVolantDirect;
	VolantLisse = bAngle ? Touches.Volant : VolantLisse + FMath::Clamp(Touches.Volant - VolantLisse, -PasVolant, PasVolant) * FMath::Min(1.f, 12.f * Dt);
	Conduite->bSteeringWheelInput = bAngle;
	// moteur cassé (T02p, tâche 7) : ni gaz ni nitro ; le volant et les freins gardés
	Conduite->SetThrottleInput(bCasse ? 0.f : Touches.Gaz);
	Conduite->SetBrakeInput(Touches.Frein);
	Conduite->SetSteeringInput(VolantLisse);
	Conduite->SetHandbrakeInput(Touches.bFreinMain ? 1.f : 0.f);
	Conduite->SetNitroInput(!bCasse && Touches.bNitro);
	Conduite->SimulateStep(Dt, Acces, false);
}

// ============================================================================================================
// Chaque image : touches du conducteur, ce qui se voit
// ============================================================================================================

void AHotPointVoiture::Tick(float Delta)
{
	using namespace HotPointVoitureForme;
	Super::Tick(Delta);

	// la conduite neuve : la photo de son dernier pas ; sa demande de remise sur roues (serveur : sur le toit, arrêtée, depuis
	// remise_sur_roues_s : reposée sur place, à plat, même cap)
	bool bRemettre = false;
	{
		FScopeLock Verrou(&VerrouPas);
		PoursuiteJeu = PoursuitePhoto;
#if !UE_BUILD_SHIPPING
		const auto* PCTrace = Cast<APlayerController>(GetController());
		bTraceTC4 = PCTrace && PCTrace->IsLocalController() && CVarTC4Trace.GetValueOnGameThread() != 0;
		if (bTraceTC4 && PCTrace->PlayerCameraManager)
			ChampTC4 = PCTrace->PlayerCameraManager->GetFOVAngle();
		if (!bTraceTC4 && TracesTC4.Num()) { TracesTC4.Empty(); HorlogeTC4 = 0.; IndexTC4 = 0; }
#endif
		bRemettre = bRemettreSurRouesDemande && !bRemiseAPasser;
		bRemettreSurRouesDemande = false;
	}
	if (bRemettre && HasAuthority() && ModeConduite == EHotPointModeConduite::Poursuite)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Voiture '%s' : sur le toit, arrêtée : remise sur ses roues sur place"), *GetName());
		Teleporter(FTransform(FRotator(0.0, GetActorRotation().Yaw, 0.0), GetActorLocation() + FVector(0.0, 0.0, RemiseSurRouesHauteurCm)), 0.f);
	}
	// serveur : la vitesse du corps à cette image, avant que la physique de l'image ne la change (la vitesse d'avant un choc : SurCoup)
	if (HasAuthority() && Corps)
	{
		FHotPointVitesseNotee Notee;
		Notee.Image = GFrameCounter;
		Notee.Temps = GetWorld()->GetTimeSeconds();
		Notee.Vitesse = Corps->GetPhysicsLinearVelocity();
		Notee.Rotation = Corps->GetPhysicsAngularVelocityInRadians();
		Notee.Centre = Corps->GetCenterOfMass();
		if (VitessesNotees.Num() < VitessesNoteesMax)
		{
			VitessesNotees.Add(Notee);
		}
		else
		{
			VitessesNotees[ProchaineVitesse] = Notee;
		}
		ProchaineVitesse = (ProchaineVitesse + 1) % VitessesNoteesMax;
	}
	// (p) levier 1 (fiche 08, 06/12) : une voiture sans conducteur, immobile et inchangée depuis 2 s s'endort pour le réseau
	// (DORM_DormantAll, Actor.h:3174) : le serveur ne l'examine plus et n'envoie plus rien ; elle se réveille dès qu'elle bouge (choc,
	// tir, poussée), qu'on y monte, ou que ce que voient les joueurs change (modèle, peinture, garée, moteur cassé, conduite ;
	// les dégâts réveillent par ForceNetUpdate, Actor.cpp:3028). HotPoint.Reseau.SommeilVoitures 0 : comme avant (mesure avant/après).
	if (HasAuthority() && Corps && GetNetMode() != NM_Standalone)
	{
		const double Maintenant = GetWorld()->GetTimeSeconds();
		const uint32 Signature = HashCombine(HashCombine(HashCombine(GetTypeHash(NomVoiture), GetTypeHash(TypeVoiture)), HashCombine(GetTypeHash(bGaree), GetTypeHash(bMoteurCasse))),
			HashCombine(HashCombine(GetTypeHash(Habillage.Couleur), GetTypeHash(Habillage.EstPreparee())),
				HashCombine(GetTypeHash(static_cast<uint8>(ModeConduite)), HashCombine(GetTypeHash(bEntreeGlisseAncienne), GetTypeHash(bConduiteAvant)))));
		const bool bOccupee = Conducteur != nullptr || GetController() != nullptr;
		const bool bBouge = Corps->GetPhysicsLinearVelocity().SizeSquared() > FMath::Square(5.0) || Corps->GetPhysicsAngularVelocityInRadians().SizeSquared() > FMath::Square(0.05);
		const bool bPermis = CVarHotPointSommeilVoitures.GetValueOnGameThread() != 0;
		if (!bPermis || bOccupee || bBouge || Signature != SignatureReseau)
		{
			CalmeReseauDepuis = Maintenant;
			SignatureReseau = Signature;
			if (!IsReplicatingMovement())
			{
				SetReplicatingMovement(true);
			}
			if (GetPhysicsReplicationMode() != EPhysicsReplicationMode::PredictiveInterpolation)
			{
				SetPhysicsReplicationMode(EPhysicsReplicationMode::PredictiveInterpolation);
			}
			if (NetDormancy != DORM_Awake)
			{
				SetNetDormancy(DORM_Awake);
			}
			FScopeLock Verrou(&VerrouPas);
			bSommeilPhysiquePas = false;
		}
		else if (NetDormancy == DORM_Awake && Maintenant - CalmeReseauDepuis >= 2.0)
		{
			// mesure du 06/12 (canal compteur d'octets) : 90 voitures « endormies » envoyaient encore ~0,5 ko/s chacune par joueur : le corps
			// physique d'une voiture garée tremble de quelques millimètres, sa place répliquée change à chaque image et le moteur ne peut
			// pas finir de l'endormir. Endormie, elle n'envoie plus sa place (les copies restent là où elles sont, immobiles) ; réveillée,
			// elle la renvoie aussitôt.
			// 06/12, 20 h : sans sa place, un joueur arrivé après (ou qui la revoit après l'avoir perdue de vue) la voyait à sa place de la
			// carte, pas là où le serveur l'a laissée (mesure : 9 à 16 m d'écart, conducteur du banc refusé « trop loin »). Depuis que son
			// corps dort aussi (SommeilPhysique), sa place ne tremble plus : elle reste envoyée (ouverture du canal) et le sommeil réseau
			// s'achève quand même. Sans le sommeil physique, comme le 06/12 à midi (place coupée).
			// Mesure suivante (même soir) : place gardée, chaque voiture envoyait encore ~0,6 ko/s : en PredictiveInterpolation, le mouvement
			// répliqué porte le numéro du pas de physique du serveur (ActorReplication.cpp:448-458), changé à chaque pas : jamais « inchangé »,
			// le sommeil réseau ne s'achevait pas (la vraie cause du « tremblement » du midi). Endormie, elle passe en mode Default (état du
			// corps endormi : fixe) ; réveillée, elle reprend PredictiveInterpolation. Réglage du serveur seulement (non répliqué, Actor.h:919).
			if (CVarHotPointSommeilPhysique.GetValueOnGameThread() == 0)
			{
				SetReplicatingMovement(false);
			}
			else
			{
				SetPhysicsReplicationMode(EPhysicsReplicationMode::Default);
			}
			SetNetDormancy(DORM_DormantAll);
			FScopeLock Verrou(&VerrouPas);
			bSommeilPhysiquePas = CVarHotPointSommeilPhysique.GetValueOnGameThread() != 0;
		}
	}
	// un type de voiture changé (ou reçu du serveur) : la boîte reteintée
	if (TypeVoiture != TypePeint)
	{
		Peindre();
	}
#if WITH_EDITOR
	// dans l'éditeur, Data/ConduitePoursuite.csv est relu toutes les 0,5 s : un réglage changé est pris en roulant (le corps aussi)
	const double Horloge = FPlatformTime::Seconds();
	if (Horloge >= ProchaineRelecture)
	{
		ProchaineRelecture = Horloge + RelectureS;
		ActualiserProfilPoursuite();
	}
#endif

	if (Tableau.DebutSiege >= 0. && (HasAuthority() || IsLocallyControlled())) ActualiserSiegeTC4();
	if (IsLocallyControlled())
	{
		if (!bPiloteAuto)
		{
			LireClavier();
		}
		// un invité envoie ses touches au serveur, qui décide
		if (!HasAuthority())
		{
			EnvoyerEntrees(Delta);
		}
	}
	else if (!HasAuthority())
	{
		// plus au volant : sa copie redevient une copie comme les autres
		ArreterPrediction();
	}
	if (HasAuthority())
	{
		if (ModeConduite == EHotPointModeConduite::Poursuite && IsPlayerControlled() && !bMoteurCasse)
			StyleTC4.Avancer(PoursuiteJeu.Mesures(), GetActorLocation(), Delta);
		else if (bMoteurCasse) StyleTC4.Choc();
		MettreAJourTableau();
	}
	MettreAJourVisuel(Delta);
	if (GetNetMode() != NM_DedicatedServer)
	{
		MettreAJourSon(Delta);
		// T02q : les effets du pack, d'après l'état déjà connu ici (les roues viennent d'être placées à l'écran)
		if (Effets)
		{
			Effets->MettreAJour(Delta);
		}
		// T02s : le plugin DVKPresentation (vibrations, écran J, rig K), créé au premier besoin et seulement sur la voiture que conduit le
		// joueur de cette machine (jamais pour toutes les voitures)
		if (!PresentationDVK && UHotPointPresentationDVK::EstConduiteIci(this))
		{
			PresentationDVK = NewObject<UHotPointPresentationDVK>(this, TEXT("PresentationDVK"));
			PresentationDVK->RegisterComponent();
		}
		if (PresentationDVK)
		{
			PresentationDVK->MettreAJour(Delta);
		}
	}
	// notre tableau de bord, sauf quand l'écran du pack est posé (touche J de l'outil d'essai)
	MettreAJourEcran(IsLocallyControlled() && IsPlayerControlled() && EstVoitureValide() && !UHotPointPresentationDVK::EcranDVKActif(GetController()));
}

float AHotPointVoiture::GetRegimeLimite() const
{
	if (ModeConduite == EHotPointModeConduite::Poursuite)
	{
		return bPoursuiteValide ? ReglagesPoursuite.regime_max_rpm : 0.f;
	}
	const UDVKVehicleDataAsset* Donnees = Conduite ? Conduite->VehicleData.Get() : nullptr;
	return bVoitureValide && Donnees ? Donnees->Engine.LimitRpm : 0.f;
}

void AHotPointVoiture::MettreAJourTableau()
{
	// moteur allumé : quelqu'un la conduit (joueur ou pilote automatique), et il n'est pas cassé (T02p, tâche 7)
	const bool bMoteur = (Conducteur != nullptr || GetController() != nullptr || bPiloteAuto) && !bMoteurCasse;
	// T02q [4.7] : conduite par le pilote automatique (IA d'essai), sans joueur ; dès la première image (avant le premier pas)
	Tableau.bPiloteAuto = bPiloteAuto && Conducteur == nullptr && !IsPlayerControlled();
	if (ModeConduite == EHotPointModeConduite::Poursuite)
	{
		// la conduite neuve : régime et rapport virtuels, la pédale lissée, ses pneus, son turbo et le score de style
		const FHotPointMesuresPoursuite& M = PoursuiteJeu.Mesures();
		// avant son premier pas, ses mesures sont vides (régime 0) : le tableau garde ses valeurs de départ
		if (M.Regime <= 0.f)
		{
			return;
		}
		Tableau.Regime = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt(M.Regime), 0, 65535));
		Tableau.Rapport = static_cast<int8>(FMath::Clamp(M.Rapport, -1, 12));
		Tableau.Charge = static_cast<uint8>(FMath::RoundToInt(FMath::Clamp(M.Charge01, 0.f, 1.f) * 255.f));
		Tableau.Crissement = static_cast<uint8>(FMath::RoundToInt(FMath::Clamp(M.Crissement01, 0.f, 1.f) * 255.f));
		// 08.6 : turbo coupé (sous 10 % de vie) ou moteur cassé : le tableau montre un turbo vide (vu à l'image le 03/12 : « 100 % »)
		Tableau.Nitro = EstTurboCoupe() ? 0 : static_cast<uint8>(FMath::RoundToInt(FMath::Clamp(M.Turbo01, 0.f, 1.f) * 100.f));
		const bool bPrimes = bMoteur && !EstTurboCoupe();
		Tableau.GainSautPct = bPrimes ? M.GainSautPct : 0;
		Tableau.GainDerivePct = bPrimes ? M.GainDerivePct : 0;
		Tableau.Derive = StyleTC4.Points;
		Tableau.Multiplicateur = uint8(10 * FMath::Max(1, StyleTC4.Palier));
		Tableau.DeriveTotale = StyleTC4.Total;
		Tableau.AngleGlisse = int8(FMath::Clamp(FMath::RoundToInt(M.GlisseDeg), -90, 90));
		Tableau.bPivot = M.bPivot;
		Tableau.bMoteur = bMoteur;
		// le turbo pousse (le pas l'a décidé : touche, réserve, gaz, marche avant, moteur pas cassé)
		Tableau.bTurbo = M.bTurbo && bMoteur;
		return;
	}

	const FDVKTelemetry& T = Conduite->GetTelemetry();
	// avant le premier pas du plugin, sa télémétrie est vide (régime 0, nitro 0) : le tableau garde ses valeurs de départ
	if (T.EngineRpm <= 0.f)
	{
		return;
	}
	Tableau.Regime = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt(T.EngineRpm), 0, 65535));
	Tableau.Rapport = static_cast<int8>(FMath::Clamp(T.Gear, -1, 12));
	// la pédale qui fait avancer : en marche arrière, c'est le frein (comme dans le plugin)
	const float Pedale = T.Gear < 0 ? Entrees.Frein : Entrees.Gaz;
	Tableau.Charge = static_cast<uint8>(FMath::RoundToInt(FMath::Clamp(Pedale, 0.f, 1.f) * 255.f));
	// les pneus crissent comme dans le pion de démonstration du pack (DVKVehiclePawn::FillPresentationState) : glissement au-delà de
	// 0,1 (sur 0,6) ou angle de dérive au-delà de 3° (sur 10°), la roue au sol qui glisse le plus
	float Crisse = 0.f;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FDVKWheelState W = Conduite->GetWheelState(Index);
		if (W.bGrounded)
		{
			Crisse = FMath::Max(Crisse, FMath::Clamp((FMath::Abs(W.SlipRatio) - 0.1f) / 0.6f, 0.f, 1.f));
			Crisse = FMath::Max(Crisse, FMath::Clamp((FMath::Abs(FMath::RadiansToDegrees(W.SlipAngleRad)) - 3.f) / 10.f, 0.f, 1.f));
		}
	}
	Tableau.Crissement = static_cast<uint8>(FMath::RoundToInt(Crisse * 255.f));
	Tableau.GainSautPct = 0;
	Tableau.GainDerivePct = 0;
	Tableau.Nitro = EstTurboCoupe() ? 0 : static_cast<uint8>(FMath::RoundToInt(FMath::Clamp(T.NitroRemaining, 0.f, 1.f) * 100.f));
	Tableau.Derive = FMath::RoundToInt(Derive->GetChainScore());
	Tableau.Multiplicateur = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Derive->GetMultiplier() * 10.f), 0, 255));
	Tableau.DeriveTotale = FMath::RoundToInt(Derive->GetTotalScore());
	Tableau.bMoteur = bMoteur;
	// la nitro du plugin pousse : sa règle (touche, réserve d'au moins 10 %, force multipliée par la pédale : pédale au-dessus de 0), le
	// moteur en marche (pas cassé : SimulerPas coupe la touche)
	Tableau.bTurbo = bMoteur && Entrees.bNitro && T.NitroRemaining >= HotPointVoitureForme::ReserveNitroPlugin && Pedale > 0.f;
}

void AHotPointVoiture::MettreAJourSon(float Delta)
{
	// S1 sons-voitures (11/11) : le composant du son décide de tout (sons enregistrés de la voiture, distance, sons ponctuels, klaxon
	// et sirène) d'après l'état déjà répliqué ; rien à entendre ou trop loin : le son est arrêté (il ne coûte rien)
	Son->MettreAJour(Delta);
	bSonJoue = Son->IsPlaying();
	if (!bSonJoue)
	{
		return;
	}

	// vérification : après 5 s de son, une ligne au journal dit s'il est calculé (0 échantillon : pas d'audio, par exemple sans écran)
	TempsSon += Delta;
	if (!bSonVerifie && TempsSon > 5.f)
	{
		bSonVerifie = true;
		UE_LOG(LogHotPoint, Display, TEXT("Voiture '%s' : son %s : %lld échantillons en %.0f s, niveau %.2f, %d voix (%s, %d cylindres)"), *GetName(),
			Son->UtiliseBanque() ? *FString::Printf(TEXT("enregistré (banque %s)"), *Son->GetNomBanque()) : TEXT("calculé"),
			Son->GetEchantillons(), TempsSon, Son->GetNiveau(), Son->GetVoixActives(), *GetInfoVoiture().Nom, GetInfoVoiture().Cylindres);
	}
}

namespace HotPointInstruments
{
	/** Affichage local, sans interpolation de la vitesse ni de la réserve répliquée. */
	class SCompteur final : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCompteur) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&, AHotPointVoiture* Source)
		{
			Voiture = Source;
			Arrivee = Source->GetWorld()->GetTimeSeconds();
			SetVisibility(EVisibility::HitTestInvisible);
			ForceVolatile(true);
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Sortie,
			int32 Couche, const FWidgetStyle&, bool) const override
		{
			const AHotPointVoiture* V = Voiture.Get();
			if (!V) return Couche;
			const FHotPointTableauVoiture& B = V->GetTableau();
			const FVector2f T = Geo.GetLocalSize();
			const FVector2f Marge = T * (HotPointReglages::MargeEcran() / 100.f);
			const float S = (T.Y - 2.f * Marge.Y) / 900.f * HotPointReglages::TailleInterface() / 100.f;
			const FVector2f Base = T - Marge - FVector2f(334.f, 196.f) * S;
			const bool bContraste = HotPointOptionsTC4::Contraste();
			const FLinearColor Fond(0.005f, 0.012f, 0.025f, 0.83f);
			const FLinearColor Or = FLinearColor::FromSRGBColor(FColor(255, 195, 43));
			const FLinearColor Glace = FLinearColor::FromSRGBColor(FColor(87, 238, 222));
			const FLinearColor Blanc = FLinearColor::White;
			const FLinearColor Froid(0.61f, 0.73f, 0.81f);
			const FLinearColor Cuve(0.061f, 0.098f, 0.138f);
			const FSlateRoundedBoxBrush Plat(Blanc, 1.5f * S);
			auto Bloc = [&](float X, float Y, float L, float H, const FLinearColor& Teinte)
			{
				if (L <= 0.f) return;
				// Le décalage suit la même pente pour toutes les bandes.
				const FVector2f Ancre = Base + FVector2f(X + (81.f - Y - H * 0.5f) * 0.105f, Y) * S;
				FSlateDrawElement::MakeBox(Sortie, ++Couche, Geo.ToPaintGeometry(FVector2f(L, H) * S, FSlateLayoutTransform(Ancre),
					FSlateRenderTransform(FShear2D(-0.105f, 0.f)), FVector2f(0.5f, 0.5f)), &Plat, ESlateDrawEffect::None, Teinte);
			};
			const auto Mesure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			auto Inscrire = [&](const FString& Mot, float X, float Y, float Taille, const FLinearColor& Teinte, float Align = 0.f)
			{
				auto Police = FCoreStyle::GetDefaultFontStyle("BoldItalic", FMath::Max(7, FMath::RoundToInt(Taille * S * 0.75f)));
				Police.OutlineSettings.OutlineSize = FMath::Max(1, FMath::RoundToInt(S * (bContraste ? 2.5f : 1.5f)));
				Police.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.003f, 0.012f, 0.84f);
				const FVector2f Dims(Mesure->Measure(Mot, Police));
				const FVector2f Place = Base + FVector2f(X, Y) * S - FVector2f(Dims.X * Align, Dims.Y * 0.5f);
				FSlateDrawElement::MakeText(Sortie, ++Couche, Geo.ToPaintGeometry(Dims, FSlateLayoutTransform(Place)), Mot, Police, ESlateDrawEffect::None, Teinte);
			};
			const FHotPointDegatsVisibles& D = V->GetDegatsVisibles();
			const int32 Vie = D.Vie == 0 ? 0 : FMath::Max(1, FMath::RoundToInt(D.Vie * (100.f / 255.f)));
			const FLinearColor Alerte = FLinearColor::FromSRGBColor(FColor(255, 83, 67));
			const FLinearColor Sante = Vie <= 25 ? Alerte : Vie <= 55 ? Or : Glace;
			const auto& Fiche = V->GetInfoVoiture();
			const double Tps = V->GetWorld()->GetTimeSeconds();
			const float Vitesse = V->GetVitesseSolKmh();
			const int32 Angle = FMath::RoundToInt(V->GetGlisseDeg());
			const bool bPoursuite = V->GetModeConduite() == EHotPointModeConduite::Poursuite;
			float Sens = 0.f;
			const bool bChoc = V->ImpactTC4(Sens) > 0.f;
			const auto& M = V->MesuresCompteurTC4();
			Lecture.Actualiser(M, Tps, !bPoursuite || bChoc || Vie == 0);
			const bool bPivot = bPoursuite && !bChoc && M.bPivot && M.RouesAuSol >= 2;
			const bool bGlisse = bPoursuite ? Lecture.bGlisse :
				(!bChoc && V->GetRouesAuSol() >= 2 && B.Derive > 0 && Vitesse >= 15.f && FMath::Abs(Angle) >= 10);
			if (bContraste) Bloc(7, -34, 296, 204, Fond);
			const TCHAR* AlerteEtat = D.Etat == 2 ? TEXT("EN FEU") : D.Etat == 3 ? TEXT("ÉPAVE") :
				(Vie == 0 || D.Etat != 0) ? TEXT("MOTEUR HS") : V->EstTurboCoupe() ? TEXT("NITRO HS") : TEXT("");
			if (*AlerteEtat)
				Inscrire(AlerteEtat, 288, -10, 22, Alerte, 1.f);
			else if (bGlisse || bPivot)
				Inscrire(FString::Printf(TEXT("%+d°   %s"), Angle, bPivot ? TEXT("PIVOT") : TEXT("DÉRIVE")), 288, -10, 22, Glace, 1.f);
			else if (HotPointOptionsTC4::Relance() && Tps - Lecture.Reprise < 0.65)
				Inscrire(TEXT("RELANCE"), 288, -10, 22, Glace, 1.f);
			else if (Tps - Arrivee < 2.6)
				Inscrire(FString::Printf(TEXT("%s   %.0f KM/H"), *Fiche.Nom.Replace(TEXT("_"), TEXT(" ")), Fiche.VitesseKmh), 288, -10, 15, Froid, 1.f);
			const FString Rapport = B.Rapport < 0 ? TEXT("R") : (B.Rapport == 0 || Vie == 0 ? TEXT("N") : FString::FromInt(B.Rapport));
			Inscrire(FString::FromInt(FMath::RoundToInt(Vitesse)), 212, 56, 95, Blanc, 1.f);
			Inscrire(Rapport, 262, 41, 38, B.bTurbo ? Glace : Or, 0.5f);
			Inscrire(TEXT("KM/H"), 262, 78, 17, Blanc, 0.5f);
			if (B.GainSautPct)
				Inscrire(FString::Printf(TEXT("SAUT  +%d %%"), int32(B.GainSautPct)), 36, 118, 17, Or);
			else if (B.GainDerivePct)
				Inscrire(FString::Printf(TEXT("DÉRIVE  +%d %%"), int32(B.GainDerivePct)), 36, 118, 17, Or);
			else
				Inscrire(B.bTurbo ? TEXT("NITRO  +") : TEXT("NITRO"), 36, 118, 17, Glace);
			Inscrire(FString::Printf(TEXT("%d %%"), int32(B.Nitro)), 290, 118, 17, Blanc, 1.f);
			Bloc(39, 130, 252, 6, Cuve);
			Bloc(39, 130, 252 * FMath::Clamp(B.Nitro / 100.f, 0.f, 1.f), 6, Glace);
			Inscrire(FString::Printf(TEXT("VIE   %d %%"), Vie), 288, 154, 17, Sante, 1.f);
			if (B.Derive > 0)
			{
				Inscrire(FString::Printf(TEXT("+%d   ×%.1f"), B.Derive, B.Multiplicateur * 0.1f),
					38, 154, 15 + FMath::Min(5.f, B.Multiplicateur * 0.1f), Or);
			}
			else if (B.DeriveTotale > 0)
				Inscrire(FString::Printf(TEXT("STYLE   %d"), B.DeriveTotale), 38, 154, 15, Blanc);
			return Couche;
		}
	private:
		double Arrivee = 0.;
		mutable FHotPointLectureGlisse Lecture;
		TWeakObjectPtr<AHotPointVoiture> Voiture;
	};
}

TSharedRef<SWidget> AHotPointVoiture::CreerCompteur()
{
	return SNew(HotPointInstruments::SCompteur, this);
}

void AHotPointVoiture::MettreAJourEcran(bool bVoulu)
{
	if (!bVoulu)
	{
		if (EcranTableau.IsValid())
		{
			if (UGameViewportClient* Vue = VueTableau.Get())
			{
				Vue->RemoveViewportWidgetContent(EcranTableau.ToSharedRef());
			}
			EcranTableau.Reset();
			VueTableau.Reset();
		}
		return;
	}
	if (EcranTableau.IsValid() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	const APlayerController* Joueur = Cast<APlayerController>(GetController());
	const ULocalPlayer* Local = Joueur ? Joueur->GetLocalPlayer() : nullptr;
	if (!Local || !Local->ViewportClient)
	{
		return;
	}
	EcranTableau = CreerCompteur();
	Local->ViewportClient->AddViewportWidgetContent(EcranTableau.ToSharedRef(), 400);
	VueTableau = Local->ViewportClient;
}

FString AHotPointVoiture::TexteTableauBord() const
{
	const int32 Rapport = Tableau.Rapport;
	const FString TexteRapport = Rapport < 0 ? TEXT("R") : (Rapport == 0 ? TEXT("N") : FString::FromInt(Rapport));
	FString Texte = FString::Printf(TEXT("%.0f km/h     %s     %d tr/min"), FMath::Abs(GetVitesseKmh()), *TexteRapport, static_cast<int32>(Tableau.Regime));
	// la conduite neuve : le turbo (Maj), pas de score de dérive ; le pack : la nitro et la dérive de son plugin
	if (ModeConduite == EHotPointModeConduite::Poursuite)
	{
		Texte += FString::Printf(TEXT("\nTURBO %d %% (Maj)"), static_cast<int32>(Tableau.Nitro));
		return Texte;
	}
	Texte += FString::Printf(TEXT("\nNITRO %d %% (Maj)"), static_cast<int32>(Tableau.Nitro));
	if (Tableau.Derive > 0)
	{
		Texte += FString::Printf(TEXT("     DÉRIVE %d  ×%.1f"), Tableau.Derive, Tableau.Multiplicateur / 10.f);
	}
	if (Tableau.DeriveTotale > 0)
	{
		Texte += FString::Printf(TEXT("     total %d"), Tableau.DeriveTotale);
	}
	return Texte;
}

void AHotPointVoiture::SuivreBraquageCopie(float EmpattementCm, float BraquageMaxDeg, float Delta)
{
	const FTransform Repere = GetActorTransform();
	const float VAvant = static_cast<float>(FVector::DotProduct(Corps->GetPhysicsLinearVelocity(), Repere.GetUnitAxis(EAxis::X)));
	const float Rotation = static_cast<float>(FVector::DotProduct(Corps->GetPhysicsAngularVelocityInRadians(), Repere.GetUnitAxis(EAxis::Z)));
	if (FMath::Abs(VAvant) > 300.f)
	{
		const float Vise = FMath::RadiansToDegrees(FMath::Atan(EmpattementCm * Rotation / VAvant));
		BraquageAffiche = FMath::FInterpTo(BraquageAffiche, FMath::Clamp(Vise, -BraquageMaxDeg, BraquageMaxDeg), Delta, 12.f);
	}
	else if (IsLocallyControlled())
	{
		BraquageAffiche = FMath::FInterpTo(BraquageAffiche, Entrees.Volant * BraquageMaxDeg, Delta, 8.f);
	}
}

void AHotPointVoiture::EclairerRoute(bool bAllume, bool bFrein)
{
	if (!bAllume && EclairageRoute.IsEmpty()) return;
	if (bAllume && EclairageRoute.IsEmpty())
	{
		for (int32 I = 0; I < 4; ++I)
		{
			const bool bArriere = I >= 2;
			USpotLightComponent* Feu = NewObject<USpotLightComponent>(this);
			Feu->SetupAttachment(Corps);
			Feu->SetMobility(EComponentMobility::Movable);
			Feu->SetCastShadows(false);
			Feu->ShadowResolutionScale = 0.5f;
			Feu->SetIntensityUnits(ELightUnits::Candelas);
			Feu->SetInnerConeAngle(bArriere ? 23.f : 9.f);
			Feu->SetOuterConeAngle(bArriere ? 46.f : 23.f);
			Feu->SetSourceRadius(bArriere ? 12.f : 9.f);
			Feu->SetLightColor(bArriere ? FLinearColor(1.f, 0.016f, 0.005f) : FLinearColor(1.f, 0.93f, 0.82f));
			Feu->SetAttenuationRadius(bArriere ? 320.f : 3400.f);
			Feu->SetMaxDrawDistance(bArriere ? 3500.f : 7500.f);
			Feu->SetMaxDistanceFadeRange(1400.f);
			Feu->SetVolumetricScatteringIntensity(0.f);
			Feu->SetIndirectLightingIntensity(0.f);
			Feu->SetRelativeRotation(bArriere ? FRotator(-35, 180, 0) : FRotator(-5, I ? 6 : -6, 0));
			Feu->SetIntensity(bArriere ? 0.8f : 165.f);
			Feu->RegisterComponent();
			EclairageRoute.Add(Feu);
		}
	}
	// Les optiques suivent la boîte de chaque modèle, même si la caméra masque sa carrosserie.
	if (bAllume)
	{
		const double Z = GetSolSousCentreLocal().Z + 67.0;
		// Dégager les pare-chocs qui dépassent la boîte de collision.
		const double X = DemiBoiteCm.X + 32.0;
		const double Y = DemiBoiteCm.Y * 0.73;
		const bool bOmbres = IsLocallyControlled() && IsPlayerControlled();
		for (int32 I = 0; I < 2; ++I)
		{
			const double Cote = I ? Y : -Y;
			EclairageRoute[I]->SetRelativeLocation(FVector(X, Cote, Z));
			EclairageRoute[I]->SetCastShadows(bOmbres);
			const float CoteTouche = (I ? DegatsVisibles.Droite : DegatsVisibles.Gauche) / 255.f;
			const float Optique = FMath::Clamp(1.f - 0.85f * FMath::Square(DegatsVisibles.Avant / 255.f) - 0.65f * CoteTouche, 0.f, 1.f);
			EclairageRoute[I]->SetIntensity(165.f * Optique);
			EclairageRoute[2 + I]->SetRelativeLocation(FVector(-X, Cote, Z));
			EclairageRoute[2 + I]->SetIntensity((bFrein ? 3.2f : 0.8f) * (1.f - 0.9f * DegatsVisibles.Arriere / 255.f));
		}
	}
	for (USpotLightComponent* Feu : EclairageRoute)
	{
		if (Feu->GetVisibleFlag() != bAllume) Feu->SetVisibility(bAllume);
	}
}

void AHotPointVoiture::MettreAJourVisuel(float Delta)
{
	using namespace HotPointVoitureForme;
	const FRotator Assiette = GetActorRotation();
	PencheDeg = FVector2D(Assiette.Roll, Assiette.Pitch);
	if (GetNetMode() == NM_DedicatedServer || Roues.Num() < 4 || !Corps || !EstVoitureValide())
	{
		return;
	}
	// la caméra de cette machine dans la carrosserie (vues yeux, tableau de bord, pare-chocs, capot… : la carrosserie est fermée et ses
	// vitres opaques) : la carrosserie est cachée ici seulement, tant que la caméra y est
	if (Caisse3D && Caisse3D->GetStaticMesh())
	{
		const APlayerController* Local = GetWorld()->GetFirstPlayerController();
		const bool bDedans = Local && Local->PlayerCameraManager && Caisse3D->GetStaticMesh()->GetBoundingBox().ExpandBy(-2.0)
			.IsInside(Caisse3D->GetComponentTransform().InverseTransformPosition(Local->PlayerCameraManager->GetCameraLocation()));
		if (bDedans != bCaisseDansCamera)
		{
			bCaisseDansCamera = bDedans;
			Caisse3D->SetHiddenInGame(bDedans);
		}
	}
	// TC1 : la voiture détaillée, de même (la boîte de sa caisse)
	if (Visuel3D)
	{
		const UStaticMeshComponent* Caisse = Visuel3D->GetMorceau(TEXT("CAISSE"));
		const APlayerController* Local = GetWorld()->GetFirstPlayerController();
		const bool bDedans = Caisse && Caisse->GetStaticMesh() && Local && Local->PlayerCameraManager
			&& Caisse->GetStaticMesh()->GetBoundingBox().ExpandBy(-2.0).IsInside(Caisse->GetComponentTransform().InverseTransformPosition(Local->PlayerCameraManager->GetCameraLocation()));
		Visuel3D->Cacher(bDedans);
	}
	// les centres des roues posés à l'écran (repère du corps), pour la voiture détaillée ; sa vitesse d'avance
	FVector CentresRoues[4];
	const double VitesseAvance = FVector::DotProduct(GetVelocity(), GetActorForwardVector());
	// E10 : phares en marche la nuit ou sous la pluie, feux stop quand la voiture ralentit
	// de plus de 2,5 m/s² au-dessus de 2 m/s (gardés 0,3 s) : déduits sur chaque machine de l'état déjà répliqué, rien de neuf au réseau
	if (Delta > 0.f && (Visuel3D || GetController() || Tableau.bMoteur || !EclairageRoute.IsEmpty()))
	{
		const double Maintenant = GetWorld()->GetTimeSeconds();
		if (Maintenant >= ProchaineLectureCiel)
		{
			ProchaineLectureCiel = Maintenant + 1.0;
			if (!CielVu.IsValid())
			{
				for (TActorIterator<AHotPointCiel> It(GetWorld()); It; ++It)
				{
					CielVu = *It;
					break;
				}
			}
			if (const AHotPointCiel* Ciel = CielVu.Get())
			{
				const float Heure = Ciel->HeureActuelle();
				bNuitVue = Heure < 7.f || Heure > 20.5f || Ciel->MeteoActuelle().Pluie > 0.35f;
			}
		}
		const double Deceleration = (FMath::Abs(VitesseAvancePrecedente) - FMath::Abs(VitesseAvance)) / Delta;
		FreinTenuS = (Deceleration > 250.0 && FMath::Abs(VitesseAvance) > 200.0) ? 0.3f : FMath::Max(0.f, FreinTenuS - Delta);
		// (Tableau.bMoteur : chez un invité, ni le contrôleur ni le corps caché d'un policier IA n'existent)
		const bool bEnMarche = !bMoteurCasse && (Conducteur || GetController() || bPiloteAuto || Tableau.bMoteur);
		if (Visuel3D)
		{
			Visuel3D->AppliquerChocs(DegatsVisibles);
			Visuel3D->DefinirPhares(bNuitVue && bEnMarche, FreinTenuS > 0.f, bEnMarche);
			Visuel3D->DefinirFeux(GyropharesVoulus(), false);
		}
		EclairerRoute(bNuitVue && bEnMarche && DegatsVisibles.Etat == 0, FreinTenuS > 0.f);
	}
	VitesseAvancePrecedente = VitesseAvance;

	if (ModeConduite == EHotPointModeConduite::Poursuite)
	{
		// ---- Sur le serveur et chez le conducteur qui prédit, conserver le contre-braquage réel. Sur les copies, estimer l'angle. Chaque
		// roue au bout de sa sonde (la sphère de sonde est rayon_sonde_cm au-dessus du sol, le centre de la roue rayon_roue_cm) ----
		const FHotPointLigneConduitePoursuite& R = ReglagesPoursuite;
		const FHotPointMesuresPoursuite& M = PoursuiteJeu.Mesures();
		if (M.bBraquageSimule)
		{
			BraquageAffiche = M.BraquageDeg;
		}
		else
		{
			SuivreBraquageCopie(2.f * R.demi_empattement_cm, R.braquage_lent_deg, Delta);
		}
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const float Vise = R.longueur_ressort_cm - M.CompressionCm[Index];
			DistanceAffichee[Index] = Delta > 0.f ? FMath::FInterpTo(DistanceAffichee[Index], Vise, Delta, SuiviRoueParS) : Vise;
			const FVector Centre = PoursuiteJeu.AttacheLocale(Index) - FVector(0.0, 0.0, DistanceAffichee[Index] - (R.rayon_roue_cm - R.rayon_sonde_cm));
			const double Braquage = Index < 2 ? BraquageAffiche : 0.0;
			Roues[Index]->SetRelativeLocationAndRotation(Centre, FRotator(0.0, Braquage, 90.0));
			CentresRoues[Index] = Centre;
		}
		if (Visuel3D)
		{
			Visuel3D->PoserRoues(CentresRoues, BraquageAffiche, VitesseAvance, Delta);
		}
		else
		{
			TournerRouesRue(CentresRoues, VitesseAvance, Delta);
		}
		return;
	}

	const UDVKVehicleDataAsset* D = Conduite ? Conduite->VehicleData.Get() : nullptr;
	if (!D)
	{
		return;
	}
	// ---- L'angle des roues avant : celui du plugin sur le serveur ; sur les copies, celui du virage que la voiture fait vraiment ----
	if (HasAuthority())
	{
		BraquageAffiche = FMath::RadiansToDegrees(0.5f * (Conduite->GetWheelState(0).SteerAngleRad + Conduite->GetWheelState(1).SteerAngleRad));
	}
	else
	{
		SuivreBraquageCopie(D->FrontLeft.Location.X - D->RearLeft.Location.X, D->Steering.MaxAngleDeg, Delta);
	}

	// ---- Les roues : au bout du ressort de chaque roue du plugin (son enfoncement au dernier pas), les avant braquent ----
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FDVKWheelSetup& Roue = D->GetWheel(Index);
		const float Longueur = D->GetSuspensionForWheel(Index).TravelCm + Roue.RadiusCm;
		const FDVKWheelState Etat = Conduite->GetWheelState(Index);
		const float Vise = Etat.bGrounded ? FMath::Clamp(Longueur - Etat.Compression * 100.f, Roue.RadiusCm, Longueur) : Longueur;
		DistanceAffichee[Index] = Delta > 0.f ? FMath::FInterpTo(DistanceAffichee[Index], Vise, Delta, SuiviRoueParS) : Vise;

		const FVector Centre = Roue.Location - FVector(0.0, 0.0, DistanceAffichee[Index] - Roue.RadiusCm);
		const double Braquage = Index < 2 ? BraquageAffiche : 0.0;
		// le cylindre couché : son axe (Z) le long de l'essieu (Y), puis braqué
		Roues[Index]->SetRelativeLocationAndRotation(Centre, FRotator(0.0, Braquage, 90.0));
		CentresRoues[Index] = Centre;
	}
	if (Visuel3D)
	{
		Visuel3D->PoserRoues(CentresRoues, BraquageAffiche, VitesseAvance, Delta);
	}
	else
	{
		TournerRouesRue(CentresRoues, VitesseAvance, Delta);
	}
}
