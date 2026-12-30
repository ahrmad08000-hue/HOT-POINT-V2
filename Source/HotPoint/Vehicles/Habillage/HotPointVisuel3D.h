// La voiture détaillée à l'écran (fiche TC1, S2 du 11/11) : le composant visuel du plugin DVKPresentation du pack (UDVKCarVisualComponent :
// un composant par morceau du modèle, à son pivot ; gyrophares, halos et sirène de UDVKEmergencyLightsComponent), monté d'après l'ensemble
// visuel DA_<Nom> (Content/Vehicules/Modeles3D, fait par Tools/voitures_3d/unreal/importer_voitures.py), et ce que le jeu y ajoute :
//   - la peinture choisie par le serveur, posée par les données de primitive (M_PeintureVoiture : couleur 0-2, métal 3, rugosité 4,
//     vernis 5, paillettes 6 ; UPrimitiveComponent::SetCustomPrimitiveDataVector4, PrimitiveComponent.h:1203) ; portes blanches pour
//     les livrées de patrouille ;
//   - la version d'origine ou préparée (morceaux KIT_X à la place de X) ;
//   - les optiques de police (M_FeuPolice : allumée 8, cadence 9), le gyrophare posé de la banalisée ;
//   - les roues posées par la voiture (centre, braquage, rotation selon la vitesse) au lieu des cylindres du moteur.
// Jamais créé sur un serveur dédié : il n'y charge ni maillage ni texture ni son (fiche TC1 E16).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"   // DVKCarVisual.h (plugin) déclare un acteur sans inclure son en-tête
#include "DVKCarVisual.h"
#include "Vehicles/Degats/HotPointDegatsVisibles.h"
#include "Vehicles/Habillage/HotPointHabillage.h"
#include "HotPointVisuel3D.generated.h"

class UMaterialInstanceDynamic;

UCLASS(ClassGroup = (Vehicle))
class HOTPOINT_API UHotPointVisuel3D : public UDVKCarVisualComponent
{
	GENERATED_BODY()

public:
	UHotPointVisuel3D();

	/** Monte les morceaux de l'ensemble (ses roues en avance de 0) et la police si l'ensemble en a ; faux si rien n'est monté */
	bool Monter(UDVKCarVisualSet* Ensemble, const FHotPointEquipementPolice* Police);
	UDVKCarVisualSet* GetEnsemble() const { return Ensemble; }

	/** La peinture de la caisse ; Portes : celle des portes (livrée de patrouille), sinon nulle */
	void Peindre(const FHotPointPeinture& Caisse, const FHotPointPeinture* Portes);
	/** Version préparée : les morceaux KIT_X se montrent et X se cache ; d'origine : l'inverse */
	void DefinirVersion(bool bPreparee);
	/**
	 * En service : la voiture est une voiture de police du jeu. Hors service (le même modèle volé, conduit par un bandit ou pris au départ
	 * d'un essai), la rampe et les inscriptions « POLICE » (nœuds RAMPE*, INSCRIPTION*) sont cachées : la rampe n'est que sur les voitures
	 * de police (retour du chef, 13/11)
	 */
	void DefinirService(bool bEnService);
	/** Gyrophares (spots, halos, optiques) et sirène */
	void DefinirFeux(bool bGyrophares, bool bSirene);
	/**
	 * Les roues : centre de chaque roue dans le repère du parent de ce composant (le corps de la voiture), braquage des roues avant [°],
	 * vitesse d'avance [cm/s] ; les étriers suivent le braquage sans tourner
	 */
	void PoserRoues(const FVector CentresParent[4], double BraquageDeg, double VitesseCmS, float Delta);
	/** Cache tout (la caméra est dans la voiture) */
	void Cacher(bool bCacher);
	/**
	 * Phares et feux (E10) : la nuit, phares allumés et feux arrière en veilleuse ; feux stop au freinage (de jour comme de nuit). Joue sur
	 * l'émission des matières glTF des morceaux PHARES et FEUX (paramètre EmissiveStrength, InterchangeGLTFMaterial.h:86)
	 */
	void DefinirPhares(bool bNuit, bool bFrein, bool bJour = false);
	void OuvrirPorte(bool Droite, float Part);
	void AppliquerChocs(const FHotPointDegatsVisibles& Chocs);

	// ---- lectures (essais) ----
	bool EstVersionPreparee() const { return bPreparee; }
	bool SontGyropharesAllumes() const { return bGyrophares; }
	bool EstSireneAllumee() const { return bSirene; }
	bool SontPharesAllumes() const { return bPhares; }
	bool SontFeuxStopAllumes() const { return bFeuxStop; }
	/** Nombre de matières de phares et feux pilotées */
	int32 NbLumieres() const { return Lumieres.Num(); }
	FLinearColor GetCouleurCaisse() const { return CouleurCaisse; }
	/** Les composants qui dessinent les morceaux, par nom */
	UStaticMeshComponent* GetMorceau(FName Nom) const;
	int32 NbMorceauxVisibles() const;
	/** Le nombre d'optiques de police (composants qui portent M_FeuPolice) */
	int32 NbOptiques() const { return Optiques.Num(); }

private:
	// Composants possédés par l'acteur, attachés aux tôles pour suivre les portes et les chocs.
	TArray<TWeakObjectPtr<class UProceduralMeshComponent>> Livrees;
	UPROPERTY(Transient)
	TObjectPtr<UDVKCarVisualSet> Ensemble;
	/** Les morceaux montés, par nom */
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UStaticMeshComponent>> Morceaux;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Optiques;
	/** Phares et feux : matière dynamique, émission d'origine, à l'arrière (feux) ou à l'avant (phares) */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Lumieres;
	TArray<float> LumieresBase;
	TArray<bool> LumieresArriere;
	bool bDiurnes = false;
	bool bPhares = true;
	bool bEmissionSale = true;
	bool bChocsPoses = false;
	FHotPointDegatsVisibles DerniersChocs;
	TMap<FName, FTransform> Repos;
	TMap<FName, FVector> Finition;
	TMap<FName, FTransform> PortesFermees;
	bool bFeuxStop = true;
	/** Repos des nœuds de roue et d'étrier (repère de ce composant), par coin */
	FVector ReposRoue[4];
	FName NomRoue[4];
	FName NomEtrier[4];
	double AngleRoue[4] = { 0.0, 0.0, 0.0, 0.0 };
	double RayonRoueCm = 33.0;
	bool bPreparee = false;
	bool bGyrophares = false;
	bool bFeuxPoses = false;
	bool bSirene = false;
	bool bMagnetique = false;
	bool bCache = false;
	bool bEnService = true;
	float CadenceHz = 2.5f;
	FLinearColor CouleurCaisse = FLinearColor::Black;
};
