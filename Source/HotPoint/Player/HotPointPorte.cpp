// Une porte à charnière : voir HotPointPorte.h

#include "Player/HotPointPorte.h"
#include "HotPoint.h"
#include "Acces/HotPointSerrures.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointActeur.h"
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
	if (!Serrure.IsNone() && !HotPointSerrures::Trouver(Serrure))
	{
		// mieux vaut une porte ouverte qu'une porte que personne ne peut ouvrir
		UE_LOG(LogHotPoint, Error, TEXT("PORTE %s : serrure « %s » absente de Data/Acces/Serrures.csv : elle s'ouvre librement"), *GetName(), *Serrure.ToString());
		Serrure = NAME_None;
	}

	FHotPointLigneJoueur Ligne;
	if (HotPointTableJoueur::Trouver(Ligne))
	{
		AngleOuvert = Ligne.porte_angle_deg;
		DureeS = FMath::Max(0.05f, Ligne.porte_duree_s);
	}

	Battant->SetRelativeLocation(FVector(DimensionsCm.X * 0.5f, 0.f, DimensionsCm.Z * 0.5f));
	Battant->SetRelativeScale3D(DimensionsCm / 100.f);
}

FHotPointInfoInteraction AHotPointPorte::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	if (EstVerrouillee())
	{
		const HotPointSerrures::FSerrure* S = HotPointSerrures::Trouver(Serrure);
		if (!S || !Acteur) { return Info; }
		if (Occupant && Occupant != Acteur)
		{
			Info.Message = FText::FromString(TEXT("Quelqu'un s'occupe déjà de cette serrure"));
			return Info;
		}
		// un policier ne crochète pas : il enfonce la porte
		const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Acteur);
		const bool bPolice = E && E->GetEquipe() == EHotPointEquipe::Police;
		const HotPointSerrures::FFacon Calme = bPolice ? HotPointSerrures::FFacon() : HotPointSerrures::Choisir(*S, Acteur, false, Lieu);
		const HotPointSerrures::FFacon Forte = HotPointSerrures::Choisir(*S, Acteur, true, Lieu);
		const HotPointSerrures::FFacon& Choix = HotPointActeur::ForcageDemande(Acteur) ? Forte : Calme;
		Info.Message = FText::FromString(HotPointSerrures::Invite(Calme, Forte, false));
		Info.bDisponible = Occupant == Acteur || Choix.Methode != nullptr;
		Info.DureeMaintienS = Occupant == Acteur ? DureeEnCoursS : Choix.DureeS;
		return Info;
	}
	Info.bDisponible = true;
	Info.Message = FText::FromString(bOuverte ? TEXT("E — Fermer") : TEXT("E — Ouvrir"));
	return Info;
}

void AHotPointPorte::Interagir(APawn* Acteur)
{
	// le serveur décide
	if (!HasAuthority()) { return; }
	if (EstVerrouillee())
	{
		// seul celui qui a tenu jusqu'au bout (HotPointMains compte le temps au serveur)
		if (!Acteur || Occupant != Acteur || !HotPointSerrures::ServeurPayer(Methode, HotPointSerrures::Trouver(Serrure), Acteur, Lieu)) { return; }
		bDeverrouillee = true;
	}
	bOuverte = !bOuverte;
}

void AHotPointPorte::DebutMaintien(APawn* Acteur)
{
	const HotPointSerrures::FSerrure* S = EstVerrouillee() ? HotPointSerrures::Trouver(Serrure) : nullptr;
	if (!HasAuthority() || !S || !Acteur || (Occupant && Occupant != Acteur) || !DonnerInfoInteraction(Acteur).bDisponible) { return; }
	const HotPointSerrures::FFacon F = HotPointSerrures::Choisir(*S, Acteur, HotPointActeur::ForcageDemande(Acteur), Lieu);
	if (!F.Methode) { return; }
	Occupant = Acteur;
	DureeEnCoursS = F.DureeS;
	Methode = F.Methode->Nom;
	HotPointSerrures::ServeurDebut(*F.Methode, Acteur, Battant->GetComponentLocation());
}

void AHotPointPorte::FinMaintien(APawn* Acteur, bool bTermine)
{
	if (!HasAuthority() || Occupant != Acteur) { return; }
	if (const HotPointSerrures::FMethode* M = HotPointSerrures::Methode(Methode)) { HotPointSerrures::ServeurFin(*M, Acteur, Battant->GetComponentLocation(), bTermine && bDeverrouillee); }
	Occupant = nullptr;
	DureeEnCoursS = 0.f;
	Methode = NAME_None;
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
	DOREPLIFETIME(AHotPointPorte, Serrure);
	DOREPLIFETIME(AHotPointPorte, Lieu);
	DOREPLIFETIME(AHotPointPorte, bDeverrouillee);
	DOREPLIFETIME(AHotPointPorte, Occupant);
	DOREPLIFETIME(AHotPointPorte, DureeEnCoursS);
}
