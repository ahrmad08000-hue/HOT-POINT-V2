// TM4 — circulation civile : les feux tricolores de la carte montrent la phase que suit la circulation (fiche TASKS/TM4-circulation.md, E3).
//
// Les feux de L_VilleNeuve (Mobilier_VilleNeuve.csv, type FEU ; maillage de Tools/ville_neuve/blender/mobilier.py) ont une lampe rouge
// en haut et une verte en bas, toujours allumées. Sur chaque machine qui a un écran, cet acteur local (non répliqué : la phase se calcule
// depuis l'heure du serveur, la même partout) pose devant chaque feu un cache sombre sur la lampe éteinte, et une lampe orange entre les
// deux pendant le jaune. Chaque feu est rattaché à l'approche du carrefour qu'il regarde (voie qui arrive en face de lui).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HotPointFeuxCirculation.generated.h"

class UInstancedStaticMeshComponent;
class FHotPointCirculationReseau;

UCLASS(NotBlueprintable, NotPlaceable)
class HOTPOINT_API AHotPointFeuxCirculation : public AActor
{
	GENERATED_BODY()

public:
	AHotPointFeuxCirculation();

	/** Rattache chaque feu (lieu au pied [cm], lacet [deg]) à une voie qui arrive à un carrefour à feux ; renvoie le nombre rattaché */
	int32 Preparer(const FHotPointCirculationReseau& Reseau, const TArray<FVector>& Lieux, const TArray<float>& Lacets);
	/** Met les caches à la phase de l'instant Temps [s du serveur] */
	void MettreAJour(const FHotPointCirculationReseau& Reseau, double Temps, float VertS, float JauneS, float DegagementS);

	int32 NbFeux() const { return Voies.Num(); }
	int32 NbRattaches() const;
	/** Couleur montrée par le feu Index (0 vert, 1 jaune, 2 rouge ; -1 : feu non rattaché) */
	int32 CouleurMontree(int32 Index) const { return Montre.IsValidIndex(Index) ? Montre[Index] : -1; }

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> CachesRouges;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> CachesVerts;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Oranges;
	TArray<int32> Voies;
	TArray<FTransform> Places;
	TArray<int32> Montre;
};
