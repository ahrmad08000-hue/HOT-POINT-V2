#include "Partie/HotPointRecherchesPartie.h"

#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"

UHotPointRecherchesPartie* UHotPointRecherchesPartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointRecherchesPartie>() : nullptr;
}

TFunction<int32(const APlayerState*)>& UHotPointRecherchesPartie::FournisseurPrime()
{
	static TFunction<int32(const APlayerState*)> Prime;
	return Prime;
}

bool UHotPointRecherchesPartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointRecherchesPartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>())
	{
		HMoment = P->OnMoment.AddUObject(this, &UHotPointRecherchesPartie::SurMoment);
	}
}

void UHotPointRecherchesPartie::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnMoment.Remove(HMoment);
	}
	Super::Deinitialize();
}

bool UHotPointRecherchesPartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

void UHotPointRecherchesPartie::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace)
	{
		ServeurClasser();
	}
}

void UHotPointRecherchesPartie::ServeurClasser()
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!EstServeur() || !P)
	{
		return;
	}
	Liste.Reset();
	Rangs.Reset();
	const TFunction<int32(const APlayerState*)>& Prime = FournisseurPrime();
	struct FCandidat
	{
		APlayerState* Joueur = nullptr;
		int32 Prime = 0;
	};
	TArray<FCandidat> Candidats;
	if (Prime)
	{
		for (APlayerState* J : P->GetJoueurs()) // dans l'ordre d'inscription
		{
			const int32 Montant = (J && P->GetCamp(J) == EHotPointEquipe::Bandit) ? Prime(J) : 0;
			if (Montant > 0)
			{
				Candidats.Add({ J, Montant });
			}
		}
	}
	// la plus forte prime d'abord ; à égalité, l'ordre d'inscription (tri stable)
	Candidats.StableSort([](const FCandidat& A, const FCandidat& B) { return A.Prime > B.Prime; });
	const int32 Nombre = FMath::Min(Candidats.Num(), FMath::Max(0, FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("recherches_nombre"), 3.f))));
	FString Noms;
	for (int32 I = 0; I < Nombre; ++I)
	{
		FHotPointRecherche& R = Liste.AddDefaulted_GetRef();
		R.Nom = Candidats[I].Joueur->GetPlayerName();
		R.Prime = Candidats[I].Prime;
		R.Rang = static_cast<uint8>(I + 1);
		R.Joueur = Candidats[I].Joueur;
		Rangs.Add(UHotPointDeconnexionPartie::Identite(Candidats[I].Joueur), I + 1);
		Noms += FString::Printf(TEXT("%s%s (%d $)"), Noms.IsEmpty() ? TEXT("") : TEXT(", "), *R.Nom, R.Prime);
	}
	if (AHotPointPartieEtat* E = P->GetEtat())
	{
		E->ServeurDefinirRecherches(Liste);
	}
	UE_LOG(LogHotPoint, Display, TEXT("Recherches : %d classé(s) %s"), Liste.Num(), *Noms);
	if (Liste.Num() > 0)
	{
		P->ServeurAnnoncer(TEXT("RECHERCHES"), nullptr, Noms);
	}
}

int32 UHotPointRecherchesPartie::GetRang(const APlayerState* Voleur) const
{
	const int32* R = Voleur ? Rangs.Find(UHotPointDeconnexionPartie::Identite(Voleur)) : nullptr;
	return R ? *R : 0;
}

float UHotPointRecherchesPartie::GetMajoration(const APlayerState* Voleur) const
{
	const int32 Rang = GetRang(Voleur);
	if (Rang == 1)
	{
		return HotPointPartieDonnees::Reglage(TEXT("recherche_n1_mult"), 1.5f);
	}
	return Rang > 1 ? HotPointPartieDonnees::Reglage(TEXT("recherche_n23_mult"), 1.25f) : 1.f;
}
