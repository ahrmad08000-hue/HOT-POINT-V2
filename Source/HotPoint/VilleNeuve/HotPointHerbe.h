// L'herbe en volume autour de la caméra (fiche TASKS/TG5-herbe.md, 26/12) : les pelouses étaient des aplats verts.
//
//   - Décor local : chaque machine sème la sienne autour de SA caméra ; rien n'est répliqué, aucune collision, rien sur un serveur dédié.
//   - Le sol dit où semer : un rayon par touffe, et seule une matière de pelouse (« Herbe » dans son nom) en reçoit. Une route, du sable, un
//     toit, une allée ou un objet posé sur la pelouse n'en ont jamais.
//   - Les rayons partent sur les fils de travail (AsyncLineTraceByChannel) : une case par image au plus, lue à l'image suivante.
//   - Même case, même herbe : la place des touffes est tirée du numéro de la case, donc rien ne bouge quand on revient.
//   - Touffes de 25 cm au plus : un joueur couché reste visible, l'herbe n'avantage ni le voleur ni le policier.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "WorldCollision.h"
#include "HotPointHerbe.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;

namespace HotPointHerbe
{
	/** Place (dans la case, en cm), lacet et taille de la touffe Numero de la case ; toujours les mêmes */
	HOTPOINT_API FTransform Touffe(const FIntPoint& Case, int32 Numero, float CoteCm);
	/** La case la plus proche de la caméra qui manque ; faux si tout le rayon est semé */
	HOTPOINT_API bool CaseSuivante(const FVector2D& Camera, float RayonCm, float CoteCm, const TSet<FIntPoint>& Faites, FIntPoint& Sortie);
}

UCLASS()
class HOTPOINT_API UHotPointHerbe : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	/** Essais : cases semées et touffes posées en ce moment */
	int32 Cases() const { return Semees.Num(); }
	int32 Touffes() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Vider();
	void Lire();
	void Demander(const FIntPoint& Case, const FVector& Camera);
	UInstancedStaticMeshComponent* Prendre();

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> Modele;
	UPROPERTY(Transient)
	TObjectPtr<AActor> Porteur;
	/** Composants rendus par les cases quittées, prêts à resservir */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Libres;
	/** Cases semées ; nul : rien n'y pousse */
	UPROPERTY(Transient)
	TMap<FIntPoint, TObjectPtr<UInstancedStaticMeshComponent>> Semees;

	FIntPoint EnCours = FIntPoint::ZeroValue;
	TArray<FTraceHandle> Rayons;
	bool bModeleCherche = false;
};
