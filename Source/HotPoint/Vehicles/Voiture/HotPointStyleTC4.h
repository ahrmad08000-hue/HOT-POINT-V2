#pragma once

#include "CoreMinimal.h"
#include "Vehicles/Voiture/HotPointConduitePoursuite.h"

// Le compteur suit une glisse commandée. Un choc ou une perte d’appui annule la relance.
struct FHotPointLectureGlisse
{
	bool bGlisse = false;
	double Reprise = -10.;

	void Actualiser(const FHotPointMesuresPoursuite& M, double Temps, bool bChoc)
	{
		if (bChoc || M.bPivot || M.bMarcheArriere || M.RouesAuSol < 2 || M.VitesseSolKmh < 15.f)
		{
			*this = {};
			return;
		}
		const float Angle = FMath::Abs(M.GlisseDeg);
		if (!bGlisse && (M.bDrift || M.bFreinMain) && Angle >= 10.f)
		{
			bGlisse = true;
			Reprise = -10.;
		}
		if (bGlisse && Angle < 5.f)
		{
			if (M.RouesAuSol >= 3 && !M.bFreinMain && M.VitesseSolKmh > 18.f && FMath::Abs(M.LacetDegS) < 18.f)
				Reprise = Temps;
			bGlisse = false;
		}
	}
};

// Sur le serveur seulement. Un enchaînement appartient à une possession, sans effet sur la progression.
struct FHotPointStyleTC4
{
	int32 Points = 0, Total = 0, Palier = 0;
	float Fenetre = 0.f, Duree = 0.f, Angle = 0.f, Rotation = 0.f, Propre = 0.f, Pause = 0.f;
	FVector Depart = FVector::ZeroVector;
	bool bPivot = false;

	void Choc()
	{
		const int32 Acquis = Total;
		*this = {};
		Total = Acquis;
		Pause = 1.2f;
	}

	void Avancer(const FHotPointMesuresPoursuite& M, const FVector& Position, float Dt)
	{
		if (Dt <= 0.f) return;
		Pause = FMath::Max(0.f, Pause - Dt);
		if (Fenetre > 0.f && (Fenetre -= Dt) <= 0.f)
		{
			Total += Points;
			Points = Palier = 0;
		}
		if (Pause > 0.f) return;
		const float A = FMath::Abs(M.GlisseDeg);
		if (M.RouesAuSol < 2 || M.VitesseSolKmh < 12.f || M.bMarcheArriere)
		{
			Duree = Angle = Rotation = Propre = 0.f;
			bPivot = false;
			return;
		}
		const bool bCourbe = FMath::Abs(M.AccelLateraleG) > 0.42f && M.VitesseSolKmh > 48.f && A < 5.f;
		const bool bDerive = (M.bDrift || M.bFreinMain) && A > 10.f && M.VitesseSolKmh > 28.f;
		if (Duree == 0.f && !bCourbe && !bDerive && !M.bPivot) return;
		if (Duree == 0.f) Depart = Position;
		Duree += Dt;
		Angle = FMath::Max(A, Angle);
		// La détection du pivot arrive après l'amorce. Reprendre le cap cumulé de la physique
		// pour inclure ces premiers degrés, même à basse vitesse et à faible cadence.
		if (M.bPivot) Rotation = M.RotationPivotDeg;
		else Rotation += Dt * M.LacetDegS;
		if (bCourbe) Propre += Dt;
		bPivot |= M.bPivot;
		if (Duree > 5.f || FMath::Abs(Rotation) > 215.f) { Choc(); return; }
		if (M.bPivot || A >= 5.f || FMath::Abs(M.LacetDegS) > 14.f || bCourbe) return;
		const bool bDemiTour = bPivot && FMath::IsWithinInclusive(FMath::Abs(Rotation), 165.f, 195.f);
		const bool bNet = !bPivot && ((Angle > 12.f && Duree > 0.28f) || Propre > 0.45f);
		if ((bDemiTour || bNet) && FVector::DistSquared2D(Depart, Position) > FMath::Square(400.0))
		{
			Palier = FMath::Min(5, Palier + 1);
			Points += Palier * (bDemiTour ? 150 : 50 + FMath::RoundToInt(FMath::Min(60.f, Angle + Propre * 30.f)));
			Fenetre = 4.f;
			Pause = 0.45f;
		}
		Duree = Angle = Rotation = Propre = 0.f;
		bPivot = false;
	}
};
