// Le flash à l'écran quand la police est proche (T02q, tâche 4 ; PP_Police du pack, refait par nous) : un modificateur de caméra,
// UHotPointFlashPolice, posé pour le joueur de cette machine par le composant d'effets de la voiture qu'il conduit. Il ne touche JAMAIS au
// point de vue (place, orientation, champ : la 20/20 et les vues du pack restent telles quelles) : il ajoute seulement un mélange de
// post-traitement, à chaque image où la force du flash est au-dessus de 0. La force est calculée par le composant d'effets de la voiture
// conduite (HotPointEffetsCalcul::ForceFlash : 1 jusqu'à flash_plein_m de la voiture de police la plus proche, 0 au-delà de flash_nul_m).
//   - Avec M_FlashPolice (fait à la tâche 5) : le matériau de post-traitement, poids 1, ses paramètres Force (la force du flash), Couleur
//     (celle des gyrophares), RayonMasque, DensiteMasque et Vitesse (Data/Effets.csv, flash_*).
//   - Sans lui (repli) : l'image teintée vers la couleur des gyrophares, de force × flash_masque_densite.
// Outil d'essai, comme les gyrophares : seulement près des voitures de police IA d'essai (fiche T02q, choix 6 ; voir UHotPointEffetsVoiture).
// Posé seulement quand l'outil d'essai est demandé (UHotPointTourEssai::EstDemande, comme les caméras du pack : rien dans le jeu livré),
// les effets en marche, pour un joueur qui ne conduit pas une voiture de police (un policier n'est pas ébloui par ses collègues) [4.3].

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "Camera/CameraTypes.h"
#include "HotPointFlashPolice.generated.h"

class APlayerController;
class UMaterialInstanceDynamic;

UCLASS()
class HOTPOINT_API UHotPointFlashPolice : public UCameraModifier
{
	GENERATED_BODY()

public:
	UHotPointFlashPolice(const FObjectInitializer& ObjectInitializer);

	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

	/** Le modificateur de ce joueur (ajouté au besoin) ; nul s'il n'a pas de gestionnaire de caméra */
	static UHotPointFlashPolice* Assurer(APlayerController* Joueur);

	/** Le modificateur de ce joueur s'il a été posé, sinon nul */
	static UHotPointFlashPolice* Trouver(const APlayerController* Joueur);

	// ---- Lecture (essais) ----

	/** La force du flash à la dernière image (0 : rien) */
	float GetForce() const { return Force; }

	/** Un mélange de post-traitement a été ajouté à la dernière image */
	bool EstApplique() const { return bApplique; }

	/** Le dernier mélange était le matériau M_FlashPolice (faux : la teinte de repli) */
	bool AvecMatiere() const { return bAvecMatiere; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MatiereDynamique;

	float Force = 0.f;
	bool bApplique = false;
	bool bAvecMatiere = false;
};
