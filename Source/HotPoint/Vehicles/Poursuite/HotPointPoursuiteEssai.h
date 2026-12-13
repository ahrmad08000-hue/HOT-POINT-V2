// Les poursuites d'essai (T02p, tâche 7) : des voitures de police IA qui prennent le joueur en chasse, un bandit IA qui fuit et que le
// joueur poursuit. Un outil d'essai, jamais dans le jeu livré : créé comme le tour d'essai (-HotPointParcours, ou
// UHotPointTourEssai::ForcerPourEssai), sur L_Ville seulement, jamais sur une copie de joueur (le serveur décide).
//   - F8 : une police IA de plus (3 au plus), posée sur une case de chaussée à 60-120 m derrière le joueur, hors de sa vue si possible ;
//   - B : un bandit IA, posé 40 m devant le joueur ; les polices IA le prennent en chasse au lieu du joueur ;
//   - Suppr : toutes les IA retirées.
// Les voitures IA sont des voitures du jeu (AHotPointVoiture, conduite neuve), posées comme celle du tour (boîte libre vérifiée), sans
// contrôleur : à chaque image, la décision de leur pilote (FHotPointPiloteIA) devient leurs touches (DefinirEntrees), comme un clavier.
// En haut à droite : le nombre de polices IA et la plus proche, le bandit, les touches ; « BANDIT ARRÊTÉ » / « TU ES SAISI » quand la
// voiture poursuivie reste sous 5 km/h avec une police à moins de 6 m de bord à bord pendant 5 s (GAME_DESIGN.md §10 : affichage
// d'essai seulement, rien dans Core/).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Vehicles/Poursuite/HotPointPiloteIA.h"
#include "HotPointPoursuiteEssai.generated.h"

class AHotPointVoiture;
class SWidget;

/** Une voiture IA de l'outil et son pilote */
struct FHotPointIAEssai
{
	TWeakObjectPtr<AHotPointVoiture> Voiture;
	FHotPointPiloteIA Pilote;
	/** Prochaine tentative de la reposer [s de jeu] ; son état à l'image d'avant (journal) */
	float ProchaineRepose = 0.f;
	FHotPointPiloteIA::EEtat EtatAvant = FHotPointPiloteIA::EEtat::Arret;
};

UCLASS()
class HOTPOINT_API UHotPointPoursuiteEssai : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** L'outil est en service (serveur, L_Ville) */
	bool EstActif() const { return bActif; }

	// ---- Les touches (et les essais) ----

	/** F8 : une police IA de plus (3 au plus), 60 à 120 m derrière le joueur, hors de sa vue si possible ; nullptr si aucune place */
	AHotPointVoiture* AjouterPolice();
	/** B : le bandit IA (un seul), 40 m devant le joueur ; nullptr si aucune place (ou déjà là : celui-là) */
	AHotPointVoiture* AjouterBandit();
	/** Suppr : toutes les IA retirées */
	void RetirerTout();

	/** Une IA posée à cette place (F8 et B passent par là ; les essais aussi) : police (Poursuivre) ou bandit (Fuir) */
	AHotPointVoiture* PoserIA(FHotPointPiloteIA::EComportement Comportement, const FTransform& Place);
	/**
	 * Une place pour une voiture en PointM [m] : une case de chaussée dégagée de 3 m, le sol trouvé sous elle (autour de l'altitude
	 * ZRepereCm), la boîte de la voiture libre (aucune voiture, aucun personnage, aucun obstacle), le sol sous ses 4 coins à la même hauteur
	 * (jamais sur le dessus d'un obstacle) ; le nez vers CapDeg
	 */
	bool PlaceLibre(const FVector2D& PointM, double ZRepereCm, double CapDeg, FTransform& OutPlace) const;
	/** Un joueur est à moins de 60 m de cette voiture et la voit (rien entre sa caméra et elle) : jamais de téléportation alors */
	bool JoueurVoit(const AActor* Voiture) const;

	// ---- Lecture (écran, télémétrie du tour, essais) ----

	int32 NombrePolice() const;
	/** Du joueur à la police IA la plus proche, à la voiture du bandit [m] (centre à centre) ; -1 s'il n'y en a pas */
	float DistancePoliceProcheM() const;
	float DistanceBanditM() const;
	TArray<AHotPointVoiture*> GetPolices() const;
	AHotPointVoiture* GetBandit() const;
	/** Le pilote d'une voiture IA (nullptr si ce n'en est pas une) */
	const FHotPointPiloteIA* GetPilote(const AHotPointVoiture* Voiture) const;
	/** Combien de voitures IA reposées (bloquées) ; combien de fois une remise a été refusée (un joueur la voyait) */
	int32 GetReposees() const { return Reposees; }
	int32 GetReposesRefusees() const { return ReposesRefusees; }
	/** La voiture poursuivie est saisie (affichage d'essai) */
	bool EstSaisie() const { return bSaisie; }
	FText TexteEcran() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Le pion du joueur de cette machine (sa voiture, ou son personnage à pied) */
	APawn* Joueur() const;
	/** Rien ne cache B depuis A (rayon de vue entre les deux, à 1 m de haut ; les voitures IA et le joueur ne cachent rien) */
	bool Voit(const AActor* A, const AActor* B) const;
	/** Une voiture IA bloquée posée sur la case de chaussée libre la plus proche, le nez vers son but */
	bool Reposer(FHotPointIAEssai& IA);
	/** Le nez d'une voiture posée en PointM [m] vers Vers [m], par le chemin des rues (sa première direction) ; faux sans chemin */
	bool CapVers(const FVector2D& PointM, const FVector2D& VersM, double& OutCapDeg) const;
	/** Ce que le tour d'essai a posé sur les rues (son tremplin, son mur), absent de la grille : les chemins des IA n'y passent pas */
	TArray<FHotPointZoneInterdite> ZonesDuTour() const;
	/** La saisie : la voiture poursuivie sous 5 km/h, une police à moins de 6 m de bord à bord, pendant 5 s */
	void SuivreSaisie(float Dt);
	void CreerEcran();
	void RetirerEcran();

	bool bActif = false;
	TArray<FHotPointIAEssai> IAs;
	float Maintenant = 0.f;
	int32 Reposees = 0;
	int32 ReposesRefusees = 0;
	float TempsSaisie = 0.f;
	bool bSaisie = false;
	TSharedPtr<SWidget> Ecran;
	bool bToucheF8 = false;
	bool bToucheB = false;
	bool bToucheSuppr = false;
};
