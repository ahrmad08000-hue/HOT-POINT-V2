// Le recul de la caméra du joueur qui tire une arme d'Arsenal : voir HotPointReculCamera.h

#include "Weapons/HotPointReculCamera.h"
#include "Data/HotPointTablesJeu.h"
#include "ModeleArme/HotPointModeleArme.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

UHotPointReculCamera::UHotPointReculCamera()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	SetIsReplicatedByDefault(false);
}

UHotPointReculCamera* UHotPointReculCamera::Pour(APawn* Pion)
{
	if (!Pion || !Pion->IsLocallyControlled() || !Cast<APlayerController>(Pion->GetController()))
	{
		return nullptr;
	}
	if (UHotPointReculCamera* Existant = Pion->FindComponentByClass<UHotPointReculCamera>())
	{
		return Existant;
	}
	UHotPointReculCamera* Nouveau = NewObject<UHotPointReculCamera>(Pion, TEXT("ReculCamera"));
	Nouveau->RegisterComponent();
	return Nouveau;
}

void UHotPointReculCamera::Tirer(FName Ligne, bool bVisee, int32 Graine)
{
	FHotPointLigneArmeTir T;
	FHotPointLigneArme Jeu;
	const UWorld* Monde = GetWorld();
	if (!Monde || !HotPointArmesDonnees::TrouverTir(Ligne, T) || !HotPointTablesJeu::TrouverArme(Ligne, Jeu))
	{
		return;
	}
	Regler(Ligne);
	DernierCoup = Motif.Tirer(T, Jeu.cadence_par_s, Monde->GetTimeSeconds(), bVisee ? 1.f : 0.f, Graine);
	ReculAAppliquer += DernierCoup;
	++NbCoups;
}

void UHotPointReculCamera::Coup(FName Ligne, const FRotator& LeCoup)
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}
	Regler(Ligne);
	Motif.DernierTirS = Monde->GetTimeSeconds();
	DernierCoup = LeCoup;
	ReculAAppliquer += LeCoup;
	++NbCoups;
}

void UHotPointReculCamera::Regler(FName Ligne)
{
	FHotPointLigneArmeTir T;
	if (HotPointArmesDonnees::TrouverTir(Ligne, T))
	{
		RetourS = FMath::Max(0.05f, T.recul_retour_s);
		DelaiS = FMath::Max(0.f, T.recul_retour_delai_s);
	}
	FHotPointLigneModeleArme L;
	RetourPart = HotPointModeleArme::Ligne(Ligne, L) ? FMath::Clamp(L.ReculRetourPct / 100.f, 0.f, 1.f) : 1.f;
	bRetourPris = false;
}

void UHotPointReculCamera::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const APawn* Pion = Cast<APawn>(GetOwner());
	APlayerController* PC = Pion ? Cast<APlayerController>(Pion->GetController()) : nullptr;
	const UWorld* Monde = GetWorld();
	if (!PC || !Monde)
	{
		return;
	}
	// la montée : en quelques images (un coup sec, pas un saut d'image)
	FRotator Pas = ReculAAppliquer * FMath::Min(1.f, DeltaTime * 30.f);
	ReculAAppliquer -= Pas;
	ReculApplique += Pas;
	// le retour : quand on cesse de tirer, la visée redescend de ce que le recul a monté (pas de ce que le joueur a corrigé)
	if (Monde->GetTimeSeconds() - Motif.DernierTirS > DelaiS)
	{
		// seule une part revient (Call of Duty, CS2 : le motif se tient à la souris, il ne se défait pas tout seul en entier)
		if (!bRetourPris)
		{
			bRetourPris = true;
			ReculApplique *= RetourPart;
		}
		const FRotator Rend = ReculApplique * FMath::Min(1.f, DeltaTime / RetourS * 2.5f);
		ReculApplique -= Rend;
		Pas -= Rend;
	}
	if (!Pas.IsNearlyZero(0.0001f))
	{
		FRotator Rot = PC->GetControlRotation();
		Rot.Pitch = FRotator::ClampAxis(Rot.Pitch + Pas.Pitch);
		Rot.Yaw += Pas.Yaw;
		PC->SetControlRotation(Rot);
	}
}
