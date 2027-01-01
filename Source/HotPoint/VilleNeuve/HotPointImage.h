#pragma once

#include "Engine/Scene.h"
#include "HAL/IConsoleManager.h"

// TG4. Volume global de la ville, avant les réglages propres à l'arme et à la voiture.
// Ne pas forcer une méthode d'éclairage sur les petites configurations.
namespace HotPointImage
{
	// Le ciel éclaire aussi les pièces fermées en Bas. Compenser le couvert de nuit
	// progressivement, en gardant la valeur du plein jour et la voie Lumen.
	inline float PartCiel(bool bSansLumen, bool bRelief, float Jour, float Gris)
	{
		if (!bSansLumen)
		{
			return 1.f;
		}
		const float Nuit = bRelief ? .25f - .01f * Gris : .21f - .09f * Gris;
		return FMath::Lerp(Nuit, .58f, Jour);
	}

	// DA5 (31/12) : la lumière dorée de fin d'après-midi de l'image A, dans toute la ville, vient de la direction du soleil.
	/** Degrés ajoutés à la direction du soleil le jour : il éclaire les façades témoins au lieu de les laisser à l'ombre. */
	inline float SoleilTour()
	{
		static TAutoConsoleVariable<float> Reglage(TEXT("HotPoint.Lumiere.SoleilTour"), 0.f,
			TEXT("Degrés ajoutés à la direction du soleil le jour (0 : il se couche sur la mer)"));
		return Reglage.GetValueOnGameThread();
	}

	inline void Appliquer(FPostProcessSettings& Image, const FPostProcessSettings& Origine,
		bool bActif, float Jour, float Gris, float Humidite)
	{
		const float Soleil = FMath::Clamp(Jour, 0.f, 1.f) * (1.f - FMath::Clamp(Gris, 0.f, 1.f));
		const float Pluie = FMath::Clamp(Humidite, 0.f, 1.f);

		// Réduire les hautes lumières du plein soleil sans aplatir les ombres.
		// Garder les détails des vêtements au crépuscule.
		Image.bOverride_LocalExposureHighlightContrastScale = bActif || Origine.bOverride_LocalExposureHighlightContrastScale;
		Image.LocalExposureHighlightContrastScale = bActif ? FMath::Lerp(0.82f, 0.68f, Soleil) : Origine.LocalExposureHighlightContrastScale;
		Image.bOverride_LocalExposureShadowContrastScale = bActif || Origine.bOverride_LocalExposureShadowContrastScale;
		Image.LocalExposureShadowContrastScale = bActif ? FMath::Lerp(0.77f, 0.88f, Soleil) : Origine.LocalExposureShadowContrastScale;
		Image.bOverride_LocalExposureDetailStrength = bActif || Origine.bOverride_LocalExposureDetailStrength;
		Image.LocalExposureDetailStrength = bActif ? 1.f + 0.055f * Soleil : Origine.LocalExposureDetailStrength;

		// Donner plus d'échantillons aux reflets du bitume mouillé. Les surfaces mates
		// restent éclairées par les sondes au lieu de tracer un rayon par pixel.
		Image.bOverride_LumenReflectionQuality = bActif || Origine.bOverride_LumenReflectionQuality;
		Image.LumenReflectionQuality = bActif ? 1.f + 0.20f * Pluie : Origine.LumenReflectionQuality;
		Image.bOverride_LumenMaxRoughnessToTraceReflections = bActif || Origine.bOverride_LumenMaxRoughnessToTraceReflections;
		Image.LumenMaxRoughnessToTraceReflections = bActif ? 0.36f + 0.04f * Pluie : Origine.LumenMaxRoughnessToTraceReflections;

		// Durée d'exposition stable même si la cadence varie. Le curseur de qualité
		// reste libre de couper le flou. Aucune modification du mouvement de la caméra.
		Image.bOverride_MotionBlurTargetFPS = bActif || Origine.bOverride_MotionBlurTargetFPS;
		Image.MotionBlurTargetFPS = bActif ? 48 : Origine.MotionBlurTargetFPS;
		Image.bOverride_MotionBlurMax = bActif || Origine.bOverride_MotionBlurMax;
		Image.MotionBlurMax = bActif ? 2.5f : Origine.MotionBlurMax;
	}
}
