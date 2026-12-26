// La caméra de la voiture : la caméra notée 20/20 par le créateur (23/10), reprise telle quelle pour la base blanche (fiche T02z ;
// GAME_DESIGN.md §6 : « on n'y touche pas »). Un modificateur de caméra posé par le contrôleur du joueur ; il ne fait rien tant que
// le joueur n'est pas au volant d'une AHotPointVoiture.
//
// Ce qui a fait le 20/20, et rien d'autre : une seule place, 5,25 m derrière l'arrière de la voiture et 2,05 m au-dessus du sol
// sous elle, regard 4° vers le bas ; cap = nez + 30 % de la trajectoire (dès 20 à 30 km/h, rien en marche arrière) + souris, avec
// un retard de 0,12 s (0,3 s quand l'arrière glisse) ; souris libre tout autour et de haut en bas (FHotPointCameraLibre :
// 1,52° par unité à la sensibilité par défaut, retour après 3,5 s même à l’arrêt) ; horizon toujours droit ; la caméra ne traverse pas les murs ; champ de
// vision 72° à l'arrêt, 80° à 150 km/h, 86° au plus, lissé à 3 par seconde. Ces chiffres sont fixes (ce ne sont pas des réglages).
// Réseau : rien, la caméra ne vit que sur l'écran du joueur qui conduit.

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

	FHotPointCameraLibre Souris;
	TWeakObjectPtr<AHotPointVoiture> VoitureSuivie;
	float LacetAffiche = 0.f;
	float ChampAffiche = 0.f;
	bool bInitialise = false;
	bool bEnService = false;
};
