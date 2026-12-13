// Les types de la piste (atelier B, chose 5 ; règles : TASKS/PRODUCTION-AAA/03_chaleur-police.md R2, GAME_DESIGN §5).

#pragma once

#include "CoreMinimal.h"
#include "HotPointPisteTypes.generated.h"

class AActor;
class APlayerState;

/** Un signalement : une source réelle a vu ou entendu un voleur (la police n'apprend rien par magie) */
USTRUCT()
struct FHotPointSignalement
{
	GENERATED_BODY()

	/** La source (ligne de Data/Signalements.csv : COUP_DE_FEU, ALARME_LIEU, VU_POLICIER_IA…) */
	UPROPERTY()
	FName Source;

	/** Le voleur signalé */
	UPROPERTY()
	TObjectPtr<APlayerState> Suspect;

	/** Où la source l'a vu ou entendu [cm, monde] */
	UPROPERTY()
	FVector Position = FVector::ZeroVector;

	/** La source le dit en voiture (le point chaud grandit plus vite) */
	UPROPERTY()
	bool bEnVoiture = false;

	/** Le lieu (sources « lieu exact » : nom du lieu, la police le voit marqué sur sa carte) */
	UPROPERTY()
	FName Lieu;

	/** Ce qui a été vu (voiture, tenue) */
	UPROPERTY()
	FString Description;

	/** Qui signale (un policier, une caméra, un témoin) : la répétition se compte par source ET par émetteur */
	UPROPERTY()
	TObjectPtr<AActor> Emetteur;
};

/** Un point chaud : où la police cherche un voleur (ou ce que le voleur voit de sa propre recherche) */
USTRUCT()
struct FHotPointPointChaud
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<APlayerState> Suspect;

	/** Le centre [cm, monde] */
	UPROPERTY()
	FVector Centre = FVector::ZeroVector;

	/** Le rayon au moment du signalement [m] ; il grandit ensuite (RayonA) */
	UPROPERTY()
	float RayonBaseM = 0.f;

	/** L'heure de partie du dernier signalement traité [s] : l'âge du point chaud */
	UPROPERTY()
	float SignaleA = 0.f;

	UPROPERTY()
	bool bVoiture = false;

	UPROPERTY()
	FName Source;

	/** Le lieu exact (police seulement ; vide chez le voleur) */
	UPROPERTY()
	FName Lieu;

	UPROPERTY()
	FString Description;

	/** Le palier du suspect quand le signalement a été traité (couleur du cercle) */
	UPROPERTY()
	uint8 Palier = 0;

	/** Le rayon à cette heure de partie [m] (grandit à la vitesse présumée, plafonné) */
	float RayonA(float HeureS, float CroissancePiedMS, float CroissanceVoitureMS, float RayonMaxM) const
	{
		const float Age = FMath::Max(0.f, HeureS - SignaleA);
		return FMath::Min(RayonMaxM, RayonBaseM + Age * (bVoiture ? CroissanceVoitureMS : CroissancePiedMS));
	}
};
