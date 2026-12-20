// Une arme posée au sol : voir HotPointArmeAuSol.h

#include "Weapons/HotPointArmeAuSol.h"
#include "Player/HotPointActeur.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointPersonnage.h"
#include "Sac/HotPointSacContenu.h"
#include "Sac/HotPointSacs.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

#define LOCTEXT_NAMESPACE "HotPointArmes"

AHotPointArmeAuSol::AHotPointArmeAuSol()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 1.f;
	bReplicates = true;
	SetReplicatingMovement(false);
	SetNetCullDistanceSquared(FMath::Square(150.f * 100.f));

	// la zone que la touche E trouve (requêtes seulement : elle n'arrête ni balle, ni personnage, ni voiture)
	Zone = CreateDefaultSubobject<USphereComponent>(TEXT("Zone"));
	Zone->InitSphereRadius(30.f);
	Zone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Zone->SetCollisionObjectType(ECC_WorldDynamic);
	Zone->SetCollisionResponseToAllChannels(ECR_Ignore);
	Zone->SetCanEverAffectNavigation(false);
	RootComponent = Zone;

	ModeleSquelette = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ModeleSquelette"));
	ModeleSquelette->SetupAttachment(Zone);
	ModeleSquelette->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModeleSquelette->SetCanEverAffectNavigation(false);

	ModeleStatique = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ModeleStatique"));
	ModeleStatique->SetupAttachment(Zone);
	ModeleStatique->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModeleStatique->SetCanEverAffectNavigation(false);
}

AHotPointArmeAuSol* AHotPointArmeAuSol::Poser(UWorld* Monde, FName NomArme, int32 Balles, const FVector& Pres, float LacetDeg, AActor* Origine)
{
	if (!Monde || NomArme.IsNone() || Monde->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	// posée sur le sol trouvé sous le point (sinon au point)
	FVector Ou = Pres;
	FHitResult Sol;
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(ArmeAuSol), false, Origine);
	if (Monde->LineTraceSingleByChannel(Sol, Pres + FVector(0.f, 0.f, 50.f), Pres - FVector(0.f, 0.f, 400.f), ECC_WorldStatic, Requete))
	{
		Ou = Sol.ImpactPoint + FVector(0.f, 0.f, 3.f);
	}
	FActorSpawnParameters Param;
	Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AHotPointArmeAuSol* Nouvelle = Monde->SpawnActor<AHotPointArmeAuSol>(AHotPointArmeAuSol::StaticClass(), FTransform(FRotator(0.f, LacetDeg, 0.f), Ou), Param);
	if (Nouvelle)
	{
		Nouvelle->Arme = NomArme;
		Nouvelle->Chargeur = FMath::Max(0, Balles);
		Nouvelle->FinS = Monde->GetTimeSeconds() + HotPointArmesDonnees::Reglages().au_sol_duree_s;
		Nouvelle->AfficherModele();
	}
	return Nouvelle;
}

void AHotPointArmeAuSol::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority() && FinS <= 0.0 && GetWorld())
	{
		FinS = GetWorld()->GetTimeSeconds() + HotPointArmesDonnees::Reglages().au_sol_duree_s;
	}
	AfficherModele();
}

void AHotPointArmeAuSol::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointArmeAuSol, Arme);
	DOREPLIFETIME(AHotPointArmeAuSol, Chargeur);
}

void AHotPointArmeAuSol::SurRepArme()
{
	AfficherModele();
}

void AHotPointArmeAuSol::AfficherModele()
{
	if (GetNetMode() == NM_DedicatedServer || Arme.IsNone())
	{
		return;
	}
	FHotPointLigneArmeVisuel V;
	if (!HotPointArmesDonnees::TrouverVisuel(Arme, V) || V.maillage.IsEmpty())
	{
		return;
	}
	UObject* Modele = LoadObject<UObject>(nullptr, *V.maillage);
	// couchée sur le côté (le canon à l'horizontale)
	const FRotator Couchee(0.f, 0.f, 90.f);
	HotPointArmesDonnees::DemonterPieces(ModeleSquelette);
	if (USkeletalMesh* Squelette = Cast<USkeletalMesh>(Modele))
	{
		ModeleSquelette->SetSkeletalMeshAsset(Squelette);
		HotPointArmesDonnees::MonterPieces(ModeleSquelette, V.pieces, [](UPrimitiveComponent*) {});
		ModeleSquelette->SetRelativeRotation(Couchee);
		ModeleStatique->SetStaticMesh(nullptr);
	}
	else if (UStaticMesh* Statique = Cast<UStaticMesh>(Modele))
	{
		ModeleStatique->SetStaticMesh(Statique);
		ModeleStatique->SetRelativeRotation(Couchee);
		ModeleSquelette->SetSkeletalMeshAsset(nullptr);
	}
}

FHotPointInfoInteraction AHotPointArmeAuSol::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	if (!EstDisponible() || !Acteur || HotPointActeur::Neutralise(Acteur) || HotPointActeur::EnVoiture(Acteur))
	{
		return Info;
	}
	Info.bDisponible = true;
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
	const bool bPolice = Etat && Etat->GetEquipe() == EHotPointEquipe::Police;
	const FText Nom = HotPointArmesDonnees::NomAffiche(Arme);
	Info.Message = bPolice
		? FText::Format(LOCTEXT("SaisirArme", "E — Saisir {0}"), Nom)
		: (Chargeur > 0 ? FText::Format(LOCTEXT("RamasserArmeBalles", "E — Ramasser {0} ({1})"), Nom, FText::AsNumber(Chargeur))
		                : FText::Format(LOCTEXT("RamasserArme", "E — Ramasser {0}"), Nom));
	return Info;
}

void AHotPointArmeAuSol::Interagir(APawn* Acteur)
{
	if (UHotPointArmes* Armes = UHotPointArmes::De(Acteur))
	{
		Armes->ServeurRamasser(this);
	}
}

void AHotPointArmeAuSol::Retirer()
{
	if (!HasAuthority() || bRetire)
	{
		return;
	}
	bRetire = true;
	Destroy();
}

void AHotPointArmeAuSol::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || bRetire || !GetWorld() || GetWorld()->GetTimeSeconds() < FinS)
	{
		return;
	}
	// oubliée au sol : elle part aux scellés (S6), que les voleurs peuvent cambrioler
	if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
	{
		FHotPointContenuSac Contenu;
		FHotPointCaseSac Case;
		Case.Objet = Arme;
		Case.Quantite = 1;
		Case.bButin = false;
		Contenu.Cases.Add(Case);
		Sacs->Sceller(Contenu, TEXT("ARME_ABANDONNEE"), nullptr, GetActorLocation());
	}
	Retirer();
}

#undef LOCTEXT_NAMESPACE
