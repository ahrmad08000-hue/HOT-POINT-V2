// Un employé de la ville : voir HotPointEmploye.h

#include "Ville/Commerces/HotPointEmploye.h"
#include "Mecaniques/HotPointAnnonce.h"

#include "Player/HotPointActeur.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Core/HotPointEvenements.h"
#include "Player/HotPointPersonnage.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Commerces/HotPointVilleTables.h"
#include "Weapons/HotPointSante.h"

namespace
{
	/** Hauteur des yeux au-dessus du sol (cm) et demi-hauteur de la capsule (Manny) */
	constexpr float HauteurYeuxCm = 160.f;
	constexpr float DemiHauteurCm = 90.f;
	float FinFrappeEmploye()
	{
		const auto* L = UHotPointAnnonceAttaque::Regle(TEXT("MELEE"));
		return L ? (L->PreparationMs + L->FrappeMs + L->ReposMs) / 1000.f : 0.f;
	}
	/** La fuite : durée du trajet du poste à la porte de service */
	constexpr float FuiteS = 4.f;

	const TCHAR* NomEtat(EHotPointEtatEmploye Etat)
	{
		switch (Etat)
		{
		case EHotPointEtatEmploye::AuPoste: return TEXT("AU_POSTE");
		case EHotPointEtatEmploye::Encaisse: return TEXT("ENCAISSE");
		case EHotPointEtatEmploye::MainsLevees: return TEXT("MAINS_LEVEES");
		case EHotPointEtatEmploye::Remplit: return TEXT("REMPLIT");
		case EHotPointEtatEmploye::Cache: return TEXT("CACHE");
		case EHotPointEtatEmploye::Couche: return TEXT("COUCHE");
		case EHotPointEtatEmploye::Fuite: return TEXT("FUITE");
		case EHotPointEtatEmploye::Riposte: return TEXT("RIPOSTE");
		case EHotPointEtatEmploye::Frappe: return TEXT("FRAPPE");
		case EHotPointEtatEmploye::Mort: return TEXT("MORT");
		default: return TEXT("ABSENT");
		}
	}
}

AHotPointEmploye::AHotPointEmploye(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	// sa place se déduit de son état sur chaque machine : aucun mouvement envoyé (Actor.h l.766)
	SetReplicateMovement(false);
	// endormi tant qu'il ne change pas (Actor.h l.869, l.3178) ; posé par la partie, jamais chargé avec la carte (Actor.h l.486)
	NetDormancy = DORM_DormantAll;
	bNetLoadOnClient = false;
	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = nullptr;

	GetCapsuleComponent()->InitCapsuleSize(34.f, DemiHauteurCm);
	GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
	GetCapsuleComponent()->SetCanEverAffectNavigation(false);

	USkeletalMeshComponent* Corps = GetMesh();
	Corps->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -DemiHauteurCm), FRotator(0.f, -90.f, 0.f));
	Corps->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// les gestes ne tournent que s'ils se voient (serveur dédié : rien)
	Corps->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Corps->SetAnimationMode(EAnimationMode::AnimationSingleNode);

	// aucun déplacement physique : sa place se calcule (BeginPlay coupe aussi le mode de déplacement)
	GetCharacterMovement()->bRunPhysicsWithNoController = false;
	GetCharacterMovement()->PrimaryComponentTick.bStartWithTickEnabled = false;

	Sante = CreateDefaultSubobject<UHotPointSante>(TEXT("Sante"));
}

void AHotPointEmploye::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointEmploye, RoleActeur);
	DOREPLIFETIME(AHotPointEmploye, Groupe);
	DOREPLIFETIME(AHotPointEmploye, Titre);
	DOREPLIFETIME(AHotPointEmploye, Modele);
	DOREPLIFETIME(AHotPointEmploye, Poste);
	DOREPLIFETIME(AHotPointEmploye, Sortie);
	DOREPLIFETIME(AHotPointEmploye, Etat);
	DOREPLIFETIME(AHotPointEmploye, DebutEtatS);
	DOREPLIFETIME(AHotPointEmploye, RondeS);
	DOREPLIFETIME(AHotPointEmploye, Cible);
	DOREPLIFETIME(AHotPointEmploye, LieuMort);
	DOREPLIFETIME(AHotPointEmploye, AvanceFrappe);
}

void AHotPointEmploye::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	GetCharacterMovement()->SetComponentTickEnabled(false);
	Hasard.Initialize(GetTypeHash(GetName()));
	if (HasAuthority())
	{
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
		{
			AbonnementCrime = Canal->OnCrime.AddUObject(this, &AHotPointEmploye::SurCrime);
			AbonnementATerre = Canal->OnMisATerre.AddUObject(this, &AHotPointEmploye::SurMisATerre);
		}
	}
	AppliquerModele();
	AppliquerEtat();
}

void AHotPointEmploye::EndPlay(const EEndPlayReason::Type Raison)
{
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->OnCrime.Remove(AbonnementCrime);
		Canal->OnMisATerre.Remove(AbonnementATerre);
	}
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearAllTimersForObject(this);
	}
	Super::EndPlay(Raison);
}

void AHotPointEmploye::Initialiser(AActor* InRole, FName InGroupe, const FString& InModele, const FTransform& InPoste, const FTransform& InSortie, FName InTitre)
{
	if (!HasAuthority())
	{
		return;
	}
	FlushNetDormancy();
	RoleActeur = InRole;
	Groupe = InGroupe;
	Titre = InTitre;
	Modele = InModele;
	Poste = InPoste;
	Sortie = InSortie;
	AppliquerModele();
	AppliquerEtat();
}

bool AHotPointEmploye::EstPresent() const
{
	return Etat != EHotPointEtatEmploye::Absent && Etat != EHotPointEtatEmploye::Mort && Etat != EHotPointEtatEmploye::Fuite;
}

IHotPointRoleEmploye* AHotPointEmploye::Role() const
{
	return RoleActeur ? Cast<IHotPointRoleEmploye>(RoleActeur.Get()) : nullptr;
}

// ---- L'état ----

void AHotPointEmploye::ServeurChangerEtat(EHotPointEtatEmploye Nouveau, AActor* InCible)
{
	if (!HasAuthority() || (Etat == EHotPointEtatEmploye::Mort && Nouveau != EHotPointEtatEmploye::Absent))
	{
		return;
	}
	if (Nouveau == Etat && InCible == Cible)
	{
		return;
	}
	FlushNetDormancy();
	if (Nouveau == EHotPointEtatEmploye::Riposte || Etat == EHotPointEtatEmploye::Riposte)
	{
		UHotPointAnnonceAttaque::Annuler(this);
		bOuvertureTir = true;
	}
	if (Nouveau == EHotPointEtatEmploye::Frappe)
	{
		const FVector Vers = InCible ? InCible->GetActorLocation() - Poste.GetLocation() : FVector::ZeroVector;
		AvanceFrappe = Vers.GetSafeNormal2D() * FMath::Max(0., Vers.Size2D() - 85.);
	}
	Etat = Nouveau;
	Cible = InCible;
	DebutEtatS = HotPointVille::TempsServeur(GetWorld());
	if (Nouveau == EHotPointEtatEmploye::Mort)
	{
		LieuMort = GetActorLocation();
	}
	AppliquerEtat();
}

void AHotPointEmploye::ServeurRonde(float InRondeS)
{
	if (!HasAuthority() || FMath::IsNearlyEqual(RondeS, InRondeS))
	{
		return;
	}
	FlushNetDormancy();
	RondeS = InRondeS;
	AppliquerEtat();
}

float AHotPointEmploye::LacetRonde(double TempsS, float RondeS)
{
	if (RondeS <= 0.f)
	{
		return 0.f;
	}
	// la moitié du temps devant, l'autre derrière ; il se retourne en DemiTourS à la fin de chaque moitié
	const float DemiTourS = FMath::Min(1.6f, RondeS * 0.25f);
	const float T = static_cast<float>(FMath::Fmod(TempsS, static_cast<double>(RondeS)));
	const float Moitie = RondeS * 0.5f;
	const float Fini = FMath::SmoothStep(Moitie - DemiTourS, Moitie, FMath::Fmod(T, Moitie));
	return T < Moitie ? 180.f * Fini : 180.f + 180.f * Fini;
}

void AHotPointEmploye::OnRep_Etat()
{
	AppliquerEtat();
}

void AHotPointEmploye::OnRep_Modele()
{
	AppliquerModele();
}

void AHotPointEmploye::AppliquerModele()
{
	if (Modele.IsEmpty() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (USkeletalMesh* Maillage = HotPointVille::MaillageSquelette(Modele))
	{
		if (GetMesh()->GetSkeletalMeshAsset() != Maillage)
		{
			GetMesh()->SetSkeletalMeshAsset(Maillage);
			GesteJoue = NAME_None;
			JouerGeste(NomGeste());
		}
	}
}

FName AHotPointEmploye::NomGeste() const
{
	return FName(*FString::Printf(TEXT("%s_%s"), *Groupe.ToString(), NomEtat(Etat)));
}

void AHotPointEmploye::AppliquerEtat()
{
	const bool bAbsent = Etat == EHotPointEtatEmploye::Absent;
	SetActorHiddenInGame(bAbsent);
	SetActorEnableCollision(!bAbsent);
	// mort : le corps se voit, mais ne bloque plus (on l'enjambe ; les balles ne le cherchent plus : il est à terre)
	GetCapsuleComponent()->SetCollisionEnabled(Etat == EHotPointEtatEmploye::Mort || bAbsent ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);

	float Lacet = 0.f;
	const FVector Position = PositionVoulue(Lacet);
	SetActorLocationAndRotation(Position, FRotator(0.f, Lacet, 0.f), false, nullptr, ETeleportType::TeleportPhysics);

	// en mouvement (fuite, frappe), chaque machine suit le trajet image par image
	const bool bBouge = Etat == EHotPointEtatEmploye::Fuite || Etat == EHotPointEtatEmploye::Frappe || EclairRestantS > 0.f
		|| Etat == EHotPointEtatEmploye::Riposte || Etat == EHotPointEtatEmploye::MainsLevees || (Etat == EHotPointEtatEmploye::AuPoste && RondeS > 0.f);
	SetActorTickEnabled(bBouge);
	JouerGeste(NomGeste());
}

FVector AHotPointEmploye::PositionVoulue(float& LacetOut) const
{
	const FVector Base = Poste.GetLocation() + FVector(0.f, 0.f, DemiHauteurCm);
	LacetOut = Poste.Rotator().Yaw;
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	const float Ecoule = static_cast<float>(FMath::Max(0.0, Maintenant - DebutEtatS));
	const AActor* Vise = Cible;

	auto FaceA = [&LacetOut](const FVector& De, const FVector& Vers)
	{
		const FVector Dir = (Vers - De).GetSafeNormal2D();
		if (!Dir.IsNearlyZero())
		{
			LacetOut = Dir.Rotation().Yaw;
		}
	};

	switch (Etat)
	{
	case EHotPointEtatEmploye::Absent:
		return Sortie.GetLocation() + FVector(0.f, 0.f, DemiHauteurCm);
	case EHotPointEtatEmploye::Mort:
		LacetOut = GetActorRotation().Yaw;
		return FVector(LieuMort);
	case EHotPointEtatEmploye::Fuite:
	{
		const FVector Fin = Sortie.GetLocation() + FVector(0.f, 0.f, DemiHauteurCm);
		const float Alpha = FMath::Clamp(Ecoule / FuiteS, 0.f, 1.f);
		FaceA(Base, Fin);
		return FMath::Lerp(Base, Fin, Alpha);
	}
	case EHotPointEtatEmploye::Frappe:
	{
		const FVector Avance(AvanceFrappe);
		const auto* L = UHotPointAnnonceAttaque::Regle(TEXT("MELEE"));
		if (!L) return Base;
		const float AgeMs = Ecoule * 1000.f;
		const float Alpha = AgeMs < L->PreparationMs ? FMath::Max(0.f, AgeMs / L->PreparationMs)
			: 1.f - FMath::Clamp((AgeMs - L->PreparationMs - L->FrappeMs) / L->ReposMs, 0.f, 1.f);
		FaceA(Base, Base + Avance);
		return Base + Avance * Alpha;
	}
	default:
		// au poste : il regarde sa cible s'il en a une (menace, braquage, riposte)
		if (Vise && (Etat == EHotPointEtatEmploye::MainsLevees || Etat == EHotPointEtatEmploye::Riposte || Etat == EHotPointEtatEmploye::Remplit))
		{
			FaceA(Base, Vise->GetActorLocation());
		}
		else if (Etat == EHotPointEtatEmploye::AuPoste)
		{
			LacetOut += LacetRonde(Maintenant, RondeS);
		}
		return Base;
	}
}

void AHotPointEmploye::JouerGeste(FName Nom)
{
	if (GetNetMode() == NM_DedicatedServer || Nom == GesteJoue || !GetMesh()->GetSkeletalMeshAsset())
	{
		return;
	}
	FHotPointLigneGesteEmploye Ligne;
	if (!HotPointVilleTables::TrouverGeste(Nom, Ligne))
	{
		// repli : le geste commun de l'état (DEFAUT_MORT, DEFAUT_FUITE…)
		const FName Commun(*FString::Printf(TEXT("DEFAUT_%s"), NomEtat(Etat)));
		if (!HotPointVilleTables::TrouverGeste(Commun, Ligne))
		{
			return;
		}
	}
	GesteJoue = Nom;
	const TArray<FString> Gestes = HotPointVilleTables::Liste(Ligne.animations);
	if (Gestes.IsEmpty())
	{
		return;
	}
	UWorld* Monde = GetWorld();
	if (Monde)
	{
		Monde->GetTimerManager().ClearAllTimersForObject(this);
	}
	UAnimSequence* Premier = HotPointVille::Geste(Gestes[0]);
	if (!Premier)
	{
		return;
	}
	const bool bSuite = Gestes.Num() > 1;
	GetMesh()->PlayAnimation(Premier, !bSuite && Ligne.boucle != 0);
	GetMesh()->SetPlayRate(FMath::Max(0.1f, Ligne.vitesse));
	if (bSuite && Monde)
	{
		// le début, puis la boucle (SkeletalMeshComponent.h l.1258)
		TWeakObjectPtr<AHotPointEmploye> Moi(this);
		const FString Boucle = Gestes.Last();
		const bool bBoucle = Ligne.boucle != 0;
		const float Vitesse = FMath::Max(0.1f, Ligne.vitesse);
		FTimerHandle Poignee;
		Monde->GetTimerManager().SetTimer(Poignee, FTimerDelegate::CreateLambda([Moi, Boucle, bBoucle, Vitesse]()
		{
			if (AHotPointEmploye* Employe = Moi.Get())
			{
				if (UAnimSequence* Suite = HotPointVille::Geste(Boucle))
				{
					Employe->GetMesh()->PlayAnimation(Suite, bBoucle);
					Employe->GetMesh()->SetPlayRate(Vitesse);
				}
			}
		}), FMath::Max(0.05f, Premier->GetPlayLength() / Vitesse), false);
	}
}

void AHotPointEmploye::Tick(float DeltaS)
{
	Super::Tick(DeltaS);
	float Lacet = 0.f;
	const FVector Position = PositionVoulue(Lacet);
	SetActorLocationAndRotation(Position, FRotator(0.f, Lacet, 0.f), false, nullptr, ETeleportType::TeleportPhysics);

	if (Eclair)
	{
		EclairRestantS = FMath::Max(0.f, EclairRestantS - DeltaS);
		Eclair->SetIntensity(EclairRestantS > 0.f ? 6000.f : 0.f);
	}

	if (!HasAuthority())
	{
		return;
	}
	const float Ecoule = static_cast<float>(HotPointVille::TempsServeur(GetWorld()) - DebutEtatS);
	if (Etat == EHotPointEtatEmploye::Fuite && Ecoule >= FuiteS)
	{
		// arrivé dehors : il n'est plus là (le rôle décide de son retour)
		ServeurChangerEtat(EHotPointEtatEmploye::Absent);
	}
	else if (Etat == EHotPointEtatEmploye::Frappe && Ecoule >= FinFrappeEmploye())
	{
		ServeurChangerEtat(EHotPointEtatEmploye::AuPoste);
	}
}

// ---- Voir, tirer, frapper ----

FVector AHotPointEmploye::Oeil() const
{
	const FVector Pieds = GetActorLocation() - FVector(0.f, 0.f, DemiHauteurCm);
	return Pieds + FVector(0.f, 0.f, Etat == EHotPointEtatEmploye::Cache || Etat == EHotPointEtatEmploye::Couche ? 70.f : HauteurYeuxCm);
}

FVector AHotPointEmploye::DirectionRegard() const
{
	return GetActorRotation().Vector();
}

bool AHotPointEmploye::Voit(const FVector& Point, float ConeDeg, float PorteeM, const AActor* Ignore) const
{
	if (!EstPresent())
	{
		return false;
	}
	const FVector De = Oeil();
	if (FVector::Dist(De, Point) > PorteeM * 100.f)
	{
		return false;
	}
	if (HotPointVille::AngleVers(De, DirectionRegard(), Point) > ConeDeg * 0.5f)
	{
		return false;
	}
	return HotPointVille::LigneDeVue(GetWorld(), De, Point, { this, Ignore });
}

bool AHotPointEmploye::ServeurTirer(AActor* InCible, float PrecisionPct, float Degats)
{
	if (!HasAuthority() || !IsValid(InCible) || InCible != Cible || Etat != EHotPointEtatEmploye::Riposte
		|| UHotPointAnnonceAttaque::Phase(this) != EHotPointPhaseAttaque::Libre) return false;
	if (!bOuvertureTir) return TirApresAnnonce(InCible, PrecisionPct, Degats);
	UHotPointAnnonceAttaque::Preparer(this, TEXT("TIR_IA"),
		[Agent = MakeWeakObjectPtr(this), Vise = MakeWeakObjectPtr(InCible), PrecisionPct, Degats]()
		{
			if (!Agent.IsValid() || !Vise.IsValid() || Agent->Cible != Vise.Get() || Agent->Etat != EHotPointEtatEmploye::Riposte
				|| !Agent->Voit(Vise->GetActorLocation() + FVector(0.f, 0.f, 40.f), 160.f, 40.f, Vise.Get())) return;
			const APawn* P = Cast<APawn>(Vise.Get());
			if (P && !HotPointVille::EstPolicier(P) && !HotPointActeur::Neutralise(P) && Agent->TirApresAnnonce(Vise.Get(), PrecisionPct, Degats))
				Agent->bOuvertureTir = false;
		});
	return false;
}

bool AHotPointEmploye::TirApresAnnonce(AActor* InCible, float PrecisionPct, float Degats)
{
	if (!HasAuthority() || !InCible || !EstPresent())
	{
		return false;
	}
	const FVector Debut = Oeil() - FVector(0.f, 0.f, 25.f) + GetActorRotation().Vector() * 40.f;
	const FVector Vise = InCible->GetActorLocation() + FVector(0.f, 0.f, 30.f);

	// A7 : il ne tire pas si un autre que sa cible est sur la ligne (personnage dont la capsule croise la ligne avant elle)
	const float DistanceCible = FVector::Dist(Debut, Vise);
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		const ACharacter* Autre = *It;
		if (Autre == this || Autre == InCible || Autre->IsHidden() || !Autre->GetCapsuleComponent())
		{
			continue;
		}
		const FVector Point = FMath::ClosestPointOnSegment(Autre->GetActorLocation(), Debut, Vise);
		if (FVector::Dist(Point, Debut) < DistanceCible - 20.f && FVector::Dist2D(Point, Autre->GetActorLocation()) < Autre->GetCapsuleComponent()->GetScaledCapsuleRadius() + 15.f
			&& FMath::Abs(Point.Z - Autre->GetActorLocation().Z) < Autre->GetCapsuleComponent()->GetScaledCapsuleHalfHeight())
		{
			return false;
		}
	}
	// et rien de solide entre eux
	if (!HotPointVille::LigneDeVue(GetWorld(), Debut, Vise, { this, InCible }))
	{
		return false;
	}
	const bool bTouche = Hasard.FRand() * 100.f < PrecisionPct;
	FVector Fin = Vise;
	if (bTouche)
	{
		if (UHotPointSante* SanteCible = InCible->FindComponentByClass<UHotPointSante>())
		{
			SanteCible->RecevoirDegats(Degats, this);
		}
	}
	else
	{
		// la balle passe à côté (0,5 à 1,2 m)
		const FVector Cote = FVector::CrossProduct((Vise - Debut).GetSafeNormal(), FVector::UpVector).GetSafeNormal();
		Fin = Vise + Cote * (Hasard.FRandRange(50.f, 120.f) * (Hasard.FRand() < 0.5f ? -1.f : 1.f)) + FVector(0.f, 0.f, Hasard.FRandRange(-40.f, 60.f));
	}
	MulticastTir(Debut, Fin, bTouche);
	UE_LOG(LogHotPointVille, Log, TEXT("%s tire sur %s : %s"), *GetName(), *InCible->GetName(), bTouche ? TEXT("touché") : TEXT("raté"));
	return true;
}

void AHotPointEmploye::MulticastTir_Implementation(FVector_NetQuantize Debut, FVector_NetQuantize Fin, bool bTouche)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// l'éclair du coup de feu (sans ombre) ; le son du pistolet viendra de la session armes (S8)
	if (!Eclair)
	{
		Eclair = NewObject<UPointLightComponent>(this, TEXT("EclairTir"));
		Eclair->SetupAttachment(GetRootComponent());
		Eclair->SetLightColor(FLinearColor(1.f, 0.75f, 0.4f));
		Eclair->SetAttenuationRadius(600.f);
		Eclair->SetCastShadows(false);
		Eclair->RegisterComponent();
	}
	Eclair->SetWorldLocation(Debut);
	EclairRestantS = 0.06f;
	SetActorTickEnabled(true);
}

bool AHotPointEmploye::ServeurFrapper(AActor* InCible, float Degats, float PorteeM)
{
	if (!HasAuthority() || !InCible || !EstVivant())
	{
		return false;
	}
	if (FVector::Dist(GetActorLocation(), InCible->GetActorLocation()) > PorteeM * 100.f
		|| !HotPointVille::LigneDeVue(GetWorld(), Oeil(), InCible->GetActorLocation(), { this, InCible }))
	{
		return false;
	}
	if (UHotPointSante* SanteCible = InCible->FindComponentByClass<UHotPointSante>())
	{
		SanteCible->RecevoirDegats(Degats, this);
	}
	// le coup coupe l'action du bandit (barre E) : c'est le personnage qui la coupe (accord de la fouille, commit 9558bff6)
	if (APawn* Perso = HotPointActeur::Joueur(InCible))
	{
		HotPointActeur::CouperMaintien(Perso);
	}
	return true;
}

void AHotPointEmploye::ServeurRetirerCorps()
{
	if (!HasAuthority() || Etat != EHotPointEtatEmploye::Mort)
	{
		return;
	}
	ServeurChangerEtat(EHotPointEtatEmploye::Absent);
}

// ---- Ce qui lui arrive (serveur) ----

void AHotPointEmploye::SurCrime(const FHotPointCrime& Crime)
{
	if (Crime.Victime != this || !EstVivant() || (Sante && Sante->EstATerre()))
	{
		return;
	}
	if (Crime.Type == EHotPointTypeCrime::Tir || Crime.Type == EHotPointTypeCrime::Coup)
	{
		if (IHotPointRoleEmploye* R = Role())
		{
			R->EmployeTouche(this, Crime.Auteur);
		}
	}
}

void AHotPointEmploye::SurMisATerre(AActor* Victime, AActor* Auteur)
{
	if (Victime != this || !EstVivant())
	{
		return;
	}
	// pas d'état « à terre » pour un PNJ : il meurt, et ne reçoit plus rien (règle commune des civils)
	if (Sante)
	{
		Sante->ServeurDefinirIntouchable(true);
	}
	ServeurChangerEtat(EHotPointEtatEmploye::Mort);
	if (IHotPointRoleEmploye* R = Role())
	{
		R->EmployeMort(this, Auteur);
	}
}

// ---- La touche E : son rôle répond ----

FHotPointInfoInteraction AHotPointEmploye::DonnerInfoInteraction(const APawn* Acteur) const
{
	const IHotPointRoleEmploye* R = Role();
	return R ? R->InfoSurEmploye(this, Acteur) : FHotPointInfoInteraction();
}

void AHotPointEmploye::Interagir(APawn* Acteur)
{
	if (IHotPointRoleEmploye* R = Role())
	{
		R->InteragirEmploye(this, Acteur);
	}
}

void AHotPointEmploye::DebutMaintien(APawn* Acteur)
{
	if (IHotPointRoleEmploye* R = Role())
	{
		R->DebutMaintienEmploye(this, Acteur);
	}
}

void AHotPointEmploye::FinMaintien(APawn* Acteur, bool bTermine)
{
	if (IHotPointRoleEmploye* R = Role())
	{
		R->FinMaintienEmploye(this, Acteur, bTermine);
	}
}
