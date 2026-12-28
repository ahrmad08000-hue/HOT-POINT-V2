#include "Partie/Filieres/HotPointSortieJoueur.h"

#include "Core/HotPointEtatJoueur.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HotPoint.h"
#include "Net/UnrealNetwork.h"
#include "Partie/HotPointPartie.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointMains.h"
#include "Player/HotPointSiege.h"
#include "Player/HotPointTouches.h"
#include "UI/HotPointMenusPack.h"
#include "Vehicles/Saisie/HotPointSaisie.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

UHotPointSortieJoueur::UHotPointSortieJoueur()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UHotPointSortieJoueur::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UHotPointSortieJoueur, Telephone, COND_OwnerOnly);
	DOREPLIFETIME(UHotPointSortieJoueur, bSonne);
}

// ============================================================================================================ serveur

APlayerState* UHotPointSortieJoueur::Joueur() const
{
	// (au volant ou passager, son personnage n'a plus d'état : son propriétaire est resté son contrôleur)
	const APawn* P = Cast<APawn>(GetOwner());
	const APlayerController* PC = P ? Cast<APlayerController>(P->GetController() ? P->GetController() : P->GetOwner()) : nullptr;
	return PC ? PC->PlayerState : nullptr;
}

void UHotPointSortieJoueur::ServeurDefinirTelephone(const FHotPointTelephone& T)
{
	if (!(T == Telephone)) { Telephone = T; }
}

void UHotPointSortieJoueur::ServeurSonner(float S)
{
	bSonne = S > 0.f;
	SonneJusqua = GetWorld()->GetTimeSeconds() + S;
}

void UHotPointSortieJoueur::ServeurAppeler_Implementation()
{
	FString Raison;
	UHotPointFilieres* F = UHotPointFilieres::Get(this);
	if (F && !F->ServeurAppeler(Joueur(), &Raison)) { ClientReponse(Raison); }
}

void UHotPointSortieJoueur::ServeurTenir_Implementation(AHotPointVoiture* V)
{
	if (UHotPointFilieres* F = UHotPointFilieres::Get(this)) { F->ServeurTenir(Joueur(), V); }
}

void UHotPointSortieJoueur::ServeurDescendre_Implementation()
{
	if (UHotPointFilieres* F = UHotPointFilieres::Get(this)) { F->ServeurDescendre(Joueur()); }
}

// ============================================================================================================ chez le joueur

void UHotPointSortieJoueur::Dire(const FString& Texte, double S)
{
	Mot = Texte;
	MotFin = GetWorld()->GetTimeSeconds() + S;
}

void UHotPointSortieJoueur::ClientReponse_Implementation(const FString& Texte) { Dire(Texte, 3.0); }

void UHotPointSortieJoueur::ClientVibre_Implementation() { Dire(TEXT("Ton téléphone vibre : le fourgon arrive"), 4.0); }

APlayerController* UHotPointSortieJoueur::Local() const
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	APawn* P = PC && PC->IsLocalController() ? PC->GetPawn() : nullptr;
	if (!P) { return nullptr; }
	if (const AHotPointSiege* S = Cast<AHotPointSiege>(P)) { return S->GetCorps() == GetOwner() ? PC : nullptr; }
	if (const AHotPointVoiture* V = Cast<AHotPointVoiture>(P)) { return HotPointActeur::Conducteur(V) == GetOwner() ? PC : nullptr; }
	return P == GetOwner() ? PC : nullptr;
}

AHotPointVoiture* UHotPointSortieJoueur::VehiculeProche() const
{
	const double Portee = HotPointFilieres::Reglage(TEXT("montee_m"), 3.f) * 100.0;
	for (TActorIterator<AHotPointVoiture> It(GetWorld()); It; ++It)
	{
		if (It->bDuPasseur && !It->EstMoteurCasse() && !It->EstSaisie() && It->GetVitesseSolKmh() < 5.f && UHotPointSaisie::DistanceBord(*It, GetOwner()->GetActorLocation()) <= Portee) { return *It; }
	}
	return nullptr;
}

void UHotPointSortieJoueur::AppliquerSonne()
{
	ACharacter* C = Cast<ACharacter>(GetOwner());
	if (!C) { return; }
	if (GetOwner()->HasAuthority() && bSonne && GetWorld()->GetTimeSeconds() >= SonneJusqua) { bSonne = false; }
	if (bSonne == bSonneApplique && !bSonne) { return; }
	// le serveur et son joueur, ensemble : aucune correction
	if (bSonne) { C->GetCharacterMovement()->DisableMovement(); }
	else { C->GetCharacterMovement()->SetMovementMode(MOVE_Falling); }
	bSonneApplique = bSonne;
}

void UHotPointSortieJoueur::LireTelephone(APlayerController* PC, float Dt)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!P || !P->EstJouee()) { return; }
	const float Duree = HotPointFilieres::Reglage(TEXT("appel_maintien_s"), 2.f);
	const double T = GetWorld()->GetTimeSeconds();
	const bool bT = PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Radio"))) && !HotPointActeur::Neutralise(Cast<APawn>(GetOwner()));
	if (bT) { EcranJusqua = T + 3.0; }
	const FHotPointTelephone& Tel = Telephone;
	const bool bPeutAppeler = Tel.Etat == 0 || (Tel.Etat == 2 && Tel.bChange);
	if (Appel.Avancer(bT && bPeutAppeler, Dt, Duree)) { ServeurAppeler(); }
	if (T < MotFin)
	{
		Invite = Mot;
		return;
	}
	if (Tel.Etat == 1)
	{
		Invite = TEXT("Tu appelles : la police apprend ton quartier. Bouge !");
		return;
	}
	if (T >= EcranJusqua) { return; }
	// le téléphone en main : lui seul dit l'heure (rien ne reste à l'écran)
	const FString Touche = HotPointTouches::Etiquette(HotPointTouches::Touche(TEXT("Radio")));
	const float Heure = P->GetHeurePartieS();
	const int32 Reste = FMath::Max(0, FMath::CeilToInt(Tel.HeureS - Heure));
	const int32 Metres = FMath::RoundToInt(FVector::Dist2D(GetOwner()->GetActorLocation(), Tel.Lieu) / 100.0);
	if (Tel.Etat == 2)
	{
		Invite = FString::Printf(TEXT("Le fourgon arrive dans %d s, à %d m d'ici"), Reste, Metres);
		if (Tel.bChange) { Invite += FString::Printf(TEXT("\n%s (maintenir) : changer de coin"), *Touche); }
	}
	else if (Tel.Etat == 3) { Invite = FString::Printf(TEXT("Le fourgon t'attend à %d m, encore %d s"), Metres, Reste); }
	else if (Tel.Etat == 0)
	{
		const int32 Pct = HotPointFilieres::CommissionPour(GetOwner(), Heure);
		Invite = Tel.RappelS > Heure ? FString::Printf(TEXT("Le passeur ne répond pas avant %d s"), FMath::CeilToInt(Tel.RappelS - Heure))
			: FString::Printf(TEXT("%s (maintenir) : appeler le fourgon%s"), *Touche, *(Pct > 0 ? FString::Printf(TEXT(" (il prend %d %%)"), Pct) : FString()));
	}
	if (bT && bPeutAppeler && !Appel.bFait) { InviteAvancee = Appel.Avancee(Duree); }
}

void UHotPointSortieJoueur::LireMontee(APlayerController* PC, float Dt)
{
	const bool bE = PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Agir"))) || HotPointTouches::JustePressee(PC, TEXT("Agir"));
	if (!bE) { bAttendRelache = false; }
	const UHotPointConduitePack* C = UHotPointConduitePack::De(GetOwner());
	if (C && C->EstPassager())
	{
		// à bord
		if (Telephone.Etat == 4)
		{
			Invite = TEXT("TIENS BON : IL FUIT");
			InviteAvancee = Telephone.FaitPct / 100.f;
		}
		else if (Telephone.Etat == 5)
		{
			Invite = HotPointTouches::InviteAction(TEXT("À bord\nE : descendre"));
			if (bE && !bAttendRelache)
			{
				bAttendRelache = true;
				ServeurDescendre();
			}
		}
		Montee = FHotPointMaintienTouche();
		return;
	}
	const UHotPointMains* Mains = UHotPointMains::De(GetOwner());
	const bool bLibre = C && !C->GetVoiture() && !bSonne && !HotPointActeur::Neutralise(Cast<APawn>(GetOwner())) && !(Mains && Mains->AUneCible());
	AHotPointVoiture* V = bLibre ? VehiculeProche() : nullptr;
	AHotPointVoiture* Voulu = bE && !bAttendRelache ? V : nullptr;
	if (Voulu != Tenu.Get())
	{
		Tenu = Voulu;
		ServeurTenir(Voulu);
	}
	const float Duree = HotPointFilieres::Reglage(TEXT("montee_s"), 2.f);
	if (!Telephone.bPause || !Voulu) { Montee.Avancer(Voulu != nullptr, Dt, Duree); }
	if (V)
	{
		Invite = Voulu && Telephone.bPause ? TEXT("LA POLICE VOIT LE VÉHICULE : ATTENDS") : HotPointTouches::InviteAction(TEXT("E (maintenir) — Monter et sortir de la ville"));
		InviteAvancee = Voulu ? Montee.Avancee(Duree) : -1.f;
	}
}

void UHotPointSortieJoueur::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fonction)
{
	Super::TickComponent(Dt, Type, Fonction);
	AppliquerSonne();
	Invite.Reset();
	InviteAvancee = -1.f;
	APlayerController* PC = Local();
	const AHotPointEtatJoueur* E = PC ? Cast<AHotPointEtatJoueur>(PC->PlayerState) : nullptr;
	if (!E || E->GetEquipe() != EHotPointEquipe::Bandit || !UHotPointFilieres::EstActif() || UHotPointMenusPack::EstOuvert(GetWorld()))
	{
		return;
	}
	LireTelephone(PC, Dt);
	LireMontee(PC, Dt);
}
