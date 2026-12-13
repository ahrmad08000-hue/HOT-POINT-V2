// Un sac au sol : voir HotPointSacAuSol.h

#include "Sac/HotPointSacAuSol.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PhysicsVolume.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/WorldSettings.h"
#include "HotPoint.h"
#include "Net/UnrealNetwork.h"
#include "Player/HotPointPersonnage.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacs.h"
#include "Sac/HotPointSacTables.h"

#define LOCTEXT_NAMESPACE "HotPointSac"

namespace
{
	constexpr uint8 SolFinRamasse = 1;
	constexpr uint8 SolFinSaisi = 2;
	constexpr uint8 SolFinDelai = 3;
	constexpr uint8 SolFinEau = 4;

	/** Après sa fin, le sac reste caché ce temps avant de disparaître (la fin arrive aux machines, 50 ms et pertes compris) */
	constexpr float SolDelaiDisparitionS = 2.f;

	/** Un sac lancé se pose au plus tard après ce temps de vol [s] */
	constexpr float SolVolMaxS = 8.f;
}

AHotPointSacAuSol::AHotPointSacAuSol()
{
	bReplicates = true;
	SetReplicatingMovement(true);
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	// posé, il ne bouge plus (30 fois par seconde en vol) : ses changements (ouvert, occupé, fin) partent par ForceNetUpdate
	SetNetUpdateFrequency(2.f);
	SetMinNetUpdateFrequency(1.f);

	Boite = CreateDefaultSubobject<UBoxComponent>(TEXT("Boite"));
	RootComponent = Boite;
	Boite->SetBoxExtent(FVector(27.6f, 16.f, 12.9f));
	// il ne répond qu'aux questions (touche E, sol sous lui) : aucune physique, rien ne le heurte ni n'est poussé
	Boite->SetCollisionObjectType(ECC_PhysicsBody);
	Boite->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Boite->SetCollisionResponseToAllChannels(ECR_Block);
	Boite->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Boite->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Boite->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Boite->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore);
	Boite->SetGenerateOverlapEvents(false);
	Boite->SetCanEverAffectNavigation(false);
	Boite->SetShouldUpdatePhysicsVolume(true);
	Boite->CanCharacterStepUpOn = ECB_No;

	Maillage = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Maillage"));
	Maillage->SetupAttachment(Boite);
	Maillage->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Maillage->SetGenerateOverlapEvents(false);
	Maillage->SetCanEverAffectNavigation(false);
	Maillage->CanCharacterStepUpOn = ECB_No;

	Vol = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Vol"));
	Vol->UpdatedComponent = Boite;
	Vol->SetAutoActivate(false);
	Vol->bShouldBounce = true;
	Vol->Bounciness = 0.2f;
	Vol->Friction = 0.6f;
	Vol->BounceVelocityStopSimulatingThreshold = 40.f;
	Vol->ProjectileGravityScale = 1.f;
	Vol->bRotationFollowsVelocity = false;
	Vol->InitialSpeed = 0.f;
	Vol->MaxSpeed = 3000.f;
}

AHotPointSacAuSol* AHotPointSacAuSol::Poser(UWorld* Monde, const FVector& Ou, float Lacet, FHotPointContenuSac&& NouveauContenu, bool bSacAbime,
	APlayerState* QuiPose, EHotPointModeleSac ModeleDos, float DureeS, const FVector& Vitesse)
{
	if (!Monde || NouveauContenu.EstVide() || Monde->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	FActorSpawnParameters Parametres;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// posé par la partie, jamais enregistré dans la carte (carte remise à zéro à chaque partie)
	Parametres.ObjectFlags |= RF_Transient;
	AHotPointSacAuSol* Sac = Monde->SpawnActor<AHotPointSacAuSol>(AHotPointSacAuSol::StaticClass(), Ou, FRotator(0.f, Lacet, 0.f), Parametres);
	if (!Sac)
	{
		return nullptr;
	}
	Sac->Contenu = MoveTemp(NouveauContenu);
	Sac->bAbime = bSacAbime;
	Sac->Poseur = QuiPose;
	Sac->ModeleDosPorteur = ModeleDos;
	Sac->PoseLeS = Sac->HeureServeur();
	Sac->FinS = Sac->PoseLeS + (DureeS > 0.f ? DureeS : HotPointSacTables::Reglages().au_sol_s);
	Sac->Actualiser();
	if (!Vitesse.IsNearlyZero())
	{
		// lancé : il vole, puis se pose (Atterrir) ; son délai au sol compte dès le lancer
		Sac->bEnVol = true;
		Sac->EnVolS = 0.f;
		Sac->SetNetUpdateFrequency(30.f);
		Sac->Vol->Velocity = Vitesse;
		Sac->Vol->Activate(true);
	}
	else
	{
		Sac->PoserAuSol();
		Sac->EffetsDeChute(bSacAbime); // chez l'hôte
	}
	Sac->ForceNetUpdate();
	return Sac;
}

void AHotPointSacAuSol::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Vol->OnProjectileStop.AddDynamic(this, &AHotPointSacAuSol::SurArret);
	}
	else
	{
		// le vol n'est calculé que par le serveur ; la machine reçoit la position
		Vol->SetComponentTickEnabled(false);
		Vol->Deactivate();
	}
	AppliquerModele();
	// une machine qui le reçoit juste après la pose entend la chute ; reçu plus tard (en s'approchant) : rien à rejouer
	if (!HasAuthority() && Fin == 0 && !bEnVol && HeureServeur() - PoseLeS < 1.0)
	{
		EffetsDeChute(bAbime);
	}
}

void AHotPointSacAuSol::EndPlay(const EEndPlayReason::Type Raison)
{
	if (HasAuthority() && Vol)
	{
		Vol->OnProjectileStop.RemoveDynamic(this, &AHotPointSacAuSol::SurArret);
	}
	Super::EndPlay(Raison);
}

double AHotPointSacAuSol::HeureServeur() const
{
	const UWorld* Monde = GetWorld();
	const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
	return Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
}

void AHotPointSacAuSol::Actualiser()
{
	const FHotPointLigneSac& R = HotPointSacTables::Reglages();
	const int32 Valeur = Contenu.ValeurButin();
	Taille = static_cast<uint8>(FHotPointContenuSac::Taille(Valeur, R));
	// du butin : le sac de sport (le grand au-delà de la taille 2) ; seulement de l'équipement : le sac à dos tombé (D-S6-8)
	const EHotPointModeleSac Choix = !Contenu.ContientButin() ? ModeleDosPorteur
		: (Taille <= 2 ? EHotPointModeleSac::SacSport01 : EHotPointModeleSac::SacSport02);
	Modele = static_cast<uint8>(Choix);
	ValeurAffichee = Valeur <= 0 ? 0 : FMath::Max(50, FMath::RoundToInt(static_cast<float>(Valeur) / 50.f) * 50);
	AppliquerModele();
	ForceNetUpdate();
}

void AHotPointSacAuSol::AppliquerModele()
{
	if (ModeleApplique == Modele && OuvertApplique == static_cast<int32>(bOuvert) && AbimeApplique == static_cast<int32>(bAbime))
	{
		return;
	}
	ModeleApplique = Modele;
	OuvertApplique = bOuvert;
	AbimeApplique = bAbime;
	UStaticMesh* Forme = HotPointSacModeles::Statique(GetModele(), bOuvert);
	if (!Forme)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Sac au sol : modèle introuvable dans Content/YI_Luggage (%d, ouvert %d)"), Modele, bOuvert ? 1 : 0);
		return;
	}
	Maillage->SetStaticMesh(Forme);
	if (UMaterialInterface* Matiere = HotPointSacModeles::Matiere(bAbime))
	{
		Maillage->SetMaterial(0, Matiere);
	}
	// la boîte épouse le modèle (relevé du 11/11 : l'origine des maillages est en bas, au centre)
	const FBoxSphereBounds Bornes = Forme->GetBounds();
	const float AncienneDemiHauteur = Boite->GetUnscaledBoxExtent().Z;
	Boite->SetBoxExtent(Bornes.BoxExtent, true);
	Maillage->SetRelativeLocation(-Bornes.Origin);
	if (HasAuthority() && Fin == 0 && !FMath::IsNearlyEqual(AncienneDemiHauteur, static_cast<float>(Bornes.BoxExtent.Z)))
	{
		// garder le bas du sac sur le sol
		AddActorWorldOffset(FVector(0.f, 0.f, Bornes.BoxExtent.Z - AncienneDemiHauteur));
	}
}

void AHotPointSacAuSol::PoserAuSol()
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}
	const FVector Depart = GetActorLocation() + FVector(0.f, 0.f, 60.f);
	const FVector Arrivee = GetActorLocation() - FVector(0.f, 0.f, 600.f);
	FCollisionObjectQueryParams Objets;
	Objets.AddObjectTypesToQuery(ECC_WorldStatic);
	Objets.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(SacAuSol), false, this);
	FHitResult Sol;
	if (Monde->LineTraceSingleByObjectType(Sol, Depart, Arrivee, Objets, Requete))
	{
		SetActorLocation(Sol.ImpactPoint + FVector(0.f, 0.f, Boite->GetScaledBoxExtent().Z));
	}
}

void AHotPointSacAuSol::EffetsDeChute(bool bPoussiere) const
{
	const FVector Bas = GetActorLocation() - FVector(0.f, 0.f, Boite->GetScaledBoxExtent().Z);
	HotPointSacModeles::JouerSon(this, EHotPointSonSac::Chute, Bas);
	if (bPoussiere)
	{
		// un sac lancé qui atterrit, ou tombé d'un tué : un peu de poussière (P_Smoke du pack, en petit)
		HotPointSacModeles::FaireEffet(this, EHotPointEffetSac::Poussiere, Bas, 0.25f);
	}
}

void AHotPointSacAuSol::SurArret(const FHitResult& Impact)
{
	Atterrir();
}

void AHotPointSacAuSol::Atterrir()
{
	if (!HasAuthority() || !bEnVol)
	{
		return;
	}
	bEnVol = false;
	Vol->StopMovementImmediately();
	Vol->Deactivate();
	// garder seulement le cap : le sac est posé à plat
	SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));
	PoserAuSol();
	SetNetUpdateFrequency(2.f);
	ForceNetUpdate();
	OnRep_EnVol(); // chez l'hôte
}

void AHotPointSacAuSol::OnRep_EnVol()
{
	if (!bEnVol && Fin == 0)
	{
		EffetsDeChute(true);
	}
}

void AHotPointSacAuSol::Tick(float Delta)
{
	Super::Tick(Delta);
	if (!HasAuthority() || Fin != 0)
	{
		return;
	}
	if (bEnVol)
	{
		EnVolS += Delta;
		if (EnVolS > SolVolMaxS)
		{
			Atterrir();
		}
	}
	// dans l'eau (personne ne nage, fiche TM3), ou tombé hors du monde : aux scellés tout de suite (S2)
	const APhysicsVolume* Volume = GetPhysicsVolume();
	const AWorldSettings* Reglages = GetWorldSettings();
	if ((Volume && Volume->bWaterVolume) || (Reglages && GetActorLocation().Z < Reglages->KillZ + 200.f))
	{
		ServeurAuxScelles(TEXT("EAU"));
		return;
	}
	if (!bEnVol && HeureServeur() >= FinS)
	{
		ServeurAuxScelles(TEXT("DELAI"));
	}
}

void AHotPointSacAuSol::ServeurAuxScelles(FName Raison)
{
	if (!HasAuthority() || Fin != 0)
	{
		return;
	}
	if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
	{
		Sacs->Sceller(Contenu, Raison, nullptr, GetActorLocation());
		Sacs->Mesurer(TEXT("SCELLES"), nullptr, Contenu.ValeurButin(), Contenu.Charge(HotPointSacTables::Reglages()), GetActorLocation());
	}
	Contenu.Vider();
	Finir(Raison == TEXT("EAU") ? SolFinEau : SolFinDelai);
}

void AHotPointSacAuSol::ServeurMarquerOuvert()
{
	if (HasAuthority() && !bOuvert)
	{
		bOuvert = true;
		Actualiser();
	}
}

void AHotPointSacAuSol::Finir(uint8 Raison)
{
	Fin = Raison;
	Occupant = nullptr;
	if (bEnVol)
	{
		bEnVol = false;
		Vol->StopMovementImmediately();
		Vol->Deactivate();
	}
	Boite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ForceNetUpdate();
	OnRep_Fin(); // chez l'hôte
	SetLifeSpan(SolDelaiDisparitionS);
}

void AHotPointSacAuSol::OnRep_Fin()
{
	if (Fin == 0)
	{
		return;
	}
	Maillage->SetVisibility(false);
	EffetsDeFin();
}

void AHotPointSacAuSol::EffetsDeFin() const
{
	const FVector Ou = GetActorLocation();
	switch (Fin)
	{
	case SolFinRamasse:
		HotPointSacModeles::JouerSon(this, EHotPointSonSac::SacOuvert, Ou);
		break;
	case SolFinSaisi:
		HotPointSacModeles::JouerSon(this, EHotPointSonSac::SacFerme, Ou);
		HotPointSacModeles::FaireEffet(this, EHotPointEffetSac::PetitNuage, Ou);
		break;
	case SolFinDelai:
	case SolFinEau:
		HotPointSacModeles::FaireEffet(this, EHotPointEffetSac::Nuage, Ou);
		break;
	default:
		break;
	}
}

void AHotPointSacAuSol::OnRep_Apparence()
{
	const bool bEtaitOuvert = OuvertApplique > 0;
	AppliquerModele();
	if (bOuvert && !bEtaitOuvert && OuvertApplique > 0 && Fin == 0)
	{
		// fouillé en partie par quelqu'un : chaque machine entend le sac qu'on ouvre
		HotPointSacModeles::JouerSon(this, EHotPointSonSac::SacOuvert, GetActorLocation());
	}
}

FHotPointInfoInteraction AHotPointSacAuSol::DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const
{
	FHotPointInfoInteraction Info;
	if (!Acteur || bEnVol || Fin != 0 || (Occupant && Occupant.Get() != Acteur))
	{
		return Info;
	}
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
	const bool bPolicier = Etat && Etat->GetEquipe() == EHotPointEquipe::Police;
	Info.bDisponible = true;
	Info.DureeMaintienS = HotPointSacTables::Reglages().ramasser_s;
	if (bPolicier)
	{
		Info.Message = LOCTEXT("SaisirSac", "E — Saisir le sac");
	}
	else if (ValeurAffichee > 0)
	{
		Info.Message = FText::Format(LOCTEXT("RamasserSacValeur", "E — Ramasser le sac (≈ {0} $)"), FText::AsNumber(ValeurAffichee));
	}
	else
	{
		Info.Message = LOCTEXT("RamasserSac", "E — Ramasser le sac");
	}
	return Info;
}

void AHotPointSacAuSol::DebutMaintien(AHotPointPersonnage* Acteur)
{
	if (HasAuthority() && !Occupant && Fin == 0)
	{
		Occupant = Acteur;
		ForceNetUpdate();
	}
}

void AHotPointSacAuSol::FinMaintien(AHotPointPersonnage* Acteur, bool bTermine)
{
	if (HasAuthority() && Occupant.Get() == Acteur)
	{
		Occupant = nullptr;
		ForceNetUpdate();
	}
}

void AHotPointSacAuSol::Interagir(AHotPointPersonnage* Acteur)
{
	if (!HasAuthority() || !Acteur || bEnVol || Fin != 0 || (Occupant && Occupant.Get() != Acteur))
	{
		return;
	}
	UHotPointSacs* Sacs = UHotPointSacs::Get(this);
	const FHotPointLigneSac& R = HotPointSacTables::Reglages();
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
	if (Etat && Etat->GetEquipe() == EHotPointEquipe::Police)
	{
		// un policier ne ramasse jamais : il saisit, et le contenu part aux scellés (GD §7.3)
		if (Sacs)
		{
			Sacs->Sceller(Contenu, TEXT("SAISI"), Acteur, GetActorLocation());
			Sacs->Mesurer(TEXT("SAISIR"), Acteur, Contenu.ValeurButin(), Contenu.Charge(R), GetActorLocation());
		}
		Contenu.Vider();
		Finir(SolFinSaisi);
		return;
	}
	UHotPointSac* Sac = UHotPointSac::De(Acteur);
	if (!Sac)
	{
		return;
	}
	const int32 Avant = Contenu.ValeurButin();
	const bool bBouge = Sac->Verser(Contenu);
	if (bBouge && bAbime)
	{
		Sac->ServeurMarquerAbime();
	}
	if (Sacs)
	{
		Sacs->Mesurer(TEXT("RAMASSER"), Acteur, Avant - Contenu.ValeurButin(), Contenu.Charge(R), GetActorLocation());
	}
	if (Contenu.EstVide())
	{
		Finir(SolFinRamasse);
	}
	else if (bBouge)
	{
		// il reste quelque chose (sac plein) : le sac reste, ouvert, avec son délai déjà entamé (S2)
		ServeurMarquerOuvert();
		HotPointSacModeles::JouerSon(this, EHotPointSonSac::SacOuvert, GetActorLocation());
	}
}

void AHotPointSacAuSol::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointSacAuSol, Modele);
	DOREPLIFETIME(AHotPointSacAuSol, bOuvert);
	DOREPLIFETIME(AHotPointSacAuSol, bAbime);
	DOREPLIFETIME(AHotPointSacAuSol, Taille);
	DOREPLIFETIME(AHotPointSacAuSol, ValeurAffichee);
	DOREPLIFETIME(AHotPointSacAuSol, FinS);
	DOREPLIFETIME(AHotPointSacAuSol, PoseLeS);
	DOREPLIFETIME(AHotPointSacAuSol, Fin);
	DOREPLIFETIME(AHotPointSacAuSol, bEnVol);
	DOREPLIFETIME(AHotPointSacAuSol, Occupant);
}

#undef LOCTEXT_NAMESPACE
