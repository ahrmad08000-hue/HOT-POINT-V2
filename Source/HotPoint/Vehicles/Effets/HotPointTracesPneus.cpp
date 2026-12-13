// Ce que les effets du pack partagent dans un monde : voir HotPointTracesPneus.h

#include "Vehicles/Effets/HotPointTracesPneus.h"
#include "HotPoint.h"
#include "Vehicles/Voiture/HotPointTourEssai.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "NiagaraSystem.h"
#include "ProceduralMeshComponent.h"

namespace HotPointTracesPneusPrive
{
	/** Morceaux par section du maillage : seules les sections touchées sont renvoyées (découpage, pas un réglage) */
	constexpr int32 MorceauxParSection = 100;
	constexpr int32 SommetsParMorceau = 4;

	/** Paramètres des matériaux : Couleur (M_TracePneu) ; Color (matériau du moteur, alpha = opacité) */
	const FName ParamCouleur(TEXT("Couleur"));
	const FName ParamColor(TEXT("Color"));

	/** Le coût par image compté par tranches de PasHistogrammeMs, jusqu'à TranchesHistogramme tranches (au-delà : la dernière) ; mesure */
	constexpr double PasHistogrammeMs = 0.01;
	constexpr int32 TranchesHistogramme = 2000;

	/** Essais : chaque asset d'effets cherché compte comme absent (point de vigilance 4) */
	bool bAssetsAbsentsForces = false;
}

void UHotPointTracesPneus::ForcerAssetsAbsentsPourEssai(bool bAbsents)
{
	HotPointTracesPneusPrive::bAssetsAbsentsForces = bAbsents;
}

bool UHotPointTracesPneus::AssetsAbsentsForces()
{
	return HotPointTracesPneusPrive::bAssetsAbsentsForces;
}

// ============================================================================================================
// Les chemins des assets
// ============================================================================================================

const TCHAR* HotPointAssetsEffets::Fumee() { return TEXT("/Game/Vehicules/Effets/NS_FumeePneu.NS_FumeePneu"); }
const TCHAR* HotPointAssetsEffets::Etincelles() { return TEXT("/Game/Vehicules/Effets/NS_Etincelles.NS_Etincelles"); }
const TCHAR* HotPointAssetsEffets::Flamme() { return TEXT("/Game/Vehicules/Effets/NS_FlammeTurbo.NS_FlammeTurbo"); }
const TCHAR* HotPointAssetsEffets::MatiereTrace() { return TEXT("/Game/Vehicules/Effets/M_TracePneu.M_TracePneu"); }
const TCHAR* HotPointAssetsEffets::MatiereFlash() { return TEXT("/Game/Vehicules/Effets/M_FlashPolice.M_FlashPolice"); }
const TCHAR* HotPointAssetsEffets::MatiereMoteur() { return TEXT("/Engine/EngineDebugMaterials/M_SimpleUnlitTranslucent.M_SimpleUnlitTranslucent"); }

TArray<const TCHAR*> HotPointAssetsEffets::Tous()
{
	return { Fumee(), Etincelles(), Flamme(), MatiereTrace(), MatiereFlash() };
}

// ============================================================================================================
// Le sous-système
// ============================================================================================================

UHotPointTracesPneus* UHotPointTracesPneus::Get(const UObject* ContexteMonde)
{
	const UWorld* Monde = ContexteMonde ? ContexteMonde->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointTracesPneus>() : nullptr;
}

bool UHotPointTracesPneus::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UHotPointTracesPneus::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointTracesPneus, STATGROUP_Tickables);
}

void UHotPointTracesPneus::Deinitialize()
{
	// le monde qui se termine détruit lui-même ses acteurs ; sinon l'acteur des traces est retiré ici
	const UWorld* Monde = GetWorld();
	AActor* Acteur = ActeurTraces.Get();
	if (IsValid(Acteur) && Monde && !Monde->bIsTearingDown)
	{
		Acteur->Destroy();
	}
	ActeurTraces = nullptr;
	Maillage = nullptr;
	Super::Deinitialize();
}

UObject* UHotPointTracesPneus::ChargerAsset(const TCHAR* Chemin, UClass* Classe)
{
	// le paquet d'abord (aucun message du moteur pour un asset absent), puis l'objet sans message ; absent (ou compté comme tel par un
	// essai) : un avertissement à nous
	UObject* Objet = nullptr;
	if (!HotPointTracesPneusPrive::bAssetsAbsentsForces && FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Chemin))))
	{
		Objet = StaticLoadObject(Classe, nullptr, Chemin, {}, LOAD_NoWarn | LOAD_Quiet);
	}
	if (!Objet)
	{
		++AssetsManquants;
		++AvertissementsAssets;
		UE_LOG(LogHotPoint, Warning, TEXT("T02q effets : asset absent %s (%s) : cet effet s'en passe (fiche T02q, tâche 5)%s"), Chemin, *Classe->GetName(),
			HotPointTracesPneusPrive::bAssetsAbsentsForces ? TEXT(" [absent forcé par un essai]") : TEXT(""));
	}
	return Objet;
}

void UHotPointTracesPneus::ChargerAssets()
{
	if (bAssetsCharges)
	{
		return;
	}
	bAssetsCharges = true;
	const double Debut = FPlatformTime::Seconds();
	// les assets faits par nous (une fois par monde ; un avertissement par asset absent) et le matériau de repli du moteur
	Fumee = Cast<UNiagaraSystem>(ChargerAsset(HotPointAssetsEffets::Fumee(), UNiagaraSystem::StaticClass()));
	Etincelles = Cast<UNiagaraSystem>(ChargerAsset(HotPointAssetsEffets::Etincelles(), UNiagaraSystem::StaticClass()));
	Flamme = Cast<UNiagaraSystem>(ChargerAsset(HotPointAssetsEffets::Flamme(), UNiagaraSystem::StaticClass()));
	MatiereTrace = Cast<UMaterialInterface>(ChargerAsset(HotPointAssetsEffets::MatiereTrace(), UMaterialInterface::StaticClass()));
	MatiereFlash = Cast<UMaterialInterface>(ChargerAsset(HotPointAssetsEffets::MatiereFlash(), UMaterialInterface::StaticClass()));
	MatiereMoteur = LoadObject<UMaterialInterface>(nullptr, HotPointAssetsEffets::MatiereMoteur());
	const double Duree = FPlatformTime::Seconds() - Debut;
	CoutChargement += Duree;
	CoutPreparation += Duree;
	UE_LOG(LogHotPoint, Display, TEXT("T02q effets : assets de %s : %d asset(s) d'effets sur 5 (%d absent(s)), chargés en %.1f ms"),
		*GetWorld()->GetName(), 5 - AssetsManquants, AssetsManquants, 1000.0 * Duree);
}

void UHotPointTracesPneus::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// rien de visuel sur un serveur dédié ; ailleurs, les assets chargés maintenant plutôt qu'à la première image d'une voiture
	if (InWorld.GetNetMode() != NM_DedicatedServer)
	{
		ChargerAssets();
	}
	// S17 (12/11) : le lanceur d'essai du créateur part dans l'état qu'il a validé, « H : effets NON » (-HotPointEffetsPackNon) ; la touche
	// H les remet. Le boost (flamme et écran) n'en dépend pas (turbo_flamme_toujours), la fumée et les traces non plus
	// (glisse_effets_toujours).
	// S17 (13/11 au soir, conduite notée 20/20, à porter « telle quelle » dans la ville et le lanceur unique) : le JEU part dans ce même
	// état, sans option à donner ; seul l'outil du tour d'essai (-HotPointParcours, ou un essai automatique) part avec les effets du pack
	// en marche, pour ses essais et sa touche H
	if (!UHotPointTourEssai::EstDemande() || FParse::Param(FCommandLine::Get(), TEXT("HotPointEffetsPackNon")))
	{
		bEffetsEnService = false;
	}
	UE_LOG(LogHotPoint, Display, TEXT("T02q effets : au départ, effets du pack %s (outil du tour %s)"), bEffetsEnService ? TEXT("en marche") : TEXT("à l'arrêt : l'état validé"),
		UHotPointTourEssai::EstDemande() ? TEXT("demandé") : TEXT("absent : le jeu"));
}

void UHotPointTracesPneus::Preparer(const FHotPointLigneEffets& InReglages)
{
	if (bPrepare)
	{
		return;
	}
	bPrepare = true;
	Reglages = InReglages;
	Tampon.Reinitialiser(Reglages.trace_morceaux);
	SectionsSales.Init(false, FMath::DivideAndRoundUp(Tampon.Capacite(), HotPointTracesPneusPrive::MorceauxParSection));
	ChargerAssets();
	UE_LOG(LogHotPoint, Display, TEXT("T02q effets : prêts dans %s : %d asset(s) d'effets sur 5 (%d absent(s)), tampon des traces de %d morceaux"),
		*GetWorld()->GetName(), 5 - AssetsManquants, AssetsManquants, Tampon.Capacite());
}

double UHotPointTracesPneus::GetCoutCentileMs(double Part) const
{
	using namespace HotPointTracesPneusPrive;
	if (ImagesMesurees <= 0 || Histogramme.Num() == 0)
	{
		return 0.0;
	}
	// la première tranche où le compte cumulé atteint Part des images ; sa borne haute
	const int64 Vise = FMath::Max<int64>(1, static_cast<int64>(FMath::CeilToDouble(FMath::Clamp(Part, 0.0, 1.0) * ImagesMesurees)));
	int64 Cumul = 0;
	for (int32 Tranche = 0; Tranche < Histogramme.Num(); ++Tranche)
	{
		Cumul += Histogramme[Tranche];
		if (Cumul >= Vise)
		{
			return Tranche + 1 < Histogramme.Num() ? (Tranche + 1) * PasHistogrammeMs : GetCoutMaxMs();
		}
	}
	return GetCoutMaxMs();
}

void UHotPointTracesPneus::DefinirEffetsEnService(bool bEnService)
{
	bEffetsEnService = bEnService;
	if (Maillage)
	{
		// S17 : les traces du drift restent quand H coupe les effets du pack (glisse_effets_toujours)
		Maillage->SetVisibility(bEnService || Reglages.glisse_effets_toujours > 0.5f);
	}
}

void UHotPointTracesPneus::ReinitialiserCout()
{
	CoutImage = 0.0;
	CoutTotal = 0.0;
	CoutMax = 0.0;
	ImagesMesurees = 0;
	Histogramme.Init(0, HotPointTracesPneusPrive::TranchesHistogramme);
}

// ============================================================================================================
// Les traces
// ============================================================================================================

void UHotPointTracesPneus::Ajouter(TConstArrayView<FHotPointMorceauTrace> Nouveaux)
{
	if (!bPrepare || !(bEffetsEnService || Reglages.glisse_effets_toujours > 0.5f) || Nouveaux.Num() == 0 || Tampon.Capacite() <= 0)
	{
		return;
	}
	if (!Maillage)
	{
		// une fois : compté à part (pas dans le coût de l'image du composant d'effets qui appelle)
		const double Debut = FPlatformTime::Seconds();
		CreerMaillage();
		const double Duree = FPlatformTime::Seconds() - Debut;
		CoutPreparation += Duree;
		CoutImage -= Duree;
	}
	for (const FHotPointMorceauTrace& Morceau : Nouveaux)
	{
		const int32 Case = Tampon.Ajouter(Morceau);
		if (Case >= 0)
		{
			SectionsSales[Case / HotPointTracesPneusPrive::MorceauxParSection] = true;
			++MorceauxAjoutes;
		}
	}
}

void UHotPointTracesPneus::CreerMaillage()
{
	using namespace HotPointTracesPneusPrive;
	UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// un acteur posé par le code, à l'origine (les sommets sont dans le monde), jamais enregistré ni répliqué
	FActorSpawnParameters Param;
	Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Param.ObjectFlags |= RF_Transient;
	AActor* Acteur = Monde->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Param);
	if (!Acteur)
	{
		return;
	}
	UProceduralMeshComponent* Nouveau = NewObject<UProceduralMeshComponent>(Acteur, TEXT("TracesPneus"));
	Nouveau->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Nouveau->SetGenerateOverlapEvents(false);
	Nouveau->SetCanEverAffectNavigation(false);
	Nouveau->SetCastShadow(false);
	Nouveau->SetReceivesDecals(false);
	Acteur->SetRootComponent(Nouveau);
	Nouveau->RegisterComponent();
	ActeurTraces = Acteur;
	Maillage = Nouveau;
	// les sommets d'une section renvoyée, gardés d'une image à l'autre (aucune allocation par image)
	const int32 SommetsMax = MorceauxParSection * SommetsParMorceau;
	SommetsSection.SetNumUninitialized(SommetsMax);
	NormalesSection.SetNumUninitialized(SommetsMax);
	UVSection.SetNumUninitialized(SommetsMax);
	CouleursSection.SetNumUninitialized(SommetsMax);

	// toutes les sections vides (sommets confondus, transparents) ; leurs triangles ne changent plus : seules les places et les couleurs
	// sont renvoyées ensuite
	const int32 Sections = SectionsSales.Num();
	for (int32 Section = 0; Section < Sections; ++Section)
	{
		const int32 Morceaux = FMath::Min(MorceauxParSection, Tampon.Capacite() - Section * MorceauxParSection);
		TArray<FVector> Sommets;
		Sommets.Init(FVector::ZeroVector, Morceaux * SommetsParMorceau);
		TArray<FVector> Normales;
		Normales.Init(FVector::UpVector, Morceaux * SommetsParMorceau);
		TArray<FVector2D> UV;
		UV.Init(FVector2D::ZeroVector, Morceaux * SommetsParMorceau);
		TArray<FLinearColor> Couleurs;
		Couleurs.Init(FLinearColor::Transparent, Morceaux * SommetsParMorceau);
		TArray<int32> Triangles;
		Triangles.Reserve(Morceaux * 6);
		for (int32 Morceau = 0; Morceau < Morceaux; ++Morceau)
		{
			// les coins 0 début gauche, 1 début droite, 2 fin droite, 3 fin gauche (CoinsMorceau) : deux triangles tournés vers le haut
			// (même ordre que la face du dessus d'UKismetProceduralMeshLibrary::GenerateBoxMesh)
			const int32 B = Morceau * SommetsParMorceau;
			Triangles.Append({ B + 0, B + 1, B + 3, B + 1, B + 2, B + 3 });
		}
		Nouveau->CreateMeshSection_LinearColor(Section, Sommets, Triangles, Normales, UV, Couleurs, TArray<FProcMeshTangent>(), false, false);
	}

	// M_TracePneu (sa couleur) ; sinon le matériau translucide du moteur, à la couleur des traces et à leur opacité la plus forte
	// (il ne lit pas les couleurs des sommets)
	const FLinearColor Couleur = HotPointEffetsCalcul::CouleurTrace(Reglages);
	bTracesAvecMatiere = MatiereTrace != nullptr;
	UMaterialInterface* Parent = MatiereTrace ? MatiereTrace.Get() : MatiereMoteur.Get();
	MatiereTraceDynamique = Parent ? UMaterialInstanceDynamic::Create(Parent, this) : nullptr;
	if (MatiereTraceDynamique)
	{
		if (bTracesAvecMatiere)
		{
			MatiereTraceDynamique->SetVectorParameterValue(ParamCouleur, Couleur);
		}
		else
		{
			MatiereTraceDynamique->SetVectorParameterValue(ParamColor, FLinearColor(Couleur.R, Couleur.G, Couleur.B, FMath::Clamp(1.f - Reglages.trace_retrait, 0.f, 1.f)));
		}
		for (int32 Section = 0; Section < Sections; ++Section)
		{
			Nouveau->SetMaterial(Section, MatiereTraceDynamique);
		}
	}
	Nouveau->SetVisibility(bEffetsEnService || Reglages.glisse_effets_toujours > 0.5f);
	UE_LOG(LogHotPoint, Display, TEXT("T02q effets : maillage des traces posé (%d sections de %d morceaux, matériau %s)"), Sections, MorceauxParSection,
		bTracesAvecMatiere ? TEXT("M_TracePneu") : TEXT("du moteur (repli)"));
}

void UHotPointTracesPneus::RenvoyerSection(int32 Section)
{
	using namespace HotPointTracesPneusPrive;
	const int32 Premier = Section * MorceauxParSection;
	const int32 Morceaux = FMath::Min(MorceauxParSection, Tampon.Capacite() - Premier);
	// les tableaux gardés, à la taille de cette section (sans jamais les réduire : aucune allocation), réécrits en entier
	const int32 Sommets = Morceaux * SommetsParMorceau;
	SommetsSection.SetNumUninitialized(Sommets, EAllowShrinking::No);
	NormalesSection.SetNumUninitialized(Sommets, EAllowShrinking::No);
	UVSection.SetNumUninitialized(Sommets, EAllowShrinking::No);
	CouleursSection.SetNumUninitialized(Sommets, EAllowShrinking::No);
	const FLinearColor Couleur = HotPointEffetsCalcul::CouleurTrace(Reglages);
	for (int32 Morceau = 0; Morceau < Morceaux; ++Morceau)
	{
		const int32 Case = Premier + Morceau;
		const int32 B = Morceau * SommetsParMorceau;
		if (Case >= Tampon.Num())
		{
			// case jamais écrite : sommets confondus, transparents
			for (int32 Coin = 0; Coin < SommetsParMorceau; ++Coin)
			{
				SommetsSection[B + Coin] = FVector::ZeroVector;
				NormalesSection[B + Coin] = FVector::UpVector;
				UVSection[B + Coin] = FVector2D::ZeroVector;
				CouleursSection[B + Coin] = FLinearColor::Transparent;
			}
			continue;
		}
		const FHotPointMorceauTrace& M = Tampon.Morceau(Case);
		FVector Coins[4];
		HotPointEffetsCalcul::CoinsMorceau(M, Reglages, Coins);
		const FVector Normale = M.Normale.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		for (int32 Coin = 0; Coin < SommetsParMorceau; ++Coin)
		{
			SommetsSection[B + Coin] = Coins[Coin];
			NormalesSection[B + Coin] = Normale;
			// U : de gauche à droite ; V : du début à la fin du morceau ; alpha : la force de la trace à ce bout
			UVSection[B + Coin] = FVector2D(Coin == 1 || Coin == 2 ? 1.0 : 0.0, Coin >= 2 ? 1.0 : 0.0);
			CouleursSection[B + Coin] = FLinearColor(Couleur.R, Couleur.G, Couleur.B, Coin >= 2 ? M.ForceFin : M.ForceDebut);
		}
	}
	Maillage->UpdateMeshSection_LinearColor(Section, SommetsSection, NormalesSection, UVSection, CouleursSection, TArray<FProcMeshTangent>(), false);
	++SectionsRenvoyees;
}

void UHotPointTracesPneus::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const double Debut = FPlatformTime::Seconds();
	// une fois par image : les sections touchées depuis l'image d'avant
	if (Maillage)
	{
		for (int32 Section = 0; Section < SectionsSales.Num(); ++Section)
		{
			if (SectionsSales[Section])
			{
				SectionsSales[Section] = false;
				RenvoyerSection(Section);
			}
		}
	}
	// le coût de cette image : les composants d'effets des voitures (ajoutés par eux) et le renvoi des traces
	const double Cout = FMath::Max(CoutImage + (FPlatformTime::Seconds() - Debut), 0.0);
	CoutImage = 0.0;
	if (bPrepare)
	{
		using namespace HotPointTracesPneusPrive;
		CoutTotal += Cout;
		CoutMax = FMath::Max(CoutMax, Cout);
		++ImagesMesurees;
		if (Histogramme.Num() != TranchesHistogramme)
		{
			Histogramme.Init(0, TranchesHistogramme);
		}
		++Histogramme[FMath::Clamp(static_cast<int32>(1000.0 * Cout / PasHistogrammeMs), 0, TranchesHistogramme - 1)];
	}
}
