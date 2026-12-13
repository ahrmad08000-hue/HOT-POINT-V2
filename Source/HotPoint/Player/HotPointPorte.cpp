// Une porte à charnière : voir HotPointPorte.h

#include "Player/HotPointPorte.h"
#include "Player/HotPointPersonnage.h"
#include "Data/HotPointTableJoueur.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AHotPointPorte::AHotPointPorte()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	// la charnière est la racine : le battant tourne autour d'elle
	Charniere = CreateDefaultSubobject<USceneComponent>(TEXT("Charniere"));
	SetRootComponent(Charniere);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Battant = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Battant"));
	Battant->SetupAttachment(Charniere);
	Battant->SetStaticMesh(Cube.Object);
	Battant->SetMobility(EComponentMobility::Movable);
	Battant->SetCollisionProfileName(TEXT("BlockAll"));
	Battant->SetRelativeLocation(FVector(DimensionsCm.X * 0.5f, 0.f, DimensionsCm.Z * 0.5f));
	Battant->SetRelativeScale3D(DimensionsCm / 100.f);
}

void AHotPointPorte::BeginPlay()
{
	Super::BeginPlay();

	FHotPointLigneJoueur Ligne;
	if (HotPointTableJoueur::Trouver(Ligne))
	{
		AngleOuvert = Ligne.porte_angle_deg;
		DureeS = FMath::Max(0.05f, Ligne.porte_duree_s);
	}

	Battant->SetRelativeLocation(FVector(DimensionsCm.X * 0.5f, 0.f, DimensionsCm.Z * 0.5f));
	Battant->SetRelativeScale3D(DimensionsCm / 100.f);
}

FHotPointInfoInteraction AHotPointPorte::DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const
{
	FHotPointInfoInteraction Info;
	Info.bDisponible = true;
	Info.Message = FText::FromString(bOuverte ? TEXT("E — Fermer") : TEXT("E — Ouvrir"));
	return Info;
}

void AHotPointPorte::Interagir(AHotPointPersonnage* Acteur)
{
	// le serveur décide
	if (HasAuthority())
	{
		bOuverte = !bOuverte;
	}
}

void AHotPointPorte::Tick(float Delta)
{
	Super::Tick(Delta);

	// le battant tourne vers l'angle voulu ; l'angle d'ouverture est atteint en DureeS secondes
	const float Cible = bOuverte ? AngleOuvert : 0.f;
	const float Pas = AngleOuvert / DureeS * Delta;
	AngleActuel += FMath::Clamp(Cible - AngleActuel, -Pas, Pas);
	// le battant est décalé de la charnière (son centre est à mi-largeur) : il tourne autour d'elle
	const FRotator Rotation(0.f, SensOuverture * AngleActuel, 0.f);
	Battant->SetRelativeLocationAndRotation(Rotation.RotateVector(FVector(DimensionsCm.X * 0.5f, 0.f, DimensionsCm.Z * 0.5f)), Rotation);
}

void AHotPointPorte::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointPorte, bOuverte);
}
