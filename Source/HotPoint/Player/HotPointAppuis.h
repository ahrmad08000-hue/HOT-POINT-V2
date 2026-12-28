#pragma once

#include "CoreMinimal.h"

// TC4. État de présentation uniquement. Les entrées réseau et la capsule restent à CharacterMovement.
struct FHotPointAppuis
{
	FVector MainsCm = FVector::ZeroVector;
	float Inclinaison = 0.f;
	float Compression = 0.f;
	float Phase = 0.f;
	bool bMesure = false;
	FVector Precedente = FVector::ZeroVector;

	static float Reception(const FVector& Vitesse, const FVector& Normale, float Saut)
	{
		// Seule la composante qui entre dans le sol comprime les jambes.
		const float Choc = float(-FVector::DotProduct(Vitesse, Normale));
		return FMath::SmoothStep(100.f, FMath::Max(250.f, 1.65f * Saut), Choc);
	}

	void Avancer(float Dt, const FVector& Vitesse, const FQuat& Corps, const FVector& Sol,
		float Marche, float Course, float Acceleration, bool bAuSol, bool bBas)
	{
		if (Dt <= 0.f) return;
		if (Dt > 0.15f) *this = FHotPointAppuis();
		const FVector Variation = bMesure ? (Vitesse - Precedente) / Dt : FVector::ZeroVector;
		Precedente = Vitesse;
		bMesure = true;
		const float V = float(Vitesse.Size2D());
		const float Sprint = FMath::SmoothStep(Marche, FMath::Max(Marche + 1.f, Course), V);
		const float Appui = bAuSol ? FMath::SmoothStep(0.f, FMath::Max(Marche, 1.f), V) : 0.f;
		const FVector A = Corps.UnrotateVector(Variation.GetSafeNormal2D() *
			FMath::Min(1.0, Variation.Size2D() / FMath::Max(Acceleration, 1.f)));
		const FVector Pente = bAuSol ? Corps.UnrotateVector(Sol) : FVector::UpVector;
		const float Suivi = 1.f - FMath::Exp(-14.f * Dt);
		const float FouleeCm = FMath::Lerp(155.f, 255.f, Sprint) * (bBas ? 0.75f : 1.f);
		if (bAuSol) Phase = FMath::Fmod(Phase + UE_TWO_PI * V * Dt / FouleeCm, UE_TWO_PI);
		const float Amplitude = Appui * (bBas ? 0.18f : 0.4f + 0.35f * Sprint);
		const FVector Cible(-0.75 * A.X - 1.5 * Sprint, Amplitude * FMath::Sin(Phase) - A.Y,
			-0.65 * Amplitude * FMath::Cos(2.f * Phase) - 2.0 * Compression - Sprint - Appui * Pente.X);
		MainsCm += (Cible - MainsCm) * Suivi;
		const float Angle = float(-A.Y * 1.35 - Pente.Y * Appui);
		Inclinaison += (Angle - Inclinaison) * Suivi;
		Compression *= FMath::Exp(-12.f * Dt);
	}
};
