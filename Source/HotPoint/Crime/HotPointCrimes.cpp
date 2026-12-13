// Les crimes et le statut « recherché » : voir HotPointCrimes.h

#include "Crime/HotPointCrimes.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointEtatJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

bool UHotPointCrimes::RendRecherche(const FHotPointCrime& Crime)
{
	// GAME_DESIGN §8 : une alarme, un tir, un coup, une arme sortie dehors rendent toujours recherché, quel que soit l'acte
	// (l'alarme silencieuse d'un gros lieu crocheté arrive avec l'acte CAMBRIOLAGE_DISCRET : elle rend recherché quand même)
	switch (Crime.Type)
	{
	case EHotPointTypeCrime::Alarme:
	case EHotPointTypeCrime::VolVoiture:
	case EHotPointTypeCrime::Tir:
	case EHotPointTypeCrime::Coup:
	case EHotPointTypeCrime::ObjetIllegalSorti:
		return true;
	default:
		break;
	}
	// les autres crimes (ButinPorte : vols, dégradations, sabotage, marqueurs) : la colonne rend_recherche de leur acte
	// (Data/ChaleurActes.csv) ; le sac visible rend recherché par sa propre règle (session argent-sac, OnButinPorte)
	FHotPointLigneActeChaleur Ligne;
	if (!Crime.Acte.IsNone() && HotPointTablesJeu::TrouverActeChaleur(Crime.Acte, Ligne))
	{
		return Ligne.rend_recherche;
	}
	return Crime.Acte.IsNone() ? false : true; // sans acte : rien ; acte inconnu de la table : prudence, recherché comme avant
}

UHotPointCrimes* UHotPointCrimes::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointCrimes>() : nullptr;
}

bool UHotPointCrimes::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointCrimes::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UHotPointEvenements>();
	Brancher(UHotPointEvenements::Get(this));
}

void UHotPointCrimes::Deinitialize()
{
	Brancher(nullptr);
	Super::Deinitialize();
}

void UHotPointCrimes::Brancher(UHotPointEvenements* Evenements)
{
	if (UHotPointEvenements* Ancien = Canal.Get())
	{
		Ancien->OnVoitureVolee.Remove(HVolee);
		Ancien->OnCrime.Remove(HCrime);
		Ancien->OnChaleurChangee.Remove(HChaleur);
	}
	Canal = Evenements;
	if (Evenements)
	{
		HVolee = Evenements->OnVoitureVolee.AddUObject(this, &UHotPointCrimes::SurVoitureVolee);
		HCrime = Evenements->OnCrime.AddUObject(this, &UHotPointCrimes::SurCrime);
		HChaleur = Evenements->OnChaleurChangee.AddUObject(this, &UHotPointCrimes::SurChaleurChangee);
	}
}

bool UHotPointCrimes::PeutAgir() const
{
	const UWorld* Monde = GetWorld();
	return !Monde || UHotPointEvenements::DiffuseDans(Monde->GetNetMode());
}

void UHotPointCrimes::SurVoitureVolee(AActor* Voiture, AActor* Voleur)
{
	if (!PeutAgir() || !Canal.IsValid())
	{
		return;
	}
	// l'alarme se déclenche : un crime est commis, au lieu du vol
	FHotPointCrime Crime;
	Crime.Type = EHotPointTypeCrime::VolVoiture;
	Crime.Auteur = Voleur;
	Crime.Lieu = Voiture ? Voiture->GetActorLocation() : FVector::ZeroVector;
	Canal->DiffuserCrime(Crime);
}

void UHotPointCrimes::SurCrime(const FHotPointCrime& Crime)
{
	if (!PeutAgir() || !Canal.IsValid())
	{
		return;
	}
	AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Crime.Auteur);
	if (!Etat || Etat->GetEquipe() == EHotPointEquipe::Police || Etat->EstRecherche())
	{
		return; // la police n'est jamais recherchée ; un recherché reste recherché
	}
	if (!RendRecherche(Crime))
	{
		return; // délit discret ou marqueur : un peu de chaleur (Heat), mais personne ne le sait (T04b, A4)
	}
	Etat->ServeurDefinirRecherche(true);
	Canal->DiffuserStatutRechercheChange(Crime.Auteur, true);
}

void UHotPointCrimes::SurChaleurChangee(AActor* Joueur, float Ancienne, float Nouvelle)
{
	if (!PeutAgir() || !Canal.IsValid() || Nouvelle > 0.f)
	{
		return;
	}
	AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Joueur);
	if (Etat && Etat->EstRecherche())
	{
		Etat->ServeurDefinirRecherche(false);
		Canal->DiffuserStatutRechercheChange(Joueur, false);
	}
}
