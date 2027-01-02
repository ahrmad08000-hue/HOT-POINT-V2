#include "Partie/HotPointDeconnexionPartie.h"

#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/HotPointPresencePartie.h"

UHotPointDeconnexionPartie* UHotPointDeconnexionPartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointDeconnexionPartie>() : nullptr;
}

TFunction<bool(const APlayerState*)>& UHotPointDeconnexionPartie::FournisseurTenu()
{
	static TFunction<bool(const APlayerState*)> Tenu;
	return Tenu;
}

FString UHotPointDeconnexionPartie::Identite(const APlayerState* Joueur)
{
	if (!Joueur)
	{
		return FString();
	}
	// l'identifiant lui-même (appel virtuel de FUniqueNetId) : FUniqueNetIdWrapper::ToString est dans CoreOnline, que le module ne lie pas
	const FUniqueNetIdRepl& Id = Joueur->GetUniqueId();
	if (Id.IsValid() && Id.IsV1() && Id.GetV1Unsafe().IsValid())
	{
		return Id.GetV1Unsafe()->ToString();
	}
	return Joueur->GetPlayerName();
}

bool UHotPointDeconnexionPartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointDeconnexionPartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>())
	{
		HAvance = P->OnAvance.AddUObject(this, &UHotPointDeconnexionPartie::SurAvance);
		HMoment = P->OnMoment.AddUObject(this, &UHotPointDeconnexionPartie::SurMoment);
	}
}

void UHotPointDeconnexionPartie::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnAvance.Remove(HAvance);
		P->OnMoment.Remove(HMoment);
	}
	Super::Deinitialize();
}

bool UHotPointDeconnexionPartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

bool UHotPointDeconnexionPartie::ServeurGarderPlace(APlayerState* Joueur, EHotPointEquipe Camp)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!EstServeur() || !P || !V || !Joueur || !P->EstJouee() || Camp == EHotPointEquipe::Aucune)
	{
		return false;
	}
	const EHotPointEtatVie Etat = V->GetEtat(Joueur);
	if (Etat != EHotPointEtatVie::EnJeu && Etat != EHotPointEtatVie::AttenteRetour)
	{
		return false; // éliminé, parti avec le convoi, hors partie : rien à garder
	}
	FHotPointAbsence A;
	A.Identite = Identite(Joueur);
	A.Nom = Joueur->GetPlayerName();
	A.Camp = Camp;
	A.DepuisS = P->GetHeurePartieS();
	if (A.Identite.IsEmpty() || TrouverAbsent(A.Identite))
	{
		return false;
	}
	// tenu au départ (plaqué, à terre, menotté) : arrestation confirmée d'abord (L10, socle B)
	const TFunction<bool(const APlayerState*)>& Tenu = FournisseurTenu();
	if (Etat == EHotPointEtatVie::EnJeu && Camp == EHotPointEquipe::Bandit && Tenu && Tenu(Joueur))
	{
		UE_LOG(LogHotPoint, Display, TEXT("Déconnexion : %s part tenu : arrestation confirmée"), *A.Nom);
		V->ServeurSignalerArrestationConfirmee(Joueur, TArray<AActor*>());
		if (V->GetEtat(Joueur) == EHotPointEtatVie::Elimine)
		{
			return false; // plus de vie : sa partie est finie, rien à garder
		}
	}
	if (const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(Joueur)) { A.Service = E->GetService(); }
	if (const auto* Presence = UHotPointPresencePartie::Get(this))
	{
		A.TempsEnVilleS = Presence->TempsEnVilleS(Joueur);
	}
	Absents.Add(A);
	UE_LOG(LogHotPoint, Display, TEXT("Déconnexion : %s absent, place gardée %.0f s"), *A.Nom, HotPointPartieDonnees::Reglage(TEXT("reconnexion_s"), 120.f));
	OnAbsent.Broadcast(Joueur, A);
	return true;
}

bool UHotPointDeconnexionPartie::ServeurPreparerRetour(APlayerState* Joueur, EHotPointEquipe& Camp) const
{
	const FHotPointAbsence* A = EstServeur() ? TrouverAbsent(Identite(Joueur)) : nullptr;
	if (!A)
	{
		return false;
	}
	Camp = A->Camp;
	return true;
}

void UHotPointDeconnexionPartie::ServeurConfirmerRetour(APlayerState* Joueur)
{
	const FString Id = Identite(Joueur);
	const int32 I = EstServeur() ? Absents.IndexOfByPredicate([&Id](const FHotPointAbsence& A) { return A.Identite == Id; }) : INDEX_NONE;
	if (I == INDEX_NONE)
	{
		return;
	}
	const FHotPointAbsence A = Absents[I];
	Absents.RemoveAt(I);
	UE_LOG(LogHotPoint, Display, TEXT("Déconnexion : %s revient après %.0f s"), *A.Nom, UHotPointPartie::Get(this) ? UHotPointPartie::Get(this)->GetHeurePartieS() - A.DepuisS : 0.f);
	if (AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(Joueur))
	{
		// Les autres services doivent déjà voir le bon camp lors de OnRevenu.
		E->ServeurDefinirEquipe(A.Camp);
		E->ServeurRestaurerService(A.Service);
	}
	OnRevenu.Broadcast(Joueur, A);
}

bool UHotPointDeconnexionPartie::ServeurAbsentTenu(const FString& Id)
{
	const FHotPointAbsence* A = EstServeur() ? TrouverAbsent(Id) : nullptr;
	if (!A || A->bDisparu || A->Camp != EHotPointEquipe::Bandit)
	{
		return false; // le corps n'est plus là, ou ce n'est pas un voleur
	}
	UE_LOG(LogHotPoint, Display, TEXT("Déconnexion : %s, absent, est tenu : arrestation confirmée"), *A->Nom);
	const FHotPointAbsence Copie = *A;
	OnAbsentTenu.Broadcast(Copie);
	return true;
}

void UHotPointDeconnexionPartie::ServeurMarquerPlaceIA(const FString& Id)
{
	if (FHotPointAbsence* A = Absents.FindByPredicate([&Id](const FHotPointAbsence& X) { return X.Identite == Id; }))
	{
		A->bPlaceIA = true;
	}
}

bool UHotPointDeconnexionPartie::ServeurFinirAbsence(const FString& Id, bool bElimine)
{
	const int32 I = Absents.IndexOfByPredicate([&Id](const FHotPointAbsence& A) { return A.Identite == Id; });
	if (I == INDEX_NONE)
	{
		return false;
	}
	const FHotPointAbsence A = Absents[I];
	Absents.RemoveAt(I);
	UE_LOG(LogHotPoint, Display, TEXT("Déconnexion : absence de %s finie (%s), place libérée"), *A.Nom, bElimine ? TEXT("éliminé") : TEXT("partie quittée"));
	OnAbsenceFinie.Broadcast(A, bElimine);
	return true;
}

int32 UHotPointDeconnexionPartie::NbAbsents(EHotPointEquipe Camp) const
{
	return Absents.FilterByPredicate([Camp](const FHotPointAbsence& A) { return A.Camp == Camp; }).Num();
}

const FHotPointAbsence* UHotPointDeconnexionPartie::TrouverAbsent(const FString& Id) const
{
	return Id.IsEmpty() ? nullptr : Absents.FindByPredicate([&Id](const FHotPointAbsence& A) { return A.Identite == Id; });
}

void UHotPointDeconnexionPartie::SurAvance(float Avant, float Apres)
{
	if (Absents.Num() == 0 || !EstServeur())
	{
		return;
	}
	const float SurPlace = HotPointPartieDonnees::Reglage(TEXT("deconnexion_sur_place_s"), 30.f);
	const float Garde = HotPointPartieDonnees::Reglage(TEXT("reconnexion_s"), 120.f);
	TArray<FHotPointAbsence> Disparus;
	TArray<FString> Finies;
	for (FHotPointAbsence& A : Absents)
	{
		if (!A.bDisparu && Apres + KINDA_SMALL_NUMBER >= A.DepuisS + SurPlace)
		{
			A.bDisparu = true;
			UE_LOG(LogHotPoint, Display, TEXT("Déconnexion : le personnage de %s disparaît"), *A.Nom);
			Disparus.Add(A);
		}
		if (Apres + KINDA_SMALL_NUMBER >= A.DepuisS + Garde)
		{
			Finies.Add(A.Identite);
		}
	}
	// Un rappel peut retirer une place ou ajouter une absence. Ne pas diffuser
	// directement depuis le tableau en cours de parcours.
	for (const FHotPointAbsence& A : Disparus)
	{
		OnDisparu.Broadcast(A);
	}
	for (const FString& Id : Finies)
	{
		ServeurFinirAbsence(Id, false);
	}
}

void UHotPointDeconnexionPartie::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	// au bilan (ou une partie neuve) : les absences finissent toutes (partie quittée)
	if (EstServeur() && (Nouveau == EHotPointMomentPartie::Bilan || Nouveau == EHotPointMomentPartie::Fermee || Nouveau == EHotPointMomentPartie::MiseEnPlace))
	{
		TArray<FString> Toutes;
		for (const FHotPointAbsence& A : Absents)
		{
			Toutes.Add(A.Identite);
		}
		for (const FString& Id : Toutes)
		{
			ServeurFinirAbsence(Id, false);
		}
	}
}
