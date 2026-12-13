// Personnalisation des joueurs (TP1) : pose le composant d'apparence sur l'état de chaque joueur. Voir HotPointPersonnagesSousSysteme.h

#include "Personnages/HotPointPersonnagesSousSysteme.h"
#include "Personnages/HotPointApparenceEtat.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

bool UHotPointPersonnagesSousSysteme::DoesSupportWorldType(const EWorldType::Type TypeMonde) const
{
	return TypeMonde == EWorldType::Game || TypeMonde == EWorldType::PIE;
}

void UHotPointPersonnagesSousSysteme::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	PoigneeArrivee = FGameModeEvents::OnGameModePostLoginEvent().AddUObject(this, &UHotPointPersonnagesSousSysteme::QuandJoueurArrive);
}

void UHotPointPersonnagesSousSysteme::Deinitialize()
{
	FGameModeEvents::OnGameModePostLoginEvent().Remove(PoigneeArrivee);
	Super::Deinitialize();
}

void UHotPointPersonnagesSousSysteme::QuandJoueurArrive(AGameModeBase* Mode, APlayerController* Joueur)
{
	// l'événement est commun à tous les mondes (plusieurs en jeu dans l'éditeur) : seulement celui de ce monde
	if (!Mode || Mode->GetWorld() != GetWorld() || !Joueur)
	{
		return;
	}
	AjouterA(Joueur->PlayerState);
}

FString UHotPointPersonnagesSousSysteme::CleDe(const APlayerState* Etat)
{
	// identifiant du joueur ; fonctions en ligne de CoreOnline.h (IsV1, GetV1Unsafe : l.540-559) et ToString virtuel de
	// FUniqueNetId : pas besoin de lier le module CoreOnline (FUniqueNetIdWrapper::ToString n'est pas en ligne)
	if (!Etat || !Etat->GetUniqueId().IsValid() || !Etat->GetUniqueId().IsV1())
	{
		return FString();
	}
	const FUniqueNetIdPtr& Id = Etat->GetUniqueId().GetV1Unsafe();
	return Id.IsValid() ? Id->ToString() : FString();
}

void UHotPointPersonnagesSousSysteme::Retenir(APlayerState* Etat, const FHotPointApparence& Choix)
{
	UWorld* Monde = Etat ? Etat->GetWorld() : nullptr;
	UHotPointPersonnagesSousSysteme* Moi = Monde ? Monde->GetSubsystem<UHotPointPersonnagesSousSysteme>() : nullptr;
	const FString Cle = CleDe(Etat);
	if (Moi && !Cle.IsEmpty())
	{
		Moi->Choisis.Add(Cle, Choix);
	}
}

UHotPointApparenceEtat* UHotPointPersonnagesSousSysteme::AjouterA(APlayerState* Etat)
{
	if (!Etat || !Etat->HasAuthority())
	{
		return nullptr;
	}
	if (UHotPointApparenceEtat* Existant = Etat->FindComponentByClass<UHotPointApparenceEtat>())
	{
		return Existant;
	}
	UHotPointApparenceEtat* Composant = NewObject<UHotPointApparenceEtat>(Etat, TEXT("ApparenceEtat"));
	Composant->SetIsReplicated(true);
	Etat->AddInstanceComponent(Composant);
	Composant->RegisterComponent();

	// revenu dans la même partie : son choix l'attend (il ne peut pas rechoisir en se reconnectant)
	UWorld* Monde = Etat->GetWorld();
	const UHotPointPersonnagesSousSysteme* Moi = Monde ? Monde->GetSubsystem<UHotPointPersonnagesSousSysteme>() : nullptr;
	const FString Cle = CleDe(Etat);
	if (const FHotPointApparence* Retenu = (Moi && !Cle.IsEmpty()) ? Moi->Choisis.Find(Cle) : nullptr)
	{
		Composant->ServeurRestaurer(*Retenu);
	}
	return Composant;
}
