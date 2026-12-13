// Le plugin DVKPresentation du PluginPackage du 01/11 (Plugins/DVKPresentation) branché sur notre voiture (fiche T02s, tâche 4,
// décision 6). Un composant, UHotPointPresentationDVK, créé au premier besoin par AHotPointVoiture, seulement sur la voiture que conduit
// le joueur de cette machine (jamais sur les autres voitures, jamais sur un serveur dédié). Il ne décide rien : à chaque image, il
// remplit l'état de présentation du plugin (FDVKPresentationState) avec ce que cette machine sait déjà de sa voiture (le tableau de bord
// calculé par le serveur et répliqué, la vitesse du corps, les touches de cette machine), puis :
//   - les vibrations de la manette (UDVKForceFeedbackComponent du plugin, créé au premier passage ; son tick est coupé, le pas est
//     appelé ici ; force du volant coupée : Unreal n'a aucune sortie pour un volant). Rien ne vibre sans manette ;
//   - l'écran de conduite du pack (ADVKHud), quand l'outil d'essai l'a posé (touche J, UHotPointTourEssai) : rempli ici ;
//   - les 10 vues du rig de caméra du pack (UDVKCameraRig, touche K) : le rig est créé au premier appel de PoseRig (par le modificateur
//     UHotPointCameraRigDVK), jamais actif (il ne devient jamais la caméra de la voiture), et sa pose est rendue au modificateur.
// Réglages : Data/PresentationDVK.csv (vibrations, force, mouvement et secousses du rig, table des supports de caméra) ; supports de
// caméra de chaque voiture : Data/DVK/cameras_datatable.csv (copie du paquet). Fichier absent : un avertissement et les défauts.
// Réseau : rien de nouveau ; tout est local, à partir de l'état déjà répliqué.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraTypes.h"
#include "Components/ActorComponent.h"
#include "DVKPresentationTypes.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "HotPointPresentationDVK.generated.h"

class AController;
class UDataTable;
class UDVKCameraRig;
class UDVKForceFeedbackComponent;

/** Les réglages de Data/PresentationDVK.csv (colonnes Cle, Valeur, Explication) */
struct FHotPointReglagesPresentationDVK
{
	/** retour_manette : vibrations de la manette en marche */
	bool bRetourManette = true;
	/** force_manette : force des vibrations, 0 à 1 (UDVKForceFeedbackComponent::PadStrength) */
	float ForceManette = 1.f;
	/** rig_mouvement_dynamique : le mouvement « monde ouvert » du paquet (UDVKCameraRig::bDynamicMovement), sinon le classique */
	bool bRigMouvementDynamique = true;
	/** rig_secousses : les secousses de la route dans les vues du rig (UDVKCameraRig::bShakeEnabled) */
	bool bRigSecousses = true;
	/** table_cameras : la table des supports de caméra de chaque voiture, depuis le dossier du projet */
	FString TableCameras = TEXT("Data/DVK/cameras_datatable.csv");
};

/** Ce que la machine du conducteur sait de sa voiture : l'entrée du calcul de l'état de présentation */
struct FHotPointEntreeEtatDVK
{
	/** Vitesse du corps dans le monde [cm/s], l'avant et la droite de la voiture */
	FVector VitesseMonde = FVector::ZeroVector;
	FVector Avant = FVector::ForwardVector;
	FVector Droite = FVector::RightVector;
	/** Vitesse vers l'avant, sans signe [km/h] */
	float VitesseKmh = 0.f;
	/** Le tableau de bord calculé par le serveur (répliqué) et les touches de cette machine */
	FHotPointTableauVoiture Tableau;
	FHotPointEntreesVoiture Entrees;
	/** Le limiteur du moteur [tr/min] (0 : inconnu) */
	float LimiteurTrMin = 0.f;
	/** Roues au sol au dernier pas de la physique */
	int32 RouesAuSol = 4;
	/** Le choc en attente (0 à 100, la vitesse du choc en km/h) */
	float Choc = 0.f;
};

namespace HotPointPresentationDVKCalcul
{
	/** L'état de présentation du plugin d'après ce que sait la machine du conducteur (calcul pur) */
	HOTPOINT_API FDVKPresentationState Etat(const FHotPointEntreeEtatDVK& E);

	/** L'angle entre l'avant de la voiture et sa vitesse dans le plan [degrés, positif vers la droite] ; 0 sous 5 km/h. En marche
	 *  arrière, l'angle avec l'arrière (une voiture qui recule droit : 0) */
	HOTPOINT_API float AngleDeriveDeg(const FVector& VitesseMonde, const FVector& Avant, const FVector& Droite);

	/** Lit Data/PresentationDVK.csv (ou le fichier Chemin) ; fichier ou valeur absente : un avertissement et le défaut */
	HOTPOINT_API FHotPointReglagesPresentationDVK LireReglages(const FString& Chemin);
}

UCLASS()
class HOTPOINT_API UHotPointPresentationDVK : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointPresentationDVK();

	/** Chaque image (AHotPointVoiture::Tick, après les effets) : l'état, les vibrations, l'écran J ; rien si la voiture n'est pas conduite
	 *  par le joueur de cette machine (le choc en attente est alors oublié) */
	void MettreAJour(float Delta);

	/** Un choc diffusé par le serveur (MulticastChoc) : vibration au prochain MettreAJour (0 à 100) */
	void Choc(uint8 VitesseChocKmh);

	/**
	 * Le rig de caméra du pack dans la vue Mode (UHotPointCameraRigDVK, touche K) : le rig est créé au premier appel (jamais actif), ses
	 * supports chargés quand la voiture du pack change, puis son pas ; Vue reçoit sa place, son orientation et son champ. Vrai : la vue
	 * est posée ; faux : rien n'est touché (voiture pas conduite ici, rig pas encore calculé).
	 */
	bool PoseRig(EDVKCameraMode Mode, float Dt, FMinimalViewInfo& Vue);

	/** L'écran du pack (ADVKHud) est l'écran de ce contrôleur (touche J de l'outil d'essai) */
	static bool EcranDVKActif(const AController* Controleur);

	/** La voiture est conduite par le joueur de cette machine (pas un serveur dédié) : la seule où ce composant agit */
	static bool EstConduiteIci(const AHotPointVoiture* Voiture);

	/** Essais : ce fichier tient lieu de Data/PresentationDVK.csv (vide : le vrai) ; lu par les composants créés ensuite */
	static void ForcerReglagesPourEssai(const FString& CheminCsv);

	// ---- Lecture (essais) ----

	/** Les vibrations du plugin et son rig de caméra : nuls tant qu'ils n'ont pas servi */
	UDVKForceFeedbackComponent* GetRetour() const { return Retour; }
	UDVKCameraRig* GetRig() const { return Rig; }
	/** L'état de présentation du dernier MettreAJour */
	const FDVKPresentationState& GetEtat() const { return Etat; }
	/** Les réglages lus (au premier besoin) */
	const FHotPointReglagesPresentationDVK& GetReglages() const { return Reglages; }
	/** La voiture du pack dont les supports de caméra sont posés sur le rig (NAME_None avant) ; vrai si sa ligne était dans la table */
	FName GetLigneRig() const { return LigneRig; }
	bool LigneRigTrouvee() const { return bLigneRigTrouvee; }

private:
	void LireReglagesUneFois();
	UDataTable* TableCameras();
	void CreerRetour(AHotPointVoiture& Voiture);
	void CreerRig(AHotPointVoiture& Voiture);
	FDVKPresentationState CalculerEtat(const AHotPointVoiture& Voiture, float ChocKmh) const;

	UPROPERTY(Transient)
	TObjectPtr<UDVKForceFeedbackComponent> Retour;

	UPROPERTY(Transient)
	TObjectPtr<UDVKCameraRig> Rig;

	/** Data/DVK/cameras_datatable.csv lue une fois (nulle si elle ne se lit pas) */
	UPROPERTY(Transient)
	TObjectPtr<UDataTable> Table;

	FHotPointReglagesPresentationDVK Reglages;
	bool bReglagesLus = false;
	bool bTableLue = false;
	FName LigneRig;
	bool bLigneRigPosee = false;
	bool bLigneRigTrouvee = false;
	/** Le rig a fait au moins un pas (sa pose est valable) */
	bool bRigCalcule = false;
	float ChocEnAttente = 0.f;
	FDVKPresentationState Etat;
};
