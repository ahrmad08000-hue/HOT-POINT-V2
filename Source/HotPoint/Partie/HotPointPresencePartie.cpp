#include "Partie/HotPointPresencePartie.h"

#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Progression/HotPointProgression.h"

UHotPointPresencePartie* UHotPointPresencePartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointPresencePartie>() : nullptr;
}

bool UHotPointPresencePartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointPresencePartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>();
	UHotPointViesPartie* V = Collection.InitializeDependency<UHotPointViesPartie>();
	Collection.InitializeDependency<UHotPointProgressionPartie>();
	if (P)
	{
		// le camp est souvent fixé après l'inscription : on vérifie aux deux moments
		HInscrit = P->OnJoueurInscrit.AddLambda([this](APlayerState* J)
		{
			const UHotPointPartie* Pa = UHotPointPartie::Get(this);
			FPresence& Pr = Presences.FindOrAdd(J);
			if (!Pr.bArriveeVue && Pa) { Pr.EntreeS = FMath::Max(0.f, Pa->GetHeurePartieS()); }
			if (Pa && !Pa->EstJouee())
			{
				Pr.bArriveeVue = true; // là avant le départ (ou pendant la mise en place) : toujours accepté
			}
			else
			{
				AVerifier.Add(J);
			}
			Rafraichir(J);
		});
		HCamp = P->OnCampDefini.AddUObject(this, &UHotPointPresencePartie::Verifier);
		HAvance = P->OnAvance.AddUObject(this, &UHotPointPresencePartie::SurAvance);
		HMoment = P->OnMoment.AddUObject(this, &UHotPointPresencePartie::SurMoment);
	}
	if (UHotPointDeconnexionPartie* D = Collection.InitializeDependency<UHotPointDeconnexionPartie>())
	{
		// absent (L10) : plus surveillé ; revenu à temps : son arrivée est déjà vue (accepté même après 49:00), et un policier
		// dont l'IA tenait la place la reprend (lot 03 retire l'IA)
		HAbsent = D->OnAbsent.AddLambda([this](APlayerState* J, const FHotPointAbsence& A)
		{
			TempsSuspendus.Add(A.Identite, TempsEnVilleS(J));
			Presences.Remove(J);
			AVerifier.Remove(TWeakObjectPtr<APlayerState>(J));
		});
		HRevenu = D->OnRevenu.AddLambda([this](APlayerState* J, const FHotPointAbsence& A)
		{
			FPresence& Pr = Presences.FindOrAdd(J);
			Pr.bArriveeVue = true;
			float Acquis = 0.f;
			TempsSuspendus.RemoveAndCopyValue(A.Identite, Acquis);
			const UHotPointPartie* Pa = UHotPointPartie::Get(this);
			Pr.EntreeS = Pa ? FMath::Max(0.f, Pa->GetHeurePartieS() - Acquis) : 0.f;
			Rafraichir(J);
			if (A.Camp == EHotPointEquipe::Police && A.bPlaceIA)
			{
				OnPlaceReprise.Broadcast(J);
			}
		});
	}
	if (V)
	{
		// revenu en jeu : son compteur d'inactivité repart de là
		HEtat = V->OnEtatChange.AddLambda([this](APlayerState* J, EHotPointEtatVie, EHotPointEtatVie Nouveau)
		{
			if (Nouveau == EHotPointEtatVie::EnJeu)
			{
				Rafraichir(J);
			}
		});
	}
}

void UHotPointPresencePartie::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnJoueurInscrit.Remove(HInscrit);
		P->OnCampDefini.Remove(HCamp);
		P->OnAvance.Remove(HAvance);
		P->OnMoment.Remove(HMoment);
	}
	if (UHotPointViesPartie* V = UHotPointViesPartie::Get(this))
	{
		V->OnEtatChange.Remove(HEtat);
	}
	if (UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this))
	{
		D->OnAbsent.Remove(HAbsent);
		D->OnRevenu.Remove(HRevenu);
	}
	Super::Deinitialize();
}

bool UHotPointPresencePartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

int32 UHotPointPresencePartie::Occupes(EHotPointEquipe Camp, const APlayerState* Sauf) const
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	int32 N = 0;
	if (P && V)
	{
		for (APlayerState* J : P->GetJoueurs())
		{
			// une place est tenue par un joueur encore en jeu (l'attente de réapparition compte)
			N += (J != Sauf && P->GetCamp(J) == Camp && V->EstEnJeu(J)) ? 1 : 0;
		}
	}
	// les absents gardent leur place 120 s (L10)
	if (const UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this))
	{
		N += D->NbAbsents(Camp);
	}
	return N;
}

bool UHotPointPresencePartie::PeutArriver(EHotPointEquipe Camp, FString* Raison) const
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!P)
	{
		return false;
	}
	if (P->EstJouee() && P->GetHeurePartieS() >= HotPointPartieDonnees::Reglage(TEXT("arrivee_fin_s"), 2940.f))
	{
		if (Raison)
		{
			*Raison = TEXT("entrées closes à 49:00");
		}
		return false;
	}
	if (P->GetMoment() == EHotPointMomentPartie::Bilan || P->GetMoment() == EHotPointMomentPartie::Fermee)
	{
		if (Raison)
		{
			*Raison = TEXT("la partie est finie");
		}
		return false;
	}
	const int32 Places = FMath::RoundToInt(HotPointPartieDonnees::Reglage(Camp == EHotPointEquipe::Police ? TEXT("places_forces") : TEXT("places_voleurs"), Camp == EHotPointEquipe::Police ? 5.f : 10.f));
	if (Camp != EHotPointEquipe::Aucune && Occupes(Camp, nullptr) >= Places)
	{
		if (Raison)
		{
			*Raison = FString::Printf(TEXT("plus de place dans ce camp (%d)"), Places);
		}
		return false;
	}
	return true;
}

void UHotPointPresencePartie::Verifier(APlayerState* Joueur)
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!EstServeur() || !P || !V || !Joueur)
	{
		return;
	}
	FPresence& Pr = Presences.FindOrAdd(Joueur);
	const EHotPointEquipe Camp = P->GetCamp(Joueur);
	if (Pr.bArriveeVue && Camp != EHotPointEquipe::Aucune)
	{
		return; // déjà vérifié avec son camp
	}
	Pr.bArriveeVue = Camp != EHotPointEquipe::Aucune;
	if (!P->EstJouee())
	{
		return; // avant 0:00 : tout le monde arrive (la mise en relation remplit les camps)
	}
	FString Raison;
	const bool bHeure = P->GetHeurePartieS() < HotPointPartieDonnees::Reglage(TEXT("arrivee_fin_s"), 2940.f);
	const int32 Places = FMath::RoundToInt(HotPointPartieDonnees::Reglage(Camp == EHotPointEquipe::Police ? TEXT("places_forces") : TEXT("places_voleurs"), Camp == EHotPointEquipe::Police ? 5.f : 10.f));
	if (!bHeure)
	{
		Raison = TEXT("entrées closes à 49:00");
	}
	else if (Camp != EHotPointEquipe::Aucune && Occupes(Camp, Joueur) >= Places)
	{
		Raison = FString::Printf(TEXT("plus de place dans ce camp (%d)"), Places);
	}
	if (!Raison.IsEmpty())
	{
		if (V->EstEnJeu(Joueur))
		{
			UE_LOG(LogHotPoint, Display, TEXT("Présence : arrivée de %s refusée (%s)"), *Joueur->GetPlayerName(), *Raison);
			V->ServeurSignalerHorsPartie(Joueur);
			OnArriveeRefusee.Broadcast(Joueur, Raison);
		}
		return;
	}
	if (Camp == EHotPointEquipe::Police)
	{
		OnPlaceReprise.Broadcast(Joueur); // une IA lui laisse sa place (lot 03)
	}
}

void UHotPointPresencePartie::ServeurSignalerIntention(APlayerState* Joueur)
{
	if (!EstServeur() || !Joueur)
	{
		return;
	}
	Presences.FindOrAdd(Joueur).bSuivi = true;
	Rafraichir(Joueur);
}

void UHotPointPresencePartie::Rafraichir(APlayerState* Joueur)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!P || !Joueur)
	{
		return;
	}
	FPresence& Pr = Presences.FindOrAdd(Joueur);
	Pr.DerniereIntentionS = P->GetHeurePartieS();
	Pr.bAverti = false;
}

float UHotPointPresencePartie::TempsEnVilleS(const APlayerState* Joueur) const
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const FPresence* Pr = Joueur ? Presences.Find(Joueur) : nullptr;
	return P && Pr && P->EstJouee() ? FMath::Max(0.f, P->GetHeurePartieS() - Pr->EntreeS) : 0.f;
}

float UHotPointPresencePartie::InactifDepuisS(const APlayerState* Joueur) const
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const FPresence* Pr = Joueur ? Presences.Find(Joueur) : nullptr;
	return (P && Pr) ? FMath::Max(0.f, P->GetHeurePartieS() - Pr->DerniereIntentionS) : 0.f;
}

void UHotPointPresencePartie::SurAvance(float Avant, float Apres)
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!P || !V)
	{
		return;
	}
	for (const TWeakObjectPtr<APlayerState>& W : AVerifier)
	{
		Verifier(W.Get());
	}
	AVerifier.Reset();
	if (!P->EstJouee())
	{
		return;
	}
	const float Avertir = HotPointPartieDonnees::Reglage(TEXT("inactif_avertissement_s"), 90.f);
	const float Retirer = HotPointPartieDonnees::Reglage(TEXT("inactif_retrait_s"), 180.f);
	TArray<APlayerState*> ARetirer;
	for (TPair<TWeakObjectPtr<APlayerState>, FPresence>& E : Presences)
	{
		APlayerState* J = E.Key.Get();
		if (!J || !E.Value.bSuivi || V->GetEtat(J) != EHotPointEtatVie::EnJeu)
		{
			continue;
		}
		const float Depuis = Apres - E.Value.DerniereIntentionS;
		if (Depuis >= Retirer)
		{
			ARetirer.Add(J);
		}
		else if (Depuis >= Avertir && !E.Value.bAverti)
		{
			E.Value.bAverti = true;
			P->ServeurAnnoncer(TEXT("INACTIF"), J);
			OnAvertiInactif.Broadcast(J);
		}
	}
	for (APlayerState* J : ARetirer)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Présence : %s retiré pour inactivité"), *J->GetPlayerName());
		if (UHotPointProgressionPartie* X = UHotPointProgressionPartie::Get(this))
		{
			X->ServeurSignalerInactif(J); // pas d'XP de temps (L11)
		}
		V->ServeurRetirer(J); // hors jeu ; un policier rend sa place à l'IA
		OnRetireInactif.Broadcast(J);
	}
}

void UHotPointPresencePartie::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (Nouveau == EHotPointMomentPartie::Police || Nouveau == EHotPointMomentPartie::MiseEnPlace)
	{
		TempsSuspendus.Reset();
		// à 0:00, tout le monde repart de zéro (la mise en place ne compte pas comme une absence)
		const UHotPointPartie* P = UHotPointPartie::Get(this);
		for (TPair<TWeakObjectPtr<APlayerState>, FPresence>& E : Presences)
		{
			E.Value.EntreeS = 0.f;
			E.Value.DerniereIntentionS = P ? P->GetHeurePartieS() : 0.f;
			E.Value.bAverti = false;
		}
	}
}
