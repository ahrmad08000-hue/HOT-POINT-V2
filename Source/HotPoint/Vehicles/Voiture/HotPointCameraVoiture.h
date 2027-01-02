// Vue de poursuite initiale, puis orbite libre en repère monde jusqu'au recentrage explicite.
// Caméra locale au conducteur, indépendante du volant et de la réplication.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "Camera/CameraTypes.h"
#include "Vehicles/Voiture/HotPointCameraLibre.h"
#include "HotPointCameraVoiture.generated.h"

class AHotPointVoiture;

namespace HotPointCameraVoitureCalcul
{
	/** La place notée 20/20 : recul derrière l'arrière [m], hauteur au-dessus du sol [cm], regard vers le bas [degrés] */
	constexpr float ReculArriereM = 5.25f;
	constexpr float HauteurSolCm = 205.f;
	constexpr float PlongeeDeg = 4.f;
	/** Retard du cap [s], et quand l'arrière glisse ; part de la trajectoire dans le cap */
	constexpr float RetardS = 0.12f;
	constexpr float RetardGlisseS = 0.3f;
	constexpr float SuitTrajectoire = 0.3f;
	/** Champ de vision [degrés] : à l'arrêt, à 150 km/h, au plus */
	constexpr float ChampArretDeg = 72.f;
	constexpr float Champ150Deg = 80.f;
	constexpr float ChampMaxDeg = 86.f;

	/** La souris de la caméra 20/20 */
	HOTPOINT_API FHotPointReglagesCameraLibre ReglagesSouris();

	/** Champ de vision voulu [degrés] à cette vitesse : de l'arrêt à 150 km/h, puis plafond */
	inline float ChampVoulu(float Kmh)
	{
		return FMath::Min(FMath::Lerp(ChampArretDeg, Champ150Deg, FMath::Abs(Kmh) / 150.f), ChampMaxDeg);
	}

	/** Part de la trajectoire dans le cap : en fondu de 20 à 30 km/h ; rien en marche arrière */
	inline float PartTrajectoire(float KmhAvant, float KmhHorizontal)
	{
		if (KmhAvant < 0.f)
		{
			return 0.f;
		}
		return SuitTrajectoire * FMath::SmoothStep(20.f, 30.f, KmhHorizontal);
	}
}

struct FHotPointOrbiteVoiture
{
	FHotPointCameraLibre Regard;
	float Base = 0.f;
	float ReculCm = 525.f;
	float ReculViseCm = 525.f;
	bool bLibre = false;

	// Rentrer immédiatement devant un obstacle. Lisser seulement le retour
	// vers la distance demandée pour ne pas ajouter de retard au zoom libre.
	float LimiteCm = -1.f;
	float ReculDisponible(float Dt, float ViseCm, float LibreCm)
	{
		const float MaxCm = FMath::Clamp(LibreCm, 0.f, ViseCm);
		if (LimiteCm < 0.f || MaxCm <= LimiteCm) LimiteCm = MaxCm;
		else LimiteCm = FMath::Lerp(LimiteCm, MaxCm, 1.f - FMath::Exp(-10.f * FMath::Max(0.f, Dt)));
		if (ViseCm - LimiteCm < .5f && MaxCm >= ViseCm)
		{
			LimiteCm = -1.f;
			return ViseCm;
		}
		return LimiteCm;
	}

	float Actualiser(float Dt, float CapSuivi, float X, float Y, float Zoom, bool bRecentrer, FHotPointReglagesCameraLibre R)
	{
		if (bRecentrer)
		{
			bLibre = false;
			ReculViseCm = HotPointCameraVoitureCalcul::ReculArriereM * 100.f;
			X = Y = Zoom = 0.f;
		}
		if (!bLibre) { Base = CapSuivi; }
		if (X != 0.f || Y != 0.f) { bLibre = true; }
		R.AttenteS = 0.f;
		Regard.MettreAJour(Dt, X, Y, !bLibre, R);
		ReculViseCm = FMath::Clamp(ReculViseCm - Zoom * 60.f, 180.f, 900.f);
		ReculCm = FMath::Lerp(ReculCm, ReculViseCm, 1.f - FMath::Exp(-10.f * Dt));
		return FRotator::NormalizeAxis(Base + Regard.GetLacetDeg());
	}
};

UCLASS()
class UHotPointCameraVoiture : public UCameraModifier
{
	GENERATED_BODY()

public:
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

	/** Le modificateur de ce joueur (ajouté au besoin) */
	static UHotPointCameraVoiture* Assurer(class APlayerController* Joueur);

	/** Le dernier point de vue a été posé par la caméra de la voiture (essais) */
	bool EstEnService() const { return bEnService; }

private:
	/** Remet la caméra derrière la voiture (nouvelle voiture) */
	void Reinitialiser();

	FHotPointOrbiteVoiture Orbite;
	TWeakObjectPtr<AHotPointVoiture> VoitureSuivie;
	float LacetAffiche = 0.f;
	float ChampAffiche = 0.f;
	bool bInitialise = false;
	bool bEnService = false;
};
