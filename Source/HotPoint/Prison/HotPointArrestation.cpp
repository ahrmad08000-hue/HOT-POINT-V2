// Le composant d'arrestation d'un personnage : voir HotPointArrestation.h

#include "Prison/HotPointArrestation.h"
#include "Mecaniques/HotPointAnnonce.h"
#include "Player/HotPointJoueurPack.h"
#include "Prison/HotPointBlessure.h"
// S4 scène de crime : son code n'est pas encore enregistré sur la branche (11/11) : le branchement n'existe que s'il est là
#if __has_include("Crime/HotPointIndices.h")
#include "Crime/HotPointIndices.h"
#define HOTPOINT_AVEC_INDICES 1
#else
#define HOTPOINT_AVEC_INDICES 0
#endif
#include "Prison/HotPointPrison.h"
#include "Prison/HotPointCellule.h"
#include "Prison/HotPointMouvement.h"
#include "Prison/HotPointTableArrestation.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Data/HotPointTablesJeu.h"
#include "Weapons/HotPointArmes.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointSante.h"
#include "HotPoint.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace
{
	/** La raison d'être intouchable posée par les menottes (la santé en garde plusieurs : protection du commissariat, militaires) */
	const FName ArrRaisonMenotte(TEXT("MENOTTE"));
	const FName ArrRaisonCellule(TEXT("CELLULE"));
	/** Un facteur de vitesse reste entre 10 % et 100 % : rien n'arrête un personnage, rien ne le fait aller plus vite que sa course */
	float ArrBornerFacteur(float Facteur)
	{
		return FMath::Clamp(Facteur, 0.1f, 1.f);
	}

	/** Recul maximal de la vue d'un client si Tir.csv manque [s] (la valeur du CSV de T05b) */
	constexpr double ArrRembobinageParDefautS = 0.3;

	const AHotPointEtatJoueur* ArrEtatDe(const AActor* Acteur)
	{
		return Acteur ? AHotPointEtatJoueur::De(Acteur) : nullptr;
	}

	bool ArrEstATerre(const AActor* Acteur)
	{
		const UHotPointSante* Sante = Acteur ? Acteur->FindComponentByClass<UHotPointSante>() : nullptr;
		return Sante && Sante->EstATerre();
	}

	bool ArrEstImmobilise(const AActor* Acteur)
	{
		const UHotPointArrestation* Arrestation = Acteur ? Acteur->FindComponentByClass<UHotPointArrestation>() : nullptr;
		return Arrestation && Arrestation->EstImmobilise();
	}

	/** À pied : ni assis dans une voiture (attaché, caché), ni en l'air hors d'un saut sans fin */
	bool ArrEstAPied(const AActor* Acteur)
	{
		// (08.15 : une voiture conduite n'est pas « à pied »)
		return Acteur && !Acteur->IsA<AHotPointVoiture>() && !Acteur->GetAttachParentActor() && !Acteur->IsHidden();
	}

	/** Un policier à moins de cette distance de l'arrêté à la confirmation l'a « gardé » (GAME_DESIGN §8 : prime partagée) [cm] */
	constexpr float ArrGardeCm = 2000.f;

	UHotPointBlessure* ArrBlessure(const AActor* Acteur)
	{
		return Acteur ? Acteur->FindComponentByClass<UHotPointBlessure>() : nullptr;
	}

	UHotPointSante* ArrSante(const AActor* Acteur)
	{
		return Acteur ? Acteur->FindComponentByClass<UHotPointSante>() : nullptr;
	}

	/** « 4 » ou « 3,5 » (à la française) */
	FString ArrSecondes(float S)
	{
		return FMath::IsNearlyEqual(S, FMath::RoundToFloat(S)) ? FString::Printf(TEXT("%.0f"), S) : FString::Printf(TEXT("%.1f"), S).Replace(TEXT("."), TEXT(","));
	}
}

UHotPointArrestation::UHotPointArrestation()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHotPointArrestation::BeginPlay()
{
	Super::BeginPlay();
	// un personnage qui arrive (réapparition, nouveau joueur) prend la version de la partie
	if (EstServeur())
	{
		if (const UHotPointPrison* Prison = UHotPointPrison::Get(this))
		{
			Version = Prison->GetVersion();
		}
	}
}

void UHotPointArrestation::EndPlay(const EEndPlayReason::Type Raison)
{
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuteurPlaque);
		Monde->GetTimerManager().ClearTimer(MinuteurSurPlace);
	}
	Super::EndPlay(Raison);
}

void UHotPointArrestation::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointArrestation, Version);
	DOREPLIFETIME(UHotPointArrestation, bObjetLourd);
	DOREPLIFETIME(UHotPointArrestation, FacteurObjetLourd);
	DOREPLIFETIME(UHotPointArrestation, FacteurArme);
	DOREPLIFETIME(UHotPointArrestation, Etat);
	DOREPLIFETIME(UHotPointArrestation, FinPlaqueS);
	DOREPLIFETIME(UHotPointArrestation, FinProtectionS);
	DOREPLIFETIME(UHotPointArrestation, FinSurPlaceS);
	DOREPLIFETIME(UHotPointArrestation, FinCelluleS);
	DOREPLIFETIME_CONDITION(UHotPointArrestation, CrochetCrans, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointArrestation, CrochetClicS, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointArrestation, CrochetRepriseS, COND_OwnerOnly);
	DOREPLIFETIME(UHotPointArrestation, DebutSurPlaceS);
	DOREPLIFETIME(UHotPointArrestation, bMenotteDepuisSol);
	DOREPLIFETIME(UHotPointArrestation, bLiberable);
	DOREPLIFETIME(UHotPointArrestation, bParMilitaires);
}

bool UHotPointArrestation::EstServeur() const
{
	const AActor* Proprietaire = GetOwner();
	return Proprietaire && Proprietaire->HasAuthority();
}

double UHotPointArrestation::HeureServeur() const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return 0.0;
	}
	const AGameStateBase* EtatPartie = Monde->GetGameState();
	return EtatPartie ? EtatPartie->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
}

bool UHotPointArrestation::Ligne(FHotPointLigneArrestation& LigneOut) const
{
	return HotPointTableArrestation::Trouver(GetVersion(), LigneOut);
}

// ============================================================================================================
// Lot 1 : version et vitesse
// ============================================================================================================

FName UHotPointArrestation::GetVersion() const
{
	return Version.IsNone() ? HotPointTableArrestation::VersionParDefaut() : Version;
}

float UHotPointArrestation::GetFacteurVitesse() const
{
	return (bObjetLourd ? ArrBornerFacteur(FacteurObjetLourd) : 1.f) * ArrBornerFacteur(FacteurArme);
}

void UHotPointArrestation::ServeurDefinirVersion(FName NouvelleVersion)
{
	if (EstServeur() && HotPointTableArrestation::EstVersion(NouvelleVersion))
	{
		Version = NouvelleVersion;
	}
}

void UHotPointArrestation::ServeurDefinirObjetLourd(bool bPorte, float Facteur)
{
	if (EstServeur())
	{
		bObjetLourd = bPorte;
		FacteurObjetLourd = bPorte ? ArrBornerFacteur(Facteur) : 1.f;
	}
}

void UHotPointArrestation::ServeurDefinirFacteurArme(float Facteur)
{
	if (EstServeur())
	{
		FacteurArme = ArrBornerFacteur(Facteur);
	}
}

// ============================================================================================================
// Lot 2 : les questions
// ============================================================================================================

bool UHotPointArrestation::EstProtege() const
{
	return Etat == EHotPointEtatArrestation::Libre && FinProtectionS > 0.0 && HeureServeur() < FinProtectionS;
}

bool UHotPointArrestation::PolicierEtCibleValides(const AActor* Policier, FString* Raison) const
{
	const AActor* Cible = GetOwner();
	auto Non = [Raison](const TCHAR* Pourquoi)
	{
		if (Raison)
		{
			*Raison = Pourquoi;
		}
		return false;
	};
	if (!Policier || !Cible || Policier == Cible)
	{
		return Non(TEXT("personne"));
	}
	const AHotPointEtatJoueur* EtatPolicier = ArrEtatDe(Policier);
	if (!EtatPolicier || EtatPolicier->GetEquipe() != EHotPointEquipe::Police)
	{
		return Non(TEXT("pas un policier"));
	}
	if (!ArrEstAPied(Policier) || ArrEstATerre(Policier) || ArrEstImmobilise(Policier))
	{
		return Non(TEXT("policier en voiture ou à terre"));
	}
	// seul un recherché se plaque et se menotte (GAME_DESIGN §8) : jamais un policier, jamais un civil
	const AHotPointEtatJoueur* EtatCible = ArrEtatDe(Cible);
	if (!EtatCible || !EtatCible->EstRecherche())
	{
		return Non(TEXT("pas recherché"));
	}
	if (!ArrEstAPied(Cible))
	{
		return Non(TEXT("en voiture"));
	}
	return true;
}

bool UHotPointArrestation::PeutEtrePlaquePar(const AActor* Policier, bool bDistance, FString* Raison) const
{
	if (!PolicierEtCibleValides(Policier, Raison))
	{
		return false;
	}
	auto Non = [Raison](const TCHAR* Pourquoi)
	{
		if (Raison)
		{
			*Raison = Pourquoi;
		}
		return false;
	};
	if (Etat != EHotPointEtatArrestation::Libre)
	{
		return Non(TEXT("déjà plaqué ou menotté"));
	}
	if (ArrEstATerre(GetOwner()))
	{
		return Non(TEXT("à terre"));
	}
	if (EstProtege())
	{
		return Non(TEXT("protégé"));
	}
	// A20 : pendant l'escalade, il n'est plus au sol (accroupi ou couché, il se plaque)
	const ACharacter* Perso = Cast<ACharacter>(GetOwner());
	const UHotPointMouvement* Mouvement = Perso ? Cast<UHotPointMouvement>(Perso->GetCharacterMovement()) : nullptr;
	if (Mouvement && (Mouvement->EstEnEscalade() || (Perso->GetLocalRole() == ROLE_SimulatedProxy && Perso->GetCharacterMovement()->MovementMode == MOVE_Flying)))
	{
		return Non(TEXT("en train de grimper"));
	}
	FHotPointLigneArrestation L;
	if (!Ligne(L))
	{
		return Non(TEXT("Arrestation.csv manque"));
	}
	if (bDistance && FVector::Dist(Policier->GetActorLocation(), GetOwner()->GetActorLocation()) > L.plaquage_portee_m * 100.f)
	{
		return Non(TEXT("trop loin"));
	}
	return true;
}

bool UHotPointArrestation::PeutEtreMenottePar(const AActor* Policier, FString* Raison) const
{
	if (!PolicierEtCibleValides(Policier, Raison))
	{
		return false;
	}
	// plaqué, ou à terre (mis à terre par n'importe qui : police, bandit, PNJ qui riposte ; décision « comme un vrai criminel »)
	const bool bTenu = Etat == EHotPointEtatArrestation::Plaque || (Etat == EHotPointEtatArrestation::Libre && ArrEstATerre(GetOwner()));
	if (!bTenu && Raison)
	{
		*Raison = TEXT("ni plaqué ni à terre");
	}
	return bTenu;
}

bool UHotPointArrestation::PeutEtreLiberePar(const AActor* Voleur, bool bDistance, FString* Raison) const
{
	auto Non = [Raison](const TCHAR* Pourquoi)
	{
		if (Raison)
		{
			*Raison = Pourquoi;
		}
		return false;
	};
	const AActor* Arrete = GetOwner();
	if (!Voleur || !Arrete || Voleur == Arrete)
	{
		return Non(TEXT("personne"));
	}
	if (Etat != EHotPointEtatArrestation::Menotte)
	{
		return Non(TEXT("pas menotté"));
	}
	if (!bLiberable)
	{
		return Non(TEXT("arrêté par les militaires"));
	}
	// n'importe quel voleur, allié ou inconnu (GAME_DESIGN §9) ; jamais un policier
	const AHotPointEtatJoueur* EtatVoleur = ArrEtatDe(Voleur);
	if (!EtatVoleur || EtatVoleur->GetEquipe() != EHotPointEquipe::Bandit)
	{
		return Non(TEXT("pas un voleur"));
	}
	if (!ArrEstAPied(Voleur) || ArrEstATerre(Voleur) || ArrEstImmobilise(Voleur))
	{
		return Non(TEXT("voleur en voiture, à terre ou tenu"));
	}
	FHotPointLigneArrestation L;
	if (!Ligne(L))
	{
		return Non(TEXT("Arrestation.csv manque"));
	}
	// la portée se mesure entre les pieds (le menotté est à genoux, le voleur debout) ; 30 cm de marge pour le retard du réseau
	if (bDistance && FVector::Dist2D(Voleur->GetActorLocation(), Arrete->GetActorLocation()) > L.liberation_portee_m * 100.f + 30.f)
	{
		return Non(TEXT("trop loin"));
	}
	return true;
}

FHotPointInfoInteraction UHotPointArrestation::InfoInteraction(const AActor* Autre) const
{
	FHotPointInfoInteraction Info;
	FHotPointLigneArrestation L;
	if (!Ligne(L))
	{
		return Info;
	}
	// la portée : sur les positions actuelles pour l'affichage et pour un joueur sans retard (hôte, IA) ; pour la demande d'un client,
	// le serveur la mesure lui-même sur la position rejouée (ServeurPlaquer), sinon un plaquage vu au contact serait souvent refusé
	const APawn* PionAutre = Cast<APawn>(Autre);
	const bool bDistance = !EstServeur() || (PionAutre && PionAutre->IsLocallyControlled());
	if (PeutEtrePlaquePar(Autre, bDistance))
	{
		Info.bDisponible = true;
		Info.Message = FText::FromString(TEXT("E — Plaquer"));
		Info.DureeMaintienS = 0.f;
	}
	else if (PeutEtreMenottePar(Autre))
	{
		Info.bDisponible = true;
		Info.Message = FText::FromString(FString::Printf(TEXT("E — Menotter (%s s)"), *ArrSecondes(L.menottes_s)));
		Info.DureeMaintienS = L.menottes_s;
	}
	else if (PeutEtreLiberePar(Autre, true))
	{
		Info.bDisponible = true;
		Info.Message = FText::FromString(FString::Printf(TEXT("E — Libérer (%s s)"), *ArrSecondes(L.liberation_s)));
		Info.DureeMaintienS = L.liberation_s;
	}
	return Info;
}

// ============================================================================================================
// Lot 2 : serveur
// ============================================================================================================

bool UHotPointArrestation::ServeurInteragir(AActor* Policier, double TempsVue)
{
	if (!EstServeur())
	{
		return false;
	}
	if (PeutEtreLiberePar(Policier, false))
	{
		return ServeurLibererPar(Policier);
	}
	if (PeutEtreMenottePar(Policier))
	{
		return ServeurMenotter(Policier);
	}
	if (!PeutEtrePlaquePar(Policier, true)) return false;
	return UHotPointAnnonceAttaque::Preparer(Policier, TEXT("PLAQUAGE"),
		[Cible = MakeWeakObjectPtr(this), Agent = MakeWeakObjectPtr(Policier)]()
		{
			if (Cible.IsValid() && Agent.IsValid() && Cible->PeutEtrePlaquePar(Agent.Get(), true))
				Cible->ServeurPlaquer(Agent.Get(), Agent->GetWorld()->GetTimeSeconds());
		});
}

bool UHotPointArrestation::ServeurPlaquer(AActor* Policier, double TempsVue)
{
	return ServeurPlaquerAvec(Policier, TempsVue, -1.f, -1.f, -1.f);
}

bool UHotPointArrestation::ServeurPlaquerAvec(AActor* Policier, double TempsVue, float PorteeCm, float AuSolS, float ProtectionS)
{
	UWorld* Monde = GetWorld();
	AActor* Cible = GetOwner();
	UHotPointPrison* Prison = UHotPointPrison::Get(this);
	if (!EstServeur() || !Monde || !Cible)
	{
		return false;
	}
	FString Raison;
	FHotPointLigneArrestation L;
	if (!PeutEtrePlaquePar(Policier, false, &Raison) || !Ligne(L))
	{
		if (Prison)
		{
			Prison->SignalerRefus(Policier, Cible, FString::Printf(TEXT("plaquage : %s"), Raison.IsEmpty() ? TEXT("Arrestation.csv manque") : *Raison));
		}
		return false;
	}

	// la distance à l'instant où le policier voyait la cible (historique de T05b), bornée comme un tir : un client ne recule pas plus
	const double Maintenant = Monde->GetTimeSeconds();
	FHotPointLigneTir Tir;
	const double RembobinageMax = HotPointTablesJeu::TrouverTir(Tir) ? Tir.rembobinage_max_s : ArrRembobinageParDefautS;
	const double Instant = FMath::Clamp(TempsVue, Maintenant - RembobinageMax, Maintenant);
	const UHotPointArmes* Historique = Cible->FindComponentByClass<UHotPointArmes>();
	const UHotPointTirPack* HistoriquePack = Cible->FindComponentByClass<UHotPointTirPack>();
	const FVector PositionVue = Historique ? Historique->PositionA(Instant) : HistoriquePack ? HistoriquePack->PositionA(Instant) : Cible->GetActorLocation();
	const float Distance = static_cast<float>(FVector::Dist(Policier->GetActorLocation(), PositionVue));
	const float Portee = PorteeCm > 0.f ? PorteeCm : L.plaquage_portee_m * 100.f;
	const float AuSol = AuSolS > 0.f ? AuSolS : L.plaquage_au_sol_s;
	if (Distance > Portee)
	{
		if (Prison)
		{
			Prison->SignalerRefus(Policier, Cible, FString::Printf(TEXT("plaquage : trop loin (%.0f cm à l'instant vu, il y a %.0f ms ; portée %.0f cm)"), Distance, (Maintenant - Instant) * 1000.0, Portee));
		}
		return false;
	}

	Etat = EHotPointEtatArrestation::Plaque;
	FinPlaqueS = HeureServeur() + AuSol;
	FinProtectionS = 0.0;
	ProtectionApresPlaque = ProtectionS;
	Plaqueur = Policier;
	// le corps tombe : plaqué de dos, sur le ventre ; de face, sur le dos (comme une balle, HotPointBlessure)
	if (UHotPointBlessure* Blessure = ArrBlessure(Cible))
	{
		Blessure->ServeurChute(Policier);
	}
	AppliquerPosture();
	Monde->GetTimerManager().SetTimer(MinuteurPlaque, this, &UHotPointArrestation::SurFinPlaque, FMath::Max(0.1f, AuSol), false);
	UE_LOG(LogHotPoint, Display, TEXT("Arrestation : %s plaque %s (%.0f cm à l'instant vu)"), *Policier->GetName(), *Cible->GetName(), Distance);
	if (Prison)
	{
		Prison->SignalerPlaque(Cible, Policier);
	}
	return true;
}

void UHotPointArrestation::SurFinPlaque()
{
	if (!EstServeur() || Etat != EHotPointEtatArrestation::Plaque)
	{
		return;
	}
	FHotPointLigneArrestation L;
	const float Protection = ProtectionApresPlaque >= 0.f ? ProtectionApresPlaque : (Ligne(L) ? L.protection_plaquage_s : 5.f);
	Etat = EHotPointEtatArrestation::Libre;
	FinPlaqueS = 0.0;
	FinProtectionS = HeureServeur() + Protection;
	if (UHotPointBlessure* Blessure = ArrBlessure(GetOwner()))
	{
		Blessure->ServeurRelevement(false);
	}
	AppliquerPosture();
	if (UHotPointPrison* Prison = UHotPointPrison::Get(this))
	{
		Prison->SignalerPlaquageSansArrestation(GetOwner(), Plaqueur.Get());
	}
}

bool UHotPointArrestation::ServeurMenotter(AActor* Policier, bool bPeutEtreLibere)
{
	UWorld* Monde = GetWorld();
	AActor* Cible = GetOwner();
	FString Raison;
	FHotPointLigneArrestation L;
	if (!EstServeur() || !Monde || !Cible || !PeutEtreMenottePar(Policier, &Raison) || !Ligne(L))
	{
		if (UHotPointPrison* Prison = UHotPointPrison::Get(this))
		{
			Prison->SignalerRefus(Policier, Cible, FString::Printf(TEXT("menottes : %s"), *Raison));
		}
		return false;
	}

	// l'arrestation : le bandit reste menotté sur place, à genoux, 2 min 30 (GAME_DESIGN §8 et §9, décision du créateur du 08/11),
	// intouchable ; un voleur peut le libérer ; sinon il succombe
	Monde->GetTimerManager().ClearTimer(MinuteurPlaque);
	bMenotteDepuisSol = Etat == EHotPointEtatArrestation::Plaque || ArrEstATerre(Cible);
	Etat = EHotPointEtatArrestation::Menotte;
	FinPlaqueS = 0.0;
	FinProtectionS = 0.0;
	DebutSurPlaceS = HeureServeur();
	FinSurPlaceS = DebutSurPlaceS + L.arrete_sur_place_s;
	bLiberable = bPeutEtreLibere;
	Menotteur = Policier;
	if (UHotPointSante* Sante = ArrSante(Cible))
	{
		// à terre : il passe à genoux, sans « relevé » ; plus aucun dégât ne compte
		if (Sante->EstATerre())
		{
			Sante->ServeurRemettreDebout(FMath::Max(1.f, Sante->GetSante()), nullptr, false);
		}
		Sante->ServeurDefinirIntouchable(true, ArrRaisonMenotte);
	}
	if (UHotPointBlessure* Blessure = ArrBlessure(Cible))
	{
		Blessure->ServeurDefinirTenu(false);
	}
	AppliquerPosture();
	Monde->GetTimerManager().SetTimer(MinuteurSurPlace, this, &UHotPointArrestation::SurFinSurPlace, FMath::Max(0.1f, L.arrete_sur_place_s), false);
	UE_LOG(LogHotPoint, Display, TEXT("Arrestation : %s arrête %s"), *Policier->GetName(), *Cible->GetName());

	// Core : l'arrestation (le moment des menottes). La chaleur, la prime, l'équipement qui tombe attendent la confirmation
	// (OnArrestationConfirmee, fin des 2 min 30) : un arrêté libéré reste recherché (GAME_DESIGN §9)
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->DiffuserArrestation(Policier, Cible);
	}
	return true;
}

void UHotPointArrestation::ServeurMenotterParMilitaires(AActor* Militaire)
{
	UWorld* Monde = GetWorld();
	AActor* Cible = GetOwner();
	if (!EstServeur() || !Monde || !Cible || Etat == EHotPointEtatArrestation::Succombe || Etat == EHotPointEtatArrestation::Cellule || bParMilitaires)
	{
		return;
	}
	// hors de la partie (GAME_DESIGN §1 et §9) : à genoux, menotté, sans compte à rebours ni libération ; ni saisie ni confirmation ici
	// (les militaires arrêtent aussi les policiers ; les sacs écoutent le même événement)
	Monde->GetTimerManager().ClearTimer(MinuteurPlaque);
	Monde->GetTimerManager().ClearTimer(MinuteurSurPlace);
	bMenotteDepuisSol = Etat == EHotPointEtatArrestation::Plaque || ArrEstATerre(Cible);
	Etat = EHotPointEtatArrestation::Menotte;
	bParMilitaires = true;
	bLiberable = false;
	FinPlaqueS = 0.0;
	FinProtectionS = 0.0;
	DebutSurPlaceS = HeureServeur();
	FinSurPlaceS = 0.0;
	Menotteur = Militaire;
	if (UHotPointSante* Sante = ArrSante(Cible))
	{
		if (Sante->EstATerre())
		{
			Sante->ServeurRemettreDebout(FMath::Max(1.f, Sante->GetSante()), nullptr, false);
		}
		Sante->ServeurDefinirIntouchable(true, ArrRaisonMenotte);
	}
	if (UHotPointBlessure* Blessure = ArrBlessure(Cible))
	{
		Blessure->ServeurDefinirTenu(false);
	}
	AppliquerPosture();
	UE_LOG(LogHotPoint, Display, TEXT("Arrestation : %s arrêté par les militaires (%s) : à genoux, hors de la partie"), *Cible->GetName(), *GetNameSafe(Militaire));
}

bool UHotPointArrestation::ServeurLibererPar(AActor* Voleur)
{
	AActor* Arrete = GetOwner();
	FString Raison;
	FHotPointLigneArrestation L;
	if (!EstServeur() || !Arrete || !PeutEtreLiberePar(Voleur, true, &Raison) || !Ligne(L))
	{
		if (UHotPointPrison* Prison = UHotPointPrison::Get(this))
		{
			Prison->SignalerRefus(Voleur, Arrete, FString::Printf(TEXT("libération : %s"), Raison.IsEmpty() ? TEXT("Arrestation.csv manque") : *Raison));
		}
		return false;
	}
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuteurSurPlace);
	}
	// l'arrestation est annulée : relevé avec 50, garde ce qui est sur lui, reste recherché, 10 s sans plaquage (GAME_DESIGN §9)
	Etat = EHotPointEtatArrestation::Libre;
	FinSurPlaceS = 0.0;
	DebutSurPlaceS = 0.0;
	FinProtectionS = HeureServeur() + L.liberation_protection_s;
	Plaqueur.Reset();
	Menotteur.Reset();
	if (UHotPointSante* Sante = ArrSante(Arrete))
	{
		Sante->ServeurDefinirIntouchable(false, ArrRaisonMenotte);
		Sante->ServeurRemettreDebout(L.liberation_sante, Voleur, false);
	}
	if (UHotPointBlessure* Blessure = ArrBlessure(Arrete))
	{
		Blessure->ServeurRelevement(true);
	}
	AppliquerPosture();
	UE_LOG(LogHotPoint, Display, TEXT("Arrestation : %s libère %s"), *Voleur->GetName(), *Arrete->GetName());
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->DiffuserLiberation(Arrete);
	}
	if (UHotPointPrison* Prison = UHotPointPrison::Get(this))
	{
		Prison->SignalerLiberation(Arrete, Voleur);
	}
	return true;
}

TArray<AActor*> UHotPointArrestation::Gardiens() const
{
	TArray<AActor*> Liste;
	for (const TWeakObjectPtr<AActor>& Qui : { Plaqueur, Menotteur })
	{
		if (Qui.IsValid())
		{
			Liste.AddUnique(Qui.Get());
		}
	}
	if (const UWorld* Monde = GetWorld())
	{
		for (TActorIterator<APawn> It(Monde); It; ++It)
		{
			const AHotPointEtatJoueur* E = ArrEtatDe(*It);
			if (E && E->GetEquipe() == EHotPointEquipe::Police && *It != GetOwner() && !It->GetAttachParentActor()
				&& FVector::Dist(It->GetActorLocation(), GetOwner()->GetActorLocation()) <= ArrGardeCm)
			{
				Liste.AddUnique(*It);
			}
		}
	}
	return Liste;
}

void UHotPointArrestation::ServeurSuccomber()
{
	AActor* Arrete = GetOwner();
	if (!EstServeur() || !Arrete || Etat != EHotPointEtatArrestation::Menotte || bParMilitaires)
	{
		return;
	}
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuteurSurPlace);
	}
	const TArray<AActor*> Policiers = Gardiens();
	// décision du créateur (11/11) : la police saisit 90 % de son butin ; il garde 10 % et ses armes équipées ; rien ne tombe au sol
	UHotPointPrison* PrisonSaisie = UHotPointPrison::Get(this);
	const int32 ValeurSaisie = PrisonSaisie ? PrisonSaisie->SaisirALaConfirmation(Arrete) : 0;
	Etat = EHotPointEtatArrestation::Succombe;
	FinSurPlaceS = 0.0;
	AppliquerPosture();
	if (UHotPointBlessure* Blessure = ArrBlessure(Arrete))
	{
		Blessure->ServeurMourir();
	}
	// S4 scène de crime : sa marque (craie), puis le drap, la housse et l'enlèvement du corps au passage de la police
#if HOTPOINT_AVEC_INDICES
	if (UHotPointIndices* Indices = UHotPointIndices::Get(this))
	{
		Indices->SignalerMort(Arrete, Arrete->GetActorLocation(), static_cast<float>(Arrete->GetActorRotation().Yaw), TEXT("arrêté"));
	}
#endif
	UE_LOG(LogHotPoint, Display, TEXT("Arrestation : %s succombe ; arrestation confirmée (%d policier(s))"), *Arrete->GetName(), Policiers.Num());
	if (UHotPointPrison* Prison = UHotPointPrison::Get(this))
	{
		Prison->SignalerArrestationConfirmee(Arrete, Policiers, ValeurSaisie);
	}
}

void UHotPointArrestation::ServeurDefinirResteSurPlace(float S)
{
	UWorld* Monde = GetWorld();
	if (!EstServeur() || !Monde || Etat != EHotPointEtatArrestation::Menotte)
	{
		return;
	}
	const float Reste = FMath::Max(0.05f, S);
	FinSurPlaceS = HeureServeur() + Reste;
	Monde->GetTimerManager().SetTimer(MinuteurSurPlace, this, &UHotPointArrestation::SurFinSurPlace, Reste, false);
}

void UHotPointArrestation::SurFinSurPlace()
{
	if (!EstServeur() || Etat != EHotPointEtatArrestation::Menotte)
	{
		return;
	}
	// pas libéré à temps : il part en cellule (T133, GDD maître §5) ; sur une carte sans cellule, il succombe comme avant
	ServeurConfirmerArrestation();
}

void UHotPointArrestation::ServeurConfirmerArrestation()
{
	AActor* Arrete = GetOwner();
	if (!EstServeur() || !Arrete || Etat != EHotPointEtatArrestation::Menotte || bParMilitaires)
	{
		return;
	}
	UHotPointPrison* Prison = UHotPointPrison::Get(this);
	AHotPointCellule* Cellule = Prison ? Prison->GetCellule() : nullptr;
	APawn* Pion = Cast<APawn>(Arrete);
	if (!Cellule || !Pion)
	{
		ServeurSuccomber();
		return;
	}
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuteurSurPlace);
	}
	// les gardiens et la saisie se prennent là où il est arrêté, avant le transfert
	const TArray<AActor*> Policiers = Gardiens();
	const int32 ValeurSaisie = Prison->SaisirALaConfirmation(Arrete);
	if (!Cellule->ServeurEnfermer(Pion))
	{
		ServeurSuccomber();
		return;
	}
	UE_LOG(LogHotPoint, Display, TEXT("Arrestation : %s en cellule ; arrestation confirmée (%d policier(s))"), *Arrete->GetName(), Policiers.Num());
	// l'arrestation compte à l'entrée en cellule, une fois, même s'il s'évade ensuite (GDD maître §8)
	Prison->SignalerArrestationConfirmee(Arrete, Policiers, ValeurSaisie);
}

double UHotPointArrestation::ServeurEnfermer(float DureeS)
{
	UWorld* Monde = GetWorld();
	AActor* Cible = GetOwner();
	if (!EstServeur() || !Monde || !Cible)
	{
		return 0.0;
	}
	Monde->GetTimerManager().ClearTimer(MinuteurPlaque);
	Monde->GetTimerManager().ClearTimer(MinuteurSurPlace);
	Etat = EHotPointEtatArrestation::Cellule;
	FinCelluleS = HeureServeur() + FMath::Max(1.f, DureeS);
	CrochetCrans = 0;
	CrochetClicS = 0.0;
	CrochetRepriseS = HeureServeur() + AHotPointCellule::ReglageCrochet(TEXT("attente_s"), 20.f);
	FinPlaqueS = 0.0;
	FinProtectionS = 0.0;
	FinSurPlaceS = 0.0;
	DebutSurPlaceS = 0.0;
	bLiberable = true;
	Plaqueur.Reset();
	Menotteur.Reset();
	if (UHotPointSante* Sante = ArrSante(Cible))
	{
		if (Sante->EstATerre())
		{
			Sante->ServeurRemettreDebout(FMath::Max(1.f, Sante->GetSante()), nullptr, false);
		}
		Sante->ServeurDefinirIntouchable(true, ArrRaisonCellule);
		Sante->ServeurDefinirIntouchable(false, ArrRaisonMenotte);
	}
	if (UHotPointBlessure* Blessure = ArrBlessure(Cible))
	{
		Blessure->ServeurDefinirTenu(false);
	}
	AppliquerPosture();
	return FinCelluleS;
}

void UHotPointArrestation::ServeurDefinirCrochet(int32 Crans, double ClicS, double RepriseS)
{
	if (EstServeur())
	{
		CrochetCrans = static_cast<uint8>(FMath::Clamp(Crans, 0, 255));
		CrochetClicS = ClicS;
		CrochetRepriseS = RepriseS;
		GetOwner()->ForceNetUpdate();
	}
}

void UHotPointArrestation::ServerCrocheter_Implementation(double HeureS)
{
	const UHotPointPrison* Prison = UHotPointPrison::Get(this);
	if (AHotPointCellule* Cellule = Prison ? Prison->GetCellule() : nullptr)
	{
		Cellule->ServeurCrocheter(Cast<APawn>(GetOwner()), HeureS);
	}
}

void UHotPointArrestation::ServeurProteger(float S)
{
	if (EstServeur() && Etat == EHotPointEtatArrestation::Libre)
	{
		FinProtectionS = FMath::Max(FinProtectionS, HeureServeur() + S);
	}
}

void UHotPointArrestation::ServeurLiberer()
{
	if (!EstServeur())
	{
		return;
	}
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuteurPlaque);
		Monde->GetTimerManager().ClearTimer(MinuteurSurPlace);
	}
	Etat = EHotPointEtatArrestation::Libre;
	FinPlaqueS = 0.0;
	FinProtectionS = 0.0;
	FinSurPlaceS = 0.0;
	FinCelluleS = 0.0;
	DebutSurPlaceS = 0.0;
	bLiberable = true;
	bParMilitaires = false;
	Plaqueur.Reset();
	Menotteur.Reset();
	if (UHotPointSante* Sante = ArrSante(GetOwner()))
	{
		Sante->ServeurDefinirIntouchable(false, ArrRaisonMenotte);
		Sante->ServeurDefinirIntouchable(false, ArrRaisonCellule);
	}
	AppliquerPosture();
}

// ============================================================================================================
// La posture (serveur et clients)
// ============================================================================================================

void UHotPointArrestation::OnRep_Etat()
{
	AppliquerPosture();
}

void UHotPointArrestation::AppliquerPosture()
{
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	if (!Perso)
	{
		return;
	}
	UCharacterMovementComponent* Mouvement = Perso->GetCharacterMovement();
	if (EstBloqueSurPlace())
	{
		// plaqué, menotté, succombé : plus de déplacement (en l'air : on laisse retomber ; le personnage rappelle cette fonction à chaque
		// image tant qu'il bouge encore). Le corps joue ses gestes par le composant des blessés (S5 : plus de mannequin pivoté de 90°)
		if (Mouvement && !Mouvement->IsFalling() && Mouvement->MovementMode != MOVE_None)
		{
			Mouvement->StopMovementImmediately();
			Mouvement->DisableMovement();
		}
	}
	else if (Mouvement && Mouvement->MovementMode == MOVE_None && ArrEstAPied(Perso))
	{
		// libre : on rend le déplacement coupé par le plaquage ou les menottes (à terre, on rampe : la santé ne le coupe plus)
		Mouvement->SetMovementMode(MOVE_Walking);
	}
}
