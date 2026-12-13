#include "VilleNeuve/CasseVitres.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Player/HotPointPersonnage.h"
#include "Core/HotPointEtatJoueur.h"
#include "VilleNeuve/CasseCalcul.h"
#include "VilleNeuve/CasseMonde.h"

AHotPointCasseVitres::AHotPointCasseVitres()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	Plaques = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Plaques"));
	SetRootComponent(Plaques);
	Plaques->SetMobility(EComponentMobility::Static);
	// invisibles (les vitres sont peintes sur les façades) ; seules les balles les touchent (la trace du tir : ECC_Visibility)
	Plaques->SetVisibility(false);
	Plaques->SetHiddenInGame(true);
	Plaques->SetCastShadow(false);
	Plaques->SetCanEverAffectNavigation(false);
	Plaques->SetGenerateOverlapEvents(false);
	Plaques->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Plaques->SetCollisionObjectType(ECC_WorldStatic);
	Plaques->SetCollisionResponseToAllChannels(ECR_Ignore);
	Plaques->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void AHotPointCasseVitres::RecevoirBalle(float PartDeViePct, AActor* Tireur, const FHitResult& Impact)
{
	UWorld* Monde = GetWorld();
	UHotPointCasseSousSysteme* Casse = Monde ? Monde->GetSubsystem<UHotPointCasseSousSysteme>() : nullptr;
	if (!Casse || !HasAuthority())
	{
		return;
	}
	const FVector Direction = (Impact.TraceEnd - Impact.TraceStart).GetSafeNormal();
	Casse->CasserVitreParBalle(Impact.Item, Impact.ImpactPoint, Direction, Tireur);
}

AHotPointVitreProche::AHotPointVitreProche()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	// envoyée à son seul joueur (son propriétaire : son contrôleur) ; posée par la partie, jamais chargée avec la carte (sans cela,
	// créée pendant le chargement, elle n'irait jamais chez les invités : Level.cpp l.3663-3714, même piège que la fouille)
	bOnlyRelevantToOwner = true;
	bNetLoadOnClient = false;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(10.f);

	Boite = CreateDefaultSubobject<UBoxComponent>(TEXT("Boite"));
	SetRootComponent(Boite);
	Boite->SetBoxExtent(Demi);
	Boite->SetCanEverAffectNavigation(false);
	Boite->SetGenerateOverlapEvents(false);
	// trouvée par la recherche de E (recouvrement par types d'objets), sans rien bloquer ; coupée tant qu'aucune vitre n'est visée
	Boite->SetCollisionObjectType(ECC_WorldDynamic);
	Boite->SetCollisionResponseToAllChannels(ECR_Overlap);
	Boite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AHotPointVitreProche::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointVitreProche, bDisponible);
	DOREPLIFETIME(AHotPointVitreProche, Demi);
	DOREPLIFETIME(AHotPointVitreProche, MaintienS);
}

FHotPointInfoInteraction AHotPointVitreProche::DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const
{
	FHotPointInfoInteraction Info;
	if (!bDisponible || !Acteur || Acteur->EstEnVoiture())
	{
		return Info;
	}
	// 03.21 (R13) : la police fait la loi mais ne casse pas pour voler
	if (const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur))
	{
		if (Etat->GetEquipe() == EHotPointEquipe::Police)
		{
			return Info;
		}
	}
	// sur le serveur, la vitre doit être encore intacte (un autre joueur a pu la casser entre-temps)
	if (HasAuthority())
	{
		const UWorld* Monde = GetWorld();
		const UHotPointCasseSousSysteme* Casse = Monde ? Monde->GetSubsystem<UHotPointCasseSousSysteme>() : nullptr;
		if (!Casse || Casse->EstCasse(Objet) || Objet == INDEX_NONE)
		{
			return Info;
		}
	}
	Info.bDisponible = true;
	Info.Message = FText::FromString(TEXT("E maintenu — Casser la vitre"));
	Info.DureeMaintienS = MaintienS;
	return Info;
}

void AHotPointVitreProche::Interagir(AHotPointPersonnage* Acteur)
{
	UWorld* Monde = GetWorld();
	UHotPointCasseSousSysteme* Casse = Monde ? Monde->GetSubsystem<UHotPointCasseSousSysteme>() : nullptr;
	if (!Casse || !HasAuthority() || Objet == INDEX_NONE || !DonnerInfoInteraction(Acteur).bDisponible)   // 03.21 : revérifié par le serveur
	{
		return;
	}
	Casse->CasserVitreAuCoude(Objet, Acteur);
	bDisponible = false;
	Appliquer();
}

void AHotPointVitreProche::DebutMaintien(AHotPointPersonnage* Acteur)
{
	bTenue = true;
}

void AHotPointVitreProche::FinMaintien(AHotPointPersonnage* Acteur, bool bTermine)
{
	bTenue = false;
}

void AHotPointVitreProche::Viser(int32 InObjet, const FHotPointVitre* Vitre, float InMaintienS)
{
	if (bTenue)
	{
		return;
	}
	Objet = Vitre ? InObjet : INDEX_NONE;
	bDisponible = Vitre != nullptr;
	MaintienS = InMaintienS;
	if (Vitre)
	{
		// 4 cm devant la vitre (la trace de vue du joueur ignore la cible, pas la vitre ni la façade : la boîte doit être devant)
		Demi = FVector(1.0, 0.5 * Vitre->LargeurCm, 0.5 * Vitre->HauteurCm);
		SetActorLocationAndRotation(Vitre->Centre + Vitre->Normale * 4.0, Vitre->Normale.Rotation());
	}
	Appliquer();
}

void AHotPointVitreProche::OnRep_Cible()
{
	Appliquer();
}

void AHotPointVitreProche::Appliquer()
{
	Boite->SetBoxExtent(Demi, false);
	Boite->SetCollisionEnabled(bDisponible ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}
