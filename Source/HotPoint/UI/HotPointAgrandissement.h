#pragma once

#include "CoreMinimal.h"

class UGameUserSettings;

namespace HotPointAgrandissement
{
	// Sur le fil de jeu, avec le périphérique initialisé. Aucun appel de module tiers obligatoire.
	bool HorsEcran();
	void Suivre(UGameUserSettings& Jeu, float DeltaTime);
	void ActualiserBudget(const UGameUserSettings& Jeu);
	FString Memoire();
	bool Disponible(FName Cle);
	int32 Lire(FName Cle);
	bool Regler(UGameUserSettings& Jeu, FName Cle, int32 Valeur);
	void EchelleManuelle(UGameUserSettings& Jeu, float Pourcentage);
	void ChoisirQualite(UGameUserSettings& Jeu, int32 Niveau);
	TArray<FString> Niveaux();
	TArray<FString> Modes();
	TArray<FString> Cibles();
	TArray<FString> Limites();
	int32 IndiceLimite(float Images);
	float ImagesLimite(int32 Indice);
}
