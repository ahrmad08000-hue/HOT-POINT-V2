#include "VilleNeuve/CasseMonde.h"

#include "Player/HotPointActeur.h"
#include "Player/HotPointMains.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Crc.h"
#include "Net/UnrealNetwork.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsProxy/SingleParticlePhysicsProxy.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointTypes.h"
#include "Player/HotPointPersonnage.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"
#include "VilleNeuve/CasseSecousse.h"
#include "VilleNeuve/CasseVitres.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogHotPointCasse, Log, All);

/** Vitres cassables en service (1) ou non (0) : pour comparer les images par seconde (-dpcvars=HotPoint.Casse.Vitres=0), lu au début de la partie */
static TAutoConsoleVariable<int32> CVarHotPointCasseVitres(TEXT("HotPoint.Casse.Vitres"), 1,
	TEXT("Vitres cassables de la ville neuve (Data/VilleNeuve/Vitres.csv) : 1 en service, 0 coupées ; lu au début de la partie"));

#if !UE_BUILD_SHIPPING
/** Essais et photos : « HotPoint.Casse.Vitre x y z » (mètres) casse la vitrine intacte la plus proche (serveur ou solo) */
static FAutoConsoleCommandWithWorldAndArgs CommandeHotPointCasseVitre(TEXT("HotPoint.Casse.Vitre"), TEXT("Casse la vitrine la plus proche de x y z (mètres)"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* Monde)
	{
		UHotPointCasseSousSysteme* S = Monde ? Monde->GetSubsystem<UHotPointCasseSousSysteme>() : nullptr;
		if (S && A.Num() >= 3)
		{
			const FVector Place(FCString::Atod(*A[0]) * 100.0, FCString::Atod(*A[1]) * 100.0, FCString::Atod(*A[2]) * 100.0);
			const int32 N = S->CasserPourEssai(TEXT("VITRE_VITRINE"), Place, 1, 600.0);
			UE_LOG(LogConsoleResponse, Display, TEXT("Vitrine cassée : %d"), N);
		}
	}));
#endif

float UHotPointCasseSousSysteme::RetourForce = -1.f;
bool UHotPointCasseSousSysteme::bVitresForcees = false;
TArray<FHotPointVitre> UHotPointCasseSousSysteme::VitresForcees;

namespace HotPointCassePrive
{
	/** L'objet cassé garde sa place mais rapetisse à presque rien : le moteur met l'instance à jour sur place, sans refaire l'arbre des
	 *  instances (HierarchicalInstancedStaticMesh.cpp, UpdateInstanceTransform : « bDoInPlaceUpdate » quand seule l'échelle change) */
	constexpr double EchelleCachee = 0.001;
	/** Un saut plus grand que ce que la voiture peut parcourir en un pas est une téléportation (aucun objet sur le chemin) [cm] */
	constexpr double SautMinCm = 500.0;
	/** Un objet que le serveur a cassé il y a plus de ce temps ne vole pas chez celui qui le reçoit (il arrive en cours de partie) [s] */
	constexpr double EnvolRecentS = 1.5;
	/** Le petit morceau : un cube de 1 m du moteur, réduit */
	const TCHAR* const CheminCube = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const CheminMatiere = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
	const FName ParamCouleur(TEXT("Color"));
	/** Étiquette d'un composant à instances qui impose son type (« Cassable=CORBEILLE ») : essais, objets futurs */
	const FString EtiquetteType = TEXT("Cassable=");
	/** L'étiquette que construire.py pose sur tout ce qu'il construit (ETIQUETTE) */
	const FName EtiquetteVille(TEXT("VilleNeuve"));
	/** Vitres : le verre brisé de la session carte (plaque de 1 × 1 m dans le plan YZ, face vers +X) ; à défaut, un cube aplati */
	const TCHAR* const CheminVerreBrise = TEXT("/Game/VilleNeuve/Modeles/SM_VN_Mob_Verre_brise.SM_VN_Mob_Verre_brise");
	const FLinearColor CouleurVerreBriseCube(0.05f, 0.07f, 0.09f);
	/** Cercles d'une vitre dans la grille (contact des voitures) [cm] ; une balle casse la vitre à moins de cette marge de son plan */
	constexpr double RayonCercleVitre = 15.0;
	constexpr double MargeBalleVitre = 30.0;
	/** Le nom du type de la vitrine de commerce (seule à donner le crime « vitre brisée ») et l'acte de chaleur */
	const FName TypeVitrine(TEXT("VITRE_VITRINE"));
	const FName ActeVitreBrisee(TEXT("VITRE_BRISEE"));
	/** DA2 : le verre transparent des immeubles modernes (vitres_halles.py écrit leurs vitrines à cette hauteur) */
	constexpr float HauteurDevantureCm = 315.f;
	/** La vitre vue est 10 cm derrière le centre de Vitres.csv (moderne.py : 8 cm sous le mur ; le centre 2 cm devant) */
	constexpr double RetraitVerreCm = 10.0;
	const FName MaillageVitreVue(TEXT("SM_FAC_Vitre"));
	const TCHAR* const CheminEclatVerre = TEXT("/Game/VilleNeuve/Maillages/SM_VN_Verre_Eclat.SM_VN_Verre_Eclat");
	const TCHAR* const CheminDentsVerre = TEXT("/Game/VilleNeuve/Maillages/SM_VN_Verre_Dents.SM_VN_Verre_Dents");
	const TCHAR* const CheminMatiereVerre = TEXT("/Game/VilleNeuve/Materiaux/M_VN_Eclat.M_VN_Eclat");
	bool EstDevanture(const FHotPointVitre& V) { return V.Type == TypeVitrine && FMath::IsNearlyEqual(V.HauteurCm, HauteurDevantureCm, 1.f); }

	FVector VecteurCasse(const Chaos::FVec3& V)
	{
		return FVector(V.X, V.Y, V.Z);
	}
}

// ============================================================================================================ liste répliquée

AHotPointCasseReseau::AHotPointCasseReseau()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);
	// les chocs partent vite (un objet cassé par un autre doit vite disparaître chez chacun) ; rien ne part tant que rien ne change
	SetNetUpdateFrequency(30.f);
}

void AHotPointCasseReseau::BeginPlay()
{
	Super::BeginPlay();
	if (UHotPointCasseSousSysteme* Sous = GetWorld() ? GetWorld()->GetSubsystem<UHotPointCasseSousSysteme>() : nullptr)
	{
		Sous->DefinirReseau(this);
	}
}

void AHotPointCasseReseau::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointCasseReseau, Casses);
	DOREPLIFETIME(AHotPointCasseReseau, EmpreinteServeur);
	DOREPLIFETIME(AHotPointCasseReseau, ObjetsServeur);
}

void AHotPointCasseReseau::Ajouter(int32 Objet, const FVector& Elan, float Temps)
{
	FHotPointCasseItem& Item = Casses.AddDefaulted_GetRef();
	Item.Objet = Objet;
	Item.DefinirElan(Elan);
	Item.Temps = Temps;
	ForceNetUpdate();
}

void AHotPointCasseReseau::Retirer(int32 Objet)
{
	const int32 I = Casses.IndexOfByPredicate([Objet](const FHotPointCasseItem& Item) { return Item.Objet == Objet; });
	if (I != INDEX_NONE)
	{
		Casses.RemoveAtSwap(I);
	}
}

void AHotPointCasseReseau::OnRep_Casses(const TArray<FHotPointCasseItem>& Avant)
{
	UHotPointCasseSousSysteme* Sous = GetWorld() ? GetWorld()->GetSubsystem<UHotPointCasseSousSysteme>() : nullptr;
	if (!Sous)
	{
		return;
	}
	TSet<int32> Anciens;
	Anciens.Reserve(Avant.Num());
	for (const FHotPointCasseItem& Item : Avant)
	{
		Anciens.Add(Item.Objet);
	}
	TSet<int32> Nouveaux;
	Nouveaux.Reserve(Casses.Num());
	for (const FHotPointCasseItem& Item : Casses)
	{
		Nouveaux.Add(Item.Objet);
		if (!Anciens.Contains(Item.Objet))
		{
			Sous->SurAjoutServeur(Item);
		}
	}
	for (const FHotPointCasseItem& Item : Avant)
	{
		if (!Nouveaux.Contains(Item.Objet))
		{
			Sous->SurRetraitServeur(Item);
		}
	}
}

// ============================================================================================================ pas de la physique

UHotPointCassePas::UHotPointCassePas()
{
	PrimaryComponentTick.bCanEverTick = false;
	// le moteur n'appelle que les composants actifs (PhysScene_Chaos.cpp : check IsActive)
	bAutoActivate = true;
	// pas encore enregistré : le drapeau seulement ; l'inscription au rappel de la physique se fait à l'enregistrement de ses ticks
	SetAsyncPhysicsTickEnabled(true);
}

void UHotPointCassePas::AsyncPhysicsTickComponent(float DeltaTime, float SimTime)
{
	Super::AsyncPhysicsTickComponent(DeltaTime, SimTime);
	if (UHotPointCasseSousSysteme* Sous = GetWorld() ? GetWorld()->GetSubsystem<UHotPointCasseSousSysteme>() : nullptr)
	{
		Sous->PasPhysique(DeltaTime, SimTime);
	}
}

// ============================================================================================================ morceaux qui volent

AHotPointCasseMorceau::AHotPointCasseMorceau()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = false;
	SetCanBeDamaged(false);

	Corps = CreateDefaultSubobject<UBoxComponent>(TEXT("Corps"));
	RootComponent = Corps;
	// il ne touche que le sol et les murs : jamais une voiture ni une personne (décor local, différent sur chaque machine)
	Corps->SetCollisionObjectType(ECC_PhysicsBody);
	Corps->SetCollisionResponseToAllChannels(ECR_Ignore);
	Corps->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Corps->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Corps->SetGenerateOverlapEvents(false);
	Corps->SetCanEverAffectNavigation(false);
	Corps->CanCharacterStepUpOn = ECB_No;
	Corps->SetHiddenInGame(true);

	Forme = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Forme"));
	Forme->SetupAttachment(Corps);
	Forme->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Forme->SetGenerateOverlapEvents(false);
	Forme->SetCanEverAffectNavigation(false);
	Forme->SetHiddenInGame(true);
}

void AHotPointCasseMorceau::Lancer(UStaticMesh* Maillage, const TArray<UMaterialInterface*>& Matieres, const FTransform& Transfo, const FBox& Boite,
	const FVector& Vitesse, const FVector& Rotation, float MasseKg, float Duree)
{
	Ranger();
	const FVector Echelle = Transfo.GetScale3D();
	const FVector Demi = (Boite.GetExtent() * Echelle.GetAbs()).ComponentMax(FVector(3.0));
	SetActorLocationAndRotation(Transfo.TransformPosition(Boite.GetCenter()), Transfo.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	Corps->SetBoxExtent(Demi, false);
	Forme->SetStaticMesh(Maillage);
	for (int32 I = 0; I < Matieres.Num(); ++I)
	{
		Forme->SetMaterial(I, Matieres[I]);
	}
	Forme->SetRelativeLocation(-Boite.GetCenter() * Echelle);
	Forme->SetRelativeRotation(FRotator::ZeroRotator);
	Forme->SetRelativeScale3D(Echelle);
	EchelleForme = Echelle;
	Forme->SetHiddenInGame(false);
	Corps->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	Corps->SetMassOverrideInKg(NAME_None, FMath::Max(1.f, MasseKg), true);
	Corps->SetLinearDamping(0.05f);
	Corps->SetAngularDamping(0.4f);
	Corps->SetSimulatePhysics(true);
	Corps->SetPhysicsLinearVelocity(Vitesse);
	Corps->SetPhysicsAngularVelocityInRadians(Rotation);
	bEnVol = true;
	Depart = GetWorld()->GetTimeSeconds();
	DureeVol = FMath::Max(0.5f, Duree);
	SetActorTickEnabled(true);
}

void AHotPointCasseMorceau::Ranger()
{
	if (Corps->IsSimulatingPhysics())
	{
		Corps->SetSimulatePhysics(false);
	}
	Corps->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Forme->SetHiddenInGame(true);
	bEnVol = false;
	SetActorTickEnabled(false);
}

void AHotPointCasseMorceau::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double T = GetWorld()->GetTimeSeconds() - Depart;
	if (T >= DureeVol || GetActorLocation().Z < -20000.0)
	{
		Ranger();
		return;
	}
	// la dernière demi-seconde, il rapetisse jusqu'à disparaître
	const double Reste = DureeVol - T;
	if (Reste < 0.5)
	{
		Forme->SetRelativeScale3D(EchelleForme * FMath::Max(0.02, Reste / 0.5));
	}
}

// ============================================================================================================ la casse sur une machine

bool UHotPointCasseSousSysteme::ShouldCreateSubsystem(UObject* Outer) const
{
	return Super::ShouldCreateSubsystem(Outer);
}

bool UHotPointCasseSousSysteme::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UHotPointCasseSousSysteme::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointCasseSousSysteme, STATGROUP_Tickables);
}

void UHotPointCasseSousSysteme::ForcerRetourPourEssai(float RetourS)
{
	RetourForce = RetourS;
}

void UHotPointCasseSousSysteme::ForcerVitresPourEssai(const TArray<FHotPointVitre>* InVitres)
{
	bVitresForcees = InVitres != nullptr;
	VitresForcees = InVitres ? *InVitres : TArray<FHotPointVitre>();
}

bool UHotPointCasseSousSysteme::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

double UHotPointCasseSousSysteme::TempsServeur() const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return 0.0;
	}
	const AGameStateBase* Etat = Monde->GetGameState();
	return Etat ? Etat->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
}

void UHotPointCasseSousSysteme::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Construire(InWorld);
	if (!bActive)
	{
		return;
	}
	// le rappel du pas de la physique : un acteur local sur chaque machine (le serveur et chaque invité calculent leurs voitures)
	FActorSpawnParameters Param;
	Param.ObjectFlags |= RF_Transient;
	Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Porteur = InWorld.SpawnActor<AHotPointCasseTroncs>(AHotPointCasseTroncs::StaticClass(), FTransform::Identity, Param);
	if (Porteur)
	{
		UHotPointCassePas* Pas = NewObject<UHotPointCassePas>(Porteur, TEXT("CassePas"));
		Pas->RegisterComponent();
		Rappel = Porteur;
	}
	Cube = LoadObject<UStaticMesh>(nullptr, HotPointCassePrive::CheminCube);
	MatiereEclat = LoadObject<UMaterialInterface>(nullptr, HotPointCassePrive::CheminMatiere);
	if (Vitres.Num() > 0 && Porteur)
	{
		// les plaques de verre brisé (toutes les machines) : une instance par vitre cassée, reprises quand la vitre revient
		UInstancedStaticMeshComponent* Plaques = NewObject<UInstancedStaticMeshComponent>(Porteur, TEXT("VerreBrise"));
		UStaticMesh* Verre = LoadObject<UStaticMesh>(nullptr, HotPointCassePrive::CheminVerreBrise, {}, LOAD_NoWarn | LOAD_Quiet);
		bPlaqueCube = Verre == nullptr;
		Plaques->SetStaticMesh(Verre ? Verre : Cube.Get());
		if (bPlaqueCube && MatiereEclat)
		{
			UMaterialInstanceDynamic* Sombre = UMaterialInstanceDynamic::Create(MatiereEclat, this);
			Sombre->SetVectorParameterValue(HotPointCassePrive::ParamCouleur, HotPointCassePrive::CouleurVerreBriseCube);
			Plaques->SetMaterial(0, Sombre);
		}
		Plaques->SetMobility(EComponentMobility::Movable);
		Plaques->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Plaques->SetCanEverAffectNavigation(false);
		Plaques->SetCastShadow(false);
		Plaques->RegisterComponent();
		PlaquesBrisees = Plaques;

		// les éclats transparents et les dents au cadre des devantures (absents : le cube et la plaque d'avant)
		MatiereVerre = LoadObject<UMaterialInterface>(nullptr, HotPointCassePrive::CheminMatiereVerre, {}, LOAD_NoWarn | LOAD_Quiet);
		MaillageEclatVerre = LoadObject<UStaticMesh>(nullptr, HotPointCassePrive::CheminEclatVerre, {}, LOAD_NoWarn | LOAD_Quiet);
		if (UStaticMesh* Dents = LoadObject<UStaticMesh>(nullptr, HotPointCassePrive::CheminDentsVerre, {}, LOAD_NoWarn | LOAD_Quiet))
		{
			UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(Porteur, TEXT("DentsVerre"));
			I->SetStaticMesh(Dents);
			if (MatiereVerre) { I->SetMaterial(0, MatiereVerre); }
			I->SetMobility(EComponentMobility::Movable);
			I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			I->SetCanEverAffectNavigation(false);
			I->SetCastShadow(false);
			I->RegisterComponent();
			DentsVerre = I;
		}
		if (EstServeur() && Cube)
		{
			// la collision des vitres intactes, pour les balles (serveur seulement : les tirs sont tracés sur le serveur)
			AHotPointCasseVitres* Porteuses = InWorld.SpawnActor<AHotPointCasseVitres>(AHotPointCasseVitres::StaticClass(), FTransform::Identity, Param);
			if (Porteuses)
			{
				Porteuses->GetPlaques()->SetStaticMesh(Cube);
				TArray<FTransform> Poses;
				Poses.Reserve(Vitres.Num());
				for (const FHotPointVitre& V : Vitres)
				{
					Poses.Add(PoseCollision(V));
				}
				Porteuses->GetPlaques()->AddInstances(Poses, false, true);
				PorteurVitres = Porteuses;
			}
		}
		UE_LOG(LogHotPointCasse, Log, TEXT("casse : %d vitres (%s) ; verre brisé : %s"), Vitres.Num(),
			PorteurVitres.IsValid() ? TEXT("collision des balles posée") : TEXT("sans collision ici"), bPlaqueCube ? TEXT("cube sombre (modèle de la carte absent)") : TEXT("modèle de la carte"));
	}
	if (EstServeur())
	{
		AHotPointCasseReseau* R = InWorld.SpawnActor<AHotPointCasseReseau>(AHotPointCasseReseau::StaticClass(), FTransform::Identity, Param);
		if (R)
		{
			R->EmpreinteServeur = EmpreinteCatalogue;
			R->ObjetsServeur = Objets.Num();
			Reseau = R;
		}
	}
	else if (!Reseau.IsValid())
	{
		// l'acteur du serveur a pu arriver avant le début de la partie chez l'invité
		for (TActorIterator<AHotPointCasseReseau> It(&InWorld); It; ++It)
		{
			DefinirReseau(*It);
		}
	}
	Hasard.Initialize(static_cast<int32>(FPlatformTime::Cycles()));
	if (InWorld.GetNetMode() != NM_DedicatedServer)
	{
		ChargerSons();
	}
}

void UHotPointCasseSousSysteme::ChargerSons()
{
	// les variantes de chaque famille citée par Cassables.csv (le pack du créateur, hors Git : absent, la casse reste muette)
	TArray<int32> Numeros;
	HotPointCasseCalcul::VariantesSon(Reglages.SonVariantes, 50, Numeros);
	for (const FHotPointCasseType& T : Types)
	{
		if (T.Son.IsNone() || SonsDeFamille.Contains(T.Son))
		{
			continue;
		}
		TArray<int32>& Liste = SonsDeFamille.Add(T.Son);
		for (const int32 N : Numeros)
		{
			if (USoundBase* Son = LoadObject<USoundBase>(nullptr, *HotPointCasseCalcul::CheminSon(T.Son, N), {}, LOAD_NoWarn | LOAD_Quiet))
			{
				Liste.Add(SonsVariantes.Add(Son));
			}
		}
	}
	Mesures.SonsCharges = SonsVariantes.Num();
	if (SonsVariantes.IsEmpty())
	{
		return;
	}
	// l'atténuation de la casse : à plein sur 5 m, puis baisse jusqu'à SonDistanceM ; placé dans l'espace
	AttenuationCasse = NewObject<USoundAttenuation>(this);
	FSoundAttenuationSettings& A = AttenuationCasse->Attenuation;
	A.bAttenuate = true;
	A.bSpatialize = true;
	A.AttenuationShape = EAttenuationShape::Sphere;
	A.AttenuationShapeExtents = FVector(500.f, 0.f, 0.f);
	A.FalloffDistance = FMath::Max(100.f, Reglages.SonDistanceM * 100.f - 500.f);
	// au plus SonSimultanes sons de casse à la fois : les plus faibles s'arrêtent
	ConcurrenceCasse = NewObject<USoundConcurrency>(this);
	ConcurrenceCasse->Concurrency.MaxCount = Reglages.SonSimultanes;
	ConcurrenceCasse->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopQuietest;
	UE_LOG(LogHotPointCasse, Log, TEXT("casse : %d sons chargés (%d familles)"), SonsVariantes.Num(), SonsDeFamille.Num());
}

void UHotPointCasseSousSysteme::JouerSon(int32 Type, const FVector& Place, double VitesseCmS)
{
	const TArray<int32>* Liste = Types.IsValidIndex(Type) ? SonsDeFamille.Find(Types[Type].Son) : nullptr;
	if (!Liste || Liste->IsEmpty())
	{
		return;
	}
	USoundBase* Son = SonsVariantes[(*Liste)[Hasard.RandRange(0, Liste->Num() - 1)]];
	UGameplayStatics::PlaySoundAtLocation(this, Son, Place, HotPointCasseCalcul::VolumeSon(VitesseCmS), Hasard.FRandRange(0.92f, 1.08f), 0.f,
		AttenuationCasse, ConcurrenceCasse);
	++Mesures.Sons;
}

void UHotPointCasseSousSysteme::Deinitialize()
{
	bActive = false;
	Voitures.Reset();
	ChocsDuPas.Reset();
	Super::Deinitialize();
}

void UHotPointCasseSousSysteme::Construire(UWorld& Monde)
{
	using namespace HotPointCassePrive;
	TArray<FString> Erreurs;
	if (!HotPointCasseCalcul::LireFichier(Types, Reglages, Erreurs))
	{
		for (const FString& E : Erreurs)
		{
			UE_LOG(LogHotPointCasse, Warning, TEXT("%s"), *E);
		}
		UE_LOG(LogHotPointCasse, Warning, TEXT("casse des objets coupée (réglages illisibles)"));
		return;
	}
	for (const FString& E : Erreurs)
	{
		UE_LOG(LogHotPointCasse, Warning, TEXT("%s"), *E);
	}
	if (RetourForce >= 0.f)
	{
		for (FHotPointCasseType& T : Types)
		{
			T.RetourS = RetourForce;
		}
	}
	TMap<FName, int32> TypeDuMaillage;
	TMap<FName, int32> TypeDuNom;
	for (int32 I = 0; I < Types.Num(); ++I)
	{
		TypeDuNom.Add(Types[I].Nom, I);
		for (const FName& M : Types[I].Maillages)
		{
			TypeDuMaillage.Add(M, I);
		}
	}

	// les familles : chaque composant à instances d'un type cassable, rangés dans le même ordre sur toutes les machines
	struct FTrouvee
	{
		UInstancedStaticMeshComponent* Composant;
		int32 Type;
		FString Cle;
	};
	TArray<FTrouvee> Trouvees;
	TArray<UInstancedStaticMeshComponent*> Obstacles;
	bool bVilleNeuve = false;
	for (TActorIterator<AActor> It(&Monde); It; ++It)
	{
		bVilleNeuve |= It->ActorHasTag(EtiquetteVille);
		TInlineComponentArray<UInstancedStaticMeshComponent*> Composants(*It);
		for (UInstancedStaticMeshComponent* C : Composants)
		{
			UStaticMesh* Maillage = C ? C->GetStaticMesh() : nullptr;
			if (!Maillage || C->GetInstanceCount() == 0)
			{
				continue;
			}
			if (It->ActorHasTag(EtiquetteVille) && C->ComponentHasTag(TEXT("obstacle")) &&
				Maillage->GetPathName() == TEXT("/Engine/BasicShapes/Cube.Cube") && !C->IsVisible())
			{
				Obstacles.Add(C);
			}
			int32 Type = INDEX_NONE;
			for (const FName& Etiquette : C->ComponentTags)
			{
				const FString Texte = Etiquette.ToString();
				if (Texte.StartsWith(EtiquetteType))
				{
					if (const int32* T = TypeDuNom.Find(FName(*Texte.Mid(EtiquetteType.Len()))))
					{
						Type = *T;
					}
				}
			}
			// sinon par son maillage, seulement dans la ville neuve (acteurs étiquetés par construire.py) : les autres cartes ne changent pas
			if (Type == INDEX_NONE && It->ActorHasTag(EtiquetteVille))
			{
				if (const int32* T = TypeDuMaillage.Find(Maillage->GetFName()))
				{
					Type = *T;
				}
			}
			if (Type == INDEX_NONE || !Types[Type].bCassable)
			{
				continue;
			}
			Trouvees.Add({ C, Type, FString::Printf(TEXT("%03d|%s|%s|%s"), Type, *It->GetFName().ToString(), *C->GetFName().ToString(), *Maillage->GetFName().ToString()) });
		}
	}
	Trouvees.Sort([](const FTrouvee& A, const FTrouvee& B) { return A.Cle < B.Cle; });

	Familles.Reset();
	Objets.Reset();
	Grille.Vider(Reglages.CaseM * 100.0);
	uint32 Crc = 0;
	TArray<int32> ParType;
	ParType.SetNumZeroed(Types.Num());
	TArray<FVector2D> Centres;
	for (const FTrouvee& T : Trouvees)
	{
		FFamille F;
		F.Composant = T.Composant;
		F.Type = T.Type;
		F.bArbre = Types[T.Type].Nom.ToString().StartsWith(TEXT("ARBRE_"));
		F.Boite = T.Composant->GetStaticMesh()->GetBoundingBox();
		const int32 IndexFamille = Familles.Add(F);
		const FHotPointCasseType& Type = Types[T.Type];
		const FTransform Composant = T.Composant->GetComponentTransform();
		const int32 N = T.Composant->GetInstanceCount();
		for (int32 I = 0; I < N; ++I)
		{
			FTransform Locale;
			if (!T.Composant->GetInstanceTransform(I, Locale, false))
			{
				continue;
			}
			const FTransform Monde3 = Locale * Composant;
			const FVector Echelle = Monde3.GetScale3D().GetAbs();
			FObjet O;
			O.Famille = IndexFamille;
			O.Instance = I;
			O.Origine = Locale;
			O.Pied = Monde3.GetLocation();
			O.Bas = static_cast<float>(O.Pied.Z + FMath::Min(0.0, F.Boite.Min.Z * Echelle.Z));
			O.Haut = static_cast<float>(O.Pied.Z + FMath::Max(10.0, F.Boite.Max.Z * Echelle.Z));
			const int32 IndexObjet = Objets.Add(O);
			if (Type.bPoteau)
			{
				Grille.Ajouter(IndexObjet, FVector2D(O.Pied.X, O.Pied.Y), Type.RayonM * 100.0 * FMath::Max(Echelle.X, Echelle.Y));
			}
			else
			{
				double Rayon = 0.0;
				HotPointCasseCalcul::CerclesBoite(F.Boite, Monde3, Centres, Rayon);
				for (const FVector2D& C : Centres)
				{
					Grille.Ajouter(IndexObjet, C, Rayon);
				}
			}
			const int32 Cle[3] = { FMath::RoundToInt(O.Pied.X / 10.0), FMath::RoundToInt(O.Pied.Y / 10.0), T.Type };
			Crc = FCrc::MemCrc32(Cle, sizeof(Cle), Crc);
			++ParType[T.Type];
		}
	}

	// Les berges et la marina ont aussi des cubes BlockAll. Un cube superposé
	// au décor cassable arrête Chaos avant la casse puis reste après le choc.
	// Ne retirer en jeu que les doublons prouvés du même acteur et du même pied.
	int32 Doublons = 0;
	for (UInstancedStaticMeshComponent* C : Obstacles)
	{
		TArray<int32> Retraits, Proches;
		for (int32 I = C->GetInstanceCount()-1; I >= 0; --I)
		{
			FTransform T;
			if (!C->GetInstanceTransform(I,T,true)) continue;
			const FVector Pied = T.TransformPosition(FVector(0,0,-50));
			const FVector2D P(Pied);
			Proches.Reset();
			Grille.Chercher(FBox2D(P - FVector2D(150,150), P + FVector2D(150,150)), Proches);
			for (int32 N : Proches)
			{
				const FObjet& O = Objets[Grille.Cercle(N).Objet];
				const FFamille& F = Familles[O.Famille];
				if (!F.Composant.IsValid() || F.Composant->GetOwner() != C->GetOwner()) continue;
				if (!F.bArbre && Types[F.Type].Nom != TEXT("BANC")) continue;
				if (FVector::DistSquared(Pied,O.Pied) <= 4.)
				{
					Retraits.Add(I);
					break;
				}
			}
		}
		if (!Retraits.IsEmpty() && C->RemoveInstances(Retraits,true)) Doublons += Retraits.Num();
	}
	UE_LOG(LogHotPointCasse, Display, TEXT("TJ8 : %d obstacles en double retires sur %d groupes"), Doublons, Obstacles.Num());

	// les vitres (07/11) : Data/VilleNeuve/Vitres.csv dans la ville neuve (ou celles d'un essai), après le mobilier, dans l'ordre du
	// fichier (le même sur toutes les machines) ; une famille par type, sans composant (la casse pose ses propres plaques)
	Vitres.Reset();
	ObjetsVitres.Reset();
	TArray<FHotPointVitre> Lues;
	if (bVitresForcees)
	{
		Lues = VitresForcees;
	}
	else if (bVilleNeuve && CVarHotPointCasseVitres.GetValueOnGameThread() != 0)
	{
		TArray<FString> ErreursVitres;
		HotPointCasseCalcul::LireFichierVitres(Lues, ErreursVitres);
		for (int32 E = 0; E < FMath::Min(5, ErreursVitres.Num()); ++E)
		{
			UE_LOG(LogHotPointCasse, Warning, TEXT("%s"), *ErreursVitres[E]);
		}
	}
	TMap<int32, int32> FamilleDuType;
	int32 VitresSansType = 0;
	for (const FHotPointVitre& V : Lues)
	{
		const int32* T = TypeDuNom.Find(V.Type);
		if (!T || !Types[*T].bVitre || !Types[*T].bCassable)
		{
			++VitresSansType;
			continue;
		}
		int32& IndexFamille = FamilleDuType.FindOrAdd(*T, INDEX_NONE);
		if (IndexFamille == INDEX_NONE)
		{
			FFamille F;
			F.Type = *T;
			IndexFamille = Familles.Add(F);
		}
		const int32 IndexVitre = Vitres.Add(V);
		FObjet O;
		O.Famille = IndexFamille;
		O.Instance = IndexVitre;
		O.Vitre = IndexVitre;
		O.Origine = PoseCollision(V);
		O.Pied = V.Centre;
		O.Bas = static_cast<float>(V.Centre.Z - 0.5 * V.HauteurCm);
		O.Haut = static_cast<float>(V.Centre.Z + 0.5 * V.HauteurCm);
		const int32 IndexObjet = Objets.Add(O);
		ObjetsVitres.Add(IndexObjet);
		HotPointCasseCalcul::CerclesVitre(V, RayonCercleVitre, Centres);
		for (const FVector2D& C : Centres)
		{
			Grille.Ajouter(IndexObjet, C, RayonCercleVitre);
		}
		const int32 Cle[3] = { FMath::RoundToInt(V.Centre.X / 10.0), FMath::RoundToInt(V.Centre.Y / 10.0), *T };
		Crc = FCrc::MemCrc32(Cle, sizeof(Cle), Crc);
		++ParType[*T];
	}
	if (VitresSansType > 0)
	{
		UE_LOG(LogHotPointCasse, Warning, TEXT("casse : %d vitres sans type cassable dans Cassables.csv (sautées)"), VitresSansType);
	}
	Mesures.Vitres = Vitres.Num();
	EmpreinteCatalogue = static_cast<int32>(Crc ^ static_cast<uint32>(Objets.Num()));
	Etats.Init(EEtat::Intact, Objets.Num());
	bActive = Objets.Num() > 0;
	FString Bilan;
	for (int32 I = 0; I < Types.Num(); ++I)
	{
		if (ParType[I] > 0)
		{
			Bilan += FString::Printf(TEXT(" %s %d ;"), *Types[I].Nom.ToString(), ParType[I]);
		}
	}
	UE_LOG(LogHotPointCasse, Log, TEXT("casse des objets (%s) : %d objets cassables dans %d composants, %d cercles, empreinte %08x ;%s"),
		Monde.GetNetMode() == NM_Client ? TEXT("invité") : TEXT("serveur"), Objets.Num(), Familles.Num(), Grille.NombreCercles(),
		static_cast<uint32>(EmpreinteCatalogue), *Bilan);
}

void UHotPointCasseSousSysteme::DefinirReseau(AHotPointCasseReseau* InReseau)
{
	if (!InReseau)
	{
		return;
	}
	Reseau = InReseau;
	if (EstServeur() || !bActive)
	{
		return;
	}
	// ce que le serveur avait déjà cassé (arrivé avant le début de la partie ici, ou joueur qui arrive en cours de partie)
	for (const FHotPointCasseItem& Item : InReseau->GetItems())
	{
		SurAjoutServeur(Item);
	}
}

void UHotPointCasseSousSysteme::EnvoyerSecousses()
{
	for (FVoiture& V : Voitures)
	{
		if (V.SecousseKmh <= 0.0)
		{
			continue;
		}
		const float Echelle = HotPointCasseCalcul::EchelleSecousse(V.SecousseKmh, Reglages);
		V.SecousseKmh = 0.0;
		APawn* Pion = V.Pion.Get();
		APlayerController* Joueur = Pion ? Cast<APlayerController>(Pion->GetController()) : nullptr;
		if (!Joueur || Echelle <= 0.f)
		{
			continue;
		}
		// appel vers le client qui conduit (chez l'hôte : tout de suite) ; la secousse passe par son gestionnaire de caméra, par-dessus
		// la vue de la voiture (fiche TM3e, « Secousse de caméra au choc »)
		Joueur->ClientStartCameraShake(UHotPointCasseSecousse::StaticClass(), Echelle);
		++Mesures.Secousses;
		Mesures.SecousseMax = FMath::Max(Mesures.SecousseMax, Echelle);
	}
}

void UHotPointCasseSousSysteme::RecenserVoitures()
{
	UWorld* Monde = GetWorld();
	const bool bServeur = EstServeur();
	TArray<FVoiture> Nouvelles;
	for (TActorIterator<APawn> It(Monde); It; ++It)
	{
		APawn* Pion = *It;
		UPrimitiveComponent* Corps = Cast<UPrimitiveComponent>(Pion->GetRootComponent());
		if (!Corps || Corps->GetCollisionObjectType() != ECC_Vehicle || !Corps->IsSimulatingPhysics())
		{
			continue;
		}
		// l'invité ne calcule que la voiture qu'il conduit (les autres lui viennent du serveur)
		if (!bServeur && !Pion->IsLocallyControlled())
		{
			continue;
		}
		FVoiture* Existante = Voitures.FindByPredicate([Pion](const FVoiture& V) { return V.Pion.Get() == Pion; });
		FVoiture V = Existante ? *Existante : FVoiture();
		V.Pion = Pion;
		V.Corps = Corps;
		if (const UBoxComponent* Boite = Cast<UBoxComponent>(Corps))
		{
			V.Demi = Boite->GetScaledBoxExtent();
		}
		else
		{
			const FCollisionShape Forme = Corps->GetCollisionShape();
			V.Demi = Forme.IsBox() ? FVector(Forme.GetExtent()) : Corps->CalcBounds(FTransform::Identity).BoxExtent;
		}
		Nouvelles.Add(MoveTemp(V));
	}
	Voitures = MoveTemp(Nouvelles);
	Mesures.Voitures = Voitures.Num();
}

void UHotPointCasseSousSysteme::PasPhysique(float Dt, float TempsSim)
{
	using namespace HotPointCassePrive;
	if (!bActive)
	{
		return;
	}
	const bool bServeur = EstServeur();
	TArray<int32> Candidats;
	TArray<int32, TInlineAllocator<8>> Touches;
	for (FVoiture& V : Voitures)
	{
		UPrimitiveComponent* Corps = V.Corps.Get();
		if (!Corps || !Corps->IsSimulatingPhysics())
		{
			V.bPrecedent = false;
			continue;
		}
		// pendant le pas de la physique, seule la poignée « AsyncPhysicsTick » est permise (comme la voiture elle-même)
		FBodyInstanceAsyncPhysicsTickHandle Poignee = Corps->GetBodyInstanceAsyncPhysicsTickHandle();
		if (!Poignee)
		{
			V.bPrecedent = false;
			continue;
		}
		const FVector Place = VecteurCasse(Poignee->X());
		const Chaos::FRotation3 R = Poignee->R();
		const FQuat Rotation(R.X, R.Y, R.Z, R.W);
		const FVector Vitesse = VecteurCasse(Poignee->V());
		if (!V.bPrecedent)
		{
			V.bPrecedent = true;
			V.PlacePrecedente = Place;
			continue;
		}
		const FVector Avant = V.PlacePrecedente;
		V.PlacePrecedente = Place;
		if (FVector::Dist(Avant, Place) > FMath::Max(SautMinCm, 3.0 * Vitesse.Size() * Dt))
		{
			continue;
		}
		// les cercles près du chemin du pas (la boîte de la voiture autour des deux places)
		const double Large = FMath::Max(V.Demi.X, V.Demi.Y);
		FBox2D Zone(ForceInit);
		Zone += FVector2D(Avant.X, Avant.Y);
		Zone += FVector2D(Place.X, Place.Y);
		Zone = Zone.ExpandBy(Large);
		Grille.Chercher(Zone, Candidats);
		Touches.Reset();
		for (const int32 C : Candidats)
		{
			const FHotPointCasseGrille::FCercle& Cercle = Grille.Cercle(C);
			if (Etats[Cercle.Objet] != EEtat::Intact || Touches.Contains(Cercle.Objet))
			{
				continue;
			}
			const FObjet& O = Objets[Cercle.Objet];
			if (HotPointCasseCalcul::Touche(Avant, Place, Rotation, V.Demi, Reglages.MargeBasM * 100.0, FVector2D(Cercle.X, Cercle.Y), Cercle.Rayon, O.Bas, O.Haut))
			{
				Touches.Add(Cercle.Objet);
			}
		}
		if (Touches.IsEmpty())
		{
			continue;
		}
		// chaque objet touché casse ; la vitesse perdue : le plus fort de ces chocs, passé au limiteur (une perte par 0,3 s, 30 %/s au plus)
		const double Horizontale = FVector(Vitesse.X, Vitesse.Y, 0.0).Size();
		double Voulue = 0.0;
		for (const int32 Objet : Touches)
		{
			Etats[Objet] = bServeur ? EEtat::Casse : EEtat::Predit;
			const FHotPointCasseType& Type = Types[Familles[Objets[Objet].Famille].Type];
			if (Horizontale > 1.0)
			{
				Voulue = FMath::Max(Voulue, HotPointCasseCalcul::PerteBrute(Type, Horizontale) / Horizontale);
			}
			FChocPas Choc;
			Choc.Objet = Objet;
			Choc.Elan = Vitesse;
			Choc.PlaceVoiture = Place;
			ChocsDuPas.Add(Choc);
			++Mesures.Chocs;
		}
		const double Part = V.Limiteur.Appliquer(TempsSim, Voulue, Reglages);
		if (Part > 0.0)
		{
			const double Garde = 1.0 - Part;
			Poignee->SetV(Chaos::FVec3(Vitesse.X * Garde, Vitesse.Y * Garde, Vitesse.Z));
			++Mesures.Pertes;
			Mesures.PerteMaxPart = FMath::Max(Mesures.PerteMaxPart, Part);
			// la secousse du conducteur : le serveur la décide, envoyée à l'image suivante (Tick, fil du jeu) [km/h perdus]
			if (bServeur)
			{
				V.SecousseKmh = FMath::Max(V.SecousseKmh, Part * Horizontale * 0.036);
			}
		}
	}
}

void UHotPointCasseSousSysteme::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bActive)
	{
		return;
	}
	UWorld* Monde = GetWorld();
	const double Maintenant = Monde->GetTimeSeconds();
	if (Maintenant >= ProchainRecensement)
	{
		RecenserVoitures();
		ProchainRecensement = Maintenant + 0.5;
	}
	const bool bServeur = EstServeur();
	if ((VerresEnAttente.Num() > 0 || VerresCaches.Num() > 0) && Maintenant >= ProchainVerreS)
	{
		SuivreVerres();
		ProchainVerreS = Maintenant + 1.0;
	}
	// les chocs des pas de la physique de cette image
	for (const FChocPas& Choc : ChocsDuPas)
	{
		Casser(Choc.Objet, Choc.Elan, Choc.PlaceVoiture, true);
		if (bServeur)
		{
			Mesures.VitresVoiture += Objets[Choc.Objet].Vitre != INDEX_NONE ? 1 : 0;
			AjouterAuReseau(Choc.Objet, Choc.Elan);
		}
		else
		{
			EnAttente.Add(Choc.Objet, Maintenant);
			++Mesures.Predits;
		}
	}
	ChocsDuPas.Reset();
	if (Reglages.SolideMax > 0 && Maintenant >= ProchainsSolides)
	{
		MettreAJourSolides();
		ProchainsSolides = Maintenant + 0.2;
	}

	if (bServeur)
	{
		EnvoyerSecousses();
		if (Vitres.Num() > 0 && Maintenant >= ProchaineVisee)
		{
			MettreAJourVitresProches();
			ProchaineVisee = Maintenant + 0.25;
		}
		if (Maintenant >= ProchainRetour)
		{
			FaireRevenir(TempsServeur());
			for (auto It = Entailles.CreateIterator(); It; ++It)
			{
				if (Maintenant - It.Value().DernierImpact > 12.) It.RemoveCurrent();
			}
			ProchainRetour = Maintenant + 1.0;
		}
		return;
	}
	// l'invité : ce que le serveur n'a pas confirmé revient
	for (auto It = EnAttente.CreateIterator(); It; ++It)
	{
		if (Maintenant - It.Value() < Reglages.ConfirmationS)
		{
			continue;
		}
		if (Etats.IsValidIndex(It.Key()) && Etats[It.Key()] == EEtat::Predit)
		{
			Etats[It.Key()] = EEtat::Intact;
			Restaurer(It.Key());
			++Mesures.NonConfirmes;
		}
		It.RemoveCurrent();
	}
	// le catalogue de l'invité doit être celui du serveur (sinon les numéros ne désignent pas les mêmes objets)
	if (!bEmpreinteVerifiee)
	{
		if (const AHotPointCasseReseau* R = Reseau.Get())
		{
			if (R->ObjetsServeur > 0)
			{
				bEmpreinteVerifiee = true;
				if (R->EmpreinteServeur != EmpreinteCatalogue || R->ObjetsServeur != Objets.Num())
				{
					UE_LOG(LogHotPointCasse, Error, TEXT("casse : le catalogue de l'invité (%d objets, %08x) n'est pas celui du serveur (%d, %08x) : la casse est coupée ici"),
						Objets.Num(), static_cast<uint32>(EmpreinteCatalogue), R->ObjetsServeur, static_cast<uint32>(R->EmpreinteServeur));
					bActive = false;
				}
			}
		}
	}
}

void UHotPointCasseSousSysteme::SurAjoutServeur(const FHotPointCasseItem& Item)
{
	if (!bActive || EstServeur() || !Etats.IsValidIndex(Item.Objet))
	{
		return;
	}
	++Mesures.Recus;
	if (Etats[Item.Objet] == EEtat::Predit)
	{
		Etats[Item.Objet] = EEtat::Casse;
		EnAttente.Remove(Item.Objet);
		++Mesures.Confirmes;
		return;
	}
	if (Etats[Item.Objet] == EEtat::Casse)
	{
		return;
	}
	Etats[Item.Objet] = EEtat::Casse;
	const FVector Pied = Objets[Item.Objet].Pied;
	const FVector Elan = Item.GetElan();
	const bool bRecent = TempsServeur() - Item.Temps < HotPointCassePrive::EnvolRecentS;
	Casser(Item.Objet, Elan, Pied - Elan.GetSafeNormal2D() * 200.0, bRecent);
}

void UHotPointCasseSousSysteme::SurRetraitServeur(const FHotPointCasseItem& Item)
{
	if (!bActive || EstServeur() || !Etats.IsValidIndex(Item.Objet) || Etats[Item.Objet] == EEtat::Intact)
	{
		return;
	}
	Etats[Item.Objet] = EEtat::Intact;
	EnAttente.Remove(Item.Objet);
	Restaurer(Item.Objet);
}

void UHotPointCasseSousSysteme::FaireRevenir(double Maintenant)
{
	AHotPointCasseReseau* R = Reseau.Get();
	if (!R || R->GetItems().IsEmpty())
	{
		return;
	}
	// seuls les joueurs (à pied ou en voiture) empêchent un objet de revenir : les policiers IA et les civils ne comptent pas
	// (08/11 : la police IA venue après un crime « vitre brisée » empêchait tout retour ; comme GTA V, l'objet revient hors de la vue des joueurs)
	TArray<FVector> Pions;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (const APawn* Pion = PC ? PC->GetPawn() : nullptr)
		{
			Pions.Add(Pion->GetActorLocation());
		}
	}
	const double Distance2 = FMath::Square(Reglages.RetourDistanceM * 100.0);
	TArray<int32> Rendus;
	for (const FHotPointCasseItem& Item : R->GetItems())
	{
		if (!Objets.IsValidIndex(Item.Objet))
		{
			continue;
		}
		const FObjet& O = Objets[Item.Objet];
		if (Maintenant - Item.Temps < Types[Familles[O.Famille].Type].RetourS)
		{
			continue;
		}
		if (Pions.ContainsByPredicate([&O, Distance2](const FVector& P) { return FVector::DistSquared(P, O.Pied) < Distance2; }))
		{
			continue;
		}
		Rendus.Add(Item.Objet);
	}
	for (const int32 Objet : Rendus)
	{
		R->Retirer(Objet);
		Etats[Objet] = EEtat::Intact;
		Restaurer(Objet);
	}
}

void UHotPointCasseSousSysteme::Casser(int32 Objet, const FVector& Elan, const FVector& PlaceVoiture, bool bEnvol)
{
	const FObjet& O = Objets[Objet];
	RetirerSolide(Objet);
	Entailles.Remove(Objet);
	if (O.Vitre != INDEX_NONE)
	{
		CasserVitre(Objet, Elan, bEnvol);
		return;
	}
	UInstancedStaticMeshComponent* C = Familles[O.Famille].Composant.Get();
	if (!C)
	{
		return;
	}
	if (bEnvol)
	{
		Envoler(Objet, Elan, PlaceVoiture);
	}
	FTransform Cache = O.Origine;
	Cache.SetScale3D(O.Origine.GetScale3D() * HotPointCassePrive::EchelleCachee);
	C->UpdateInstanceTransform(O.Instance, Cache, false, true, true);
}

void UHotPointCasseSousSysteme::Restaurer(int32 Objet)
{
	const FObjet& O = Objets[Objet];
	if (O.Vitre != INDEX_NONE)
	{
		RestaurerVitre(Objet);
		++Mesures.Retours;
		return;
	}
	if (UInstancedStaticMeshComponent* C = Familles[O.Famille].Composant.Get())
	{
		C->UpdateInstanceTransform(O.Instance, O.Origine, false, true, true);
		++Mesures.Retours;
	}
}

bool UHotPointCasseSousSysteme::PresDUneCamera(const FVector& Place, double DistanceCm) const
{
	const UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (PC && PC->IsLocalController() && PC->PlayerCameraManager
			&& FVector::DistSquared(PC->PlayerCameraManager->GetCameraLocation(), Place) < FMath::Square(DistanceCm))
		{
			return true;
		}
	}
	return false;
}

AHotPointCasseMorceau* UHotPointCasseSousSysteme::PrendreMorceau(TArray<TObjectPtr<AHotPointCasseMorceau>>& Reserve, int32 Max)
{
	AHotPointCasseMorceau* PlusVieux = nullptr;
	for (AHotPointCasseMorceau* M : Reserve)
	{
		if (!M)
		{
			continue;
		}
		if (M->EstLibre())
		{
			return M;
		}
		if (!PlusVieux || M->GetDepart() < PlusVieux->GetDepart())
		{
			PlusVieux = M;
		}
	}
	if (Reserve.Num() < FMath::Max(1, Max))
	{
		FActorSpawnParameters Param;
		Param.ObjectFlags |= RF_Transient;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AHotPointCasseMorceau* M = GetWorld()->SpawnActor<AHotPointCasseMorceau>(AHotPointCasseMorceau::StaticClass(), FTransform::Identity, Param))
		{
			Reserve.Add(M);
			return M;
		}
	}
	return PlusVieux;
}

void UHotPointCasseSousSysteme::Envoler(int32 Objet, const FVector& Elan, const FVector& PlaceVoiture)
{
	const FObjet& O = Objets[Objet];
	const FFamille& F = Familles[O.Famille];
	UInstancedStaticMeshComponent* C = F.Composant.Get();
	if (!C || !PresDUneCamera(O.Pied, Reglages.DebrisDistanceM * 100.0))
	{
		return;
	}
	const FHotPointCasseType& Type = Types[F.Type];
	TArray<UMaterialInterface*> Matieres;
	for (int32 I = 0; I < C->GetNumMaterials(); ++I)
	{
		Matieres.Add(C->GetMaterial(I));
	}
	const FTransform Place = O.Origine * C->GetComponentTransform();

	// le sens : celui de la voiture, un peu plus vite qu'elle (Envol > 1 : un objet heurté part devant, la voiture ne le rattrape pas) ;
	// il part aussi vers son côté (à droite de la voiture : à droite ; pris de face : d'un côté au hasard), pour sortir de son chemin
	// (essai sur la carte du 06/11 : lancé moins vite que la voiture, le lampadaire était rattrapé et traversé), et vers le haut
	const FVector Horizontale(Elan.X, Elan.Y, 0.0);
	const double V = Horizontale.Size();
	const FVector Sens = V > 1.0 ? Horizontale / V : (O.Pied - PlaceVoiture).GetSafeNormal2D();
	FVector Cote = O.Pied - PlaceVoiture;
	Cote.Z = 0.0;
	Cote -= Sens * FVector::DotProduct(Cote, Sens);
	if (Cote.Size() < 30.0)
	{
		Cote = FVector::CrossProduct(FVector::UpVector, Sens) * (Hasard.FRand() < 0.5f ? -1.0 : 1.0);
	}
	Cote = Cote.GetSafeNormal();
	const double Vol = FMath::Min(V * Type.Envol, Reglages.EnvolMaxMS * 100.0);
	JouerSon(F.Type, O.Pied, V);
	const FVector Vitesse = Sens * Vol + Cote * Vol * Hasard.FRandRange(0.3f, 0.5f) + FVector(0.0, 0.0, Hasard.FRandRange(150.f, 300.f) + 0.12 * Vol);
	// il bascule vers l'avant (le haut part dans le sens de la voiture), plus lentement s'il est grand
	const double Hauteur = FMath::Max(100.0, static_cast<double>(O.Haut - O.Bas));
	const double Tour = FMath::Clamp(0.8 * Vol / Hauteur, 1.0, 8.0);
	const FVector Rotation = FVector::CrossProduct(FVector::UpVector, Sens) * Tour + Hasard.GetUnitVector() * Hasard.FRandRange(0.3f, 1.2f);
	if (AHotPointCasseMorceau* M = PrendreMorceau(Doubles, Reglages.DebrisMax))
	{
		M->Lancer(C->GetStaticMesh(), Matieres, Place, F.Boite, Vitesse, Rotation, Type.MasseKg, Reglages.DebrisDureeS);
		++Mesures.Envols;
	}
	if (Type.Eclats <= 0 || !Cube || !MatiereEclat)
	{
		return;
	}
	// les éclats : de petits cubes de la couleur du type, lancés autour de l'objet
	TObjectPtr<UMaterialInstanceDynamic>& Mid = MatieresEclats.FindOrAdd(F.Type);
	if (!Mid)
	{
		Mid = UMaterialInstanceDynamic::Create(MatiereEclat, this);
		Mid->SetVectorParameterValue(HotPointCassePrive::ParamCouleur, Type.CouleurEclats);
	}
	const TArray<UMaterialInterface*> MatiereCube = { Mid.Get() };
	const FBox BoiteCube = Cube->GetBoundingBox();
	for (int32 I = 0; I < Type.Eclats; ++I)
	{
		AHotPointCasseMorceau* E = PrendreMorceau(PetitsMorceaux, Reglages.EclatsMax);
		if (!E)
		{
			break;
		}
		const double Taille = Hasard.FRandRange(0.06f, 0.18f);
		const FVector Depart = O.Pied + FVector(0.0, 0.0, Hasard.FRandRange(20.f, static_cast<float>(FMath::Min(Hauteur, 250.0))));
		const FTransform T(FRotator(Hasard.FRandRange(0.f, 360.f), Hasard.FRandRange(0.f, 360.f), Hasard.FRandRange(0.f, 360.f)).Quaternion(), Depart, FVector(Taille));
		const FVector VitesseEclat = Vitesse * Hasard.FRandRange(0.4f, 0.9f) + Hasard.GetUnitVector() * Hasard.FRandRange(200.f, 600.f);
		E->Lancer(Cube, MatiereCube, T, BoiteCube, VitesseEclat, Hasard.GetUnitVector() * 8.0, 2.f, Reglages.EclatsDureeS * Hasard.FRandRange(0.7f, 1.3f));
		++Mesures.Eclats;
	}
}

bool UHotPointCasseSousSysteme::BoiteSolide(int32 Objet, FVector& Centre, FQuat& Rotation, FVector& Demi) const
{
	const FObjet& O = Objets[Objet];
	const FFamille& F = Familles[O.Famille];
	const UInstancedStaticMeshComponent* C = F.Composant.Get();
	if (O.Vitre != INDEX_NONE || !C)
	{
		return false;
	}
	const FTransform Monde3 = O.Origine * C->GetComponentTransform();
	const FVector Echelle = Monde3.GetScale3D().GetAbs();
	const FHotPointCasseType& Type = Types[F.Type];
	if (Type.bPoteau)
	{
		// un poteau : une boîte de son rayon (celui de la grille), droite, de toute sa hauteur
		const double Rayon = Type.RayonM * 100.0 * FMath::Max(Echelle.X, Echelle.Y);
		Centre = FVector(O.Pied.X, O.Pied.Y, 0.5 * (O.Bas + O.Haut));
		Rotation = FQuat::Identity;
		Demi = FVector(Rayon, Rayon, FMath::Max(10.0, 0.5 * (O.Haut - O.Bas)));
		return true;
	}
	// un objet « boîte » : la boîte de son maillage, à sa place, tournée et à son échelle
	Centre = Monde3.TransformPosition(F.Boite.GetCenter());
	Rotation = Monde3.GetRotation();
	Demi = (F.Boite.GetExtent() * Echelle).ComponentMax(FVector(5.0));
	return true;
}

void UHotPointCasseSousSysteme::RetirerSolide(int32 Objet)
{
	int32 Boite = INDEX_NONE;
	if (SolideDeObjet.RemoveAndCopyValue(Objet, Boite) && Solides.IsValidIndex(Boite) && Solides[Boite])
	{
		Solides[Boite]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ObjetDeSolide[Boite] = INDEX_NONE;
	}
}

void UHotPointCasseSousSysteme::MettreAJourSolides()
{
	UWorld* Monde = GetWorld();
	AActor* Porteur = Rappel.Get();
	if (!Monde || !Porteur)
	{
		return;
	}
	// les personnages à pied à entourer : sur le serveur, tous les joueurs ; chez un invité, le sien (son pas est prédit chez lui)
	const bool bServeur = EstServeur();
	TArray<FVector> Centres;
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		const APawn* Perso = PC ? HotPointActeur::Joueur(PC->GetPawn()) : nullptr;
		if (Perso && !HotPointActeur::EnVoiture(Perso) && (bServeur || PC->IsLocalController()))
		{
			Centres.Add(Perso->GetActorLocation());
		}
	}
	// les objets intacts voulus (les plus proches d'abord, SolideMax au plus)
	const double Rayon = Reglages.SolideRayonM * 100.0;
	TArray<TPair<double, int32>> Voulus;
	TSet<int32> Vus;
	TArray<int32> Candidats;
	for (const FVector& C : Centres)
	{
		Grille.Chercher(FBox2D(FVector2D(C.X - Rayon, C.Y - Rayon), FVector2D(C.X + Rayon, C.Y + Rayon)), Candidats);
		for (const int32 Cercle : Candidats)
		{
			const int32 Objet = Grille.Cercle(Cercle).Objet;
			const FObjet& O = Objets[Objet];
			if (O.Vitre != INDEX_NONE || Etats[Objet] != EEtat::Intact || Vus.Contains(Objet))
			{
				continue;
			}
			const double D2 = FVector::DistSquared2D(O.Pied, C);
			if (D2 <= Rayon * Rayon)
			{
				Vus.Add(Objet);
				Voulus.Add(TPair<double, int32>(D2, Objet));
			}
		}
	}
	Voulus.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
	Voulus.SetNum(FMath::Min(Voulus.Num(), Reglages.SolideMax));
	TSet<int32> Garde;
	for (const TPair<double, int32>& V : Voulus)
	{
		Garde.Add(V.Value);
	}
	// les boîtes des objets qui ne sont plus voulus se libèrent
	for (int32 B = 0; B < ObjetDeSolide.Num(); ++B)
	{
		if (ObjetDeSolide[B] != INDEX_NONE && !Garde.Contains(ObjetDeSolide[B]))
		{
			RetirerSolide(ObjetDeSolide[B]);
		}
	}
	// les nouveaux objets prennent une boîte libre (ou une neuve, jusqu'à SolideMax) ; une boîte déjà posée ne bouge pas
	int32 Libre = 0;
	for (const TPair<double, int32>& V : Voulus)
	{
		const int32 Objet = V.Value;
		if (SolideDeObjet.Contains(Objet))
		{
			continue;
		}
		FVector Centre, Demi;
		FQuat Rotation;
		if (!BoiteSolide(Objet, Centre, Rotation, Demi))
		{
			continue;
		}
		while (Libre < ObjetDeSolide.Num() && ObjetDeSolide[Libre] != INDEX_NONE)
		{
			++Libre;
		}
		if (Libre >= ObjetDeSolide.Num())
		{
			UBoxComponent* Boite = NewObject<UBoxComponent>(Porteur);
			Boite->SetMobility(EComponentMobility::Movable);
			Boite->SetHiddenInGame(true);
			Boite->SetCanEverAffectNavigation(false);
			Boite->SetGenerateOverlapEvents(false);
			// La voiture passe par la grille de casse. La visibilité est réglée à chaque réemploi.
			Boite->SetCollisionObjectType(ECC_WorldStatic);
			Boite->SetCollisionResponseToAllChannels(ECR_Ignore);
			Boite->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			Boite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Boite->RegisterComponent();
			Solides.Add(Boite);
			ObjetDeSolide.Add(INDEX_NONE);
		}
		UBoxComponent* Boite = Solides[Libre];
		const bool bTronc = Familles[Objets[Objet].Famille].bArbre;
		Boite->SetCollisionResponseToChannel(ECC_Visibility, bTronc ? ECR_Block : ECR_Ignore);
		Boite->SetCollisionResponseToChannel(ECC_Camera, bTronc ? ECR_Block : ECR_Ignore);
		Boite->SetBoxExtent(Demi, false);
		Boite->SetWorldLocationAndRotation(Centre, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
		Boite->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		ObjetDeSolide[Libre] = Objet;
		SolideDeObjet.Add(Objet, Libre);
	}
}

void UHotPointCasseSousSysteme::AjouterAuReseau(int32 Objet, const FVector& Elan)
{
	AHotPointCasseReseau* R = Reseau.Get();
	if (!R)
	{
		return;
	}
	// la liste est pleine (2 000 objets cassés à la fois) : le plus ancien revient tout de suite
	if (R->GetItems().Num() >= AHotPointCasseReseau::MaxCasses)
	{
		const FHotPointCasseItem* PlusVieux = nullptr;
		for (const FHotPointCasseItem& Item : R->GetItems())
		{
			PlusVieux = !PlusVieux || Item.Temps < PlusVieux->Temps ? &Item : PlusVieux;
		}
		const int32 Rendu = PlusVieux->Objet;
		R->Retirer(Rendu);
		Etats[Rendu] = EEtat::Intact;
		Restaurer(Rendu);
	}
	R->Ajouter(Objet, Elan, static_cast<float>(TempsServeur()));
}

void AHotPointCasseTroncs::RecevoirBalle(float PartDeViePct, AActor* Tireur, const FHitResult& Impact)
{
	if (HasAuthority() && PartDeViePct > 0.f && Impact.GetActor() == this)
	{
		if (auto* Casse = GetWorld()->GetSubsystem<UHotPointCasseSousSysteme>()) Casse->ToucherTronc(Impact);
	}
}

void UHotPointCasseSousSysteme::ToucherTronc(const FHitResult& Impact)
{
	if (!EstServeur() || !Impact.bBlockingHit || !Impact.GetComponent()) return;
	const int32 B = Solides.IndexOfByKey(Cast<UBoxComponent>(Impact.GetComponent()));
	if (!ObjetDeSolide.IsValidIndex(B)) return;
	const int32 Objet = ObjetDeSolide[B];
	if (!Objets.IsValidIndex(Objet) || Etats[Objet] != EEtat::Intact) return;
	const FObjet& O = Objets[Objet];
	const FFamille& F = Familles[O.Famille];
	if (!F.bArbre || !Impact.GetComponent()->Bounds.GetBox().ExpandBy(5.).IsInsideOrOn(Impact.ImpactPoint)) return;
	const double T = GetWorld()->GetTimeSeconds();
	FEntaille& E = Entailles.FindOrAdd(Objet);
	if (T - E.DernierImpact > 12.) E.Coups = 0;
	E.DernierImpact = T;
	// Un palmier cède plus vite qu'un gros platane. La chute réutilise la
	// réplication et le recyclage des débris du choc automobile.
	const int32 Seuil = FMath::Clamp(FMath::RoundToInt(Types[F.Type].RayonM * 24.f), 4, 10);
	if (++E.Coups >= Seuil)
	{
		const FVector Direction = (Impact.TraceEnd - Impact.TraceStart).GetSafeNormal2D();
		CasserServeur(Objet, Direction * 380., O.Pied - Direction * 200.);
	}
}

void UHotPointCasseSousSysteme::CasserServeur(int32 Objet, const FVector& Elan, const FVector& PlaceRef)
{
	if (!bActive || !EstServeur() || !Etats.IsValidIndex(Objet) || Etats[Objet] != EEtat::Intact)
	{
		return;
	}
	Etats[Objet] = EEtat::Casse;
	Casser(Objet, Elan, PlaceRef, true);
	AjouterAuReseau(Objet, Elan);
}

FTransform UHotPointCasseSousSysteme::PoseCollision(const FHotPointVitre& V) const
{
	// le cube du moteur (1 m) aplati à 2 cm, à la taille de la vitre, tourné vers la rue (son axe X sur la normale)
	return FTransform(V.Normale.Rotation(), V.Centre, FVector(0.02, FMath::Max(0.01, V.LargeurCm / 100.0), FMath::Max(0.01, V.HauteurCm / 100.0)));
}

FTransform UHotPointCasseSousSysteme::PosePlaque(const FHotPointVitre& V) const
{
	// le verre brisé de la carte : 1 × 1 m dans le plan YZ, face vers +X ; le cube de secours : aplati à 5 mm ; 1 cm devant la vitre
	const double Epaisseur = bPlaqueCube ? 0.005 : 1.0;
	return FTransform(V.Normale.Rotation(), V.Centre + V.Normale * 1.0, FVector(Epaisseur, FMath::Max(0.01, V.LargeurCm / 100.0), FMath::Max(0.01, V.HauteurCm / 100.0)));
}

const FHotPointVitre* UHotPointCasseSousSysteme::VitreDeObjet(int32 Objet) const
{
	return Objets.IsValidIndex(Objet) && Vitres.IsValidIndex(Objets[Objet].Vitre) ? &Vitres[Objets[Objet].Vitre] : nullptr;
}

void UHotPointCasseSousSysteme::CasserVitre(int32 Objet, const FVector& Elan, bool bEnvol)
{
	const FObjet& O = Objets[Objet];
	const FHotPointVitre& V = Vitres[O.Vitre];
	// serveur : la plaque de collision s'en va (rapetissée derrière la façade) : la balle suivante passe
	if (AHotPointCasseVitres* Porteuses = PorteurVitres.Get())
	{
		FTransform Cachee = O.Origine;
		Cachee.SetLocation(V.Centre - V.Normale * 500.0);
		Cachee.SetScale3D(O.Origine.GetScale3D() * HotPointCassePrive::EchelleCachee);
		Porteuses->GetPlaques()->UpdateInstanceTransform(O.Instance, Cachee, true, false, true);
	}
	// toutes les machines : une devanture moderne perd sa vitre et garde des dents ; une fenêtre pleine reçoit la plaque brisée
	const bool bDevanture = HotPointCassePrive::EstDevanture(V) && DentsVerre.IsValid();
	if (bDevanture)
	{
		if (!CacherVerre(Objet, true))
		{
			VerresEnAttente.Add(Objet);
		}
		UInstancedStaticMeshComponent* Dents = DentsVerre.Get();
		if (!DentDeObjet.Contains(Objet))
		{
			const FTransform Pose(V.Normale.Rotation(), V.Centre - V.Normale * HotPointCassePrive::RetraitVerreCm,
				FVector(1.0, V.LargeurCm / 100.0, V.HauteurCm / 100.0));
			int32 Dent = INDEX_NONE;
			if (DentsLibres.Num() > 0)
			{
				Dent = DentsLibres.Pop(EAllowShrinking::No);
				Dents->UpdateInstanceTransform(Dent, Pose, true, true, true);
			}
			else
			{
				Dent = Dents->AddInstance(Pose, true);
			}
			DentDeObjet.Add(Objet, Dent);
		}
	}
	else if (UInstancedStaticMeshComponent* Plaques = PlaquesBrisees.Get())
	{
		if (!PlaqueDeObjet.Contains(Objet))
		{
			int32 Plaque = INDEX_NONE;
			if (PlaquesLibres.Num() > 0)
			{
				Plaque = PlaquesLibres.Pop(EAllowShrinking::No);
				Plaques->UpdateInstanceTransform(Plaque, PosePlaque(V), true, true, true);
			}
			else
			{
				Plaque = Plaques->AddInstance(PosePlaque(V), true);
			}
			PlaqueDeObjet.Add(Objet, Plaque);
		}
	}
	if (bEnvol)
	{
		EclatsVitre(Objet, Elan);
	}
}

void UHotPointCasseSousSysteme::RestaurerVitre(int32 Objet)
{
	const FObjet& O = Objets[Objet];
	if (AHotPointCasseVitres* Porteuses = PorteurVitres.Get())
	{
		Porteuses->GetPlaques()->UpdateInstanceTransform(O.Instance, O.Origine, true, false, true);
	}
	MontrerVerre(Objet);
	int32 Dent = INDEX_NONE;
	UInstancedStaticMeshComponent* Dents = DentsVerre.Get();
	if (Dents && DentDeObjet.RemoveAndCopyValue(Objet, Dent))
	{
		Dents->UpdateInstanceTransform(Dent, FTransform(FQuat::Identity, Vitres[O.Vitre].Centre - FVector(0.0, 0.0, 10000.0), FVector(HotPointCassePrive::EchelleCachee)), true, true, true);
		DentsLibres.Add(Dent);
	}
	int32 Plaque = INDEX_NONE;
	UInstancedStaticMeshComponent* Plaques = PlaquesBrisees.Get();
	if (Plaques && PlaqueDeObjet.RemoveAndCopyValue(Objet, Plaque))
	{
		// la plaque est gardée pour la prochaine vitre cassée, rapetissée loin sous la vitre
		const FHotPointVitre& V = Vitres[O.Vitre];
		Plaques->UpdateInstanceTransform(Plaque, FTransform(FQuat::Identity, V.Centre - FVector(0.0, 0.0, 10000.0), FVector(HotPointCassePrive::EchelleCachee)), true, true, true);
		PlaquesLibres.Add(Plaque);
	}
}

bool UHotPointCasseSousSysteme::CacherVerre(int32 Objet, bool bRecenser)
{
	if (VerresCaches.Contains(Objet))
	{
		return true;
	}
	UWorld* Monde = GetWorld();
	const FHotPointVitre& V = Vitres[Objets[Objet].Vitre];
	const FVector Point = V.Centre - V.Normale * HotPointCassePrive::RetraitVerreCm;
	for (int32 Passe = 0; Passe < 2; ++Passe)
	{
		for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& Faible : FacadesVerre)
		{
			UInstancedStaticMeshComponent* C = Faible.Get();
			if (!C || !C->IsRegistered() || !C->GetStaticMesh())
			{
				continue;
			}
			const FVector Milieu = C->GetStaticMesh()->GetBounds().Origin;
			for (const int32 I : C->GetInstancesOverlappingSphere(Point, 40.f, true))
			{
				FTransform T;
				if (C->GetInstanceTransform(I, T, true) && FVector::DistSquared(T.TransformPosition(Milieu), Point) < FMath::Square(60.0))
				{
					VerresCaches.Add(Objet, FVerreCache{ C, I, T });
					T.SetScale3D(T.GetScale3D() * HotPointCassePrive::EchelleCachee);
					C->UpdateInstanceTransform(I, T, true, true, true);
					return true;
				}
			}
		}
		if (!bRecenser || !Monde || Passe > 0)
		{
			break;
		}
		// pas trouvée : les façades ont pu être chargées depuis le dernier recensement
		FacadesVerre.Reset();
		for (TObjectIterator<UInstancedStaticMeshComponent> It; It; ++It)
		{
			if (It->GetWorld() == Monde && It->GetStaticMesh() && It->GetStaticMesh()->GetFName() == HotPointCassePrive::MaillageVitreVue)
			{
				FacadesVerre.Add(*It);
			}
		}
	}
	return false;
}

void UHotPointCasseSousSysteme::MontrerVerre(int32 Objet)
{
	VerresEnAttente.Remove(Objet);
	FVerreCache Cache;
	if (VerresCaches.RemoveAndCopyValue(Objet, Cache))
	{
		if (UInstancedStaticMeshComponent* C = Cache.Composant.Get())
		{
			C->UpdateInstanceTransform(Cache.Instance, Cache.Origine, true, true, true);
		}
	}
}

void UHotPointCasseSousSysteme::SuivreVerres()
{
	// une façade déchargée puis rechargée revient avec sa vitre : on la recache
	for (auto It = VerresCaches.CreateIterator(); It; ++It)
	{
		if (!It.Value().Composant.IsValid())
		{
			VerresEnAttente.Add(It.Key());
			It.RemoveCurrent();
		}
	}
	bool bRecenser = true;
	for (auto It = VerresEnAttente.CreateIterator(); It; ++It)
	{
		if (CacherVerre(*It, bRecenser))
		{
			It.RemoveCurrent();
		}
		bRecenser = false;
	}
}

void UHotPointCasseSousSysteme::EclatsVitre(int32 Objet, const FVector& Elan)
{
	const FObjet& O = Objets[Objet];
	const FHotPointCasseType& Type = Types[Familles[O.Famille].Type];
	const FHotPointVitre& V = Vitres[O.Vitre];
	if (!PresDUneCamera(V.Centre, Reglages.DebrisDistanceM * 100.0))
	{
		return;
	}
	JouerSon(Familles[O.Famille].Type, V.Centre, Elan.Size());
	if (Type.Eclats <= 0 || !Cube || !MatiereEclat)
	{
		return;
	}
	// le verre : des éclats triangulaires transparents (à défaut : des cubes aplatis teintés)
	UStaticMesh* Maillage = MaillageEclatVerre ? MaillageEclatVerre.Get() : Cube.Get();
	UMaterialInterface* Matiere = MatiereVerre.Get();
	if (!Matiere)
	{
		TObjectPtr<UMaterialInstanceDynamic>& Mid = MatieresEclats.FindOrAdd(Familles[O.Famille].Type);
		if (!Mid)
		{
			Mid = UMaterialInstanceDynamic::Create(MatiereEclat, this);
			Mid->SetVectorParameterValue(HotPointCassePrive::ParamCouleur, Type.CouleurEclats);
		}
		Matiere = Mid.Get();
	}
	const TArray<UMaterialInterface*> Matieres = { Matiere };
	const FBox Boite = Maillage->GetBoundingBox();
	// sur toute la vitre ; poussés un peu dans le sens du coup (balle, coude, voiture), surtout ils tombent : quelques grands, beaucoup de petits
	const FVector Sens = Elan.IsNearlyZero() ? -V.Normale : Elan.GetSafeNormal();
	const FVector Largeur = V.Largeur();
	const FVector Plan = V.Centre - V.Normale * (HotPointCassePrive::EstDevanture(V) ? HotPointCassePrive::RetraitVerreCm : 0.0);
	const float Poussee = FMath::Clamp(static_cast<float>(Elan.Size()), 80.f, 450.f);
	for (int32 I = 0; I < Type.Eclats; ++I)
	{
		AHotPointCasseMorceau* E = PrendreMorceau(PetitsMorceaux, Reglages.EclatsMax);
		if (!E)
		{
			break;
		}
		const double Taille = I % 5 == 0 ? Hasard.FRandRange(0.25f, 0.45f) : Hasard.FRandRange(0.06f, 0.18f);
		const FVector Depart = Plan + Largeur * Hasard.FRandRange(-0.45f, 0.45f) * V.LargeurCm + FVector(0.0, 0.0, Hasard.FRandRange(-0.45f, 0.45f) * V.HauteurCm);
		const FVector Echelle = MaillageEclatVerre ? FVector(1.0, Taille, Taille * Hasard.FRandRange(0.6f, 1.4f)) : FVector(Taille * 0.08, Taille, Taille);
		// couché dans le plan de la vitre, tourné au hasard
		const FTransform T(FQuat(V.Normale, Hasard.FRandRange(0.f, UE_TWO_PI)) * V.Normale.Rotation().Quaternion(), Depart, Echelle);
		const FVector Vitesse = Sens * Poussee * Hasard.FRandRange(0.3f, 0.9f) + Hasard.GetUnitVector() * 70.0 + FVector(0.0, 0.0, -Hasard.FRandRange(0.f, 120.f));
		E->Lancer(Maillage, Matieres, T, Boite, Vitesse, Hasard.GetUnitVector() * 5.0, 1.f, Reglages.EclatsDureeS * Hasard.FRandRange(0.8f, 1.6f));
		++Mesures.Eclats;
	}
}

int32 UHotPointCasseSousSysteme::ChercherVitre(const FVector& Point, double DistanceCm, double MargeCm) const
{
	TArray<int32> Candidats;
	Grille.Chercher(FBox2D(FVector2D(Point.X - DistanceCm, Point.Y - DistanceCm), FVector2D(Point.X + DistanceCm, Point.Y + DistanceCm)), Candidats);
	int32 Meilleur = INDEX_NONE;
	double MeilleureDistance = DistanceCm;
	for (const int32 C : Candidats)
	{
		const int32 Objet = Grille.Cercle(C).Objet;
		const FObjet& O = Objets[Objet];
		if (O.Vitre == INDEX_NONE || Etats[Objet] != EEtat::Intact || Objet == Meilleur)
		{
			continue;
		}
		const FHotPointVitre& V = Vitres[O.Vitre];
		if (MargeCm > 0.0 && !HotPointCasseCalcul::DansVitre(V, Point, MargeCm))
		{
			continue;
		}
		const double D = HotPointCasseCalcul::DistanceVitre(V, Point);
		if (D <= MeilleureDistance)
		{
			Meilleur = Objet;
			MeilleureDistance = D;
		}
	}
	return Meilleur;
}

void UHotPointCasseSousSysteme::CasserVitreParBalle(int32 Instance, const FVector& Point, const FVector& Direction, AActor* Tireur)
{
	using namespace HotPointCassePrive;
	int32 Objet = ObjetDeVitre(Instance);
	if (Objet == INDEX_NONE || Etats[Objet] != EEtat::Intact || !HotPointCasseCalcul::DansVitre(Vitres[Objets[Objet].Vitre], Point, MargeBalleVitre))
	{
		Objet = ChercherVitre(Point, 800.0, MargeBalleVitre);
	}
	if (Objet == INDEX_NONE)
	{
		return;
	}
	CasserServeur(Objet, Direction * 400.0, Point - Direction * 200.0);
	++Mesures.VitresBalle;
	// une vitrine brisée par une balle tirée à pied, de près : un crime (de loin ou d'une voiture : balle perdue, rien)
	const APawn* Pion = Cast<APawn>(Tireur);
	if (Pion && !Pion->GetAttachParentActor() && FVector::Dist(Pion->GetActorLocation(), Vitres[Objets[Objet].Vitre].Centre) <= Reglages.VitreCrimeDistanceM * 100.0)
	{
		DiffuserCrimeVitre(Objet, Tireur);
	}
}

void UHotPointCasseSousSysteme::CasserVitreAuCoude(int32 Objet, APawn* Auteur)
{
	if (!Objets.IsValidIndex(Objet) || Objets[Objet].Vitre == INDEX_NONE || Etats[Objet] != EEtat::Intact)
	{
		return;
	}
	const FHotPointVitre& V = Vitres[Objets[Objet].Vitre];
	CasserServeur(Objet, -V.Normale * 300.0, V.Centre + V.Normale * 100.0);
	++Mesures.VitresCoude;
	DiffuserCrimeVitre(Objet, Auteur);
}

bool UHotPointCasseSousSysteme::FrapperVitre(const FVector& Point, const FVector& Direction, AActor* Auteur)
{
	if (!bActive || !EstServeur())
	{
		return false;
	}
	const int32 Objet = ChercherVitre(Point, 800.0, HotPointCassePrive::MargeBalleVitre);
	if (Objet == INDEX_NONE)
	{
		return false;
	}
	CasserServeur(Objet, Direction * 400.0, Point - Direction * 200.0);
	return true;
}

void UHotPointCasseSousSysteme::DiffuserCrimeVitre(int32 Objet, AActor* Auteur)
{
	using namespace HotPointCassePrive;
	const int32 Type = Familles[Objets[Objet].Famille].Type;
	if (!Auteur || Types[Type].Nom != TypeVitrine)
	{
		return;
	}
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		FHotPointCrime Crime;
		Crime.Type = EHotPointTypeCrime::Coup;
		Crime.Auteur = Auteur;
		Crime.Lieu = Vitres[Objets[Objet].Vitre].Centre;
		Crime.Acte = ActeVitreBrisee;
		Canal->DiffuserCrime(Crime);
		++Mesures.CrimesVitre;
	}
}

AHotPointVitreProche* UHotPointCasseSousSysteme::VitreProcheDe(const APlayerController* Joueur) const
{
	for (const TPair<TWeakObjectPtr<APlayerController>, TWeakObjectPtr<AHotPointVitreProche>>& P : VitresProches)
	{
		if (P.Key.Get() == Joueur)
		{
			return P.Value.Get();
		}
	}
	return nullptr;
}

void UHotPointCasseSousSysteme::MettreAJourVitresProches()
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}
	// les joueurs partis : leur cible s'en va
	for (auto It = VitresProches.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			if (AHotPointVitreProche* Ancienne = It.Value().Get())
			{
				Ancienne->Destroy();
			}
			It.RemoveCurrent();
		}
	}
	const double Proche = Reglages.VitreProcheM * 100.0;
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC)
		{
			continue;
		}
		TWeakObjectPtr<AHotPointVitreProche>& Cible = VitresProches.FindOrAdd(PC);
		if (!Cible.IsValid())
		{
			FActorSpawnParameters Param;
			Param.Owner = PC;
			Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Cible = Monde->SpawnActor<AHotPointVitreProche>(AHotPointVitreProche::StaticClass(), FTransform(FVector(0.0, 0.0, -100000.0)), Param);
		}
		AHotPointVitreProche* V = Cible.Get();
		const APawn* Perso = HotPointActeur::Joueur(PC->GetPawn());
		const AHotPointPersonnage* Ancien = Cast<AHotPointPersonnage>(Perso);
		const UHotPointMains* Mains = UHotPointMains::De(Perso);
		// jamais déplacée pendant un maintien (sinon le maintien est coupé ou vise une autre vitre : conseil de la fouille)
		if (!V || V->EstTenue() || (Ancien && Ancien->GetCibleMaintenue() == V) || (Mains && Mains->GetCibleTenue() == V))
		{
			continue;
		}
		if (!Perso || HotPointActeur::EnVoiture(Perso))
		{
			V->Viser(INDEX_NONE, nullptr, Reglages.VitreMaintienS);
			continue;
		}
		const int32 Objet = ChercherVitre(Perso->GetPawnViewLocation(), Proche, 0.0);
		const FHotPointVitre* Vitre = VitreDeObjet(Objet);
		if (Objet != V->GetObjet() || !V->EstDisponible() || !Vitre)
		{
			V->Viser(Objet, Vitre, Reglages.VitreMaintienS);
		}
	}
}

int32 UHotPointCasseSousSysteme::CasserPourEssai(FName Type, const FVector& Place, int32 N, double VitesseCmS)
{
	const int32 IndexType = Types.IndexOfByPredicate([Type](const FHotPointCasseType& T) { return T.Nom == Type; });
	AHotPointCasseReseau* R = Reseau.Get();
	if (!bActive || !EstServeur() || IndexType == INDEX_NONE || !R)
	{
		return 0;
	}
	TArray<TPair<double, int32>> Proches;
	for (int32 O = 0; O < Objets.Num(); ++O)
	{
		if (Etats[O] == EEtat::Intact && Familles[Objets[O].Famille].Type == IndexType)
		{
			Proches.Add(TPair<double, int32>(FVector::DistSquared(Objets[O].Pied, Place), O));
		}
	}
	Proches.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
	const int32 Nombre = FMath::Min(N, Proches.Num());
	for (int32 I = 0; I < Nombre; ++I)
	{
		const int32 O = Proches[I].Value;
		const FVector Elan = (Objets[O].Pied - Place).GetSafeNormal2D() * VitesseCmS;
		Etats[O] = EEtat::Casse;
		Casser(O, Elan, Objets[O].Pied - Elan.GetSafeNormal() * 200.0, true);
		R->Ajouter(O, Elan, static_cast<float>(TempsServeur()));
	}
	return Nombre;
}

int32 UHotPointCasseSousSysteme::NombreCasses() const
{
	int32 N = 0;
	for (const EEtat E : Etats)
	{
		N += E != EEtat::Intact ? 1 : 0;
	}
	return N;
}

bool UHotPointCasseSousSysteme::InfosObjet(int32 Objet, FVector& Pied, int32& Type) const
{
	if (!Objets.IsValidIndex(Objet))
	{
		return false;
	}
	Pied = Objets[Objet].Pied;
	Type = Familles[Objets[Objet].Famille].Type;
	return true;
}

int32 UHotPointCasseSousSysteme::MorceauxEnVol() const
{
	int32 N = 0;
	for (const AHotPointCasseMorceau* M : Doubles)
	{
		N += M && !M->EstLibre() ? 1 : 0;
	}
	for (const AHotPointCasseMorceau* M : PetitsMorceaux)
	{
		N += M && !M->EstLibre() ? 1 : 0;
	}
	return N;
}
