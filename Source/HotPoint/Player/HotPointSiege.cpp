#include "Player/HotPointSiege.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Net/UnrealNetwork.h"
#include "Player/HotPointJoueurPack.h"
#include "UI/HotPointMenusPack.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

AHotPointSiege::AHotPointSiege()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bOnlyRelevantToOwner = true;
	SetReplicatingMovement(true); // l'attache au véhicule passe par là
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	// la caméra part au-dessus du toit : elle ne se cogne pas au véhicule
	Bras = CreateDefaultSubobject<USpringArmComponent>(TEXT("Bras"));
	Bras->SetupAttachment(RootComponent);
	Bras->SetRelativeLocation(FVector(0.0, 0.0, 175.0));
	Bras->TargetArmLength = 560.f;
	Bras->bUsePawnControlRotation = true;
	Bras->bEnableCameraLag = true;
	Bras->CameraLagSpeed = 12.f;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Bras);
	Camera->SetFieldOfView(85.f);
	AutoPossessAI = EAutoPossessAI::Disabled;
}

void AHotPointSiege::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointSiege, Vehicule);
	DOREPLIFETIME(AHotPointSiege, Corps);
}

void AHotPointSiege::Installer(AHotPointVoiture* V, APawn* Assis)
{
	Vehicule = V;
	Corps = Assis;
	AttachToActor(V, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
}

void AHotPointSiege::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (HasAuthority() && (!IsValid(Vehicule)))
	{
		Destroy();
		return;
	}
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController() || UHotPointMenusPack::EstOuvert(GetWorld()))
	{
		return;
	}
	float X = 0.f, Y = 0.f;
	PC->GetInputMouseDelta(X, Y);
	const double Tour = 2.5 * HotPointReglages::Sensibilite();
	FRotator R = PC->GetControlRotation();
	R.Yaw += X * Tour;
	R.Pitch = FMath::Clamp(FRotator::NormalizeAxis(R.Pitch) + (HotPointReglages::InverserVertical() ? -Y : Y) * Tour, -50.0, 15.0);
	SansSourisS = FMath::Abs(X) + FMath::Abs(Y) > 0.01f ? 0.f : SansSourisS + DeltaTime;
	if (Vehicule && SansSourisS > 1.5f)
	{
		R = FMath::RInterpTo(R, FRotator(-10.0, Vehicule->GetActorRotation().Yaw, 0.0), DeltaTime, 2.f);
	}
	PC->SetControlRotation(R);
}
