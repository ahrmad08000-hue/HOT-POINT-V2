// Bloc conduite (T02w) : la caméra libre à la souris. Voir HotPointCameraLibre.h

#include "HotPointCameraLibre.h"

void FHotPointCameraLibre::MettreAJour(float DeltaS, float SourisX, float SourisY, bool bRetourPermis, const FHotPointReglagesCameraLibre& Reglages)
{
	if (!(DeltaS > 0.f))
	{
		return;
	}
	const float Sensibilite = FMath::Max(Reglages.SensibiliteDeg, 0.f);
	if (Sensibilite > 0.f && (SourisX != 0.f || SourisY != 0.f))
	{
		LacetDeg = FRotator::NormalizeAxis(LacetDeg + SourisX * Sensibilite);
		// souris poussée vers le haut : on regarde vers le haut, la caméra descend
		TangageDeg = FMath::Clamp(TangageDeg - SourisY * Sensibilite, -FMath::Max(Reglages.TangageBasDeg, 0.f), FMath::Max(Reglages.TangageHautDeg, 0.f));
		TempsSansSourisS = 0.f;
		return;
	}

	const float AvantS = TempsSansSourisS;
	TempsSansSourisS = FMath::Min(TempsSansSourisS + DeltaS, 1000.f);
	if (!bRetourPermis || (LacetDeg == 0.f && TangageDeg == 0.f))
	{
		return;
	}
	// part de l'image passée après l'attente, et force moyenne de la rampe sur cette part (montée linéaire de 0 à 1 en RampeRetourS)
	const float Attente = FMath::Max(Reglages.AttenteS, 0.f);
	const float Debut = FMath::Max(AvantS, Attente);
	const float Fin = TempsSansSourisS;
	if (Fin <= Debut)
	{
		return;
	}
	// intégrale exacte de la force (0 à 1 en RampeRetourS après l'attente) sur [Debut, Fin] : la même quel que soit le découpage
	// en images
	auto Primitive = [Attente](float T)
	{
		const float U = T - Attente;
		return U <= RampeRetourS ? 0.5f * U * U / RampeRetourS : 0.5f * RampeRetourS + (U - RampeRetourS);
	};
	const float Taux = 3.f / FMath::Max(Reglages.RetourS, 0.05f);
	const float Facteur = FMath::Exp(-Taux * (Primitive(Fin) - Primitive(Debut)));
	LacetDeg *= Facteur;
	TangageDeg *= Facteur;
	// en dessous d'un dixième de degré, la caméra est derrière la voiture
	if (FMath::Abs(LacetDeg) < 0.1f && FMath::Abs(TangageDeg) < 0.1f)
	{
		LacetDeg = 0.f;
		TangageDeg = 0.f;
	}
}

void FHotPointCameraLibre::Reinitialiser()
{
	LacetDeg = 0.f;
	TangageDeg = 0.f;
	TempsSansSourisS = 1000.f;
}
