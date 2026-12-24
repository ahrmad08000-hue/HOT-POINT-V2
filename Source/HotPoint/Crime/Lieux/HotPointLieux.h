// Le sous-système des lieux (T06a) : sur le serveur, pose un AHotPointLieu par ligne de Lieux.csv de la carte, avant que la police
// construise la navigation (OnWorldComponentsUpdated, WorldSubsystem.h l.49 ; la police construit dans OnWorldBeginPlay,
// Police/HotPointPolice.cpp l.100-102) ; tient la remise du butin (branchée par argent-sac) et les mesures (Saved/Mesures/fouilles.csv).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Crime/Lieux/HotPointTirageButin.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "HotPointLieux.generated.h"

class AHotPointLieu;
class APawn;

/** La remise du butin à un bandit : ce qui ne rentre pas va dans Reste (sac plein) */
using FHotPointRemiseButin = TFunction<void(APawn* Bandit, const TArray<FHotPointObjetTire>& Objets, TArray<FHotPointObjetTire>& Reste)>;

/** Une ligne de mesure d'une fouille (E15 ; colonnes de la fiche) */
struct FHotPointMesureFouille
{
	FString Joueur;
	FName Lieu;
	FName TypeLieu;
	FName Objectif;
	FName Mode;            // CROCHETE, FORCE, BRAQUAGE, CLE
	float DureeS = 0.f;
	bool bTerminee = false;
	int32 Pieces = 0;
	int32 Objets = 0;
	bool bAlarme = false;
	bool bVu = false;
	double TempsS = 0.0;
	float Chaleur = 0.f;
	int32 Palier = 0;
	int32 Policiers = 0;
};

UCLASS()
class UHotPointLieux : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointLieux* Get(const UObject* Contexte);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldComponentsUpdated(UWorld& Monde) override;

	const TArray<TObjectPtr<AHotPointLieu>>& GetLieux() const { return Lieux; }

	/** Serveur : pose un lieu donné (essais) */
	AHotPointLieu* PoserPourTest(const HotPointLieuxGeometrie::FHotPointLieuPose& Pose);
#if WITH_DEV_AUTOMATION_TESTS
	/** Essais : les lieux posés par PoserPourTest, pour que l'invité (même programme) bâtisse ceux qui ne sont pas dans les tables */
	static TMap<FName, HotPointLieuxGeometrie::FHotPointLieuPose>& PosesDEssai();
#endif

	/** La remise du butin : par défaut tout est accepté ; argent-sac branche ici son sac (même module) */
	void SetRemise(FHotPointRemiseButin InRemise) { Remise = MoveTemp(InRemise); }
	void Remettre(APawn* Bandit, const TArray<FHotPointObjetTire>& Objets, TArray<FHotPointObjetTire>& Reste) const;

	/** Serveur : une ligne dans Saved/Mesures/fouilles.csv */
	void EcrireMesure(const FHotPointMesureFouille& Mesure) const;
	FString CheminMesures() const;
	/** Essais : écrire ailleurs que dans Saved/Mesures/fouilles.csv */
	void SetCheminMesuresPourTest(const FString& Chemin) { CheminMesuresTest = Chemin; }

private:
	AHotPointLieu* PoserLieu(UWorld& Monde, const HotPointLieuxGeometrie::FHotPointLieuPose& Pose);

	UPROPERTY()
	TArray<TObjectPtr<AHotPointLieu>> Lieux;

	FHotPointRemiseButin Remise;
	bool bLieuxPoses = false;
	FString CheminMesuresTest;
};
