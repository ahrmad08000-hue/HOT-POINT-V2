// Les caméras du pack PACK_CONDUITE dans le jeu (T02q, tâche 3) : un second modificateur de caméra, UHotPointCameraPack, placé APRÈS
// la caméra 20/20 dans la chaîne du gestionnaire de caméra (UHotPointCameraVoiture et les secousses du moteur : priorité 127 ; celui-ci :
// 130, appliqué après eux). La 20/20 n'est pas touchée (GAME_DESIGN.md §6, fiche T02q choix 1) : elle calcule sa vue à chaque image
// comme avant ; en vue 20/20, ce modificateur ne fait rien du tout (ni place, ni champ, ni flou) ; dans une vue du pack, il remplace la
// vue par celle du calcul pur (HotPointCameraPackCalcul), arrêtée devant les murs par la même sonde que la 20/20 (sphère de 12 cm,
// canal caméra, la voiture et ce qui y est attaché ignorés), avec le flou de mouvement du pack (Data/Effets.csv, flou_*).
//   - Touche C (outil d'essai, UHotPointTourEssai, avec -HotPointParcours) : 20/20 → poursuite → poursuite fixe → éloignée → GoPro → bas
//     de caisse → pare-chocs → capot → toit → tableau de bord → yeux → 20/20 (VueSuivante). La 20/20 reste la vue du départ.
//   - Chaque voiture a sa caméra : la ligne de Data/CamerasVoitures.csv de la voiture du pack choisie (NomVoiture, celle du départ si vide ;
//     DEFAUT si elle n'y est pas), dans les deux conduites. Les lignes sont lues quand la voiture conduite change (une autre voiture, Tab :
//     une autre voiture du pack, F7 : l'autre conduite) ; la vue repart alors de zéro (aucun retard qui traîne). Elles sont relues au plus
//     une fois par seconde dans une vue du pack (un CSV changé pendant le jeu est pris ; une lecture ratée est reprise), jamais à chaque
//     image (la lecture regarde la date du fichier).
//   - R ou une téléportation (un saut de place ou de cap que le mouvement de la voiture ne permet pas : HotPointCameraPackCalcul::
//     EstTeleportee) : la vue repart de zéro à la nouvelle place et au nouveau cap (le bras ne balance pas).
//   - Chaque saut de la vue (C : autre vue, retour à la 20/20 ; Tab, F7, R, téléportation) est une coupure de caméra pour le moteur
//     (APlayerCameraManager::SetGameCameraCutThisFrame, à cette image seulement) : ni l'historique de l'anticrénelage (TSR/TAA) ni le flou
//     de mouvement ne mélangent l'ancienne vue à la nouvelle.
//   - Le turbo des secousses vient du serveur (Tableau.bTurbo répliqué), jamais des touches de cette machine.
//   - Vue GoPro : notre matière de post-traitement M_OeilPoisson (/Game/Vehicules/Effets/, faite dans l'éditeur, tâche 5), une instance
//     créée une fois et gardée, mélangée au post-traitement de la caméra avec le poids 1 tant que la vue GoPro est posée (paramètres
//     « Densite » et « Rayon » : gopro_oeil_poisson_*). Absente : un seul avertissement, la GoPro garde son champ de 140° sans œil de poisson
//     (les essais peuvent la faire compter comme absente : ForcerOeilPoissonAbsentPourEssai, point de vigilance 4).
// Réseau : rien. La caméra ne vit que sur l'écran du joueur qui conduit (voiture contrôlée sur cette machine), à partir de l'état de la
// voiture déjà connu sur sa machine ; rien n'est écrit dans la voiture ni dans le pas de la physique.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "Camera/CameraTypes.h"
#include "Engine/Scene.h"
#include "Vehicles/Effets/HotPointCameraPackCalcul.h"
#include "Vehicles/Effets/HotPointReglagesEffets.h"
#include "HotPointCameraPack.generated.h"

class AHotPointVoiture;
class APlayerController;
class UMaterialInstanceDynamic;
class UMaterialInterface;

UCLASS()
class HOTPOINT_API UHotPointCameraPack : public UCameraModifier
{
	GENERATED_BODY()

public:
	UHotPointCameraPack(const FObjectInitializer& ObjectInitializer);

	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

	/** Le modificateur de ce joueur (ajouté au besoin) ; nul s'il n'a pas de gestionnaire de caméra */
	static UHotPointCameraPack* Assurer(APlayerController* Joueur);

	/** Le modificateur de ce joueur s'il a été posé, sinon nul */
	static UHotPointCameraPack* Trouver(const APlayerController* Joueur);

	/** Touche C : la vue suivante (20/20 → poursuite → … → yeux → 20/20) */
	void VueSuivante();

	/** Pose une vue ; la vue du pack suivante repart de zéro */
	void DefinirVue(EHotPointVueCamera NouvelleVue);

	/** R (UHotPointTourEssai::Retour) : la voiture vient d'être reposée ; la vue repart de zéro à sa nouvelle place (aucun bras qui balance) */
	void Recaler();

	EHotPointVueCamera GetVue() const { return Vue; }

	/** Le nom de la vue pour l'écran de l'outil d'essai (« 20/20 », « poursuite », « capot »…) */
	const TCHAR* GetNomVue() const { return HotPointCameraPackCalcul::NomVue(Vue); }

	// ---- Lecture (essais) ----

	/** Le dernier point de vue a été posé par une vue du pack (faux en 20/20, à pied, ou sans réglages) */
	bool EstEnService() const { return bEnService; }

	/** La ligne de Data/CamerasVoitures.csv en service (NAME_None tant qu'aucune voiture n'a été vue dans une vue du pack) */
	FName GetLigneCamera() const { return LigneCamera; }

	/** Les réglages en service : la ligne de caméra de la voiture conduite, la ligne DEFAUT de Data/Effets.csv */
	const FHotPointLigneCameraVoiture& GetReglagesCamera() const { return ReglagesCamera; }
	const FHotPointLigneEffets& GetReglagesEffets() const { return ReglagesEffets; }

	/** Le dernier point de vue du calcul pur, avant la sonde anti-mur (valable si EstEnService) */
	const FHotPointVueCalculee& GetDerniereVue() const { return DerniereVue; }

	/** Ce que le calcul garde d'une image à l'autre (bras, turbo…), après la dernière image */
	const FHotPointCameraPackLisse& GetLisse() const { return Lisse; }

	/** La sonde anti-mur a arrêté la caméra devant un obstacle au dernier point de vue */
	bool MurTouche() const { return bMurTouche; }

	/** Combien de fois les réglages ont été relus et la vue remise à zéro (voiture conduite changée : autre voiture, Tab, F7) */
	int32 GetRemisesAZero() const { return RemisesAZero; }

	/** Combien de fois les lignes de réglages ont été lues (changement de voiture, relecture au plus une fois par seconde, lecture reprise) */
	int32 GetLectures() const { return Lectures; }

	/** Combien de fois la vue est repartie de zéro après R ou une téléportation vue */
	int32 GetRecalages() const { return Recalages; }

	/** Le dernier passage a demandé une coupure de caméra au moteur (la vue a sauté à cette image) ; combien en tout */
	bool CoupureDemandee() const { return bCoupureDemandee; }
	int32 GetCoupures() const { return Coupures; }

	/** Vue GoPro : l'œil de poisson a été mélangé au post-traitement au dernier passage ; l'instance de M_OeilPoisson (nulle sans la matière) */
	bool OeilPoissonDemande() const { return bOeilPoissonDemande; }
	UMaterialInstanceDynamic* GetOeilPoisson() const { return OeilPoisson; }
	/** Avertissements écrits pour M_OeilPoisson absente (un au plus) */
	int32 GetAvertissementsOeilPoisson() const { return AvertissementsOeilPoisson; }

	/** Le chemin de notre matière d'œil de poisson (post-traitement, scalaires « Densite » et « Rayon ») */
	static const TCHAR* CheminOeilPoisson();

	/** Essais : toute lecture des lignes de réglages échoue (bRatee), comme un CSV illisible ; faux : lecture normale */
	static void ForcerLectureRateePourEssai(bool bRatee);

	/** Essais : cette matière tient lieu de M_OeilPoisson (nulle : la vraie, cherchée par son chemin) */
	static void ForcerOeilPoissonPourEssai(UMaterialInterface* Matiere);

	/**
	 * Essais (point de vigilance 4) : vrai, M_OeilPoisson compte comme absente (aucun chargement, un avertissement, la GoPro sans œil de
	 * poisson) ; faux : la vraie, cherchée par son chemin. Chaque changement fait chercher la matière de nouveau.
	 */
	static void ForcerOeilPoissonAbsentPourEssai(bool bAbsente);

private:
	/** Pose la vue du pack (vrai : posée ; la place, l'orientation, le champ, le flou, l'œil de poisson) ; faux : rien n'est touché */
	bool PoserVue(float DeltaTime, FMinimalViewInfo& InOutPOV);

	/** La voiture conduite a changé : ses lignes de réglages lues, la vue repart de zéro */
	void ChangerDeVoiture(AHotPointVoiture& Voiture);

	/** Lit les lignes de réglages de cette voiture ; ratée, les réglages déjà lus restent (sinon la 20/20 reste) et un avertissement est écrit une fois */
	void LireReglages(const AHotPointVoiture& Voiture);

	/** L'instance de l'œil de poisson, créée une fois (M_OeilPoisson cherchée une fois par son chemin) ; nulle sans la matière */
	UMaterialInstanceDynamic* OeilPoissonPret();

	/** La vue en service (touche C) */
	EHotPointVueCamera Vue = EHotPointVueCamera::VingtSurVingt;

	/** Ce que le calcul garde d'une image à l'autre */
	FHotPointCameraPackLisse Lisse;

	/** La voiture dont les réglages sont en service, sa voiture du pack (NomVoiture) et sa conduite (EHotPointModeConduite) quand ils ont été lus */
	TWeakObjectPtr<AHotPointVoiture> VoitureSuivie;
	FString NomVoitureSuivie;
	uint8 ModeSuivi = 0;

	/** Les lignes de réglages lues pour cette voiture (faux : un CSV manque, la 20/20 reste ; écrit une fois au journal) */
	bool bReglagesLus = false;
	FName LigneCamera;
	FHotPointLigneCameraVoiture ReglagesCamera;
	FHotPointLigneEffets ReglagesEffets;

	/** Temps avant la prochaine relecture des lignes [s] ; une lecture ratée déjà écrite au journal (une fois jusqu'à la prochaine réussie) */
	float TempsAvantRelecture = 0.f;
	bool bLectureRateeEcrite = false;

	/** Le repère de la voiture au dernier passage dans une vue du pack (téléportations) */
	FTransform RepereAvant = FTransform::Identity;
	bool bRepereConnu = false;

	/** M_OeilPoisson (cherchée une fois), son instance gardée, les paramètres déjà posés (négatifs : pas encore) */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> MatiereOeilPoisson;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> OeilPoisson;
	bool bOeilPoissonCherche = false;
	/** La recherche faite pour ce réglage d'essai (ForcerOeilPoissonAbsentPourEssai : un autre réglage, la matière cherchée de nouveau) */
	int32 RechercheOeilPoisson = 0;
	float DensitePosee = -1.f;
	float RayonPose = -1.f;

	/** Gardés d'une image à l'autre (aucune allocation par image dans une vue du pack) : ce qui est attaché à la voiture (sonde), le
	 *  post-traitement du pack (flou, œil de poisson) */
	TArray<AActor*> Attaches;
	FPostProcessSettings ReglagesPostTraitement;

	FHotPointVueCalculee DerniereVue;
	bool bEnService = false;
	bool bMurTouche = false;
	bool bCoupureDemandee = false;
	bool bOeilPoissonDemande = false;
	int32 RemisesAZero = 0;
	int32 Lectures = 0;
	int32 Recalages = 0;
	int32 Coupures = 0;
	int32 AvertissementsOeilPoisson = 0;
};
