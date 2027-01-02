// La santé d'un personnage : voir HotPointSante.h

#include "Weapons/HotPointSante.h"
#include "Competences/HotPointCompetences.h"
#include "Core/HotPointEtatJoueur.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Core/HotPointEvenements.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "HotPoint.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Equipement/HotPointArmure.h"
#include "GameFramework/PlayerController.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacs.h"

UHotPointSante::UHotPointSante()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

float UHotPointSante::GetSanteMax() const { return SanteMax + HotPointCompetences::Bonus(GetOwner(), TEXT("SANTE")); }

void UHotPointSante::BeginPlay()
{
	Super::BeginPlay();

	FHotPointLigneJoueur Joueur;
	if (HotPointTableJoueur::Trouver(Joueur))
	{
		SanteMax = Joueur.sante_max;
	}
	if (!HotPointTablesJeu::TrouverSante(Ligne))
	{
		UE_LOG(LogHotPoint, Error, TEXT("Santé de '%s' : ligne SANTE introuvable (Data/Sante.csv) : valeurs par défaut"), *GetOwner()->GetName());
	}
	if (GetOwner()->HasAuthority())
	{
		Sante = SanteMax;
	}
	if (ACharacter* Perso = Cast<ACharacter>(GetOwner()))
	{
		Perso->LandedDelegate.AddDynamic(this, &UHotPointSante::SurAtterrissage);
	}
}

void UHotPointSante::EndPlay(const EEndPlayReason::Type Raison)
{
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(DelaiATerre);
		Monde->GetTimerManager().ClearTimer(RegenerationCivil);
	}
	Super::EndPlay(Raison);
}

void UHotPointSante::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointSante, Sante);
	DOREPLIFETIME(UHotPointSante, bATerre);
	DOREPLIFETIME(UHotPointSante, FinATerreS);
	DOREPLIFETIME(UHotPointSante, bAgonie);
	DOREPLIFETIME(UHotPointSante, bMort);
	DOREPLIFETIME(UHotPointSante, DebutATerreS);
}

namespace
{
	/** L'heure du serveur (celle que les clients connaissent aussi : AGameStateBase::GetServerWorldTimeSeconds, GameStateBase.h l.72) */
	double SanHeureServeur(const UWorld* Monde)
	{
		const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
		return Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
	}

	TAutoConsoleVariable<float> CVarAgonieS(TEXT("HotPoint.Sante.AgonieS"), -1.f,
		TEXT("02.2 (essais) : durée de l'agonie du joueur de la base [s] ; négatif ou nul = la table (Data/Sante.csv, agonie_s)"));
}

float UHotPointSante::GetDelaiAgonie() const
{
	const float Reglage = CVarAgonieS.GetValueOnGameThread();
	return FMath::Max(0.1f, Reglage > 0.f ? Reglage : Ligne.agonie_s);
}

// ============================================================================================================
// Qui peut relever qui
// ============================================================================================================

bool UHotPointSante::PeutEtreRelevePar(const AActor* Sauveur) const
{
	if (!bATerre || bMort || !Sauveur || Sauveur == GetOwner())
	{
		return false;
	}
	// un sauveur lui-même à terre ne relève personne
	if (const UHotPointSante* SanteSauveur = Sauveur->FindComponentByClass<UHotPointSante>())
	{
		if (SanteSauveur->EstATerre())
		{
			return false;
		}
	}
	const AHotPointEtatJoueur* Moi = AHotPointEtatJoueur::De(GetOwner());
	const AHotPointEtatJoueur* Lui = AHotPointEtatJoueur::De(Sauveur);
	return Moi && Lui && Moi != Lui && Moi->GetEquipe() != EHotPointEquipe::Aucune && Moi->GetEquipe() == Lui->GetEquipe();
}

FHotPointInfoInteraction UHotPointSante::InfoReleve(const AActor* Autre) const
{
	FHotPointInfoInteraction Info;
	if (PeutEtreRelevePar(Autre))
	{
		Info.bDisponible = true;
		Info.Message = FText::FromString(TEXT("E — Relever"));
		Info.DureeMaintienS = Ligne.releve_allie_s;
	}
	return Info;
}

// ============================================================================================================
// Serveur : dégâts, mise à terre, relevé, réapparition
// ============================================================================================================

void UHotPointSante::RestaurerCivil()
{
	const auto* E = AHotPointEtatJoueur::De(GetOwner());
	if (E && E->EstCivil()) { ServeurSoigner(GetSanteMax(), nullptr); }
}

void UHotPointSante::RecevoirDegats(float Degats, AActor* Auteur, bool bSansGilet)
{
	// S5 : un menotté sur place est intouchable (GAME_DESIGN §8)
	if (!GetOwner()->HasAuthority() || bATerre || bIntouchable || Degats <= 0.f)
	{
		return;
	}
	const auto* Agent = AHotPointEtatJoueur::De(GetOwner());
	if (const auto* Attaquant = AHotPointEtatJoueur::De(Auteur); Attaquant && Attaquant->EstCivil()) { return; }
	OnTouche.Broadcast(this, Auteur);
	if (Agent && Agent->EstCivil())
	{
		const float Seuil = FMath::Clamp(HotPointPartieDonnees::Reglage(TEXT("civil_sante_min_pct"), 10.f), 1.f, 100.f);
		Sante = FMath::Max(GetSanteMax() * Seuil * 0.01f, Sante - Degats);
		GetWorld()->GetTimerManager().SetTimer(RegenerationCivil, this, &UHotPointSante::RestaurerCivil,
			HotPointPartieDonnees::Reglage(TEXT("civil_regeneration_s"), 4.f), false);
		return;
	}
	if (Agent && Agent->GetEquipe() == EHotPointEquipe::Police && Agent->GetService().FinS >= 0.f)
	{
		const auto Unite = Agent->GetService().Unite;
		Degats *= Unite == EHotPointService::Militaire ? 0.70f : Unite == EHotPointService::Swat ? 0.85f : 1.f;
	}
	// TJ1 e3 (15/11) : le gilet encaisse d'abord (GAME_DESIGN §6 « Armure » : « une barre à part qui absorbe les dégâts avant les 100
	// points de santé »). Le composant du gilet (S14) attendait cet appel, qui n'avait jamais été posé : aucun gilet n'encaissait.
	if (!bSansGilet)
	{
		Degats = UHotPointArmure::ServeurAbsorber(GetOwner(), Degats);
		if (Degats <= 0.f)
		{
			return;
		}
	}
	Sante = FMath::Max(0.f, Sante - Degats);
	if (Sante <= 0.f)
	{
		MettreATerre(Auteur);
	}
}

void UHotPointSante::MettreATerre(AActor* Auteur)
{
	bATerre = true;
	AuteurATerre = Auteur;
	AppliquerPosture();

	// sans aide, personne ne se relève seul (GAME_DESIGN §6) : agonie puis mort ; seul un policier hors joueur de la base réapparaît
	const auto* Agent = AHotPointEtatJoueur::De(GetOwner());
	const float Delai = Agent && Agent->GetService().FinS >= 0.f
		? HotPointPartieDonnees::Reglage(TEXT("reapparition_police_s"), 10.f) : Agonise() ? GetDelaiAgonie() : FMath::Max(0.1f, Ligne.reapparition_police_s);
	GetWorld()->GetTimerManager().SetTimer(DelaiATerre, this, &UHotPointSante::SurDelaiATerre, Delai, false);
	DebutATerreS = SanHeureServeur(GetWorld());
	FinATerreS = DebutATerreS + Delai;
	NbGestesEnCours = 0;
	bMortDifferee = false;
	bMortParAbandon = false;

	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->DiffuserMisATerre(GetOwner(), Auteur);
	}
}

bool UHotPointSante::ServeurRelever(AActor* Sauveur)
{
	if (!GetOwner()->HasAuthority() || !PeutEtreRelevePar(Sauveur))
	{
		return false;
	}
	Relever(Sauveur, Ligne.sante_releve_allie);
	return true;
}

void UHotPointSante::Relever(AActor* Sauveur, float NouvelleSante)
{
	GetWorld()->GetTimerManager().ClearTimer(DelaiATerre);
	Sante = FMath::Clamp(NouvelleSante, 1.f, GetSanteMax());
	bATerre = false;
	FinATerreS = 0.0;
	DebutATerreS = 0.0;
	bMortDifferee = false;
	if (bMort)
	{
		bMort = false;
		ServeurDefinirIntouchable(false, TEXT("MORT"));
	}
	AppliquerPosture();

	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->DiffuserReleve(GetOwner(), Sauveur);
	}
}

void UHotPointSante::ServeurDefinirIntouchable(bool bOui, FName Raison)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	const FName Laquelle = Raison.IsNone() ? FName(TEXT("AUTRE")) : Raison;
	if (bOui)
	{
		RaisonsIntouchable.Add(Laquelle);
	}
	else
	{
		RaisonsIntouchable.Remove(Laquelle);
	}
	bIntouchable = RaisonsIntouchable.Num() > 0;
}

float UHotPointSante::ServeurSoigner(float Points, AActor* Source)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || bATerre || Points <= 0.f)
	{
		return 0.f;
	}
	const float Avant = Sante;
	Sante = FMath::Min(GetSanteMax(), Sante + Points);
	return Sante - Avant;
}

void UHotPointSante::ServeurRemettreDebout(float NouvelleSante, AActor* Sauveur, bool bDiffuserReleve)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	if (bDiffuserReleve)
	{
		Relever(Sauveur, NouvelleSante);
		return;
	}
	GetWorld()->GetTimerManager().ClearTimer(DelaiATerre);
	Sante = FMath::Clamp(NouvelleSante, 1.f, GetSanteMax());
	bATerre = false;
	FinATerreS = 0.0;
	DebutATerreS = 0.0;
	bMortDifferee = false;
	if (bMort)
	{
		bMort = false;
		ServeurDefinirIntouchable(false, TEXT("MORT"));
	}
	AppliquerPosture();
}

void UHotPointSante::ServeurGesteCommence()
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		++NbGestesEnCours;
	}
}

void UHotPointSante::ServeurGesteFini()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	NbGestesEnCours = FMath::Max(0, NbGestesEnCours - 1);
	// le délai est tombé pendant le geste, et le geste n'a pas relevé le corps : la mort tombe maintenant
	if (NbGestesEnCours == 0 && bMortDifferee && bATerre && !bMort)
	{
		bMortDifferee = false;
		Mourir();
	}
}

bool UHotPointSante::ServeurAbandonner()
{
	if (const auto* Agent = AHotPointEtatJoueur::De(GetOwner()); Agent && Agent->GetService().FinS >= 0.f) { return false; }
	if (!GetOwner() || !GetOwner()->HasAuthority() || !bATerre || bMort)
	{
		return false;
	}
	GetWorld()->GetTimerManager().ClearTimer(DelaiATerre);
	bMortDifferee = false;
	bMortParAbandon = true;
	Mourir();
	return true;
}

void UHotPointSante::SurDelaiATerre()
{
	if (!GetOwner()->HasAuthority() || !bATerre || bMort)
	{
		return;
	}
	if (Agonise())
	{
		// 02.7 : un geste commencé avant la fin (relève) va au bout : la mort attend (ServeurGesteFini)
		if (NbGestesEnCours > 0)
		{
			bMortDifferee = true;
			FinATerreS = 0.0;
			return;
		}
		Mourir();
		return;
	}
	Reapparaitre();
}

bool UHotPointSante::Agonise() const
{
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(GetOwner());
	return bAgonie || !(Etat && Etat->GetEquipe() == EHotPointEquipe::Police);
}

void UHotPointSante::Mourir()
{
	// Une mise hors de combat en service ne produit ni mort, ni sac, ni perte de place.
	if (const auto* Agent = AHotPointEtatJoueur::De(GetOwner()); Agent && Agent->GetService().FinS >= 0.f)
	{
		Relever(nullptr, GetSanteMax());
		return;
	}
	// 02.2 : le corps reste à terre (mort) ; la vie perdue et la réapparition sont décidées par qui écoute OnMort (le joueur de la base :
	// UHotPointJoueurPackSysteme, qui passe par les règles de partie)
	bMort = true;
	FinATerreS = 0.0;
	Sante = 0.f;
	ServeurDefinirIntouchable(true, TEXT("MORT"));
	OnMort.Broadcast(this, AuteurATerre.Get());

	// l'ancien personnage n'a pas de règles de partie qui écoutent : un joueur revient avec un nouveau personnage (son sac reste 4 min là
	// où il est mort, sa poche sûre le suit) ; un corps sans joueur reste mort au sol
	APawn* Pion = Cast<APawn>(GetOwner());
	if (!bAgonie && Pion && Cast<APlayerController>(Pion->GetController()) && GetWorld()->GetAuthGameMode())
	{
		UHotPointSac* Sac = UHotPointSac::De(Pion);
		UHotPointSacs* Sacs = UHotPointSacs::Get(this);
		if (Sac && Sacs)
		{
			Sac->ServeurLacher(EHotPointChuteSac::Tue);
			FHotPointContenuSac Garde;
			Garde.PocheSure = Sac->GetContenu().PocheSure;
			Sacs->GarderPourJoueur(Pion->GetPlayerState(), Garde);
		}
		GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UHotPointSante::Reapparaitre);
	}
}

void UHotPointSante::Reapparaitre()
{
	if (const auto* Agent = AHotPointEtatJoueur::De(GetOwner()); Agent && Agent->GetService().FinS >= 0.f)
	{
		Relever(nullptr, GetSanteMax());
		return;
	}
	APawn* Pion = Cast<APawn>(GetOwner());
	AController* Controleur = Pion ? Pion->GetController() : nullptr;
	AGameModeBase* Mode = GetWorld()->GetAuthGameMode();
	if (!Controleur || !Mode)
	{
		// personne pour le faire réapparaître (policier IA, essai sans contrôleur) : il se relève avec toute sa santé
		Relever(nullptr, GetSanteMax());
		return;
	}
	// un nouveau personnage au point de départ (le commissariat viendra plus tard) ; l'ancien disparaît. Plus rien de « this » après Destroy
	Controleur->UnPossess();
	Pion->Destroy();
	Mode->RestartPlayer(Controleur);
}

// ============================================================================================================
// Posture (serveur et clients)
// ============================================================================================================

void UHotPointSante::OnRep_ATerre()
{
	AppliquerPosture();
}

void UHotPointSante::SurAtterrissage(const FHitResult& Touche)
{
	if (bATerre)
	{
		AppliquerPosture();
	}
}

void UHotPointSante::AppliquerPosture()
{
	// S5 (fiche T08a, « Blessés ») : à terre, le personnage n'est plus figé ni pivoté de 90° : il rampe lentement (vitesses d'Arrestation.csv,
	// décidées par le composant de mouvement de Prison, chez le joueur ET sur le serveur) et son corps joue les gestes du pack IRAP
	// (Prison/HotPointBlessure). La santé ne coupe donc plus le déplacement et ne pivote plus le mannequin ; relevé, elle rend seulement un
	// déplacement resté coupé (personnage posé sans contrôleur : T05a.ATerre), comme avant ; l'arrestation le recoupe s'il est menotté
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Mouvement = Perso ? Perso->GetCharacterMovement() : nullptr;
	if (bATerre)
	{
		// 02.6 (30/11 soir) : le joueur de la base, à terre, RAMPE : sa vitesse est bornée par Player/HotPointATerrePack (serveur et
		// joueur, avant chaque pas) ; la coupure du déplacement de 02.2 est retirée. Mort : le déplacement est coupé (Prison/HotPointBlessure)
		return;
	}
	if (Mouvement && Mouvement->MovementMode == MOVE_None && !Perso->GetAttachParentActor())
	{
		Mouvement->SetMovementMode(MOVE_Walking);
	}
}
