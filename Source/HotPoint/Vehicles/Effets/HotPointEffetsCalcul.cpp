// Les effets du pack, calcul pur : voir HotPointEffetsCalcul.h

#include "Vehicles/Effets/HotPointEffetsCalcul.h"

namespace HotPointEffetsCalculPrive
{
	/** Plus petite durée prise comme une vraie durée [s] ; au-dessous, le changement est immédiat (borne, pas un réglage) */
	constexpr float DureeMin = 1.e-4f;

	/** Fumée : la part de rotation de la roue est une part, au plus 1 (le min(… ; 1) du pack : borne, pas un réglage) */
	constexpr float PartRotationMax = 1.f;

	/** Part du chemin faite en Dt vers une cible suivie à Taux [par s] : exponentielle, la même à toutes les cadences d'image */
	float PartSuivie(float Taux, float Dt)
	{
		if (Dt <= 0.f)
		{
			return 0.f;
		}
		return Taux > 0.f ? 1.f - FMath::Exp(-Taux * Dt) : 0.f;
	}

	/** Durée de l'image, jamais négative (ni NaN) */
	float DureeImage(float Dt)
	{
		return Dt > 0.f ? Dt : 0.f;
	}

	/** Couleur sRGB (0 à 1 par canal) vers couleur linéaire */
	FLinearColor CouleurLineaire(float R, float V, float B)
	{
		return FLinearColor::FromSRGBColor(FLinearColor(R, V, B).ToFColor(false));
	}
}

// ---- Tampon des traces ----

void FHotPointTamponTraces::Reinitialiser(int32 InCapacite)
{
	CapaciteMax = FMath::Max(InCapacite, 0);
	Morceaux.Reset(CapaciteMax);
	Prochaine = 0;
}

int32 FHotPointTamponTraces::Ajouter(const FHotPointMorceauTrace& Nouveau)
{
	if (CapaciteMax <= 0)
	{
		return -1;
	}
	// les cases se remplissent dans l'ordre ; une fois le tampon plein, la prochaine case est celle du plus vieux morceau
	const int32 Case = Prochaine;
	if (Case < Morceaux.Num())
	{
		Morceaux[Case] = Nouveau;
	}
	else
	{
		Morceaux.Add(Nouveau);
	}
	Prochaine = (Case + 1) % CapaciteMax;
	return Case;
}

// ---- Fumée des pneus ----

float HotPointEffetsCalcul::AvancerGlissementLisse(float GlissementLisse, float Glissement01, bool bAuSol, float RotationRadS, float Dt, const FHotPointLigneEffets& E)
{
	using namespace HotPointEffetsCalculPrive;
	const float Pas = DureeImage(Dt);
	const float Lisse = FMath::Clamp(GlissementLisse, 0.f, 1.f);
	if (!bAuSol)
	{
		// roue en l'air : la fumée retombe
		return Lisse * (1.f - PartSuivie(E.fumee_air_baisse_par_s, Pas));
	}
	const float Cible = FMath::Clamp(Glissement01, 0.f, 1.f);
	// en montant : plus vite quand la roue tourne vite (part de rotation, au plus 1 : pleine dès 1 / fumee_rotation_facteur rad/s)
	const float PartRotation = FMath::Clamp(FMath::Abs(RotationRadS) * E.fumee_rotation_facteur, 0.f, PartRotationMax);
	const float Taux = Cible > Lisse ? E.fumee_montee_par_s + PartRotation : E.fumee_descente_par_s;
	return FMath::Clamp(Lisse + (Cible - Lisse) * PartSuivie(Taux, Pas), 0.f, 1.f);
}

bool HotPointEffetsCalcul::FumeeAllumee(float GlissementLisse, const FHotPointLigneEffets& E)
{
	return GlissementLisse > E.fumee_seuil;
}

float HotPointEffetsCalcul::TailleFumee(float VitesseMS, const FHotPointLigneEffets& E)
{
	return FMath::Clamp(E.fumee_taille_par_m_s * FMath::Abs(VitesseMS), 0.f, FMath::Max(E.fumee_taille_max, 0.f));
}

FLinearColor HotPointEffetsCalcul::CouleurFumee(const FHotPointLigneEffets& E)
{
	return HotPointEffetsCalculPrive::CouleurLineaire(E.fumee_couleur_r, E.fumee_couleur_v, E.fumee_couleur_b);
}

// ---- Traces au sol ----

float HotPointEffetsCalcul::ForceTrace(float Glissement01, const FHotPointLigneEffets& E)
{
	return FMath::Clamp(Glissement01 - E.trace_retrait, 0.f, 1.f);
}

float HotPointEffetsCalcul::VitessePointCmS(const FVector& VitesseCentreCmS, const FVector& RotationRadS, const FVector& BrasCm)
{
	return static_cast<float>((VitesseCentreCmS + FVector::CrossProduct(RotationRadS, BrasCm)).Size());
}

void HotPointEffetsCalcul::AvancerTrace(FHotPointTraceRoue& Roue, const FVector& PointSol, const FVector& NormaleSol, float Glissement01, bool bAuSol, float VitesseCmS,
	float Dt, const FHotPointLigneEffets& E, TArray<FHotPointMorceauTrace>& MorceauxOut)
{
	using namespace HotPointEffetsCalculPrive;
	const float Pas = DureeImage(Dt);
	const float Force = ForceTrace(Glissement01, E);

	// un saut que la vitesse ne permet pas (R, téléportation) : la trace est coupée, rien n'est posé entre les deux places
	if (Roue.bPointConnu)
	{
		const double SautPermis = FMath::Abs(VitesseCmS) * Pas + FMath::Max(E.trace_pas_cm, 0.f);
		if (FVector::Dist(PointSol, Roue.PointPrecedent) > SautPermis)
		{
			Roue.bEnCours = false;
		}
	}
	Roue.PointPrecedent = PointSol;
	Roue.bPointConnu = true;

	// la trace s'arrête quand la roue quitte le sol ou que sa force tombe à 0
	if (!bAuSol || Force <= 0.f)
	{
		Roue.bEnCours = false;
		return;
	}
	// elle commence quand sa force dépasse trace_debut
	if (!Roue.bEnCours)
	{
		if (Force > E.trace_debut)
		{
			Roue.bEnCours = true;
			Roue.DernierPoint = PointSol;
			Roue.DerniereForce = Force;
		}
		return;
	}
	if (E.trace_pas_cm <= 0.f)
	{
		return;
	}

	// en cours : un morceau de trace_pas_cm exactement chaque fois que la roue a parcouru trace_pas_cm, le reste attend l'image suivante
	const FVector Chemin = PointSol - Roue.DernierPoint;
	const double Longueur = Chemin.Size();
	const int32 Nombre = FMath::Min(static_cast<int32>(FMath::FloorToDouble(Longueur / E.trace_pas_cm)), FMath::Max(E.trace_morceaux, 1));
	if (Nombre <= 0)
	{
		return;
	}
	const FVector Direction = Chemin / Longueur;
	const float ForceDepart = Roue.DerniereForce;
	const FVector Normale = NormaleSol.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	for (int32 Morceau = 1; Morceau <= Nombre; ++Morceau)
	{
		FHotPointMorceauTrace Nouveau;
		Nouveau.Debut = Roue.DernierPoint;
		Nouveau.Fin = Roue.DernierPoint + Direction * E.trace_pas_cm;
		Nouveau.Normale = Normale;
		Nouveau.ForceDebut = Roue.DerniereForce;
		Nouveau.ForceFin = FMath::Lerp(ForceDepart, Force, static_cast<float>(Morceau) / static_cast<float>(Nombre));
		MorceauxOut.Add(Nouveau);
		Roue.DernierPoint = Nouveau.Fin;
		Roue.DerniereForce = Nouveau.ForceFin;
	}
}

void HotPointEffetsCalcul::CoinsMorceau(const FHotPointMorceauTrace& Morceau, const FHotPointLigneEffets& E, FVector (&CoinsOut)[4])
{
	const FVector Normale = Morceau.Normale.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	// côté droit du morceau : normale (haut) × sens du morceau (repère d'Unreal : X avant, Y droite, Z haut)
	FVector Cote = FVector::CrossProduct(Normale, Morceau.Fin - Morceau.Debut).GetSafeNormal();
	if (Cote.IsNearlyZero())
	{
		Cote = FVector::CrossProduct(Normale, FVector::ForwardVector).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
	}
	Cote *= E.trace_demi_largeur_cm;
	const FVector Haut = Normale * E.trace_hauteur_cm;
	CoinsOut[0] = Morceau.Debut - Cote + Haut;
	CoinsOut[1] = Morceau.Debut + Cote + Haut;
	CoinsOut[2] = Morceau.Fin + Cote + Haut;
	CoinsOut[3] = Morceau.Fin - Cote + Haut;
}

FLinearColor HotPointEffetsCalcul::CouleurTrace(const FHotPointLigneEffets& E)
{
	return HotPointEffetsCalculPrive::CouleurLineaire(E.trace_couleur_r, E.trace_couleur_v, E.trace_couleur_b);
}

// ---- Étincelles ----

EHotPointEtincelles HotPointEffetsCalcul::Etincelles(float VitesseChocKmh, const FHotPointLigneEffets& E)
{
	const float Vitesse = FMath::Abs(VitesseChocKmh);
	if (Vitesse > E.etincelles_grosses_kmh)
	{
		return EHotPointEtincelles::Grosses;
	}
	return Vitesse > E.etincelles_petites_kmh ? EHotPointEtincelles::Petites : EHotPointEtincelles::Aucune;
}

bool HotPointEffetsCalcul::EtincellesPermises(float DepuisDernieresS, const FHotPointLigneEffets& E)
{
	return DepuisDernieresS >= E.etincelles_fenetre_s;
}

// ---- Turbo ----

float HotPointEffetsCalcul::AvancerNiveauTurbo(float Niveau, bool bTurbo, float Dt, const FHotPointLigneEffets& E)
{
	using namespace HotPointEffetsCalculPrive;
	const float Pas = DureeImage(Dt);
	float Suivant = FMath::Clamp(Niveau, 0.f, 1.f);
	if (bTurbo)
	{
		// allumé : l'effet part d'au moins turbo_effet_depart, puis monte jusqu'à 1 en turbo_montee_s
		const float Depart = FMath::Clamp(E.turbo_effet_depart, 0.f, 1.f);
		Suivant = FMath::Max(Suivant, Depart);
		Suivant = E.turbo_montee_s > DureeMin ? Suivant + (1.f - Depart) / E.turbo_montee_s * Pas : 1.f;
	}
	else
	{
		// éteint : de 1 à 0 en turbo_retombee_s
		Suivant = E.turbo_retombee_s > DureeMin ? Suivant - Pas / E.turbo_retombee_s : 0.f;
	}
	return FMath::Clamp(Suivant, 0.f, 1.f);
}

float HotPointEffetsCalcul::AvancerFeuxArriere(float Intensite, bool bTurbo, float Dt, const FHotPointLigneEffets& E)
{
	using namespace HotPointEffetsCalculPrive;
	if (bTurbo)
	{
		return E.turbo_feux_intensite;
	}
	if (E.turbo_feux_arret_s <= DureeMin)
	{
		return E.feux_intensite;
	}
	// retour en ligne droite, de turbo_feux_intensite à feux_intensite en turbo_feux_arret_s
	const float Vitesse = FMath::Abs(E.turbo_feux_intensite - E.feux_intensite) / E.turbo_feux_arret_s;
	return FMath::FInterpConstantTo(Intensite, E.feux_intensite, DureeImage(Dt), Vitesse);
}

// ---- Police ----

float HotPointEffetsCalcul::AngleGyrophareDeg(double TempsS, const FHotPointLigneEffets& E)
{
	double Angle = FMath::Fmod(TempsS * static_cast<double>(E.gyrophare_vitesse_deg_s), 360.0);
	if (Angle < 0.0)
	{
		Angle += 360.0;
	}
	return static_cast<float>(Angle);
}

bool HotPointEffetsCalcul::HaloAllume(double TempsS, float PhaseS, const FHotPointLigneEffets& E)
{
	const double Cycle = static_cast<double>(E.halo_allume_s) + static_cast<double>(E.halo_eteint_s);
	if (Cycle <= 0.0 || E.halo_allume_s <= 0.f)
	{
		return false;
	}
	double DansLeCycle = FMath::Fmod(TempsS + static_cast<double>(PhaseS), Cycle);
	if (DansLeCycle < 0.0)
	{
		DansLeCycle += Cycle;
	}
	return DansLeCycle < static_cast<double>(E.halo_allume_s);
}

float HotPointEffetsCalcul::ForceFlash(float DistanceCm, const FHotPointLigneEffets& E)
{
	const float DistanceM = FMath::Abs(DistanceCm) / 100.f;
	const float Plein2 = E.flash_plein_m * E.flash_plein_m;
	const float Nul2 = E.flash_nul_m * E.flash_nul_m;
	if (Nul2 <= Plein2)
	{
		return DistanceM <= E.flash_plein_m ? 1.f : 0.f;
	}
	// plein jusqu'à flash_plein_m, rien au-delà de flash_nul_m, en ligne droite sur le carré de la distance entre les deux
	return 1.f - FMath::Clamp((DistanceM * DistanceM - Plein2) / (Nul2 - Plein2), 0.f, 1.f);
}

FLinearColor HotPointEffetsCalcul::CouleurGyrophare(const FHotPointLigneEffets& E)
{
	return HotPointEffetsCalculPrive::CouleurLineaire(E.gyrophare_couleur_r, E.gyrophare_couleur_v, E.gyrophare_couleur_b);
}
