// L'état d'un joueur partagé par les modules : voir HotPointEtatJoueur.h

#include "Core/HotPointEtatJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"

AHotPointEtatJoueur* AHotPointEtatJoueur::De(const AActor* Acteur)
{
	if (const APawn* Pion = Cast<APawn>(Acteur))
	{
		if (AHotPointEtatJoueur* Etat = Pion->GetPlayerState<AHotPointEtatJoueur>())
		{
			return Etat;
		}
		if (const AController* Controleur = Pion->GetController())
		{
			return Cast<AHotPointEtatJoueur>(Controleur->PlayerState);
		}
		// un personnage assis dans une voiture n'a plus de contrôleur : celui de la voiture qui l'emporte est le sien
		if (const AActor* Support = Pion->GetAttachParentActor())
		{
			return De(Support);
		}
		return nullptr;
	}
	if (const AController* Controleur = Cast<AController>(Acteur))
	{
		return Cast<AHotPointEtatJoueur>(Controleur->PlayerState);
	}
	return Cast<AHotPointEtatJoueur>(const_cast<AActor*>(Acteur));
}

int32 AHotPointEtatJoueur::GetPalier() const
{
	FHotPointLignePalierChaleur Palier;
	return HotPointTablesJeu::TrouverPalier(Chaleur, Palier) ? Palier.palier : 0;
}

void AHotPointEtatJoueur::ServeurDefinirEquipe(EHotPointEquipe NouvelleEquipe)
{
	if (HasAuthority())
	{
		bEquipeChoisie = true; // même s'il reste voleur : c'est un choix, plus le camp par défaut de l'arrivée
	}
	if (HasAuthority() && Equipe != NouvelleEquipe)
	{
		Equipe = NouvelleEquipe;
		if (Equipe != EHotPointEquipe::Police) { Service = {}; }
		// 10/12 : l'etat du joueur n'est envoye qu'une fois par seconde (APlayerState, PlayerState.cpp:28) : un changement de camp
		// arrivait chez les clients jusqu'a 3 s plus tard (essai reseau « perte », 100 ms / 1 %). Le camp change rarement : on l'envoie tout de suite.
		ForceNetUpdate();
	}
}

void AHotPointEtatJoueur::ServeurDefinirChaleur(float NouvelleChaleur)
{
	if (HasAuthority())
	{
		Chaleur = FMath::Clamp(NouvelleChaleur, 0.f, 100.f);
	}
}

void AHotPointEtatJoueur::ServeurDefinirOubli(float NouvelOubli)
{
	if (HasAuthority())
	{
		Oubli = FMath::Clamp(NouvelOubli, 0.f, 1.f);
	}
}

void AHotPointEtatJoueur::ServeurDefinirRecherche(bool bNouveauStatut)
{
	if (HasAuthority())
	{
		bRecherche = bNouveauStatut;
	}
}

void AHotPointEtatJoueur::ServeurDefinirReperage(float NouveauReperage)
{
	if (HasAuthority())
	{
		Reperage = FMath::Clamp(NouveauReperage, 0.f, 1.f);
	}
}

void AHotPointEtatJoueur::ServeurDefinirReperage(float NouveauReperage, const FVector& Source)
{
	ServeurDefinirReperage(NouveauReperage);
	if (HasAuthority())
	{
		// l'état du joueur part environ une fois par seconde : quand le policier qui le repère a bougé de plus de 3 m, tout de suite
		// (la flèche autour du viseur suit le policier qui court ; rien n'est envoyé tant que personne ne le repère)
		SourceReperage = Source;
		if (NouveauReperage > 0.f && FVector::DistSquared(SourceEnvoyee, Source) > FMath::Square(300.f))
		{
			SourceEnvoyee = Source;
			ForceNetUpdate();
		}
	}
}

void AHotPointEtatJoueur::ServeurDefinirPosture(bool bNouvelleArme)
{
	if (HasAuthority() && bArme != bNouvelleArme)
	{
		bArme = bNouvelleArme;
		ForceNetUpdate(); // rare et important (la police IA va tirer) : envoyé tout de suite, pas à la seconde suivante
	}
}

void AHotPointEtatJoueur::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHotPointEtatJoueur, Equipe);
	DOREPLIFETIME(AHotPointEtatJoueur, Service);
	DOREPLIFETIME(AHotPointEtatJoueur, bRecherche);
	DOREPLIFETIME_CONDITION(AHotPointEtatJoueur, Chaleur, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AHotPointEtatJoueur, Oubli, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AHotPointEtatJoueur, Reperage, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AHotPointEtatJoueur, SourceReperage, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AHotPointEtatJoueur, bArme, COND_OwnerOnly);
}

float FHotPointService::Duree(EHotPointService Choix)
{
	switch (Choix)
	{
	case EHotPointService::Patrouille: return HotPointPartieDonnees::Reglage(TEXT("service_police_s"), 1800.f);
	case EHotPointService::Swat: return HotPointPartieDonnees::Reglage(TEXT("service_swat_s"), 900.f);
	case EHotPointService::Militaire: return HotPointPartieDonnees::Reglage(TEXT("service_militaire_s"), 300.f);
	default: return 0.f;
	}
}

int32 FHotPointService::Cout(EHotPointService Choix)
{
	switch (Choix)
	{
	case EHotPointService::Patrouille: return FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("service_police_arrestations"), 2.f));
	case EHotPointService::Swat: return FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("service_swat_arrestations"), 3.f));
	case EHotPointService::Militaire: return FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("service_militaire_arrestations"), 4.f));
	default: return MAX_int32;
	}
}

bool FHotPointService::Prendre(float Heure, EHotPointService Choix, bool bInitial)
{
	const float FinPartie = HotPointPartieDonnees::Debut(EHotPointMomentPartie::Bilan);
	if (Heure < 0.f || Heure >= FinPartie || Duree(Choix) <= 0.f) { return false; }
	if (bInitial)
	{
		if (FinS >= 0.f || Choix != EHotPointService::Patrouille) { return false; }
	}
	else
	{
		const int32 Requis = Cout(Choix);
		if (!Civil(Heure) || Requis <= 0 || Credits < Requis) { return false; }
		Credits -= Requis;
	}
	AcquisS = TempsPaye(Heure);
	DebutS = Heure;
	Unite = Choix;
	FinS = FMath::Min(Heure + Duree(Choix), FinPartie);
	return true;
}

bool AHotPointEtatJoueur::EstCivil() const
{
	if (Equipe != EHotPointEquipe::Police || Service.FinS < 0.f) { return false; }
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	return P && Service.Civil(P->GetHeurePartieS());
}

EHotPointEquipe AHotPointEtatJoueur::GetEquipe() const
{
	return EstCivil() ? EHotPointEquipe::Civil : Equipe;
}

void AHotPointEtatJoueur::ServeurDebutService(float Heure)
{
	if (HasAuthority() && Service.Prendre(FMath::Max(0.f, Heure), EHotPointService::Patrouille, true)) { ForceNetUpdate(); }
}

void AHotPointEtatJoueur::ServeurCrediterArrestation()
{
	if (HasAuthority() && GetEquipe() == EHotPointEquipe::Police && Service.FinS >= 0.f)
	{
		++Service.Credits;
		ForceNetUpdate();
	}
}

void AHotPointEtatJoueur::ServeurRestaurerService(const FHotPointService& Etat)
{
	if (HasAuthority()) { Service = Etat; ForceNetUpdate(); }
}

FString AHotPointEtatJoueur::TexteService() const
{
	if (Service.FinS < 0.f || Equipe != EHotPointEquipe::Police) { return {}; }
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!P || !P->EstJouee()) { return {}; }
	if (EstCivil()) { return FString::Printf(TEXT("CIVIL   ·   %d arrestations   ·   Retour au poste"), Service.Credits); }
	const TCHAR* Nom = Service.Unite == EHotPointService::Patrouille ? TEXT("PATROUILLE") :
		Service.Unite == EHotPointService::Swat ? TEXT("SWAT") : TEXT("MILITAIRE");
	const int32 Reste = FMath::Max(0, FMath::CeilToInt(Service.FinS - P->GetHeurePartieS()));
	return FString::Printf(TEXT("%s   %02d:%02d   ·   %d arrestations"), Nom, Reste / 60, Reste % 60, Service.Credits);
}
