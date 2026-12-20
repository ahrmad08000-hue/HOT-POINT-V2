#include "Player/HotPointMains.h"

#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Data/HotPointTableJoueur.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Equipement/HotPointPriseGilet.h"
#include "GameFramework/Character.h"
#include "HotPoint.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointATerrePack.h"
#include "Player/HotPointInteractif.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointPersonnage.h"
#include "Player/HotPointTouches.h"
#include "Prison/HotPointSoins.h"
#include "UI/HotPointMenusPack.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointMainsPrive
{
	const FHotPointLigneJoueur& Ligne()
	{
		static FHotPointLigneJoueur L;
		static bool bLue = HotPointTableJoueur::Trouver(L);
		return L;
	}

	/** Ce que d'autres composants du joueur actuel savent déjà faire */
	bool Ailleurs(const AActor* A)
	{
		return A->IsA<AHotPointVoiture>() || A->IsA<AHotPointPersonnage>();
	}
}

UHotPointMains::UHotPointMains()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

UHotPointMains* UHotPointMains::De(const AActor* Acteur) { return Acteur ? Acteur->FindComponentByClass<UHotPointMains>() : nullptr; }
APawn* UHotPointMains::Pion() const { return Cast<APawn>(GetOwner()); }

bool UHotPointMains::ForcageDemande() const
{
	const APawn* P = Pion();
	// sur le serveur, la réponse vient de la demande reçue
	if (!P || Tenue.IsValid() || !P->IsLocallyControlled()) { return bForcage; }
	const APlayerController* PC = Cast<APlayerController>(P->GetController());
	return bForcage || (PC && PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Courir"))));
}

bool UHotPointMains::Libre() const
{
	const APawn* P = Pion();
	const AHotPointJoueurFPS* F = Cast<AHotPointJoueurFPS>(P);
	const UHotPointSoins* Soins = P ? P->FindComponentByClass<UHotPointSoins>() : nullptr;
	return F && F->PeutUtiliserFPS() && !(Soins && Soins->EstEnSoin());
}

bool UHotPointMains::APortee(const AActor* Sur, float MargeCm) const
{
	const FBox B = HotPointActeur::Boite(Sur);
	return B.IsValid && B.ComputeSquaredDistanceToPoint(Pion()->GetPawnViewLocation()) <= FMath::Square(HotPointMainsPrive::Ligne().distance_interaction_cm + MargeCm);
}

AActor* UHotPointMains::ChercherCible() const
{
	const APawn* P = Pion();
	const APlayerController* PC = Cast<APlayerController>(P->GetController());
	if (!PC) { return nullptr; }
	FVector Camera;
	FRotator Angle;
	PC->GetPlayerViewPoint(Camera, Angle);
	const FVector Oeil = P->GetPawnViewLocation();
	const FVector Regard = Angle.Vector();
	const float Portee = HotPointMainsPrive::Ligne().distance_interaction_cm;
	const double Cone = FMath::Cos(FMath::DegreesToRadians(static_cast<double>(HotPointMainsPrive::Ligne().cone_interaction_deg)));
	TArray<FOverlapResult> Voisins;
	GetWorld()->OverlapMultiByObjectType(Voisins, Oeil, FQuat::Identity, FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects),
		FCollisionShape::MakeSphere(Portee), FCollisionQueryParams(SCENE_QUERY_STAT(MainsE), false, P));
	AActor* Mieux = nullptr;
	double MieuxCos = -1.0;
	double MieuxD = 0.0;
	TSet<AActor*> Vus;
	TArray<AActor*> Portes;
	P->GetAttachedActors(Portes, true, true);
	for (const FOverlapResult& V : Voisins)
	{
		AActor* A = V.GetActor();
		bool bDeja = false;
		if (A) { Vus.Add(A, &bDeja); }
		const IHotPointInteractif* I = A && !bDeja ? Cast<IHotPointInteractif>(A) : nullptr;
		if (!I || HotPointMainsPrive::Ailleurs(A)) { continue; }
		// un texte sans action possible (un distributeur, qui ne se force qu'avec Maj) se lit quand même, après ce qui est faisable
		const FHotPointInfoInteraction Info = I->DonnerInfoInteraction(P);
		if (!Info.bDisponible && Info.Message.IsEmpty()) { continue; }
		const FBox B = HotPointActeur::Boite(A);
		if (!B.IsValid) { continue; }
		const FVector Point = B.GetClosestPointTo(Oeil);
		const double D = FVector::Distance(Oeil, Point);
		if (D > Portee) { continue; }
		// le regard traverse la chose : c'est elle, même si son point le plus proche des yeux est au-dessus du regard (un distributeur)
		const bool bEnPlein = FMath::LineBoxIntersection(B, Oeil, Oeil + Regard * (Portee + 100.f), Regard * (Portee + 100.f));
		// un civil ou un employé passe avant un objet posé près de lui
		const double Cos = (D < 1.0 || bEnPlein ? 1.0 : FVector::DotProduct((Point - Oeil) / D, Regard)) + (A->IsA<ACharacter>() ? 0.05 : 0.0) - (Info.bDisponible ? 0.0 : 0.1);
		// à égalité, la plus proche
		if (Cos < Cone || Cos < MieuxCos || (Cos == MieuxCos && D >= MieuxD)) { continue; }
		// un mur entre les yeux et la chose : on ne la voit pas ; un comptoir n'en cache que le bas
		FCollisionQueryParams Vue(SCENE_QUERY_STAT(MainsEVue), false, P);
		Vue.AddIgnoredActor(A);
		Vue.AddIgnoredActors(Portes); // l'arme tenue devant les yeux ne cache rien
		const FVector Centre = B.GetCenter();
		const FVector Vus3[] = { Point, Centre, FVector(Centre.X, Centre.Y, B.Max.Z - 2.0) };
		bool bVue = D <= 20.0;
		FHitResult Mur;
		for (int32 K = 0; K < 3 && !bVue; ++K)
		{
			// le décor de la carte posé au même endroit (la coque d'un distributeur) est la chose elle-même, pas un mur devant elle
			bVue = !GetWorld()->LineTraceSingleByChannel(Mur, Oeil, Vus3[K], ECC_Visibility, Vue) || B.ExpandBy(12.0).IsInside(Mur.ImpactPoint);
		}
		if (!bVue) { continue; }
		MieuxD = D;
		Mieux = A;
		MieuxCos = Cos;
	}
	return Mieux;
}

// ---- Chez lui ----

void UHotPointMains::Appuyer(bool bForcer)
{
	const IHotPointInteractif* I = Cast<IHotPointInteractif>(Cible.Get());
	if (!Libre() || !I) { return; }
	TGuardValue<bool> Garde(bForcage, bForcer);
	const FHotPointInfoInteraction Info = I->DonnerInfoInteraction(Pion());
	if (!Info.bDisponible) { return; }
	AppuiS = GetWorld()->GetTimeSeconds();
	AppuiDureeS = Info.DureeMaintienS;
	ServeurDebut(Cible.Get(), bForcer);
}

void UHotPointMains::Lacher()
{
	if (AppuiS < 0.0) { return; }
	AppuiS = -1.0;
	ServeurFin();
}

void UHotPointMains::AvancerLocal(float Delta)
{
	const APlayerController* PC = Cast<APlayerController>(Pion()->GetController());
	if (!PC || !PC->IsLocalController()) { return; }
	const UHotPointATerrePack* ATerre = UHotPointATerrePack::De(GetOwner());
	const UHotPointPriseGilet* Gilet = UHotPointPriseGilet::De(GetOwner());
	const bool bPris = (ATerre && (ATerre->AUneCible() || ATerre->GetCibleReleve())) || (Gilet && (Gilet->AUneCible() || Gilet->GetCibleEnCours()));
	const bool bPeut = Libre() && !bPris && !UHotPointMenusPack::EstOuvert(GetWorld());
	Recherche -= Delta;
	if (!bPeut) { if (!bVisePourTest) { Cible.Reset(); } }
	else if (Recherche <= 0.f && AppuiS < 0.0 && !bVisePourTest)
	{
		Recherche = 0.1f;
		Cible = ChercherCible();
	}
	const bool bE = bPeut && PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Agir")));
	const bool bNouveau = bE && !bToucheE;
	const bool bLache = !bE && bToucheE;
	bToucheE = bE;
	Invite.Reset();
	InviteAvancee = -1.f;

	if (const IHotPointInteractif* I = Cast<IHotPointInteractif>(Cible.Get()))
	{
		if (bNouveau) { Appuyer(PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Courir")))); }
		else if (bLache) { Lacher(); }
		const FHotPointInfoInteraction Info = I->DonnerInfoInteraction(Pion());
		if (!Info.bDisponible) { AppuiS = -1.0; }
		if (!Info.bDisponible && Info.Message.IsEmpty()) { Cible.Reset(); return; }
		Invite = Info.Message.ToString();
		if (AppuiS >= 0.0 && AppuiDureeS > 0.f) { InviteAvancee = FMath::Clamp(static_cast<float>(GetWorld()->GetTimeSeconds() - AppuiS) / AppuiDureeS, 0.f, 1.f); }
		return;
	}
	if (AppuiS >= 0.0 && !bSigne) { Lacher(); }

	// rien à prendre ici : sa marque, dans un lieu qu'il vient de voler (T26)
	UHotPointCarriere* C = bPeut ? UHotPointCarriere::De(Pion()->GetPlayerState()) : nullptr;
	const bool bPeutSigner = C && C->PeutSigner();
	if (bSigne && (!bPeutSigner || bLache))
	{
		if (C) { C->DemanderSigner(false); }
		bSigne = false;
		AppuiS = -1.0;
	}
	if (!bPeutSigner) { return; }
	if (bNouveau)
	{
		bSigne = true;
		AppuiS = GetWorld()->GetTimeSeconds();
		C->DemanderSigner(true);
	}
	Invite = TEXT("E (maintenir) — Laisser ta marque");
	if (bSigne) { InviteAvancee = FMath::Clamp(static_cast<float>(GetWorld()->GetTimeSeconds() - AppuiS) / HotPointCarriereTables::Reglage(TEXT("signature_s"), 2.f), 0.f, 1.f); }
}

// ---- Chez le serveur ----

void UHotPointMains::ServeurDebut_Implementation(AActor* Sur, bool bForcer)
{
	APawn* P = Pion();
	IHotPointInteractif* I = Cast<IHotPointInteractif>(Sur);
	if (!I || !Libre() || HotPointMainsPrive::Ailleurs(Sur) || !APortee(Sur, 100.f) || Tenue.Get() == Sur) { return; }
	Couper();
	// on ne force pas une serrure en courant
	bForcage = bForcer && P->GetVelocity().Size2D() <= HotPointMainsPrive::Ligne().vitesse_marche_cm_s + 10.f;
	const FHotPointInfoInteraction Info = I->DonnerInfoInteraction(P);
	if (!Info.bDisponible) { bForcage = false; return; }
	if (Info.DureeMaintienS <= 0.f)
	{
		I->Interagir(P);
		bForcage = false;
		return;
	}
	Tenue = Sur;
	DebutS = GetWorld()->GetTimeSeconds();
	DureeS = Info.DureeMaintienS;
	SanteDebut = UHotPointPackJoueur::SanteDe(P);
	I->DebutMaintien(P);
}

void UHotPointMains::ServeurFin_Implementation() { Couper(); }

void UHotPointMains::Couper()
{
	AActor* Sur = Tenue.Get();
	Tenue.Reset();
	if (IHotPointInteractif* I = Cast<IHotPointInteractif>(Sur)) { I->FinMaintien(Pion(), false); }
	bForcage = false;
}

void UHotPointMains::AvancerServeur()
{
	AActor* Sur = Tenue.Get();
	IHotPointInteractif* I = Cast<IHotPointInteractif>(Sur);
	if (!I) { return; }
	APawn* P = Pion();
	if (!Libre() || !APortee(Sur, 120.f) || !I->DonnerInfoInteraction(P).bDisponible) { Couper(); return; }
	if (GetWorld()->GetTimeSeconds() - DebutS < DureeS) { return; }
	Tenue.Reset();
	I->Interagir(P);
	if (IsValid(Sur)) { I->FinMaintien(P, true); }
	bForcage = false;
}

void UHotPointMains::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction)
{
	Super::TickComponent(Delta, Type, Fonction);
	if (!Pion()) { return; }
	if (GetOwner()->HasAuthority()) { AvancerServeur(); }
	AvancerLocal(Delta);
}

void UHotPointMains::EndPlay(const EEndPlayReason::Type Raison)
{
	if (GetOwner() && GetOwner()->HasAuthority() && Raison == EEndPlayReason::Destroyed) { Couper(); }
	Super::EndPlay(Raison);
}
