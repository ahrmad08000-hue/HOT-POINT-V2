#include "Player/HotPointActeur.h"

#include "Components/PrimitiveComponent.h"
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

FBox HotPointActeur::Boite(const AActor* Acteur)
{
	FBox B(ForceInit);
	if (Acteur)
	{
		Acteur->ForEachComponent<UPrimitiveComponent>(false, [&B](const UPrimitiveComponent* C)
		{
			if (C->IsRegistered() && (C->IsCollisionEnabled() || C->IsVisible())) { B += C->Bounds.GetBox(); }
		});
	}
	return B;
}
