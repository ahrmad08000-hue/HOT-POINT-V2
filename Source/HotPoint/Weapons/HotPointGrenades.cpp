// Les grenades, décidées par le serveur : voir HotPointGrenades.h

#include "Weapons/HotPointGrenades.h"
#include "Mecaniques/HotPointAnnonce.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "Weapons/HotPointSante.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTablesJeu.h"
#include "HotPoint.h"
#include "AIController.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

// ============================================================================================================ données

FHotPointTableCsv& HotPointGrenadesDonnees::Table()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Armes/Donnees/DT_Grenades.DT_Grenades"), TEXT("Data/Grenades.csv"), &FHotPointLigneGrenade::StaticStruct);
	return Instance;
}

UScriptStruct* HotPointGrenadesDonnees::Structure()
{
	return FHotPointLigneGrenade::StaticStruct();
}

bool HotPointGrenadesDonnees::Trouver(FName Sorte, FHotPointLigneGrenade& LigneOut)
{
	return !Sorte.IsNone() && Table().TrouverLigne(Sorte, &LigneOut);
}

namespace
{
	/** Le temps du serveur, vu d'ici (client : celui que l'état de jeu réplique) */
	double TempsServeur(const UWorld* Monde)
	{
		if (!Monde)
		{
			return 0.0;
		}
		const AGameStateBase* Etat = Monde->GetGameState();
		return (Monde->GetNetMode() == NM_Client && Etat) ? Etat->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
	}

	/** Un son de grenade entendu jusqu'à 80 m, sans réverbération (même règle que les tirs : note du créateur du 12/11) */
	void JouerSon(UWorld* Monde, const FString& Chemins, const FVector& Lieu)
	{
		const FString Chemin = HotPointArmesDonnees::UnChemin(Chemins, FMath::Rand());
		USoundBase* Son = Chemin.IsEmpty() ? nullptr : LoadObject<USoundBase>(nullptr, *Chemin, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Monde || !Son)
		{
			return;
		}
		USoundAttenuation* Attenuation = NewObject<USoundAttenuation>(GetTransientPackage());
		Attenuation->Attenuation.bAttenuate = true;
		Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
		Attenuation->Attenuation.AttenuationShapeExtents = FVector(400.f);
		Attenuation->Attenuation.FalloffDistance = 8000.f;
		Attenuation->Attenuation.bEnableReverbSend = false;
		UGameplayStatics::PlaySoundAtLocation(Monde, Son, Lieu, FRotator::ZeroRotator, 0.8f, 1.f, 0.f, Attenuation);
	}

	/** Un joueur (contrôleur de joueur), pas un personnage d'IA : l'IA posée a parfois un état de joueur (équipe), IsPlayerControlled ne suffit pas */
	bool EstUnJoueur(const APawn* Pion)
	{
		return Pion && Cast<APlayerController>(Pion->GetController()) != nullptr;
	}

	UNiagaraSystem* ChargerEffet(const FString& Chemin)
	{
		return Chemin.IsEmpty() ? nullptr : LoadObject<UNiagaraSystem>(nullptr, *Chemin, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
}

// ============================================================================================================ le porteur

UHotPointGrenades::UHotPointGrenades()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

UHotPointGrenades* UHotPointGrenades::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointGrenades>() : nullptr;
}

void UHotPointGrenades::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UHotPointGrenades, Stock, COND_OwnerOnly);
	DOREPLIFETIME(UHotPointGrenades, EtourdiFinS);
	DOREPLIFETIME(UHotPointGrenades, LenteurEtourdi);
}

int32 UHotPointGrenades::GetStock(FName Sorte) const
{
	for (const FHotPointStockGrenade& S : Stock)
	{
		if (S.Sorte == Sorte)
		{
			return S.Nombre;
		}
	}
	return 0;
}

int32 UHotPointGrenades::ServeurDonner(FName Sorte, int32 Nombre)
{
	FHotPointLigneGrenade L;
	const APawn* Pion = Cast<APawn>(GetOwner());
	if (!GetOwner() || !GetOwner()->HasAuthority() || !HotPointGrenadesDonnees::Trouver(Sorte, L) || (EstUnJoueur(Pion) && L.joueurs == 0))
	{
		return GetStock(Sorte);
	}
	FHotPointStockGrenade* Ligne = Stock.FindByPredicate([Sorte](const FHotPointStockGrenade& S) { return S.Sorte == Sorte; });
	if (!Ligne)
	{
		FHotPointStockGrenade Nouvelle;
		Nouvelle.Sorte = Sorte;
		Ligne = &Stock.Add_GetRef(Nouvelle);
	}
	Ligne->Nombre = static_cast<uint8>(FMath::Clamp(static_cast<int32>(Ligne->Nombre) + Nombre, 0, FMath::Clamp(L.porteur_max, 0, 255)));
	return Ligne->Nombre;
}

AHotPointGrenade* UHotPointGrenades::ServeurLancer(FName Sorte, const FVector& Oeil, const FVector& Direction)
{
	AActor* Lanceur = GetOwner();
	UWorld* Monde = GetWorld();
	FHotPointLigneGrenade L;
	const auto Refuser = [this](const TCHAR* Raison) -> AHotPointGrenade*
	{
		++NbRefus;
		UE_LOG(LogHotPoint, Verbose, TEXT("Grenades de '%s' : lancer refusé (%s)"), *GetNameSafe(GetOwner()), Raison);
		return nullptr;
	};
	if (!Lanceur || !Monde || !Lanceur->HasAuthority() || !HotPointGrenadesDonnees::Trouver(Sorte, L))
	{
		return Refuser(TEXT("sorte inconnue ou pas le serveur"));
	}
	const APawn* Pion = Cast<APawn>(Lanceur);
	if (EstUnJoueur(Pion) && L.joueurs == 0)
	{
		return Refuser(TEXT("sorte réservée à l'IA"));
	}
	const UHotPointArmes* Armes = UHotPointArmes::De(Lanceur);
	if (EstEtourdi() || (Armes && !Armes->PeutAgir()))
	{
		return Refuser(TEXT("à terre, étourdi ou menotté"));
	}
	if (Monde->GetTimeSeconds() - DernierLancerS < L.cadence_s)
	{
		return Refuser(TEXT("trop tôt"));
	}
	FHotPointStockGrenade* Ligne = Stock.FindByPredicate([Sorte](const FHotPointStockGrenade& S) { return S.Sorte == Sorte; });
	if (!Ligne || Ligne->Nombre == 0)
	{
		return Refuser(TEXT("plus de grenade de cette sorte"));
	}
	// l'œil annoncé : borné près des yeux du serveur (même borne que les tirs, Tir.csv) ; la direction : celle du joueur
	FHotPointLigneTir Tir;
	const float Tolerance = HotPointTablesJeu::TrouverTir(Tir) ? Tir.oeil_tolerance_cm : 300.f;
	FVector OeilServeur;
	FRotator Regard;
	Lanceur->GetActorEyesViewPoint(OeilServeur, Regard);
	const FVector Depart = FVector::Dist(Oeil, OeilServeur) <= Tolerance ? Oeil : OeilServeur;
	const FVector Dir = Direction.GetSafeNormal().IsNearlyZero() ? Regard.Vector() : Direction.GetSafeNormal();

	// devant les yeux, hors de la capsule du lanceur
	const FVector Lieu = Depart + Dir * 60.f;
	AHotPointGrenade* Grenade = Monde->SpawnActorDeferred<AHotPointGrenade>(AHotPointGrenade::StaticClass(), FTransform(Dir.Rotation(), Lieu), Lanceur,
		const_cast<APawn*>(Pion), ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Grenade)
	{
		return Refuser(TEXT("création impossible"));
	}
	Grenade->Preparer(Sorte, Lanceur, Dir * L.vitesse_cms + Lanceur->GetVelocity() * 0.5f);
	Grenade->FinishSpawning(FTransform(Dir.Rotation(), Lieu));
	--Ligne->Nombre;
	DernierLancerS = Monde->GetTimeSeconds();
	++NbLancers;
	return Grenade;
}

void UHotPointGrenades::Lancer(FName Sorte)
{
	const APawn* Pion = Cast<APawn>(GetOwner());
	const APlayerController* PC = Pion ? Cast<APlayerController>(Pion->GetController()) : nullptr;
	FVector Oeil;
	FRotator Regard;
	if (PC)
	{
		PC->GetPlayerViewPoint(Oeil, Regard);
	}
	else if (GetOwner())
	{
		GetOwner()->GetActorEyesViewPoint(Oeil, Regard);
	}
	ServeurDemandeLancer(Sorte, Oeil, Regard.Vector());
}

void UHotPointGrenades::ServeurDemandeLancer_Implementation(FName Sorte, FVector_NetQuantize Oeil, FVector_NetQuantizeNormal Direction)
{
	FHotPointLigneGrenade L;
	if (!HotPointGrenadesDonnees::Trouver(Sorte, L) || !GetStock(Sorte)
		|| (EstUnJoueur(Cast<APawn>(GetOwner())) && L.joueurs == 0)
		|| GetWorld()->GetTimeSeconds() - DernierLancerS < L.cadence_s)
	{
		++NbRefus;
		return;
	}
	if (!UHotPointAnnonceAttaque::Preparer(GetOwner(), TEXT("GRENADE"), [Composant = MakeWeakObjectPtr(this), Sorte, Direction]()
	{
		if (!Composant.IsValid()) return;
		FVector Yeux;
		FRotator Vue;
		Composant->GetOwner()->GetActorEyesViewPoint(Yeux, Vue);
		Composant->ServeurLancer(Sorte, Yeux, Direction);
	})) ++NbRefus;
}

void UHotPointGrenades::ServeurEtourdir(float DureeS, float LenteurPct)
{
	UWorld* Monde = GetWorld();
	if (!Monde || !GetOwner() || !GetOwner()->HasAuthority() || DureeS <= 0.f)
	{
		return;
	}
	EtourdiFinS = FMath::Max(EtourdiFinS, Monde->GetTimeSeconds() + DureeS);
	LenteurEtourdi = FMath::Clamp(LenteurPct / 100.f, 0.1f, 1.f);
	if (UHotPointArmes* Armes = UHotPointArmes::De(GetOwner()))
	{
		Armes->ServeurActualiserVitesse();
	}
	Monde->GetTimerManager().SetTimer(DelaiEtourdi, this, &UHotPointGrenades::FinEtourdissement, static_cast<float>(EtourdiFinS - Monde->GetTimeSeconds()) + 0.01f, false);
}

void UHotPointGrenades::FinEtourdissement()
{
	if (UHotPointArmes* Armes = UHotPointArmes::De(GetOwner()))
	{
		Armes->ServeurActualiserVitesse();
	}
}

bool UHotPointGrenades::EstEtourdi() const
{
	return TempsServeur(GetWorld()) < EtourdiFinS;
}

bool UHotPointGrenades::EstEtourdi(const AActor* Acteur)
{
	const UHotPointGrenades* G = De(Acteur);
	return G && G->EstEtourdi();
}

float UHotPointGrenades::GetFacteurVitesse() const
{
	return EstEtourdi() ? LenteurEtourdi : 1.f;
}

bool UHotPointGrenades::FumeeEntre(const UWorld* Monde, const FVector& A, const FVector& B)
{
	if (!Monde)
	{
		return false;
	}
	for (TActorIterator<AHotPointFumee> It(const_cast<UWorld*>(Monde)); It; ++It)
	{
		const float Rayon = It->RayonActuel();
		if (Rayon > 0.f && FMath::PointDistToSegment(It->GetActorLocation(), A, B) < Rayon)
		{
			return true;
		}
	}
	return false;
}

// ============================================================================================================ la grenade

AHotPointGrenade::AHotPointGrenade()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicatingMovement(true);
	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->InitSphereRadius(6.f);
	Sphere->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	// elle rebondit sur le décor, traverse les personnages (pas de blocage de capsule : une grenade ne pousse personne)
	Sphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	RootComponent = Sphere;
	Modele = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Modele"));
	Modele->SetupAttachment(Sphere);
	Modele->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mouvement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Mouvement"));
	Mouvement->bShouldBounce = true;
	Mouvement->Bounciness = 0.3f;
	Mouvement->Friction = 0.4f;
	Mouvement->bRotationFollowsVelocity = true;
	Mouvement->ProjectileGravityScale = 1.f;
	Mouvement->InitialSpeed = 0.f;
	Mouvement->MaxSpeed = 4000.f;
}

void AHotPointGrenade::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointGrenade, Sorte);
}

void AHotPointGrenade::Preparer(FName InSorte, AActor* InLanceur, const FVector& Vitesse)
{
	Sorte = InSorte;
	Lanceur = InLanceur;
	Mouvement->Velocity = Vitesse;
	if (InLanceur)
	{
		Sphere->IgnoreActorWhenMoving(InLanceur, true);
	}
}

void AHotPointGrenade::PoserPourEssai(const FVector& Lieu)
{
	Mouvement->StopMovementImmediately();
	Mouvement->ProjectileGravityScale = 0.f;
	SetActorLocation(Lieu, false, nullptr, ETeleportType::TeleportPhysics);
}

void AHotPointGrenade::BeginPlay()
{
	Super::BeginPlay();
	AppliquerApparence();
	if (!HasAuthority())
	{
		// chez les clients : la place vient du serveur (mouvement répliqué), pas d'une simulation à côté
		Mouvement->Deactivate();
	}
	FHotPointLigneGrenade L;
	if (HasAuthority() && HotPointGrenadesDonnees::Trouver(Sorte, L))
	{
		Mouvement->Bounciness = FMath::Clamp(L.rebond_pct / 100.f, 0.f, 1.f);
		GetWorldTimerManager().SetTimer(DelaiMeche, this, &AHotPointGrenade::Exploser, FMath::Max(0.05f, L.meche_s), false);
	}
}

void AHotPointGrenade::OnRep_Sorte()
{
	AppliquerApparence();
}

void AHotPointGrenade::AppliquerApparence()
{
	FHotPointLigneGrenade L;
	if (GetNetMode() == NM_DedicatedServer || !HotPointGrenadesDonnees::Trouver(Sorte, L) || Modele->GetStaticMesh())
	{
		return;
	}
	if (UStaticMesh* Maillage = L.maillage.IsEmpty() ? nullptr : LoadObject<UStaticMesh>(nullptr, *L.maillage, nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		Modele->SetStaticMesh(Maillage);
	}
}

bool AHotPointGrenade::VoitPersonnage(const FVector& Centre, const AActor* Cible) const
{
	// un mur, une voiture, un sol entre le centre et le torse : rien ne passe (les personnages ne protègent pas)
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointGrenade), false, this);
	Params.AddIgnoredActor(Cible);
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		Params.AddIgnoredActor(*It);
	}
	FHitResult Touche;
	const bool bBloque = GetWorld()->LineTraceSingleByChannel(Touche, Centre + FVector(0.f, 0.f, 20.f), Cible->GetActorLocation(), ECC_Visibility, Params);
	DernierObstacle = bBloque ? FString::Printf(TEXT("%s / %s"), *GetNameSafe(Touche.GetActor()), *GetNameSafe(Touche.GetComponent())) : FString();
	return !bBloque;
}

void AHotPointGrenade::Exploser()
{
	FHotPointLigneGrenade L;
	UWorld* Monde = GetWorld();
	if (bExplose || !Monde || !HotPointGrenadesDonnees::Trouver(Sorte, L))
	{
		return;
	}
	bExplose = true;
	const FVector Centre = GetActorLocation();
	if (L.mode == TEXT("FUMEE"))
	{
		if (AHotPointFumee* Fumee = Monde->SpawnActorDeferred<AHotPointFumee>(AHotPointFumee::StaticClass(), FTransform(Centre), GetOwner(), nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Fumee->Preparer(Sorte);
			Fumee->FinishSpawning(FTransform(Centre));
		}
	}
	else
	{
		for (TActorIterator<ACharacter> It(Monde); It; ++It)
		{
			ACharacter* Cible = *It;
			const float Distance = static_cast<float>(FVector::Dist(Centre, Cible->GetActorLocation()));
			if (Distance > L.rayon_cm)
			{
				continue;
			}
			if (!VoitPersonnage(Centre, Cible))
			{
				UE_LOG(LogHotPoint, Log, TEXT("Grenade %s en %s : %s à %.0f cm, caché (%s)"), *Sorte.ToString(), *Centre.ToCompactString(), *Cible->GetName(), Distance, *DernierObstacle);
				continue;
			}
			UE_LOG(LogHotPoint, Log, TEXT("Grenade %s en %s : %s à %.0f cm, touché"), *Sorte.ToString(), *Centre.ToCompactString(), *Cible->GetName(), Distance);
			const float Bord = FMath::Clamp(Distance / FMath::Max(1.f, L.rayon_cm), 0.f, 1.f);
			if (L.mode == TEXT("FRAG"))
			{
				if (UHotPointSante* Sante = Cible->FindComponentByClass<UHotPointSante>())
				{
					Sante->RecevoirDegats(L.degats_max * FMath::Lerp(1.f, L.degats_bord_pct / 100.f, Bord), Lanceur.Get());
					++NbTouches;
				}
			}
			else if (L.mode == TEXT("CHOC"))
			{
				if (UHotPointGrenades* G = UHotPointGrenades::De(Cible))
				{
					G->ServeurEtourdir(L.etourdi_s * FMath::Lerp(1.f, 0.5f, Bord), L.lenteur_pct);
					++NbTouches;
				}
			}
		}
	}
	MulticastExplosion(Centre);
	// le temps que l'éclatement parte à tous, puis la grenade disparaît
	Mouvement->StopMovementImmediately();
	SetActorHiddenInGame(true);
	SetLifeSpan(0.5f);
}

void AHotPointGrenade::MulticastExplosion_Implementation(FVector_NetQuantize Lieu)
{
	FHotPointLigneGrenade L;
	if (GetNetMode() == NM_DedicatedServer || !HotPointGrenadesDonnees::Trouver(Sorte, L))
	{
		return;
	}
	Modele->SetVisibility(false);
	if (UNiagaraSystem* Effet = ChargerEffet(L.effet))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Effet, Lieu);
	}
	JouerSon(GetWorld(), L.son, Lieu);
}

// ============================================================================================================ la fumée

AHotPointFumee::AHotPointFumee()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true; // un nuage se voit de loin, et les policiers IA du serveur s'en servent partout
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
}

void AHotPointFumee::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointFumee, Sorte);
	DOREPLIFETIME(AHotPointFumee, NeeS);
}

void AHotPointFumee::Preparer(FName InSorte)
{
	Sorte = InSorte;
	NeeS = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void AHotPointFumee::BeginPlay()
{
	Super::BeginPlay();
	FHotPointLigneGrenade L;
	if (!HotPointGrenadesDonnees::Trouver(Sorte, L))
	{
		return;
	}
	Rayon = L.rayon_cm;
	Duree = FMath::Max(1.f, L.duree_s);
	if (HasAuthority())
	{
		SetLifeSpan(Duree + 0.5f);
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		if (UNiagaraSystem* Systeme = ChargerEffet(L.effet_fumee))
		{
			Effet = UNiagaraFunctionLibrary::SpawnSystemAttached(Systeme, RootComponent, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true);
		}
		JouerSon(GetWorld(), L.son, GetActorLocation());
	}
}

float AHotPointFumee::RayonActuel() const
{
	// le nuage grossit en 1,5 s, tient, puis se dissipe dans ses 2 dernières secondes ; même règle pour tous (serveur et clients)
	const double Age = TempsServeur(GetWorld()) - NeeS;
	if (Age < 0.0 || Age > Duree)
	{
		return 0.f;
	}
	const float Montee = FMath::Clamp(static_cast<float>(Age / 1.5), 0.f, 1.f);
	const float Fin = FMath::Clamp(static_cast<float>((Duree - Age) / 2.0), 0.f, 1.f);
	return Rayon * FMath::Min(Montee, Fin);
}
