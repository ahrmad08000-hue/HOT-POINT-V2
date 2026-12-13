// Les 10 vues du rig de caméra du PluginPackage (UDVKCameraRig, plugin DVKPresentation) derrière la touche K de l'outil d'essai (fiche
// T02s, tâche 4, décision 6). Un troisième modificateur de caméra, placé après la 20/20 (UHotPointCameraVoiture et les secousses du
// moteur : 127) et après les vues du pack de T02q (UHotPointCameraPack : 130) : priorité 131.
//   - À l'arrêt (le départ), il ne fait rien du tout : la 20/20 reste la vue du départ, sans un chiffre de changé.
//   - K : arrêt → poursuite → poursuite fixe → éloignée → GoPro → yeux → tableau de bord → capot → pare-chocs → toit → bas de caisse →
//     arrêt. En service, il remplace la vue (place, orientation, champ) par celle du rig, que calcule UHotPointPresentationDVK sur la
//     voiture conduite par le joueur de cette machine. Le rig n'est pas dans le cycle de C (les 11 vues de T02q ne changent pas).
//   - Chaque changement de vue est une coupure de caméra pour le moteur (SetGameCameraCutThisFrame).
//   - Pas de sonde contre les murs : c'est une vue de comparaison, comme le rig du paquet.
//   - Il rend toujours faux : un vrai arrêterait les modificateurs suivants (PlayerCameraManager.cpp:302 du moteur 5.8).
// Réseau : rien. Il ne vit que sur l'écran du joueur de cette machine.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "Camera/CameraTypes.h"
#include "DVKPresentationTypes.h"
#include "HotPointCameraRigDVK.generated.h"

class APlayerController;

UCLASS()
class HOTPOINT_API UHotPointCameraRigDVK : public UCameraModifier
{
	GENERATED_BODY()

public:
	UHotPointCameraRigDVK(const FObjectInitializer& ObjectInitializer);

	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

	/** Le modificateur de ce joueur (ajouté au besoin) ; nul s'il n'a pas de gestionnaire de caméra */
	static UHotPointCameraRigDVK* Assurer(APlayerController* Joueur);

	/** Le modificateur de ce joueur s'il a été posé, sinon nul */
	static UHotPointCameraRigDVK* Trouver(const APlayerController* Joueur);

	/** Touche K : la vue suivante du rig (après la dernière : arrêt) */
	void ModeSuivant();

	/** Le rig à l'arrêt (touche C de T02q pendant que le rig est en service) */
	void Arreter();

	/** Une vue du rig est choisie (K) */
	bool EstEnService() const { return IndexMode >= 0; }

	/** La vue choisie (valable si EstEnService) */
	EDVKCameraMode GetMode() const;

	/** Le nom de la vue pour l'écran de l'outil d'essai (« arrêt », « poursuite », « capot »…) */
	const TCHAR* GetNomMode() const;

	// ---- Lecture (essais) ----

	/** Le dernier passage a posé la vue du rig */
	bool VuePosee() const { return bVuePosee; }
	/** Coupures de caméra demandées au moteur (une par changement de vue) */
	int32 GetCoupures() const { return Coupures; }

	/** Le nombre de vues du rig (10), la vue numéro Index dans l'ordre de K, son nom */
	static int32 NombreModes();
	static EDVKCameraMode ModeNumero(int32 Index);
	static const TCHAR* NomMode(EDVKCameraMode Mode);

private:
	/** -1 : à l'arrêt ; sinon le numéro de la vue dans l'ordre de K */
	int32 IndexMode = -1;
	bool bCoupureAFaire = false;
	bool bVuePosee = false;
	int32 Coupures = 0;
};
