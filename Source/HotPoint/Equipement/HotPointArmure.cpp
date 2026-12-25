// Le bouclier : voir HotPointArmure.h

#include "Equipement/HotPointArmure.h"
#include "Competences/HotPointCompetences.h"
#include "Player/HotPointActeur.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Net/UnrealNetwork.h"
#include "Player/HotPointPersonnage.h"
#include "Prison/HotPointPrison.h"
#include "TimerManager.h"
#include "UI/HotPointTextes.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointSante.h"

namespace
{
	double TU1HeureServeurArmure(const UWorld* Monde)
	{
		const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
		return Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
	}

	TMap<FName, FHotPointLigneArmure>& TU1LignesArmure()
	{
		static TMap<FName, FHotPointLigneArmure> Lignes;
		if (Lignes.Num() == 0)
		{
			TArray<TMap<FString, FString>> Csv;
			HotPointUI::LireCsv(TEXT("Data/Armure.csv"), Csv);
			for (const TMap<FString, FString>& L : Csv)
			{
				FHotPointLigneArmure Ligne;
				Ligne.Nom = FName(*HotPointUI::Chaine(L, TEXT("Name")));
				if (Ligne.Nom.IsNone())
				{
					continue;
				}
				Ligne.Armure = HotPointUI::Nombre(L, TEXT("armure"));
				Ligne.bIllegal = HotPointUI::Nombre(L, TEXT("illegal")) > 0.5f;
				Ligne.Max = FMath::Max(1, FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("max"), 1.f)));
				Ligne.DureeS = HotPointUI::Nombre(L, TEXT("duree_s"));
				Lignes.Add(Ligne.Nom, Ligne);
			}
		}
		return Lignes;
	}

	const FName TU1GiletService(TEXT("GILET_SERVICE"));
	const FName TU1PlaqueRenforcee(TEXT("PLAQUE_RENFORCEE"));
	const FName TU1PlaqueRechange(TEXT("PLAQUE_RECHANGE"));
}

// ============================================================================================================
// Le composant
// ============================================================================================================

UHotPointArmure::UHotPointArmure()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

UHotPointArmure* UHotPointArmure::De(const AActor* Acteur)
{
	if (!Acteur)
	{
		return nullptr;
	}
	if (const AHotPointVoiture* Voiture = Cast<AHotPointVoiture>(Acteur))
	{
		Acteur = HotPointActeur::Conducteur(Voiture);
		if (!Acteur)
		{
			return nullptr;
		}
	}
	return Acteur->FindComponentByClass<UHotPointArmure>();
}

bool UHotPointArmure::TrouverLigne(FName Nom, FHotPointLigneArmure& Ligne)
{
	if (const FHotPointLigneArmure* L = TU1LignesArmure().Find(Nom))
	{
		Ligne = *L;
		return true;
	}
	return false;
}

void UHotPointArmure::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointArmure, Armure);
	DOREPLIFETIME(UHotPointArmure, ArmureMax);
	DOREPLIFETIME(UHotPointArmure, Gilet);
	DOREPLIFETIME(UHotPointArmure, Plaques);
	DOREPLIFETIME_CONDITION(UHotPointArmure, PlaquesRechange, COND_OwnerOnly); // un adversaire n'a pas à le savoir
	DOREPLIFETIME(UHotPointArmure, DebutPlaqueS);
	DOREPLIFETIME(UHotPointArmure, FinPlaqueS);
}

void UHotPointArmure::EndPlay(const EEndPlayReason::Type Raison)
{
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuteriePlaque);
	}
	Super::EndPlay(Raison);
}

float UHotPointArmure::GetAvancementPlaque() const
{
	if (FinPlaqueS <= 0.0 || FinPlaqueS <= DebutPlaqueS)
	{
		return -1.f;
	}
	const double Maintenant = TU1HeureServeurArmure(GetWorld());
	return FMath::Clamp(static_cast<float>((Maintenant - DebutPlaqueS) / (FinPlaqueS - DebutPlaqueS)), 0.f, 1.f);
}

float UHotPointArmure::ServeurAbsorber(AActor* Porteur, float Degats)
{
	UHotPointArmure* Moi = De(Porteur);
	if (!Moi || Degats <= 0.f || !Moi->GetOwner() || !Moi->GetOwner()->HasAuthority() || Moi->Armure <= 0.f)
	{
		return Degats;
	}
	const float Pris = FMath::Min(Moi->Armure, Degats);
	Moi->Armure -= Pris;
	return Degats - Pris;
}

bool UHotPointArmure::ServeurEquiperGilet(FName NouveauGilet, int32 NbPlaques)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}
	FHotPointLigneArmure Ligne;
	if (!TrouverLigne(NouveauGilet, Ligne))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Armure : gilet %s absent de Data/Armure.csv"), *NouveauGilet.ToString());
		return false;
	}
	FHotPointLigneArmure LignePlaque;
	TrouverLigne(TU1PlaqueRenforcee, LignePlaque);
	Gilet = NouveauGilet;
	Plaques = static_cast<uint8>(FMath::Clamp(NbPlaques, 0, LignePlaque.Max));
	ArmureMax = Ligne.Armure + Plaques * LignePlaque.Armure + HotPointCompetences::Bonus(GetOwner(), TEXT("ARMURE"));
	Armure = ArmureMax;
	// un gilet de police porté par un bandit est un objet illégal (GAME_DESIGN §6 et §8)
	if (Ligne.bIllegal)
	{
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(GetOwner());
		if (Etat && Etat->GetEquipe() != EHotPointEquipe::Police)
		{
			if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
			{
				Canal->DiffuserObjetIllegalSorti(GetOwner(), NouveauGilet);
			}
		}
	}
	return true;
}

void UHotPointArmure::ServeurRetirerGilet()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	Gilet = NAME_None;
	Plaques = 0;
	Armure = 0.f;
	ArmureMax = 0.f;
}

void UHotPointArmure::ServeurAjouterPlaques(int32 Nombre)
{
	FHotPointLigneArmure LignePlaque;
	if (!GetOwner() || !GetOwner()->HasAuthority() || Gilet.IsNone() || !TrouverLigne(TU1PlaqueRenforcee, LignePlaque))
	{
		return;
	}
	const int32 Avant = Plaques;
	Plaques = static_cast<uint8>(FMath::Clamp(Avant + Nombre, 0, LignePlaque.Max));
	const float Ajout = (Plaques - Avant) * LignePlaque.Armure;
	ArmureMax += Ajout;
	Armure = FMath::Clamp(Armure + Ajout, 0.f, ArmureMax);
}

void UHotPointArmure::ServeurAjouterPlaquesRechange(int32 Nombre)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		PlaquesRechange = static_cast<uint8>(FMath::Clamp(static_cast<int32>(PlaquesRechange) + Nombre, 0, 255));
	}
}

void UHotPointArmure::DemanderPlaque()
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ServeurCommencerPlaque();
	}
	else
	{
		RpcDemanderPlaque();
	}
}

void UHotPointArmure::RpcDemanderPlaque_Implementation()
{
	ServeurCommencerPlaque();
}

bool UHotPointArmure::ServeurCommencerPlaque()
{
	UWorld* Monde = GetWorld();
	FHotPointLigneArmure Ligne;
	if (!Monde || !GetOwner() || !GetOwner()->HasAuthority() || Gilet.IsNone() || PlaquesRechange == 0 || Armure >= ArmureMax
		|| FinPlaqueS > 0.0 || !TrouverLigne(TU1PlaqueRechange, Ligne))
	{
		return false;
	}
	// à terre, plaqué ou menotté : ses mains ne sont pas libres
	if (HotPointActeur::Neutralise(Cast<APawn>(GetOwner())))
	{
		return false;
	}
	DebutPlaqueS = TU1HeureServeurArmure(Monde);
	FinPlaqueS = DebutPlaqueS + FMath::Max(0.1f, Ligne.DureeS);
	Monde->GetTimerManager().SetTimer(MinuteriePlaque, this, &UHotPointArmure::FinPlaque, FMath::Max(0.1f, Ligne.DureeS), false);
	return true;
}

void UHotPointArmure::FinPlaque()
{
	FHotPointLigneArmure Ligne;
	const bool bLigne = TrouverLigne(TU1PlaqueRechange, Ligne);
	DebutPlaqueS = 0.0;
	FinPlaqueS = 0.0;
	if (!bLigne || Gilet.IsNone() || PlaquesRechange == 0 || HotPointActeur::Neutralise(Cast<APawn>(GetOwner())))
	{
		return;
	}
	--PlaquesRechange;
	Armure = FMath::Min(ArmureMax, Armure + Ligne.Armure);
}

void UHotPointArmure::ServeurMisATerre()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	Armure = 0.f;
	if (FinPlaqueS > 0.0)
	{
		DebutPlaqueS = 0.0;
		FinPlaqueS = 0.0;
		if (UWorld* Monde = GetWorld())
		{
			Monde->GetTimerManager().ClearTimer(MinuteriePlaque);
		}
	}
}

// ============================================================================================================
// Le sous-système du serveur
// ============================================================================================================

UHotPointArmures* UHotPointArmures::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointArmures>() : nullptr;
}

bool UHotPointArmures::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointArmures::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_Client)
	{
		return;
	}
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(&Monde))
	{
		HMisATerre = Canal->OnMisATerre.AddUObject(this, &UHotPointArmures::SurMisATerre);
	}
}

void UHotPointArmures::Deinitialize()
{
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->OnMisATerre.Remove(HMisATerre);
	}
	HMisATerre.Reset();
	Super::Deinitialize();
}

TStatId UHotPointArmures::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointArmures, STATGROUP_Tickables);
}

void UHotPointArmures::SurMisATerre(AActor* Victime, AActor* Auteur)
{
	if (UHotPointArmure* Armure = UHotPointArmure::De(Victime))
	{
		Armure->ServeurMisATerre();
	}
}

UHotPointArmure* UHotPointArmures::Assurer(APawn* Personnage)
{
	if (!Personnage || !Personnage->HasAuthority() || !Cast<AHotPointPersonnage>(Personnage))
	{
		return nullptr;
	}
	if (UHotPointArmure* Deja = Personnage->FindComponentByClass<UHotPointArmure>())
	{
		return Deja;
	}
	UHotPointArmure* Armure = NewObject<UHotPointArmure>(Personnage, TEXT("ArmureHotPoint"));
	Armure->SetIsReplicated(true);
	Armure->RegisterComponent();
	Personnage->AddInstanceComponent(Armure);
	return Armure;
}

void UHotPointArmures::Tick(float DeltaTime)
{
	UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() == NM_Client)
	{
		return;
	}
	Attente -= DeltaTime;
	if (Attente > 0.f)
	{
		return;
	}
	Attente = 0.25f;
	// chaque personnage tenu par un joueur a son bouclier ; un policier joueur qui vient d'(ré)apparaître reçoit son gilet de service
	for (TActorIterator<AHotPointPersonnage> It(Monde); It; ++It)
	{
		AHotPointPersonnage* Personnage = *It;
		const AController* Controleur = Personnage->GetController();
		if (!Controleur || !Controleur->IsPlayerController())
		{
			continue;
		}
		UHotPointArmure* Armure = Assurer(Personnage);
		if (!Armure || Armure->bDejaEquipeParServeur)
		{
			continue;
		}
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Personnage);
		if (!Etat)
		{
			continue;
		}
		Armure->bDejaEquipeParServeur = true;
		if (Etat->GetEquipe() == EHotPointEquipe::Police && !Armure->PorteGilet())
		{
			Armure->ServeurEquiperGilet(TU1GiletService);
		}
	}
}

// ============================================================================================================
// Commandes (essais du créateur) : HotPoint.Armure.Gilet <GILET> [plaques], HotPoint.Armure.Rechange <n>
// ============================================================================================================

namespace
{
	UHotPointArmure* TU1ArmureDuJoueurLocal(UWorld* Monde)
	{
		if (!Monde || Monde->GetNetMode() == NM_Client)
		{
			return nullptr;
		}
		const APlayerController* PC = Monde->GetFirstPlayerController();
		APawn* Pion = PC ? PC->GetPawn() : nullptr;
		if (const AHotPointVoiture* Voiture = Cast<AHotPointVoiture>(Pion))
		{
			Pion = HotPointActeur::Conducteur(Voiture);
		}
		UHotPointArmures* Armures = UHotPointArmures::Get(Monde);
		return Armures ? Armures->Assurer(Pion) : nullptr;
	}

	FAutoConsoleCommandWithWorldAndArgs TU1CommandeGilet(
		TEXT("HotPoint.Armure.Gilet"),
		TEXT("Met un gilet au joueur local (serveur ou partie seule) : HotPoint.Armure.Gilet GILET_CIVIL_2 [plaques] ; AUCUN pour l'enlever"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			UHotPointArmure* Armure = TU1ArmureDuJoueurLocal(Monde);
			if (!Armure)
			{
				return;
			}
			const FName Nom = Args.Num() > 0 ? FName(*Args[0]) : TU1GiletService;
			if (Nom == FName(TEXT("AUCUN")))
			{
				Armure->ServeurRetirerGilet();
				return;
			}
			Armure->ServeurEquiperGilet(Nom, Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 0);
		}));

	FAutoConsoleCommandWithWorldAndArgs TU1CommandeRechange(
		TEXT("HotPoint.Armure.Rechange"),
		TEXT("Donne des plaques de rechange au joueur local (serveur ou partie seule) : HotPoint.Armure.Rechange 2"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			if (UHotPointArmure* Armure = TU1ArmureDuJoueurLocal(Monde))
			{
				Armure->ServeurAjouterPlaquesRechange(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1);
			}
		}));
}
