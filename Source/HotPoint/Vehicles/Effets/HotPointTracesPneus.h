// Ce que les effets du pack partagent dans un monde (T02q, tâche 4) : un sous-système du monde, UHotPointTracesPneus.
//   - Les traces au sol de TOUTES les voitures du monde (comme le pack : un seul tampon circulaire, trace_morceaux morceaux, les plus
//     vieux réécrits) : un acteur posé par le code (jamais enregistré), un maillage procédural (UProceduralMeshComponent) découpé en
//     sections de 100 morceaux ; seules les sections touchées depuis l'image d'avant sont renvoyées à la carte graphique, une fois par
//     image. Chaque morceau est une bande posée trace_hauteur_cm au-dessus du sol (HotPointEffetsCalcul::CoinsMorceau) ; l'opacité de
//     chaque bout est la force de la trace (alpha des couleurs des sommets). Aucune collision, aucune ombre.
//   - Les assets d'effets faits par nous (tâche 5), chargés une fois par monde par leur chemin sous /Game/Vehicules/Effets/, au début de
//     la partie (OnWorldBeginPlay, hors des images de jeu ; jamais sur un serveur dédié) ; un asset absent : UN avertissement au journal
//     (par monde), et les effets s'en passent (repli sur un matériau du moteur pour les traces et les halos, une teinte de l'image pour le
//     flash ; ni fumée, ni étincelles, ni flamme sans leur Niagara). Aucun plantage. Les essais peuvent les faire compter comme absents
//     (ForcerAssetsAbsentsPourEssai : point de vigilance 4).
//   - La touche H de l'outil d'essai (UHotPointTourEssai) : tous les effets de ce monde en marche ou à l'arrêt (pour comparer).
//   - Le coût des effets à chaque image (composants d'effets des voitures et renvoi des traces), pour les essais (fiche : 15 voitures
//     à moins de 1 ms) : moyen, le plus grand et un centile ; les mises en place faites une fois (assets, composants gardés, gyrophares,
//     maillage) sont comptées à part.
// Rien n'est posé sur un serveur dédié : les morceaux viennent des composants d'effets (UHotPointEffetsVoiture), qui n'y existent pas.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Vehicles/Effets/HotPointEffetsCalcul.h"
#include "Vehicles/Effets/HotPointReglagesEffets.h"
#include "HotPointTracesPneus.generated.h"

class AActor;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraSystem;
class UProceduralMeshComponent;

/** Les assets d'effets faits par nous (fiche T02q, choix 7 ; créés à la tâche 5 sous /Game/Vehicules/Effets/) */
namespace HotPointAssetsEffets
{
	/** Fumée des pneus (Niagara) : paramètres User.Taille (float), User.Couleur (couleur), User.Glissement (float), User.VitesseVoiture (vecteur, cm/s) */
	HOTPOINT_API const TCHAR* Fumee();
	/** Étincelles d'un choc (Niagara, une gerbe) : User.Grosses (bool), User.VitesseChoc (float, km/h), User.VitesseVoiture (vecteur, cm/s) */
	HOTPOINT_API const TCHAR* Etincelles();
	/** Flamme du turbo (Niagara) : User.Force (float, 0 à 1), User.Feux (float, intensité des feux arrière) */
	HOTPOINT_API const TCHAR* Flamme();
	/** Matériau des traces (surface, translucide) : paramètre vectoriel Couleur ; opacité = alpha des couleurs des sommets */
	HOTPOINT_API const TCHAR* MatiereTrace();
	/** Matériau du flash de police (post-traitement) : Force, RayonMasque, DensiteMasque, Vitesse (scalaires), Couleur (vectoriel) */
	HOTPOINT_API const TCHAR* MatiereFlash();
	/** Les cinq, dans cet ordre */
	HOTPOINT_API TArray<const TCHAR*> Tous();
	/** Matériau du moteur pris en repli (traces sans M_TracePneu, halos des gyrophares) : paramètre vectoriel Color, alpha = opacité */
	HOTPOINT_API const TCHAR* MatiereMoteur();
}

UCLASS()
class HOTPOINT_API UHotPointTracesPneus : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Le sous-système du monde de cet objet (nul hors d'une partie) */
	static UHotPointTracesPneus* Get(const UObject* ContexteMonde);

	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	/** Le début de la partie : les assets d'effets chargés (hors des images de jeu), sauf sur un serveur dédié */
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	/**
	 * Le premier composant d'effets du monde donne la ligne de Data/Effets.csv : le tampon prend sa capacité (trace_morceaux), les assets
	 * sont chargés s'ils ne l'ont pas été au début de la partie (une fois ; un avertissement par asset absent). Les appels suivants ne
	 * changent rien.
	 */
	void Preparer(const FHotPointLigneEffets& Reglages);
	bool EstPrepare() const { return bPrepare; }

	/** Les assets d'effets ont été cherchés (au début de la partie ou au premier composant d'effets) */
	bool AssetsCharges() const { return bAssetsCharges; }

	/**
	 * Essais (point de vigilance 4) : vrai, chaque asset d'effets cherché ensuite compte comme absent (aucun chargement, un avertissement
	 * chacun, les replis) ; faux : recherche normale. Vaut pour les mondes dont les assets ne sont pas encore cherchés.
	 */
	static void ForcerAssetsAbsentsPourEssai(bool bAbsents);
	static bool AssetsAbsentsForces();

	// ---- Traces au sol ----

	/** Ajoute des morceaux de trace (une roue, une image) ; la section de chaque case écrite sera renvoyée à la prochaine image */
	void Ajouter(TConstArrayView<FHotPointMorceauTrace> Nouveaux);

	/** Le tampon (au plus trace_morceaux morceaux) */
	const FHotPointTamponTraces& GetTampon() const { return Tampon; }

	/** Morceaux ajoutés depuis le début de la partie (réécrits ou non) */
	int32 GetMorceauxAjoutes() const { return MorceauxAjoutes; }

	/** Le maillage des traces (nul avant le premier morceau) */
	UProceduralMeshComponent* GetMaillage() const { return Maillage; }

	/** Sections du maillage renvoyées à la carte graphique depuis le début (pour voir qu'elles ne le sont pas toutes à chaque image) */
	int32 GetSectionsRenvoyees() const { return SectionsRenvoyees; }

	/** Le maillage dessine avec M_TracePneu (faux : repli sur le matériau du moteur, ou pas encore de maillage) */
	bool TracesAvecMatiere() const { return bTracesAvecMatiere; }

	// ---- Touche H (outil d'essai) ----

	/** Tous les effets de ce monde en marche (au départ) ou à l'arrêt ; à l'arrêt, les traces sont cachées et aucune n'est posée */
	void DefinirEffetsEnService(bool bEnService);
	bool EffetsEnService() const { return bEffetsEnService; }

	// ---- Assets (chargés par Preparer) ----

	UNiagaraSystem* GetFumee() const { return Fumee; }
	UNiagaraSystem* GetEtincelles() const { return Etincelles; }
	UNiagaraSystem* GetFlamme() const { return Flamme; }
	UMaterialInterface* GetMatiereTrace() const { return MatiereTrace; }
	UMaterialInterface* GetMatiereFlash() const { return MatiereFlash; }
	/** Le matériau de repli du moteur (toujours là) */
	UMaterialInterface* GetMatiereMoteur() const { return MatiereMoteur; }
	/** Assets absents (0 à 5) et avertissements écrits au journal pour eux (un par asset absent) */
	int32 GetAssetsManquants() const { return AssetsManquants; }
	int32 GetAvertissementsAssets() const { return AvertissementsAssets; }

	// ---- Coût (essais) ----

	/** Temps passé par un composant d'effets à cette image [s] (ajouté au coût de l'image) */
	void AjouterCout(double Secondes) { CoutImage += Secondes; }
	/** Temps d'une mise en place faite une fois (composants gardés d'une voiture, ses gyrophares) [s] : compté à part, pas dans l'image */
	void AjouterPreparation(double Secondes) { CoutPreparation += Secondes; }
	/** Coût des effets par image depuis la dernière remise à zéro : moyen et le plus grand [ms], images mesurées */
	double GetCoutMoyenMs() const { return ImagesMesurees > 0 ? 1000.0 * CoutTotal / ImagesMesurees : 0.0; }
	double GetCoutMaxMs() const { return 1000.0 * CoutMax; }
	int32 GetImagesMesurees() const { return ImagesMesurees; }
	/**
	 * Le coût par image que Part des images mesurées ne dépassent pas (0,99 : le 99e centile) [ms], à PasHistogrammeMs près (par excès) ;
	 * 0 sans image mesurée
	 */
	double GetCoutCentileMs(double Part) const;
	/** Les mises en place faites une fois, depuis le début de la partie (jamais remises à zéro) : toutes, dont le chargement des assets [ms] */
	double GetCoutPreparationMs() const { return 1000.0 * CoutPreparation; }
	double GetCoutChargementMs() const { return 1000.0 * CoutChargement; }
	void ReinitialiserCout();

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Charge un asset par son chemin, sans message du moteur ; absent : un avertissement (nul rendu) */
	UObject* ChargerAsset(const TCHAR* Chemin, UClass* Classe);
	/** Les cinq assets et le matériau de repli, une fois (temps compté dans CoutChargement et CoutPreparation) */
	void ChargerAssets();
	/** L'acteur et le maillage des traces, toutes ses sections vides (au premier morceau) */
	void CreerMaillage();
	/** Renvoie une section du maillage d'après le tampon */
	void RenvoyerSection(int32 Section);

	bool bPrepare = false;
	bool bAssetsCharges = false;
	FHotPointLigneEffets Reglages;
	FHotPointTamponTraces Tampon;
	int32 MorceauxAjoutes = 0;
	/** Une case par section : à renvoyer à la prochaine image */
	TArray<bool> SectionsSales;
	int32 SectionsRenvoyees = 0;
	/** Les sommets d'une section renvoyée : gardés d'une image à l'autre (taille d'une section, prise une fois dans CreerMaillage) */
	TArray<FVector> SommetsSection;
	TArray<FVector> NormalesSection;
	TArray<FVector2D> UVSection;
	TArray<FLinearColor> CouleursSection;
	bool bTracesAvecMatiere = false;
	bool bEffetsEnService = true;

	UPROPERTY(Transient)
	TObjectPtr<AActor> ActeurTraces;
	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> Maillage;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MatiereTraceDynamique;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> Fumee;
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> Etincelles;
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> Flamme;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> MatiereTrace;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> MatiereFlash;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> MatiereMoteur;
	int32 AssetsManquants = 0;
	int32 AvertissementsAssets = 0;

	double CoutImage = 0.0;
	double CoutTotal = 0.0;
	double CoutMax = 0.0;
	int32 ImagesMesurees = 0;
	/** Images mesurées par tranche de coût (PasHistogrammeMs chacune ; la dernière : tout ce qui dépasse) : les centiles */
	TArray<int32> Histogramme;
	double CoutPreparation = 0.0;
	double CoutChargement = 0.0;
};
