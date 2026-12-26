#include "Player/HotPointActeur.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Engine/World.h"

#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Character.h"
#include "Data/HotPointTablesJeu.h"
#include "Player/HotPointATerrePack.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointMains.h"
#include "Player/HotPointPersonnage.h"
#include "Weapons/HotPointArmes.h"

APawn* HotPointActeur::Joueur(const AActor* Acteur)
{
	return Acteur && (Acteur->IsA<AHotPointPersonnage>() || Acteur->IsA<AHotPointJoueurFPS>()) ? const_cast<APawn*>(Cast<APawn>(Acteur)) : nullptr;
}

bool HotPointActeur::ForcageDemande(const APawn* Acteur)
{
	if (const AHotPointPersonnage* P = Cast<AHotPointPersonnage>(Acteur)) { return P->EstForcageDemande(); }
	const UHotPointMains* M = UHotPointMains::De(Acteur);
	return M && M->ForcageDemande();
}

bool HotPointActeur::EnVoiture(const APawn* Acteur)
{
	if (const AHotPointPersonnage* P = Cast<AHotPointPersonnage>(Acteur)) { return P->EstEnVoiture(); }
	return UHotPointPackJoueur::VoitureDe(Acteur) != nullptr;
}

APawn* HotPointActeur::Conducteur(const AHotPointVoiture* Voiture)
{
	if (!Voiture) { return nullptr; }
	if (APawn* P = Voiture->GetConducteur()) { return P; }
	return UHotPointPackJoueur::JoueurAuVolant(Voiture);
}

bool HotPointActeur::Voit(const APawn* Acteur, const AActor* Chose, bool bLarge)
{
	const UWorld* Monde = Acteur ? Acteur->GetWorld() : nullptr;
	// un corps : sa capsule ; ses maillages (arme, sac) débordent d'un mètre et passeraient à travers un mur
	const ACharacter* Corps = Cast<ACharacter>(Chose);
	// (prise debout et droite : ses bornes grossissent de 40 % quand le corps tourne et avalaient une cloison entre deux personnes)
	const UCapsuleComponent* Capsule = Corps ? Corps->GetCapsuleComponent() : nullptr;
	const float R = Capsule ? Capsule->GetScaledCapsuleRadius() : 0.f;
	// 26/12 : une chose tournée se mesure dans son propre repère ; droite, sa boîte grossissait de 40 % et sortait du mur contre lequel elle est
	// posée (le secrétaire de la cathédrale se crochetait du dehors)
	const FTransform Repere = Capsule || !Chose ? FTransform::Identity : FTransform(Chose->GetActorRotation(), Chose->GetActorLocation());
	const FBox B = Capsule ? FBox::BuildAABB(Capsule->GetComponentLocation(), FVector(R, R, Capsule->GetScaledCapsuleHalfHeight())) : Boite(Chose, Repere);
	const double Marge = Capsule ? 0.0 : 12.0;
	if (!Monde || !B.IsValid) { return false; }
	const FVector Oeil = Acteur->GetPawnViewLocation();
	const FVector C = B.GetCenter();
	const FVector Centre = Repere.TransformPosition(C);
	const FVector Points[] = { Repere.TransformPosition(B.GetClosestPointTo(Repere.InverseTransformPosition(Oeil))), Centre, Repere.TransformPosition(FVector(C.X, C.Y, B.Max.Z - 2.0)) };
	if (FVector::DistSquared(Oeil, Points[0]) <= FMath::Square(20.0)) { return true; }
	FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointVoit), false, Acteur);
	Q.AddIgnoredActor(Chose);
	TArray<AActor*> Portes; // l'arme tenue devant les yeux ne cache rien
	Acteur->GetAttachedActors(Portes, true, true);
	Q.AddIgnoredActors(Portes);
	const FVector Cote = FVector::CrossProduct(FVector::UpVector, (Centre - Oeil).GetSafeNormal2D()) * 30.0;
	for (int32 K = 0; K < (bLarge ? 3 : 1); ++K)
	{
		const FVector De = Oeil + Cote * (K == 1 ? 1.0 : K == 2 ? -1.0 : 0.0);
		// l'œil décalé ne passe pas de l'autre côté d'une cloison
		if (K > 0 && Monde->LineTraceTestByChannel(Oeil, De, ECC_Visibility, Q)) { continue; }
		for (const FVector& Vers : Points)
		{
			// le décor de la carte posé au même endroit (la coque d'un distributeur) est la chose elle-même, pas un mur devant elle
			FHitResult Mur;
			if (!Monde->LineTraceSingleByChannel(Mur, De, Vers, ECC_Visibility, Q) || B.ExpandBy(Marge).IsInside(Repere.InverseTransformPosition(Mur.ImpactPoint))) { return true; }
		}
	}
	return false;
}

bool HotPointActeur::Neutralise(const APawn* Acteur)
{
	if (const AHotPointPersonnage* P = Cast<AHotPointPersonnage>(Acteur)) { return P->EstNeutralise(); }
	return UHotPointATerrePack::EstNeutralise(Acteur);
}

bool HotPointActeur::ATerre(const APawn* Acteur)
{
	const AHotPointPersonnage* P = Cast<AHotPointPersonnage>(Acteur);
	return P ? P->EstATerre() : UHotPointATerrePack::EstNeutralise(Acteur);
}

AActor* HotPointActeur::CibleTenue(const APawn* Acteur)
{
	if (const AHotPointPersonnage* P = Cast<AHotPointPersonnage>(Acteur)) { return P->GetCibleMaintenue(); }
	const UHotPointMains* M = UHotPointMains::De(Acteur);
	return M ? M->GetCibleTenue() : nullptr;
}

void HotPointActeur::CouperMaintien(APawn* Acteur)
{
	if (AHotPointPersonnage* P = Cast<AHotPointPersonnage>(Acteur)) { P->CouperMaintien(); }
	else if (UHotPointMains* M = UHotPointMains::De(Acteur)) { M->Couper(); }
}

FName HotPointActeur::Arme(const APawn* Acteur)
{
	if (const AHotPointPersonnage* P = Cast<AHotPointPersonnage>(Acteur)) { return P->GetArmes() ? P->GetArmes()->GetArme() : NAME_None; }
	const AHotPointJoueurFPS* F = Cast<AHotPointJoueurFPS>(Acteur);
	return F && F->CaseFPS() >= 0 ? F->LigneFPS() : NAME_None;
}

bool HotPointActeur::ArmeAFeu(const APawn* Acteur)
{
	if (const AHotPointPersonnage* P = Cast<AHotPointPersonnage>(Acteur)) { return P->GetArmes() && P->GetArmes()->EstArmeAFeu(); }
	FHotPointLigneArme L;
	const FName Nom = Arme(Acteur);
	return !Nom.IsNone() && HotPointTablesJeu::TrouverArme(Nom, L) && L.chargeur > 0;
}

bool HotPointActeur::ArmeVide(const APawn* Acteur)
{
	if (const AHotPointPersonnage* P = Cast<AHotPointPersonnage>(Acteur)) { return P->GetArmes() && P->GetArmes()->EstArmeAFeu() && P->GetArmes()->GetChargeur() <= 0; }
	const AHotPointJoueurFPS* F = Cast<AHotPointJoueurFPS>(Acteur);
	int32 Chargeur = 0, Max = 0, Reserve = 0;
	float Recharge = -1.f;
	if (F) { F->LireBallesFPS(Chargeur, Max, Reserve, Recharge); }
	return Max > 0 && Chargeur <= 0;
}

bool HotPointActeur::EnJoue(const APawn* Acteur)
{
	const AHotPointJoueurFPS* F = Cast<AHotPointJoueurFPS>(Acteur);
	return ArmeAFeu(Acteur) && (!F || (F->PeutUtiliserFPS() && F->ViseFPS() && !F->RechargeFPS()));
}

double HotPointActeur::TempsVue(const APawn* Acteur)
{
	const AHotPointPersonnage* P = Cast<AHotPointPersonnage>(Acteur);
	return P ? P->GetTempsVueInteraction() : (Acteur && Acteur->GetWorld() ? Acteur->GetWorld()->GetTimeSeconds() : 0.0);
}

FBox HotPointActeur::Boite(const AActor* Acteur, const FTransform& Repere)
{
	FBox B(ForceInit);
	if (Acteur)
	{
		Acteur->ForEachComponent<UPrimitiveComponent>(false, [&B, &Repere](const UPrimitiveComponent* C)
		{
			if (C->IsRegistered() && (C->IsCollisionEnabled() || C->IsVisible())) { B += C->CalcBounds(C->GetComponentTransform().GetRelativeTransform(Repere)).GetBox(); }
		});
	}
	return B;
}
