// Un point de fouille : la cible de la touche E dans un lieu (T06a, E2 à E4, E7, E8, E10). Voir HotPointObjectif.h.

#include "Crime/Lieux/HotPointObjectif.h"
#include "Competences/HotPointCompetences.h"

#include "Acces/HotPointSerrures.h"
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

const HotPointSerrures::FSerrure* AHotPointObjectif::GetSerrure() const
{
	return Lieu && Lieu->EstPoseConnue() ? HotPointSerrures::DuPoint(Lieu->GetPose().Ligne.type, TypeObjectif) : nullptr;
}

HotPointSerrures::FFacon AHotPointObjectif::FaconPour(const APawn* Acteur, bool bForte) const
{
	HotPointSerrures::FFacon F;
	const HotPointSerrures::FSerrure* S = GetSerrure();
	if (!S)
	{
		// sans serrure : crocheter ou forcer, aux durées du lieu
		F.Methode = HotPointSerrures::Methode(bForte ? TEXT("FORCER") : TEXT("CROCHETER"));
		F.DureeS = Lieu->DureeFouille(bForte);
		if (!bForte) { F.DureeS = HotPointCompetences::DureeCrochetage(Acteur, F.DureeS); }
		return F;
	}
	F = HotPointSerrures::Choisir(*S, Acteur, bForte, Lieu->GetNomLieu());
	const FHotPointLigneLieu& L = Lieu->GetPose().Ligne;
	const float DuLieu = bForte ? L.fouille_rapide_s : L.fouille_discrete_s;
	if (F.Methode && F.Methode->Objets.IsEmpty() && DuLieu > 0.f)
	{
		F.DureeS = bForte ? DuLieu : HotPointCompetences::DureeCrochetage(Acteur, DuLieu);
	}
	return F;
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

	const HotPointSerrures::FFacon Calme = FaconPour(Acteur, false);
	const HotPointSerrures::FFacon Forte = FaconPour(Acteur, true);
	const HotPointSerrures::FFacon& Choix = HotPointActeur::ForcageDemande(Acteur) ? Forte : Calme;
	Info.Message = FText::FromString(HotPointSerrures::Invite(Calme, Forte, Lieu->ASonAlarme()));
	Info.bDisponible = Occupant == Acteur || Choix.Methode != nullptr;
	// pendant sa fouille, le bandit garde la durée choisie au début ; avant, Maj tenue (vue par le serveur) choisit le forçage
	Info.DureeMaintienS = (Occupant == Acteur) ? DureeMaintienS : Choix.DureeS;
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
	const HotPointSerrures::FFacon Facon = FaconPour(Acteur, bForce);
	if (!Facon.Methode)
	{
		return;
	}
	ChangerObjectif();
	Occupant = Acteur;
	bForceEnCours = bForce;
	DureeMaintienS = Facon.DureeS;
	Methode = Facon.Methode->Nom;
	if (GetSerrure())
	{
		HotPointSerrures::ServeurDebut(*Facon.Methode, Acteur, GetActorLocation());
	}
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
	if (!HotPointSerrures::ServeurPayer(Methode, GetSerrure(), Acteur, Lieu->GetNomLieu()))
	{
		Lieu->SurFouilleCoupee(this, Acteur, bForceEnCours);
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
	if (const HotPointSerrures::FMethode* M = GetSerrure() ? HotPointSerrures::Methode(Methode) : nullptr)
	{
		HotPointSerrures::ServeurFin(*M, Acteur, GetActorLocation(), bTermine);
	}
	Methode = NAME_None;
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
