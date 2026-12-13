#include "Partie/HotPointFinPartie.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointViesPartie.h"

UHotPointFinPartie* UHotPointFinPartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointFinPartie>() : nullptr;
}

bool UHotPointFinPartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointFinPartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UHotPointPartie>();
	if (UHotPointViesPartie* V = Collection.InitializeDependency<UHotPointViesPartie>())
	{
		HEtat = V->OnEtatChange.AddUObject(this, &UHotPointFinPartie::SurEtat);
	}
	if (UHotPointCompteurPartie* K = Collection.InitializeDependency<UHotPointCompteurPartie>())
	{
		HBilan = K->OnAvantBilan.AddUObject(this, &UHotPointFinPartie::SurAvantBilan);
	}
}

void UHotPointFinPartie::Deinitialize()
{
	if (UHotPointViesPartie* V = UHotPointViesPartie::Get(this))
	{
		V->OnEtatChange.Remove(HEtat);
	}
	if (UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(this))
	{
		K->OnAvantBilan.Remove(HBilan);
	}
	Super::Deinitialize();
}

bool UHotPointFinPartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

APlayerState* UHotPointFinPartie::Suivant(const APlayerState* Spectateur, const APlayerState* Apres) const
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!P || !V || !Spectateur)
	{
		return nullptr;
	}
	const EHotPointEquipe Camp = P->GetCamp(Spectateur);
	TArray<APlayerState*> Possibles;
	for (APlayerState* J : P->GetJoueurs())
	{
		if (J != Spectateur && Camp != EHotPointEquipe::Aucune && P->GetCamp(J) == Camp && V->EstEnJeu(J))
		{
			Possibles.Add(J);
		}
	}
	if (Possibles.Num() == 0)
	{
		return nullptr;
	}
	// le suivant dans l'ordre d'inscription (on fait le tour de son camp)
	const int32 I = Possibles.IndexOfByKey(const_cast<APlayerState*>(Apres));
	return Possibles[(I + 1) % Possibles.Num()];
}

void UHotPointFinPartie::Envoyer(APlayerState* Spectateur, APlayerState* Cible)
{
	Spectateurs.Add(Spectateur, Cible);
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (AHotPointPartieJoueur* Canal = P ? P->GetCanal(Spectateur) : nullptr)
	{
		Canal->ServeurDefinirCibleSpectateur(Cible);
	}
	// la caméra (02.30) : le serveur met la vue de son contrôleur sur le personnage regardé (PlayerController.h, SetViewTargetWithBlend) :
	// ce personnage devient pertinent pour sa machine même loin de son corps (Actor.cpp, IsNetRelevantFor : « this == ViewTarget ») ;
	// l'interface de sa machine suit aussi la cible du canal (UI/HotPointInterfaceJeu), si l'appel du serveur arrive avant le personnage
	APlayerController* PC = Spectateur ? Cast<APlayerController>(Spectateur->GetOwner()) : nullptr;
	if (APawn* Vise = Cible ? Cible->GetPawn() : nullptr; PC && Vise)
	{
		PC->SetViewTargetWithBlend(Vise, 0.5f);
	}
	OnSpectateur.Broadcast(Spectateur, Cible);
}

bool UHotPointFinPartie::ServeurApresElimination(APlayerState* Joueur, bool bRegarder)
{
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!EstServeur() || !V || !Joueur || V->GetEtat(Joueur) != EHotPointEtatVie::Elimine)
	{
		return false;
	}
	// (un voleur passé d'AttenteReanimation à Elimine est déjà spectateur : il garde sa cible, ou retourne au salon)
	if (!bRegarder)
	{
		Spectateurs.Remove(Joueur);
		UE_LOG(LogHotPoint, Display, TEXT("Fin : %s retourne au salon"), *Joueur->GetPlayerName());
		OnRetourSalon.Broadcast(Joueur);
		return true;
	}
	Envoyer(Joueur, Suivant(Joueur, nullptr));
	return true;
}

bool UHotPointFinPartie::ServeurRegarder(APlayerState* Spectateur, APlayerState* Cible)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!EstServeur() || !P || !V || !Spectateur || !Spectateurs.Contains(Spectateur))
	{
		return false;
	}
	if (!Cible || Cible == Spectateur || P->GetCamp(Cible) != P->GetCamp(Spectateur) || !V->EstEnJeu(Cible))
	{
		UE_LOG(LogHotPoint, Display, TEXT("Fin : %s ne peut pas regarder ce joueur (autre camp ou hors jeu)"), *Spectateur->GetPlayerName());
		return false;
	}
	Envoyer(Spectateur, Cible);
	return true;
}

APlayerState* UHotPointFinPartie::GetCible(const APlayerState* Spectateur) const
{
	const TWeakObjectPtr<APlayerState>* C = Spectateur ? Spectateurs.Find(Spectateur) : nullptr;
	return C ? C->Get() : nullptr;
}

void UHotPointFinPartie::SurEtat(APlayerState* Joueur, EHotPointEtatVie Ancien, EHotPointEtatVie Nouveau)
{
	if (!EstServeur())
	{
		return;
	}
	// 02.30 (GD §9 bis) : le voleur mort qui attend sa réanimation regarde tout de suite un voleur en jeu
	if (Nouveau == EHotPointEtatVie::AttenteReanimation)
	{
		Envoyer(Joueur, Suivant(Joueur, nullptr));
		// (puis, plus bas : ceux qui le regardaient passent au suivant)
	}
	else if (Nouveau == EHotPointEtatVie::EnJeu || Nouveau == EHotPointEtatVie::AttenteRetour)
	{
		// réanimé : il ne regarde plus personne, sa vue revient à son personnage
		if (Spectateurs.Remove(Joueur) > 0)
		{
			const UHotPointPartie* P = UHotPointPartie::Get(this);
			if (AHotPointPartieJoueur* Canal = P ? P->GetCanal(Joueur) : nullptr)
			{
				Canal->ServeurDefinirCibleSpectateur(nullptr);
			}
			APlayerController* PC = Cast<APlayerController>(Joueur->GetOwner());
			if (PC && PC->GetPawn())
			{
				PC->SetViewTarget(PC->GetPawn());
			}
		}
		// un joueur revient en jeu : les spectateurs de son camp qui ne regardaient personne le regardent
		TArray<APlayerState*> SansCible;
		for (const TPair<TWeakObjectPtr<APlayerState>, TWeakObjectPtr<APlayerState>>& S : Spectateurs)
		{
			if (S.Key.IsValid() && !S.Value.IsValid())
			{
				SansCible.Add(S.Key.Get());
			}
		}
		for (APlayerState* S : SansCible)
		{
			Envoyer(S, Suivant(S, nullptr));
		}
		return;
	}
	// celui qu'on regardait sort du jeu (éliminé, parti, hors partie) : chaque spectateur qui le regardait passe au suivant
	TArray<APlayerState*> AChanger;
	for (const TPair<TWeakObjectPtr<APlayerState>, TWeakObjectPtr<APlayerState>>& S : Spectateurs)
	{
		if (S.Value.Get() == Joueur && S.Key.IsValid())
		{
			AChanger.Add(S.Key.Get());
		}
	}
	for (APlayerState* S : AChanger)
	{
		Envoyer(S, Suivant(S, Joueur));
	}
}

void UHotPointFinPartie::SurAvantBilan()
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!P || !V)
	{
		return;
	}
	// voleurs encore libres à la fin (ni partis avec le convoi, ni éliminés, ni hors partie) : ils perdent ce qu'ils portent (M1)
	TArray<APlayerState*> NonSortis;
	for (APlayerState* J : P->GetJoueurs())
	{
		if (P->GetCamp(J) == EHotPointEquipe::Bandit && V->EstEnJeu(J))
		{
			NonSortis.Add(J);
		}
	}
	UE_LOG(LogHotPoint, Display, TEXT("Fin : %d voleur(s) pas sorti(s)"), NonSortis.Num());
	OnVoleursNonSortis.Broadcast(NonSortis);
}
