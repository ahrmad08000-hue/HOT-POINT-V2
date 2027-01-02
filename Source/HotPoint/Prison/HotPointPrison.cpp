// Le sous-système de l'arrestation : voir HotPointPrison.h

#include "Prison/HotPointPrison.h"
#include "Police/HotPointForces.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointCellule.h"
#include "Prison/HotPointTableArrestation.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Weapons/HotPointSante.h"
#include "HotPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"

namespace
{
	/** L'étiquette d'un acteur de la carte qui marque une planque (en attendant les lieux de la session fouille) */
	const FName PrsEtiquettePlanque(TEXT("Planque"));

	bool PrsEstPolicier(const AActor* Acteur)
	{
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
		return Etat && Etat->GetEquipe() == EHotPointEquipe::Police;
	}

	/** Essai du créateur, en attendant le sac (session sacs) : chaque voleur a une dose de relevage sans fin */
	TAutoConsoleVariable<int32> CVarDosesEssai(TEXT("HotPoint.Blesses.DosesEssai"), 0,
		TEXT("1 : chaque voleur a une dose de relevage sans fin (relever un allié en 2 s, geste d'injection) tant que le sac ne fournit pas les doses. 0 : par défaut."));
}

UHotPointPrison* UHotPointPrison::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointPrison>() : nullptr;
}

bool UHotPointPrison::ShouldCreateSubsystem(UObject* Outer) const
{
	// seulement dans une vraie partie (jeu, jeu dans l'éditeur), comme le canal d'événements de Core
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointPrison::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	HDepart = FGameModeEvents::OnGameModeLogoutEvent().AddUObject(this, &UHotPointPrison::SurDepart);
	// S5 (12/11, note de S10) : les militaires (44:00) arrêtent sans libération possible
	if (UHotPointForces* LesForces = Collection.InitializeDependency<UHotPointForces>())
	{
		Forces = LesForces;
		HMilitaires = LesForces->OnArreteParMilitaires.AddUObject(this, &UHotPointPrison::SurArreteParMilitaires);
	}
}

void UHotPointPrison::SurArreteParMilitaires(APlayerState* EtatJoueur, APawn* Joueur, APawn* Militaire)
{
	if (UHotPointArrestation* Arrestation = Joueur ? Joueur->FindComponentByClass<UHotPointArrestation>() : nullptr)
	{
		Arrestation->ServeurMenotterParMilitaires(Militaire);
	}
}

void UHotPointPrison::Deinitialize()
{
	FGameModeEvents::OnGameModeLogoutEvent().Remove(HDepart);
	if (UHotPointForces* LesForces = Forces.Get())
	{
		LesForces->OnArreteParMilitaires.Remove(HMilitaires);
	}
	Super::Deinitialize();
}

bool UHotPointPrison::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

// ============================================================================================================
// La version (lot 1)
// ============================================================================================================

FName UHotPointPrison::GetVersion() const
{
	return Version.IsNone() ? HotPointTableArrestation::VersionParDefaut() : Version;
}

bool UHotPointPrison::DefinirVersion(FName NouvelleVersion)
{
	UWorld* Monde = GetWorld();
	if (!Monde || !EstServeur())
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Arrestation : version %s demandée par un client : refusée (le serveur décide)"), *NouvelleVersion.ToString());
		return false;
	}
	if (!HotPointTableArrestation::EstVersion(NouvelleVersion))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Arrestation : version inconnue %s (FACILE, MOYEN ou DUR)"), *NouvelleVersion.ToString());
		return false;
	}
	Version = NouvelleVersion;
	for (TActorIterator<APawn> It(Monde); It; ++It)
	{
		if (UHotPointArrestation* Arrestation = It->FindComponentByClass<UHotPointArrestation>())
		{
			Arrestation->ServeurDefinirVersion(Version);
		}
	}
	UE_LOG(LogHotPoint, Display, TEXT("Arrestation : version %s"), *Version.ToString());
	return true;
}

// ============================================================================================================
// Les événements de T08a (serveur)
// ============================================================================================================

void UHotPointPrison::SignalerPlaque(AActor* Bandit, AActor* Policier)
{
	if (EstServeur())
	{
		OnPlaque.Broadcast(Bandit, Policier);
	}
}

void UHotPointPrison::SignalerPlaquageSansArrestation(AActor* Bandit, AActor* Policier)
{
	if (EstServeur())
	{
		OnPlaquageSansArrestation.Broadcast(Bandit, Policier);
	}
}

void UHotPointPrison::SignalerMenottesAnnulees(AActor* Bandit, AActor* Policier, FName Raison)
{
	if (EstServeur())
	{
		UE_LOG(LogHotPoint, Display, TEXT("Arrestation : menottes de %s sur %s annulées (%s)"), Policier ? *Policier->GetName() : TEXT("?"), Bandit ? *Bandit->GetName() : TEXT("?"), *Raison.ToString());
		OnMenottesAnnulees.Broadcast(Bandit, Policier, Raison);
	}
}

void UHotPointPrison::SignalerLiberation(AActor* Arrete, AActor* Voleur)
{
	if (EstServeur())
	{
		++NbLiberations;
		OnLiberationArrete.Broadcast(Arrete, Voleur);
	}
}

void UHotPointPrison::SignalerArrestationConfirmee(AActor* Bandit, const TArray<AActor*>& Policiers, int32 ValeurSaisie)
{
	if (EstServeur())
	{
		++NbConfirmations;
		OnArrestationConfirmee.Broadcast(Bandit, Policiers, ValeurSaisie);
	}
}

int32 UHotPointPrison::SaisirALaConfirmation(AActor* Bandit)
{
	if (!EstServeur() || !Bandit || !SaisirButin)
	{
		return 0;
	}
	FHotPointLigneArrestation Ligne;
	const float Part = HotPointTableArrestation::Trouver(GetVersion(), Ligne) ? FMath::Clamp(Ligne.saisie_arrestation_pct / 100.f, 0.f, 1.f) : 1.f;
	const int32 Valeur = SaisirButin(Bandit, Part);
	UE_LOG(LogHotPoint, Display, TEXT("Arrestation : %s : %.0f %% saisis (butin : %d), seule la poche sûre revient"), *Bandit->GetName(), Part * 100.f, Valeur);
	return Valeur;
}

bool UHotPointPrison::ADose(const AActor* Porteur) const
{
	if (CompterDoses)
	{
		return CompterDoses(Porteur) > 0;
	}
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Porteur);
	return CVarDosesEssai.GetValueOnGameThread() != 0 && Etat && Etat->GetEquipe() == EHotPointEquipe::Bandit;
}

bool UHotPointPrison::UtiliserDose(AActor* Porteur)
{
	if (!EstServeur() || !ADose(Porteur))
	{
		return false;
	}
	return ConsommerDose ? ConsommerDose(Porteur) : true;
}

void UHotPointPrison::SignalerRefus(AActor* Demandeur, AActor* Cible, const FString& Raison)
{
	if (EstServeur())
	{
		++NbRefus;
		UE_LOG(LogHotPoint, Warning, TEXT("Arrestation : demande de %s sur %s refusée (%s)"), Demandeur ? *Demandeur->GetName() : TEXT("?"), Cible ? *Cible->GetName() : TEXT("?"), *Raison);
		OnRefus.Broadcast(Demandeur, Cible, Raison);
	}
}

// ============================================================================================================
// Les planques et la réapparition (lot 2)
// ============================================================================================================

void UHotPointPrison::AjouterPlanque(FName Nom, const FTransform& Ou)
{
	Planques.Add({ Nom, Ou });
}

TArray<FHotPointPlanque> UHotPointPrison::GetPlanques() const
{
	if (Planques.Num() > 0)
	{
		return Planques;
	}
	TArray<FHotPointPlanque> Etiquetees;
	if (const UWorld* Monde = GetWorld())
	{
		for (TActorIterator<AActor> It(Monde); It; ++It)
		{
			if (It->ActorHasTag(PrsEtiquettePlanque))
			{
				Etiquetees.Add({ FName(*It->GetName()), It->GetActorTransform() });
			}
		}
	}
	return Etiquetees;
}

AActor* UHotPointPrison::PolicierLePlusProche(const FVector& Position, float* DistanceCmOut) const
{
	AActor* Meilleur = nullptr;
	double MeilleureDistance = TNumericLimits<double>::Max();
	if (const UWorld* Monde = GetWorld())
	{
		for (TActorIterator<APawn> It(Monde); It; ++It)
		{
			APawn* Pion = *It;
			// un personnage assis dans une voiture : c'est la voiture qui compte (elle est elle-même un pion)
			if (!Pion || Pion->GetAttachParentActor() || !PrsEstPolicier(Pion))
			{
				continue;
			}
			const double Distance = FVector::Dist(Pion->GetActorLocation(), Position);
			if (Distance < MeilleureDistance)
			{
				MeilleureDistance = Distance;
				Meilleur = Pion;
			}
		}
	}
	if (DistanceCmOut)
	{
		*DistanceCmOut = Meilleur ? static_cast<float>(MeilleureDistance) : TNumericLimits<float>::Max();
	}
	return Meilleur;
}

bool UHotPointPrison::ChoisirPlanque(FHotPointPlanque& PlanqueOut) const
{
	const TArray<FHotPointPlanque> Toutes = GetPlanques();
	if (Toutes.Num() == 0)
	{
		return false;
	}
	FHotPointLigneArrestation Ligne;
	const float SansPoliceCm = HotPointTableArrestation::Trouver(GetVersion(), Ligne) ? Ligne.reapparition_sans_police_m * 100.f : 5000.f;

	// les planques sans policier à moins de 50 m, et la plus éloignée de tout policier si aucune ne l'est
	TArray<int32> Libres;
	int32 PlusLoin = 0;
	float DistancePlusLoin = -1.f;
	for (int32 I = 0; I < Toutes.Num(); ++I)
	{
		float Distance = 0.f;
		PolicierLePlusProche(Toutes[I].Ou.GetLocation(), &Distance);
		if (Distance > SansPoliceCm)
		{
			Libres.Add(I);
		}
		if (Distance > DistancePlusLoin)
		{
			DistancePlusLoin = Distance;
			PlusLoin = I;
		}
	}
	// au hasard : la police ne peut pas deviner où attendre
	PlanqueOut = Libres.Num() > 0 ? Toutes[Libres[FMath::RandRange(0, Libres.Num() - 1)]] : Toutes[PlusLoin];
	return true;
}

void UHotPointPrison::ReapparaitreApresArrestation(APawn* Bandit)
{
	UWorld* Monde = GetWorld();
	if (!Monde || !EstServeur() || !IsValid(Bandit))
	{
		return;
	}
	FHotPointPlanque Planque;
	const bool bPlanque = ChoisirPlanque(Planque);
	if (!bPlanque)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Arrestation : aucune planque sur cette carte : %s réapparaît au point de départ"), *Bandit->GetName());
	}

	AController* Controleur = Bandit->GetController();
	AGameModeBase* Mode = Monde->GetAuthGameMode();
	if (Controleur && Mode)
	{
		// un nouveau personnage : couteau, pistolet, 36 munitions, santé et endurance pleines ; les armes en plus partent avec l'ancien.
		// S5 : l'ancien corps (il a succombé) reste au sol corps_s secondes (scène de crime, GAME_DESIGN §9), puis disparaît
		Controleur->UnPossess();
		const UHotPointArrestation* Ancienne = Bandit->FindComponentByClass<UHotPointArrestation>();
		const bool bApresConfirmation = Ancienne && Ancienne->EstSuccombe();
		FHotPointLigneArrestation LigneCorps;
		if (Ancienne && Ancienne->EstSuccombe() && HotPointTableArrestation::Trouver(GetVersion(), LigneCorps) && LigneCorps.corps_s > 0.f)
		{
			Bandit->SetLifeSpan(LigneCorps.corps_s);
		}
		else
		{
			Bandit->Destroy();
		}
		if (bPlanque)
		{
			Mode->RestartPlayerAtTransform(Controleur, Planque.Ou);
		}
		else
		{
			Mode->RestartPlayer(Controleur);
		}
		UE_LOG(LogHotPoint, Display, TEXT("Arrestation : réapparition à %s"), bPlanque ? *Planque.Nom.ToString() : TEXT("point de départ"));
		// sa poche sûre passe au nouveau personnage (sacs) ; armes et gilet sont perdus
		if (bApresConfirmation && IsValid(Bandit) && Controleur->GetPawn())
		{
			for (const TFunction<void(AActor*, AActor*)>& Transfert : TransferAuQG)
			{
				if (Transfert)
				{
					Transfert(Bandit, Controleur->GetPawn());
				}
			}
		}
		OnReapparition.Broadcast(Controleur->GetPawn(), bPlanque ? Planque.Nom : NAME_None);
		return;
	}

	// sans contrôleur (personnage posé par un essai) : déplacé à la planque et remis libre
	if (bPlanque)
	{
		Bandit->SetActorLocationAndRotation(Planque.Ou.GetLocation(), Planque.Ou.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	}
	if (UHotPointArrestation* Arrestation = Bandit->FindComponentByClass<UHotPointArrestation>())
	{
		Arrestation->ServeurLiberer();
	}
	OnReapparition.Broadcast(Bandit, bPlanque ? Planque.Nom : NAME_None);
}

// ============================================================================================================
// Le départ d'un joueur tenu (A15)
// ============================================================================================================

void UHotPointPrison::SurDepart(AGameModeBase* Mode, AController* Partant)
{
	if (!Mode || Mode->GetWorld() != GetWorld() || !Partant)
	{
		return;
	}
	TraiterDepart(Partant->GetPawn());
}

AHotPointCellule* UHotPointPrison::GetCellule() const
{
	return Cellule.Get();
}

void UHotPointPrison::DefinirCellule(AHotPointCellule* Nouvelle)
{
	Cellule = Nouvelle;
}

bool UHotPointPrison::TraiterDepart(APawn* Pion)
{
	if (!EstServeur() || !IsValid(Pion))
	{
		return false;
	}
	UHotPointArrestation* Arrestation = Pion->FindComponentByClass<UHotPointArrestation>();
	const UHotPointSante* Sante = Pion->FindComponentByClass<UHotPointSante>();
	if (!Arrestation || Arrestation->EstSuccombe())
	{
		return false;
	}
	if (Arrestation->EstMenotte())
	{
		// menotté sur place qui part : l'arrestation est confirmée tout de suite (en cellule s'il y en a une : il y reviendra, T133)
		Arrestation->ServeurConfirmerArrestation();
		return false;
	}
	FHotPointLigneArrestation Ligne;
	const float PresCm = HotPointTableArrestation::Trouver(GetVersion(), Ligne) ? Ligne.reapparition_sans_police_m * 100.f : 5000.f;
	float Distance = 0.f;
	AActor* Policier = PolicierLePlusProche(Pion->GetActorLocation(), &Distance);

	// tenu : plaqué (un policier était là), ou à terre avec un policier à moins de 50 m (réponses 3 et 6 du créateur, 06/11)
	const bool bTenu = Arrestation->EstPlaque() || (Sante && Sante->EstATerre() && Policier && Distance <= PresCm);
	if (!bTenu || !Policier)
	{
		return false;
	}
	++NbArrestationsAuDepart;
	UE_LOG(LogHotPoint, Display, TEXT("Arrestation : %s part pendant qu'il est tenu : arrêté (déconnecté), crédité à %s"), *Pion->GetName(), *Policier->GetName());
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->DiffuserArrestation(Policier, Pion);
	}
	return true;
}
