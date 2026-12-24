// Un civil : voir HotPointCivil.h

#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointCivilGestes.h"
#include "PNJ/HotPointCivilIA.h"
#include "PNJ/HotPointFoule.h"
#include "PNJ/HotPointPnjTables.h"
#include "Animation/AnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Crime/HotPointIndices.h"
#include "Engine/DamageEvents.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameStateBase.h"
#include "HotPoint.h"
#include "Net/UnrealNetwork.h"
#include "Player/HotPointPersonnage.h"
#include "Prison/HotPointBlessure.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacAMain.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Distributeurs/HotPointDistributeurs.h"
#include "UObject/ConstructorHelpers.h"

const FName AHotPointCivil::Etiquette(TEXT("HotPoint.Civil"));

namespace
{
	/** Capsule des civils : celle des joueurs (Data/HotPointLigneJoueur.h, 34 et 90 cm) */
	constexpr float CivRayonCm = 34.f;
	constexpr float CivDemiHauteurCm = 90.f;
}

AHotPointCivil::AHotPointCivil(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);
	Tags.Add(Etiquette);

	AIControllerClass = AHotPointCivilIA::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	GetCapsuleComponent()->InitCapsuleSize(CivRayonCm, CivDemiHauteurCm);
	// GAME_DESIGN §6 : un civil ne bloque jamais une voiture ; la voiture le traverse et la foule juge le choc (UHotPointFoule)
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Manny(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> Animation(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	USkeletalMeshComponent* Corps = GetMesh();
	Corps->SetSkeletalMesh(Manny.Object);
	Corps->SetAnimInstanceClass(Animation.Class);
	Corps->SetRelativeRotation(FRotator(0.0, -90.0, 0.0));
	Corps->SetRelativeLocation(FVector(0.0, 0.0, -CivDemiHauteurCm));
	// Coût de l'animation d'une foule (méthode éprouvée d'Epic) : pas de pose calculée hors de la vue (ni sur un serveur dédié,
	// qui ne dessine rien : Engine/Classes/Components/SkinnedMeshComponent.h l.99-130, OnlyTickPoseWhenRendered), et cadence
	// d'animation réduite au loin (Update Rate Optimizations, bEnableUpdateRateOptimizations).
	Corps->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Corps->bEnableUpdateRateOptimizations = true;

	UCharacterMovementComponent* Mouvement = GetCharacterMovement();
	Mouvement->bOrientRotationToMovement = true;
	Mouvement->RotationRate = FRotator(0.0, 300.0, 0.0);
	Mouvement->MaxWalkSpeed = 130.f;
	Mouvement->MaxAcceleration = 600.f;
	Mouvement->BrakingDecelerationWalking = 600.f;
	// Évitement entre piétons et joueurs (RVO de CharacterMovement : pas de recherche de chemin en plus)
	Mouvement->bUseRVOAvoidance = true;
	Mouvement->AvoidanceConsiderationRadius = 300.f;
	Mouvement->AvoidanceWeight = 0.5f;
	Mouvement->NavAgentProps.AgentRadius = CivRayonCm;
	Mouvement->NavAgentProps.AgentHeight = CivDemiHauteurCm * 2.f;

	Blessure = CreateDefaultSubobject<UHotPointBlessure>(TEXT("Blessure"));
	Gestes = CreateDefaultSubobject<UHotPointCivilGestes>(TEXT("Gestes"));
}

double AHotPointCivil::HeureServeur() const
{
	const UWorld* Monde = GetWorld();
	const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
	return Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
}

USkeletalMesh* AHotPointCivil::MaillageDuType(FName Type)
{
	FHotPointLigneCivilPnj Ligne;
	if (!HotPointPnjTables::Civil(Type, Ligne) || Ligne.maillage.IsEmpty())
	{
		return nullptr;
	}
	const FString Chemin = HotPointPnjTables::CheminComplet(Ligne.maillage);
	// préchargé par la foule (UHotPointFoule) : trouvé en mémoire, sans chargement pendant la partie
	USkeletalMesh* Maillage = FindObject<USkeletalMesh>(nullptr, *Chemin);
	return Maillage ? Maillage : LoadObject<USkeletalMesh>(nullptr, *Chemin, nullptr, LOAD_NoWarn);
}

void AHotPointCivil::BeginPlay()
{
	Super::BeginPlay();
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	if (HasAuthority())
	{
		// un civil ne change pas souvent de cap : 6 envois par seconde au plus, rien au-delà de 150 m (Foule.csv, réseau)
		SetNetUpdateFrequency(FMath::Max(1.f, F.frequence_reseau_hz));
		SetMinNetUpdateFrequency(2.f);
		SetNetCullDistanceSquared(FMath::Square(F.distance_reseau_m * 100.f));
	}
	AppliquerApparence();
	if (USkeletalMeshComponent* Corps = GetMesh())
	{
		if (UAnimInstance* Instance = Corps->GetAnimInstance())
		{
			// les gestes qui avancent sont joués sur place : la capsule est déplacée par le serveur (comme HotPointBlessure)
			Instance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
		}
	}
	if (HasAuthority() && RoleCivil == EHotPointRoleCivil::Passant)
	{
		FHotPointLigneCivilPnj Ligne;
		if (HotPointPnjTables::Civil(TypeCivil, Ligne) && Ligne.objets_portes.Contains(TEXT("sac_a_main")))
		{
			// le sac à main volable des civils (S6, Sac/HotPointSacAMain.h) ; il peut contenir son téléphone
			SacAMain = AHotPointSacAMain::Equiper(this, GetMesh());
		}
	}
}

void AHotPointCivil::ServeurInitialiser(FName Type, EHotPointRoleCivil NouveauRole, int32 GraineTirage, FName NouveauLieu)
{
	if (!HasAuthority())
	{
		return;
	}
	Tirage.Initialize(GraineTirage);
	TypeCivil = Type;
	RoleCivil = NouveauRole;
	Lieu = NouveauLieu;
	GraineCorps = static_cast<uint8>(Tirage.RandRange(0, 255));

	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	FHotPointLigneCivilPnj Ligne;
	const bool bLigne = HotPointPnjTables::Civil(Type, Ligne);
	if (!bLigne)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Civil : type %s absent de Data/PNJ/Civils.csv"), *Type.ToString());
	}
	const float Ecart = FMath::Clamp(F.ecart_vitesse, 0.f, 0.5f);
	VitesseMarche = (bLigne ? HotPointPnjTables::VitesseMarche(Ligne) : F.marche_adulte_cms) * Tirage.FRandRange(1.f - Ecart, 1.f + Ecart);
	VitesseFuite = (bLigne ? HotPointPnjTables::VitesseFuite(Ligne) : F.fuite_adulte_cms) * Tirage.FRandRange(1.f - Ecart, 1.f + Ecart);
	GroupeMarche = bLigne && HotPointPnjTables::Groupe(Ligne.marche) ? Ligne.marche : FName(TEXT("MARCHE_DETENDUE"));
	GroupeFuite = bLigne && HotPointPnjTables::Groupe(Ligne.fuite) ? Ligne.fuite : FName(TEXT("FUITE_PANIQUE"));
	Vie = FMath::Max(1.f, F.vie);
	// ce qu'il porte (Civils.csv, objets_portes) : téléphone pour appeler, portefeuille à donner sous la menace
	TArray<FString> Objets;
	Ligne.objets_portes.ParseIntoArray(Objets, TEXT("|"), true);
	bTelephone = bLigne && Objets.ContainsByPredicate([](const FString& O) { return O.TrimStartAndEnd().Equals(TEXT("telephone"), ESearchCase::IgnoreCase); });
	bPortefeuille = bLigne && Objets.ContainsByPredicate([](const FString& O) { return O.TrimStartAndEnd().Equals(TEXT("portefeuille"), ESearchCase::IgnoreCase); });
	GetCharacterMovement()->MaxWalkSpeed = VitesseMarche;
	AppliquerApparence();
	ForceNetUpdate();
}

void AHotPointCivil::ServeurDefinirRole(EHotPointRoleCivil NouveauRole)
{
	if (HasAuthority() && RoleCivil != NouveauRole)
	{
		RoleCivil = NouveauRole;
		ForceNetUpdate();
	}
}

void AHotPointCivil::ServeurDefinirGeste(EHotPointEtatCivil Etat, FName Groupe, bool bFin, int32 GraineImposee)
{
	if (!HasAuthority() || (EstMort() && Etat != EHotPointEtatCivil::Mort))
	{
		return;
	}
	Geste.Etat = Etat;
	Geste.Groupe = Groupe;
	Geste.bFin = bFin;
	Geste.DebutS = HeureServeur();
	Geste.Graine = GraineImposee >= 0 ? static_cast<uint8>(GraineImposee & 0xff) : static_cast<uint8>(Tirage.RandRange(0, 255));
	ForceNetUpdate();
}

void AHotPointCivil::ServeurDefinirVitesse(float VitesseCms)
{
	if (HasAuthority())
	{
		GetCharacterMovement()->MaxWalkSpeed = FMath::Max(0.f, VitesseCms);
	}
}

void AHotPointCivil::OnRep_TypeCivil()
{
	AppliquerApparence();
}

void AHotPointCivil::AppliquerApparence()
{
	if (TypeCivil.IsNone() || TypeApplique == TypeCivil)
	{
		return;
	}
	if (USkeletalMesh* Maillage = MaillageDuType(TypeCivil))
	{
		// même squelette (SK_Mannequin) : ABP_Unarmed et les gestes continuent tels quels
		GetMesh()->SetSkeletalMeshAsset(Maillage);
		TypeApplique = TypeCivil;
	}
}

float AHotPointCivil::TakeDamage(float Degats, const FDamageEvent& Evenement, AController* Instigateur, AActor* Causeur)
{
	// Le serveur décide : les armes qui ne trouvent pas de santé de joueur (UHotPointSante) appliquent des dégâts d'Unreal
	// (UGameplayStatics::ApplyPointDamage ou TakeDamage) : le civil les reçoit ici (fiche, accord avec S8 armes-tir).
	if (!HasAuthority() || EstMort() || Degats <= 0.f)
	{
		return 0.f;
	}
	Super::TakeDamage(Degats, Evenement, Instigateur, Causeur);
	AActor* Auteur = Instigateur && Instigateur->GetPawn() ? static_cast<AActor*>(Instigateur->GetPawn()) : Causeur;
	Vie -= Degats;
	if (Vie <= 0.f)
	{
		ServeurMourir(Auteur);
	}
	else if (AHotPointCivilIA* IA = Cast<AHotPointCivilIA>(GetController()))
	{
		IA->SurTouche(Auteur, Degats, Evenement.IsOfType(FPointDamageEvent::ClassID));
	}
	return Degats;
}

void AHotPointCivil::ServeurMourir(AActor* Auteur)
{
	if (!HasAuthority() || EstMort())
	{
		return;
	}
	Vie = 0.f;
	if (AHotPointCivilIA* IA = Cast<AHotPointCivilIA>(GetController()))
	{
		IA->SurMort();
	}
	ServeurDefinirGeste(EHotPointEtatCivil::Mort);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	if (Blessure)
	{
		Blessure->ServeurMourir();
	}
	// la scène de crime (S4) : drap, housse, emporté ; rôle de la victime pour la piste
	const TCHAR* RoleVictime = RoleCivil == EHotPointRoleCivil::Commerce ? TEXT("commercant") : (RoleCivil == EHotPointRoleCivil::Garde ? TEXT("garde") : TEXT("civil"));
	if (UHotPointIndices* Indices = UHotPointIndices::Get(this))
	{
		Indices->SignalerMort(this, Auteur, GetActorLocation(), GetActorRotation().Yaw, RoleVictime);
	}
	// la chaleur et la piste (Data/ChaleurActes.csv, CIVIL_TUE : 10, violence) ; même déclaration que le vigile de la banque (S13)
	if (Cast<APawn>(Auteur))
	{
		HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Auteur, this, GetActorLocation(), TEXT("CIVIL_TUE"));
	}
	if (UHotPointFoule* Foule = UHotPointFoule::Get(this))
	{
		Foule->SurCivilMort(this, Auteur);
	}
}

void AHotPointCivil::RecevoirBalle(float PartDeViePct, AActor* Tireur, const FHitResult& Impact)
{
	// les dégâts des armes (sur 100) : la même vie que les coups (Foule.csv, vie)
	const APawn* PionTireur = Cast<APawn>(Tireur);
	const FVector Direction = Tireur ? (GetActorLocation() - Tireur->GetActorLocation()).GetSafeNormal() : FVector::ForwardVector;
	TakeDamage(PartDeViePct, FPointDamageEvent(PartDeViePct, Impact, Direction, nullptr), PionTireur ? PionTireur->GetController() : nullptr, Tireur);
}

bool AHotPointCivil::PeutAppeler() const
{
	// le sien, ou celui de son sac à main encore porté ; arraché, il n'en a plus
	return !bTelephoneVole && (bTelephone || PorteSacAMain() && SacAMain->ATelephone());
}

bool AHotPointCivil::PorteSacAMain() const
{
	return SacAMain && SacAMain->GetPorteur() == this;
}

void AHotPointCivil::ServeurArracherTelephone(AActor* Voleur)
{
	if (!HasAuthority() || EstMort() || !PeutAppeler())
	{
		return;
	}
	// le téléphone qu'il tient à l'oreille (le sien, ou celui sorti de son sac à main) part dans le sac du bandit
	bTelephoneVole = true;
	if (UHotPointSac* Sac = UHotPointSac::De(Voleur))
	{
		Sac->RecevoirObjet(TEXT("TELEPHONE"));
	}
	// un vol à l'arraché : remarqué (il fuit), chaleur VOL_CIVIL_ARRACHE ; l'appel en cours est coupé (T04b, Q2 A)
	HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Voleur, this, GetActorLocation(), TEXT("VOL_CIVIL_ARRACHE"));
}

bool AHotPointCivil::ServeurDonnerPortefeuille(AActor* Bandit)
{
	if (!HasAuthority() || !APortefeuille() || !Bandit)
	{
		return false;
	}
	bPortefeuilleDonne = true;
	if (UHotPointSac* Sac = UHotPointSac::De(Bandit))
	{
		// le portefeuille s'ouvre dans le sac : son argent, et une carte 4 fois sur 10 (Data/SacObjets.csv, S6) ;
		// il vient de retirer à un distributeur : sa carte y est à coup sûr (T06d D10)
		Sac->RecevoirObjet(TEXT("PORTEFEUILLE"));
		if (VientDeRetirer())
		{
			Sac->RecevoirObjet(TEXT("CARTE_BANCAIRE"));
		}
	}
	// et il dit son code (T06d D8 : « se le faire dire »)
	if (UHotPointDistributeurs* Distributeurs = UHotPointDistributeurs::Get(this))
	{
		Distributeurs->ServeurApprendreCode(Bandit);
	}
	return true;
}

void AHotPointCivil::ServeurNoterRetrait()
{
	RetraitS = HeureServeur();
}

bool AHotPointCivil::VientDeRetirer() const
{
	return RetraitS >= 0.0 && HeureServeur() - RetraitS < HotPointPnjTables::Foule().distributeur_apres_s;
}

FHotPointInfoInteraction AHotPointCivil::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	// pendant son appel à la police, un bandit peut lui arracher le téléphone (T04b, Q2 A : l'appel s'arrête)
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
	if (!EstMort() && GetEtat() == EHotPointEtatCivil::Appel && Etat && Etat->GetEquipe() == EHotPointEquipe::Bandit)
	{
		Info.bDisponible = true;
		Info.Message = NSLOCTEXT("HotPoint", "ArracherTelephone", "E — Arracher le téléphone");
		Info.DureeMaintienS = 1.f;
	}
	return Info;
}

void AHotPointCivil::Interagir(APawn* Acteur)
{
	if (HasAuthority() && DonnerInfoInteraction(Acteur).bDisponible)
	{
		ServeurArracherTelephone(Acteur);
	}
}

void AHotPointCivil::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointCivil, TypeCivil);
	DOREPLIFETIME(AHotPointCivil, RoleCivil);
	DOREPLIFETIME(AHotPointCivil, GroupeMarche);
	DOREPLIFETIME(AHotPointCivil, GroupeFuite);
	DOREPLIFETIME(AHotPointCivil, GraineCorps);
	DOREPLIFETIME(AHotPointCivil, Geste);
	DOREPLIFETIME(AHotPointCivil, Lieu);
}
