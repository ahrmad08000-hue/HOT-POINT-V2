// La secousse de caméra du conducteur quand il fauche un objet (fiche TASKS/TM3e-casse.md, « Secousse de caméra au choc », 07/11).
//   - le serveur la décide à chaque perte de vitesse et l'envoie par APlayerController::ClientStartCameraShake (CasseMonde.cpp,
//     EnvoyerSecousses) ; l'échelle suit la perte, avec un plafond ;
//   - elle passe par le gestionnaire de caméra du joueur, par-dessus la vue de la voiture (la caméra 20/20 n'est pas touchée) ;
//   - ses chiffres sont les lignes « _secousse_* » de Data/VilleNeuve/Cassables.csv (_secousse_echelle 0 : coupée).
// Le motif hérite de UCameraShakePattern (module Engine) : les motifs tout faits d'Epic sont dans l'extension EngineCameras, que le
// module HotPoint ne charge pas.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraShakeBase.h"
#include "VilleNeuve/CasseCalcul.h"
#include "CasseSecousse.generated.h"

/** Une onde courte qui s'éteint vite (HotPointCasseCalcul::Secousse), aux réglages de la casse du monde où elle joue */
UCLASS(NotBlueprintable, HideDropdown)
class HOTPOINT_API UHotPointCasseMotif : public UCameraShakePattern
{
	GENERATED_BODY()

public:
	UHotPointCasseMotif(const FObjectInitializer& ObjectInitializer);

	/** Essais : secousses démarrées dans ce monde depuis le lancement */
	static int32 Departs(const UWorld* Monde);

private:
	virtual void GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const override;
	virtual void StartShakePatternImpl(const FCameraShakePatternStartParams& Params) override;
	virtual void UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params, FCameraShakePatternUpdateResult& OutResult) override;
	virtual bool IsFinishedImpl() const override;
	virtual void StopShakePatternImpl(const FCameraShakePatternStopParams& Params) override;

	/** Le monde du gestionnaire de caméra qui joue la secousse (nul hors partie) */
	UWorld* MondeDeJeu() const;
	/** Les réglages de la casse de ce monde (ceux du code si elle n'y est pas) */
	FHotPointCasseReglages LireReglages() const;

	FHotPointCasseReglages Reglages;
	double Temps = 0.0;
	bool bEnCours = false;
};

/** La secousse elle-même : un seul exemplaire à la fois par joueur (un nouveau choc la relance au lieu de l'empiler) */
UCLASS(NotBlueprintable, HideDropdown)
class HOTPOINT_API UHotPointCasseSecousse : public UCameraShakeBase
{
	GENERATED_BODY()

public:
	UHotPointCasseSecousse(const FObjectInitializer& ObjectInitializer);
};
