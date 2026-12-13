// Une cible d'essai des sons d'interaction : voir HotPointSonsCibleEssai.h

#include "Sons/HotPointSonsCibleEssai.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"

AHotPointSonsCibleEssai::AHotPointSonsCibleEssai()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicatingMovement(false);
	bNetLoadOnClient = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Racine")));
}

void AHotPointSonsCibleEssai::ServeurDefinirEtat(FName InObjet, FName InEtat, float DureeS, AActor* InActeur)
{
	if (!HasAuthority())
	{
		return;
	}
	const AGameStateBase* EtatPartie = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	const double Maintenant = EtatPartie ? EtatPartie->GetServerWorldTimeSeconds() : (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0);
	Objet = InObjet;
	Etat = InEtat;
	FinS = DureeS > 0.f ? Maintenant + DureeS : 0.0;
	Acteur = InActeur;
	ForceNetUpdate();
}

FHotPointEtatSonore AHotPointSonsCibleEssai::DonnerEtatSonore() const
{
	FHotPointEtatSonore Sortie;
	Sortie.Objet = Objet;
	Sortie.Etat = Etat;
	Sortie.FinS = FinS;
	Sortie.Acteur = Acteur;
	return Sortie;
}

void AHotPointSonsCibleEssai::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointSonsCibleEssai, Objet);
	DOREPLIFETIME(AHotPointSonsCibleEssai, Etat);
	DOREPLIFETIME(AHotPointSonsCibleEssai, FinS);
	DOREPLIFETIME(AHotPointSonsCibleEssai, Acteur);
}
