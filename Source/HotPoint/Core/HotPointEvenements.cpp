// Le canal d'événements du jeu : voir HotPointEvenements.h

#include "Core/HotPointEvenements.h"
#include "Engine/World.h"

UHotPointEvenements* UHotPointEvenements::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointEvenements>() : nullptr;
}

bool UHotPointEvenements::ShouldCreateSubsystem(UObject* Outer) const
{
	// seulement dans une vraie partie (jeu, jeu dans l'éditeur) : pas dans les mondes d'aperçu de l'éditeur
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

bool UHotPointEvenements::PeutDiffuser() const
{
	const UWorld* Monde = GetWorld();
	return !Monde || DiffuseDans(Monde->GetNetMode());
}

void UHotPointEvenements::DiffuserCrime(const FHotPointCrime& Crime)
{
	if (PeutDiffuser())
	{
		OnCrime.Broadcast(Crime);
	}
}

void UHotPointEvenements::DiffuserObjetIllegalSorti(AActor* Joueur, FName Objet)
{
	if (PeutDiffuser())
	{
		OnObjetIllegalSorti.Broadcast(Joueur, Objet);
	}
}

void UHotPointEvenements::DiffuserChaleurChangee(AActor* Joueur, float Ancienne, float Nouvelle)
{
	if (PeutDiffuser())
	{
		OnChaleurChangee.Broadcast(Joueur, Ancienne, Nouvelle);
	}
}

void UHotPointEvenements::DiffuserStatutRechercheChange(AActor* Joueur, bool bRecherche)
{
	if (PeutDiffuser())
	{
		OnStatutRechercheChange.Broadcast(Joueur, bRecherche);
	}
}

void UHotPointEvenements::DiffuserMisATerre(AActor* Victime, AActor* Auteur)
{
	if (PeutDiffuser())
	{
		OnMisATerre.Broadcast(Victime, Auteur);
	}
}

void UHotPointEvenements::DiffuserReleve(AActor* Victime, AActor* Sauveur)
{
	if (PeutDiffuser())
	{
		OnReleve.Broadcast(Victime, Sauveur);
	}
}

void UHotPointEvenements::DiffuserMonte(AActor* Joueur, AActor* Voiture)
{
	if (PeutDiffuser())
	{
		OnMonte.Broadcast(Joueur, Voiture);
	}
}

void UHotPointEvenements::DiffuserDescendu(AActor* Joueur, AActor* Voiture, bool bSaut)
{
	if (PeutDiffuser())
	{
		OnDescendu.Broadcast(Joueur, Voiture, bSaut);
	}
}

void UHotPointEvenements::DiffuserVoitureVolee(AActor* Voiture, AActor* Voleur)
{
	if (PeutDiffuser())
	{
		OnVoitureVolee.Broadcast(Voiture, Voleur);
	}
}

void UHotPointEvenements::DiffuserVoitureSaisie(AActor* Voiture, AActor* Conducteur)
{
	if (PeutDiffuser())
	{
		OnVoitureSaisie.Broadcast(Voiture, Conducteur);
	}
}

void UHotPointEvenements::DiffuserArrestation(AActor* Policier, AActor* Bandit)
{
	if (PeutDiffuser())
	{
		OnArrestation.Broadcast(Policier, Bandit);
	}
}

void UHotPointEvenements::DiffuserLiberation(AActor* Joueur)
{
	if (PeutDiffuser())
	{
		OnLiberation.Broadcast(Joueur);
	}
}

void UHotPointEvenements::DiffuserTrahison(AActor* Traitre, AActor* Victime)
{
	if (PeutDiffuser())
	{
		OnTrahison.Broadcast(Traitre, Victime);
	}
}

void UHotPointEvenements::DiffuserZoneRecherche(AActor* Joueur, const FVector& Centre, float RayonCm)
{
	if (PeutDiffuser())
	{
		OnZoneRecherche.Broadcast(Joueur, Centre, RayonCm);
	}
}

void UHotPointEvenements::DiffuserVuParPolice(AActor* Joueur, bool bVu)
{
	if (PeutDiffuser())
	{
		OnVuParPolice.Broadcast(Joueur, bVu);
	}
}

void UHotPointEvenements::DiffuserPlanque(AActor* Joueur, bool bEnPlanque)
{
	if (PeutDiffuser())
	{
		OnPlanque.Broadcast(Joueur, bEnPlanque);
	}
}

void UHotPointEvenements::DiffuserButinPorte(AActor* Joueur, bool bPorte)
{
	if (PeutDiffuser())
	{
		OnButinPorte.Broadcast(Joueur, bPorte);
	}
}
