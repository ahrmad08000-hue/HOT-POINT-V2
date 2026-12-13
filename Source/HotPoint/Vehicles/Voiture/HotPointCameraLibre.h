// Bloc conduite (T02w, 21/10) : la caméra libre à la souris, pour un monde ouvert.
//
// Verdict du créateur (21/10) : « aucune liberté de caméra, alors qu'il devrait y en avoir ». La souris tourne la caméra tout
// autour de la voiture et de haut en bas. La caméra reste où le joueur l'a mise un moment (camera_souris_attente_s), puis revient
// d'elle-même derrière la voiture (camera_souris_retour_s) ; voiture presque arrêtée, elle reste (regarder autour). C'est le
// comportement des jeux en monde ouvert (GTA V, Forza Horizon, CarX Street).
//
// Logique pure : rien d'autre que CoreMinimal. Le retour est une décroissance exponentielle dont la force monte en rampe après
// l'attente (pas de coup au démarrage du retour), intégrée exactement sur chaque image : même mouvement à 30, 60 et 144 images
// par seconde.
// À l'écran du joueur seulement : rien ne touche la physique ni le réseau.

#pragma once

#include "CoreMinimal.h"

/** Réglages de la caméra libre (ceux de la caméra 20/20 : HotPointCameraVoiture.cpp) */
struct FHotPointReglagesCameraLibre
{
	/** Degrés de rotation par unité de mouvement de la souris (valeur de PlayerInput, déjà multipliée par la sensibilité du projet) */
	float SensibiliteDeg = 2.5f;
	/** Temps sans mouvement de souris avant le retour derrière la voiture [s] */
	float AttenteS = 1.f;
	/** Durée du retour : 95 % du chemin fait en ce temps, une fois la rampe passée [s] */
	float RetourS = 0.8f;
	/** Jusqu'où la caméra monte au-dessus de sa position normale (regard plongeant sur la voiture) [degrés, positif] */
	float TangageHautDeg = 40.f;
	/** Jusqu'où la caméra descend sous sa position normale (regard vers le haut) [degrés, positif] */
	float TangageBasDeg = 10.f;
};

/**
 * Le décalage que la souris donne à la caméra : un lacet (autour de la voiture, -180 à 180°) et un tangage (positif = la caméra
 * monte et regarde plus vers le bas). Une image : le mouvement de la souris, et si le retour est permis (voiture qui roule). Le
 * retour commence AttenteS après le dernier mouvement ; sa force monte en 0,3 s jusqu'à faire 95 % du chemin en RetourS.
 */
class FHotPointCameraLibre
{
public:
	/** Durée de la rampe qui démarre le retour [s] */
	static constexpr float RampeRetourS = 0.3f;

	/**
	 * Une image de DeltaS secondes. SourisX : vers la droite positif ; SourisY : vers le haut (souris poussée en avant) positif,
	 * qui fait regarder vers le haut (la caméra descend). bRetourPermis : faux = la caméra reste où elle est (voiture arrêtée)
	 */
	void MettreAJour(float DeltaS, float SourisX, float SourisY, bool bRetourPermis, const FHotPointReglagesCameraLibre& Reglages);

	/** Caméra remise derrière la voiture, sans décalage */
	void Reinitialiser();

	float GetLacetDeg() const { return LacetDeg; }
	float GetTangageDeg() const { return TangageDeg; }
	float GetTempsSansSourisS() const { return TempsSansSourisS; }

private:
	float LacetDeg = 0.f;
	float TangageDeg = 0.f;
	/** Temps depuis le dernier mouvement de souris [s] ; grand au départ : rien à rappeler */
	float TempsSansSourisS = 1000.f;
};
