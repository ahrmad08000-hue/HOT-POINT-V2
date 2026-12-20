// Un point de fouille : la cible de la touche E dans un lieu (T06a, E2 à E4, E7, E8, E10). Voir HotPointObjectif.h.

#include "Crime/Lieux/HotPointObjectif.h"

#include "Player/HotPointActeur.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Core/HotPointEtatJoueur.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointTablesLieux.h"
#include "Player/HotPointPersonnage.h"

namespace
{
	/** Une durée pour le message : « 6 », « 1,5 » (virgule française) */
	FString TexteDureeFouille(float DureeS)
	{
		const float Arrondi = FMath::RoundToFloat(DureeS);
		if (FMath::IsNearlyEqual(DureeS, Arrondi, 0.05f))
		{
			return FString::Printf(TEXT("%d"), FMath::RoundToInt(DureeS));
		}
		return FString::Printf(TEXT("%.1f"), DureeS).Replace(TEXT("."), TEXT(","));
	}
}

AHotPointObjectif::AHotPointObjectif()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	// endormi tant qu'il ne change pas ; un joueur qui arrive reçoit quand même son état (premier envoi)
	NetDormancy = DORM_DormantAll;
	// posé par la partie, jamais chargé avec la carte : sans cela, un acteur créé pendant le chargement devient « acteur de démarrage »
	// (ULevel::InitializeNetworkActors, Level.cpp l.3663-3714, appelé après les composants, World.cpp l.6016) et n'est jamais envoyé
	// aux invités, qui ne l'ont pas dans leur carte
	bNetLoadOnClient = false;

	// la boîte (taille de Fouille.csv, posée au début de la partie) : ce que E vise et ce qui bloque
	Boite = CreateDefaultSubobject<UBoxComponent>(TEXT("Boite"));
	SetRootComponent(Boite);
	Boite->SetBoxExtent(FVector(45.f, 30.f, 50.f));
	Boite->SetCollisionProfileName(TEXT("BlockAll"));
	Boite->SetCanEverAffectNavigation(true);

	// le cube gris (le lot 3 donne les couleurs et la plaque) : seulement vu, la boîte fait la collision
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMoteur(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Bloc = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bloc"));
	Bloc->SetupAttachment(Boite);
	Bloc->SetStaticMesh(CubeMoteur.Object);
	Bloc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bloc->SetCanEverAffectNavigation(false);
	Bloc->SetRelativeScale3D(FVector(0.9f, 0.6f, 1.f));
}

void AHotPointObjectif::BeginPlay()
{
	Super::BeginPlay();

	// chaque machine prend la taille dans la table (rien n'est envoyé)
	FHotPointLigneFouille Reglages;
	if (HotPointTablesLieux::TrouverReglages(Reglages))
	{
		const FVector TailleCm(Reglages.objectif_longueur_m * 100.f, Reglages.objectif_largeur_m * 100.f, Reglages.objectif_hauteur_m * 100.f);
		Boite->SetBoxExtent(TailleCm * 0.5f);
		Bloc->SetRelativeScale3D(TailleCm / 100.f);
	}
}

void AHotPointObjectif::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointObjectif, Lieu);
	DOREPLIFETIME(AHotPointObjectif, TypeObjectif);
	DOREPLIFETIME(AHotPointObjectif, Etat);
	DOREPLIFETIME(AHotPointObjectif, Occupant);
	DOREPLIFETIME(AHotPointObjectif, bForceEnCours);
	DOREPLIFETIME(AHotPointObjectif, DebutMaintienS);
	DOREPLIFETIME(AHotPointObjectif, DureeMaintienS);
}

void AHotPointObjectif::Initialiser(AHotPointLieu* InLieu, FName InTypeObjectif)
{
	if (!HasAuthority())
	{
		return;
	}
	ChangerObjectif();
	Lieu = InLieu;
	TypeObjectif = InTypeObjectif;
	Etat = EHotPointEtatObjectif::Plein;
}

FHotPointInfoInteraction AHotPointObjectif::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	if (!Acteur || !Lieu || !Lieu->EstPoseConnue())
	{
		return Info;
	}

	// la police ne fouille pas (E3) ; un point vide, tenu par un autre (Q3) ou indisponible (E14) : rien
	const AHotPointEtatJoueur* EtatJoueur = AHotPointEtatJoueur::De(Acteur);
	if (EtatJoueur && EtatJoueur->GetEquipe() == EHotPointEquipe::Police)
	{
		return Info;
	}
	if (Etat == EHotPointEtatObjectif::Vide || (Occupant && Occupant != Acteur) || !Lieu->ObjectifDisponible(this))
	{
		return Info;
	}

	Info.bDisponible = true;
	const float Crocheter = Lieu->DureeFouille(false);
	const float Forcer = Lieu->DureeFouille(true);
	Info.Message = FText::FromString(FString::Printf(TEXT("E — Crocheter (%s s)\nMaj + E — Forcer (%s s%s)"),
		*TexteDureeFouille(Crocheter), *TexteDureeFouille(Forcer), Lieu->ASonAlarme() ? TEXT(", alarme") : TEXT("")));
	// pendant sa fouille, le bandit garde la durée choisie au début ; avant, Maj tenue (vue par le serveur) choisit le forçage
	Info.DureeMaintienS = (Occupant == Acteur) ? DureeMaintienS : (HotPointActeur::ForcageDemande(Acteur) ? Forcer : Crocheter);
	return Info;
}

void AHotPointObjectif::DebutMaintien(APawn* Acteur)
{
	if (!HasAuthority() || !Acteur || !Lieu)
	{
		return;
	}
	if (Occupant && Occupant != Acteur)
	{
		UE_LOG(LogHotPointLieux, Warning, TEXT("Fouille refusée : %s tenu par %s, demandé par %s"), *GetName(), *Occupant->GetName(), *Acteur->GetName());
		return;
	}
	// 03.21 (R13) : la police ne fouille pas, revérifié ici quel que soit le chemin de la demande
	if (const AHotPointEtatJoueur* EtatJoueur = AHotPointEtatJoueur::De(Acteur))
	{
		if (EtatJoueur->GetEquipe() == EHotPointEquipe::Police)
		{
			UE_LOG(LogHotPointLieux, Warning, TEXT("Fouille refusée : %s demandée par le policier %s"), *GetName(), *Acteur->GetName());
			return;
		}
	}

	// le personnage a posé sa cible : EstForcageDemande() rend maintenant le choix vu par le serveur à la demande
	const bool bForce = HotPointActeur::ForcageDemande(Acteur);
	ChangerObjectif();
	Occupant = Acteur;
	bForceEnCours = bForce;
	DureeMaintienS = Lieu->DureeFouille(bForce);
	const AGameStateBase* EtatPartie = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	DebutMaintienS = EtatPartie ? EtatPartie->GetServerWorldTimeSeconds() : (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0);
	Lieu->SurDebutFouille(this, Acteur, bForce);
}

void AHotPointObjectif::Interagir(APawn* Acteur)
{
	if (!HasAuthority() || !Acteur || !Lieu || Occupant != Acteur)
	{
		return;
	}
	Lieu->SurFinFouille(this, Acteur, bForceEnCours);
}

void AHotPointObjectif::FinMaintien(APawn* Acteur, bool bTermine)
{
	if (!HasAuthority() || !Acteur || Occupant != Acteur)
	{
		return;
	}
	if (!bTermine && Lieu)
	{
		Lieu->SurFouilleCoupee(this, Acteur, bForceEnCours);
	}
	ChangerObjectif();
	Occupant = nullptr;
	bForceEnCours = false;
	DebutMaintienS = 0.0;
	DureeMaintienS = 0.f;
}

void AHotPointObjectif::Remplir()
{
	// un point déjà plein ne change pas : il reste endormi (aucun envoi)
	if (!HasAuthority() || (Etat == EHotPointEtatObjectif::Plein && Reste.IsEmpty()))
	{
		return;
	}
	ChangerObjectif();
	Etat = EHotPointEtatObjectif::Plein;
	Reste.Reset();
}

void AHotPointObjectif::Vider(const TArray<FHotPointObjetTire>& InReste)
{
	if (!HasAuthority())
	{
		return;
	}
	ChangerObjectif();
	Reste = InReste;
	Etat = Reste.Num() > 0 ? EHotPointEtatObjectif::Entame : EHotPointEtatObjectif::Vide;
}

void AHotPointObjectif::ChangerObjectif()
{
	// réveil avant le changement (le moteur compare puis envoie ; le point se rendort de lui-même)
	FlushNetDormancy();
}
