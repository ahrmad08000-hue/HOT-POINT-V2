// Les dégâts de chute : voir HotPointChute.h

#include "Systemes/HotPointChute.h"
#include "HotPoint.h"
#include "Weapons/HotPointSante.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UHotPointChute::UHotPointChute()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UHotPointChute::BeginPlay()
{
	Super::BeginPlay();
	Ligne = HotPointSystemes::LireChute();
	DebutS = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (ACharacter* Perso = Cast<ACharacter>(GetOwner()))
	{
		// Character.h l.948 : LandedDelegate, diffusé par ACharacter::Landed (Character.cpp l.301-306), lui-même appelé par
		// UCharacterMovementComponent::ProcessLanded AVANT SetPostLandedPhysics (CharacterMovementComponent.cpp l.6377-6380) :
		// la vitesse lue ici est encore celle de la chute.
		Perso->LandedDelegate.AddUniqueDynamic(this, &UHotPointChute::SurAtterrissage);
	}
}

void UHotPointChute::EndPlay(const EEndPlayReason::Type Raison)
{
	if (ACharacter* Perso = Cast<ACharacter>(GetOwner()))
	{
		Perso->LandedDelegate.RemoveDynamic(this, &UHotPointChute::SurAtterrissage);
	}
	Super::EndPlay(Raison);
}

void UHotPointChute::SurAtterrissage(const FHitResult& Touche)
{
	const ACharacter* Perso = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* Mouvement = Perso ? Perso->GetCharacterMovement() : nullptr;
	if (Mouvement)
	{
		ServeurAtterrir(static_cast<float>(Mouvement->Velocity.Z));
	}
}

float UHotPointChute::ServeurAtterrir(float VitesseVerticaleCmS)
{
	AActor* Moi = GetOwner();
	UWorld* Monde = GetWorld();
	if (!Moi || !Monde || !Moi->HasAuthority() || Monde->GetNetMode() == NM_Client || VitesseVerticaleCmS >= 0.f)
	{
		return 0.f;
	}
	if (Monde->GetTimeSeconds() - DebutS < Ligne.ignorer_apres_apparition_s)
	{
		return 0.f;
	}
	UHotPointSante* Sante = Moi->FindComponentByClass<UHotPointSante>();
	if (!Sante || Sante->EstATerre())
	{
		return 0.f;
	}
	const ACharacter* Perso = Cast<ACharacter>(Moi);
	const float Gravite = (Perso && Perso->GetCharacterMovement()) ? Perso->GetCharacterMovement()->GetGravityZ() : Monde->GetGravityZ();
	DerniereHauteurM = HotPointSystemes::HauteurEquivalenteM(VitesseVerticaleCmS, Gravite);
	DerniersDegats = HotPointSystemes::DegatsDeChute(DerniereHauteurM, Sante->GetSanteMax(), Ligne);
	++NombreChutes;
	if (DerniersDegats > 0.f)
	{
		const float Avant = Sante->GetSante();
		Sante->RecevoirDegats(DerniersDegats, nullptr);
		UE_LOG(LogHotPoint, Log, TEXT("Chute de %s : %.1f m, %.0f points (santé %.0f → %.0f)%s"), *Moi->GetName(), DerniereHauteurM, DerniersDegats,
			Avant, Sante->GetSante(), Sante->EstATerre() ? TEXT(", mis à terre") : TEXT(""));
	}
	return DerniersDegats;
}

// ---------------------------------------------------------------------------------------------------------------- le sous-système

bool UHotPointChuteMonde::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UHotPointChuteMonde::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_Client)
	{
		return;
	}
	for (TActorIterator<ACharacter> It(&Monde); It; ++It)
	{
		Equiper(*It);
	}
	Apparitions = Monde.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &UHotPointChuteMonde::Equiper));
}

void UHotPointChuteMonde::Deinitialize()
{
	if (UWorld* Monde = GetWorld())
	{
		Monde->RemoveOnActorSpawnedHandler(Apparitions);
	}
	Super::Deinitialize();
}

UHotPointChute* UHotPointChuteMonde::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointChute>() : nullptr;
}

void UHotPointChuteMonde::Equiper(AActor* Acteur)
{
	ACharacter* Perso = Cast<ACharacter>(Acteur);
	if (!Perso || !Perso->HasAuthority() || !Perso->FindComponentByClass<UHotPointSante>() || Perso->FindComponentByClass<UHotPointChute>())
	{
		return;
	}
	UHotPointChute* Chute = NewObject<UHotPointChute>(Perso, TEXT("HotPointChute"));
	Chute->RegisterComponent();   // l'acteur a déjà commencé à jouer : BeginPlay du composant est appelé ici
}
