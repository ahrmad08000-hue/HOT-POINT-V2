// 08.2 (07/12, session Développement) : les points d'apparition de la Ville Neuve, posés par le SERVEUR au départ du monde
// (fiche 08 (s)). Les positions viennent de Data/VilleNeuve/PointsApparition.csv (écrit par Tools/ville_neuve/points_apparition.py),
// pas de la carte : aucun .umap à modifier (quota LFS), le PC d'Ibrahim les reçoit par Git.
//
// Chaque point : sol cherché par un rayon vers le bas, refusé (et écrit au journal) si son sol est à plus de 1,5 m de celui
// de la chaussée d'à côté (toit, objet, talus ; sans chaussée : 2,5 m au-dessus de la hauteur prévue) ou s'il n'y a pas la place d'un joueur debout. Gardé : un ATargetPoint étiqueté
// `HotPoint.Reapparition.Voleur` / `.Police` (lus par UHotPointReapparitionPartie) ou `HotPoint.Depart.Voleur`, posé 1 m au-dessus
// du sol (le centre d'un personnage debout). Rien chez un client : seul le serveur tire les points.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointPointsApparition.generated.h"

UCLASS()
class UHotPointPointsApparition : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;

	/** Pose les points de ce fichier dans ce monde (le départ du monde le fait pour la Ville Neuve ; les essais l'appellent) ;
	 *  rend le nombre de points posés par type (VOLEUR_REAPPARITION, POLICE_COMMISSARIAT, VOLEUR_DEPART) */
	TMap<FString, int32> Poser(const FString& CheminCsv);

	int32 GetRefuses() const { return Refuses; }

private:
	int32 Refuses = 0;
	bool bPoses = false;
};
