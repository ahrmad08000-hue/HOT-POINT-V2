// Les tables de la piste (un chiffre, une table) :
//   - Data/Piste.csv          : par palier : délai et précision du central, alerte du palier 3, traque du palier 4
//   - Data/PisteReglages.csv  : le point chaud (croissance, plafond, perdu après 90 s…)
//   - Data/Signalements.csv   : une ligne par source (délai, précision, répétition, lieu exact, sans délai du central, vu par le voleur)

#pragma once

#include "CoreMinimal.h"

namespace HotPointPisteDonnees
{
	struct FPalier
	{
		int32 Palier = 0;
		float DelaiS = 0.f;
		float PrecisionMult = 1.f;
		float AlerteRayonM = 0.f;
		float AlertePeriodeS = 0.f;
		float TraquePeriodeS = 0.f;
		float TraqueRayonM = 0.f;
	};

	struct FSource
	{
		FName Nom;
		float DelaiS = 0.f;
		float PrecisionM = 0.f;
		float RepetitionS = 0.f;
		bool bLieuExact = false;
		bool bSansDelaiCentral = false;
		bool bVoleurVoit = true;
	};

	/** Le palier n (1 à 4) ; paliers 0 ou au-delà : le plus proche */
	const FPalier& Palier(int32 N);
	const FSource* Source(FName Nom);
	float Reglage(const TCHAR* Nom, float ParDefaut);
	void Recharger();
	bool Verifier(TArray<FString>& Erreurs);
}
