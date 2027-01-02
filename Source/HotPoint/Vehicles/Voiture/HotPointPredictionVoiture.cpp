// La voiture en réseau sans retard : voir HotPointPredictionVoiture.h

#include "Vehicles/Voiture/HotPointPredictionVoiture.h"

void FHotPointPredictionVoiture::AjouterEntree(int32 Pas, const FHotPointEntreesVoiture& Entree)
{
	int32 Place = Entrees.Num();
	while (Place > 0 && Entrees[Place - 1].Key > Pas)
	{
		--Place;
	}
	if (Place > 0 && Entrees[Place - 1].Key == Pas)
	{
		Entrees[Place - 1].Value = Entree;
		return;
	}
	Entrees.Insert(TPair<int32, FHotPointEntreesVoiture>(Pas, Entree), Place);
	if (Entrees.Num() > Capacite)
	{
		Entrees.RemoveAt(0, Entrees.Num() - Capacite);
	}
}

bool FHotPointPredictionVoiture::EntreePourPas(int32 Pas, FHotPointEntreesVoiture& Sortie)
{
	int32 Derniere = INDEX_NONE;
	for (int32 I = 0; I < Entrees.Num() && Entrees[I].Key <= Pas; ++I)
	{
		Derniere = I;
	}
	if (Derniere == INDEX_NONE)
	{
		return false;
	}
	Sortie = Entrees[Derniere].Value;
	// celles d'avant ne serviront plus ; celle-ci reste en service jusqu'à la suivante
	if (Derniere > 0)
	{
		Entrees.RemoveAt(0, Derniere);
	}
	return true;
}

void FHotPointPredictionVoiture::Noter(const FHotPointEtatCorps& Etat)
{
	// un pas déjà noté (ou plus ancien : l'horloge a été recalée) efface ce qui suit
	while (Historique.Num() > 0 && Historique.Last().Pas >= Etat.Pas)
	{
		Historique.Pop(EAllowShrinking::No);
	}
	Historique.Add(Etat);
	if (Historique.Num() > Capacite)
	{
		Historique.RemoveAt(0, Historique.Num() - Capacite);
	}
}

FHotPointRecalage FHotPointPredictionVoiture::Recaler(const FHotPointEtatCorps& Serveur, FHotPointEtatCorps& Actuel)
{
	FHotPointRecalage Recalage;
	const int32 Index = Historique.IndexOfByPredicate([&Serveur](const FHotPointEtatCorps& Etat) { return Etat.Pas == Serveur.Pas; });
	if (Index == INDEX_NONE)
	{
		return Recalage;
	}
	Recalage.bTrouve = true;
	const FHotPointEtatCorps& Ancien = Historique[Index];
	const FVector EcartPlace = Serveur.Place - Ancien.Place;
	const FVector EcartVitesse = Serveur.Vitesse - Ancien.Vitesse;
	const FVector EcartRotationVitesse = Serveur.VitesseAngulaire - Ancien.VitesseAngulaire;
	FQuat EcartRotation = (Serveur.Rotation * Ancien.Rotation.Inverse()).GetNormalized();
	// la même rotation, par le plus court (un quaternion et son opposé tournent pareil)
	if (EcartRotation.W < 0.0)
	{
		EcartRotation = FQuat(-EcartRotation.X, -EcartRotation.Y, -EcartRotation.Z, -EcartRotation.W);
	}
	Recalage.PlaceCm = EcartPlace.Size();
	Recalage.AngleDeg = FMath::RadiansToDegrees(EcartRotation.GetAngle());
	Recalage.VitesseCmS = EcartVitesse.Size();
	if (Recalage.PlaceCm < SeuilPlaceCm && Recalage.AngleDeg < SeuilAngleDeg && Recalage.VitesseCmS < SeuilVitesseCmS)
	{
		return Recalage;
	}
	Recalage.bApplique = true;
	// la hauteur et l'assiette : reprises seulement quand l'écart est grand (voiture vraiment ailleurs) ; sinon le cap seul (rotation autour
	// de la verticale) et la place et les vitesses à plat
	const FVector HautServeur = Serveur.Rotation.GetUpVector();
	const FVector HautAncien = Ancien.Rotation.GetUpVector();
	const double AssietteDeg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(HautServeur, HautAncien), -1.0, 1.0)));
	Recalage.bAssiette = FMath::Abs(EcartPlace.Z) > SeuilHauteurCm || AssietteDeg > SeuilAssietteDeg;
	FVector Place = EcartPlace;
	FVector Vitesse = EcartVitesse;
	FVector RotationVitesse = EcartRotationVitesse;
	FQuat Rotation = EcartRotation;
	if (!Recalage.bAssiette)
	{
		Place.Z = 0.0;
		Vitesse.Z = 0.0;
		RotationVitesse.X = 0.0;
		RotationVitesse.Y = 0.0;
		const double CapServeur = FMath::Atan2(Serveur.Rotation.GetForwardVector().Y, Serveur.Rotation.GetForwardVector().X);
		const double CapAncien = FMath::Atan2(Ancien.Rotation.GetForwardVector().Y, Ancien.Rotation.GetForwardVector().X);
		Rotation = FQuat(FVector::UpVector, FMath::UnwindRadians(CapServeur - CapAncien));
	}
	auto Ajouter = [&](FHotPointEtatCorps& Etat)
	{
		Etat.Place += Place;
		Etat.Rotation = (Rotation * Etat.Rotation).GetNormalized();
		Etat.Vitesse += Vitesse;
		Etat.VitesseAngulaire += RotationVitesse;
	};
	Ajouter(Actuel);
	for (int32 I = Index; I < Historique.Num(); ++I)
	{
		Ajouter(Historique[I]);
	}
	return Recalage;
}

void FHotPointPredictionVoiture::Recevoir(const FHotPointEntreesVoiture& Entree, int32 Pas)
{
	bDistant = true;
	SilenceS = 0.f;
	if (Pas == INDEX_NONE)
	{
		// L'horloge réseau est en cours de resynchronisation.
		Entrees.Reset();
		Commande = Entree;
	}
	else
	{
		AjouterEntree(Pas, Entree);
	}
}

void FHotPointPredictionVoiture::LireCommandes(int32 Pas, float Dt, FHotPointEntreesVoiture& Sortie)
{
	if (!bDistant) { return; }
	SilenceS += FMath::Max(Dt, 0.f);
	if (SilenceS >= 0.5f)
	{
		Entrees.Reset();
		Commande = {};
	}
	else
	{
		EntreePourPas(Pas, Commande);
	}
	Sortie = Commande;
}

void FHotPointPredictionVoiture::Reinitialiser()
{
	bDistant = false;
	SilenceS = 0.f;
	Commande = {};
	Entrees.Reset();
	Historique.Reset();
}
