// L'état d'un joueur partagé par les modules : voir HotPointEtatJoueur.h

#include "Core/HotPointEtatJoueur.h"
#include "Data/HotPointTablesJeu.h"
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
	DOREPLIFETIME(AHotPointEtatJoueur, bRecherche);
	DOREPLIFETIME_CONDITION(AHotPointEtatJoueur, Chaleur, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AHotPointEtatJoueur, Oubli, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AHotPointEtatJoueur, Reperage, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AHotPointEtatJoueur, SourceReperage, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AHotPointEtatJoueur, bArme, COND_OwnerOnly);
}
