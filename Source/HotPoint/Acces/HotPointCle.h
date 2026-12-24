// T49 : une clé, un badge ou une carte du trousseau (Data/Acces/Cles.csv). Elle voyage avec le contenu du sac, à part des emplacements.

#pragma once

#include "CoreMinimal.h"
#include "HotPointCle.generated.h"

USTRUCT()
struct FHotPointCle
{
	GENERATED_BODY()

	/** Son modèle : Name de Cles.csv */
	UPROPERTY()
	FName Cle;

	/** Le lieu dont elle ouvre les serrures (Name de Lieux.csv) ; vide : une clé sans lieu (menottes) */
	UPROPERTY()
	FName Lieu;

	/** Les passages qui restent ; 0 : elle ne s'use pas */
	UPROPERTY()
	int32 Usages = 0;

	/** Dans la poche sûre : ni la mort ni l'arrestation ne la prennent */
	UPROPERTY()
	bool bSure = false;

	/** Serveur : la serrure pour laquelle elle a été faite ; le lieu en change, elle ne sert plus */
	UPROPERTY(NotReplicated)
	int32 Version = 0;

	bool Est(FName AutreCle, FName AutreLieu) const { return Cle == AutreCle && Lieu == AutreLieu; }
};
