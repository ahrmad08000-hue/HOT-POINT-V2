// Accès à Data/Arrestation.csv (source de vérité) et à sa table livrée /Game/Donnees/DT_Arrestation (voir Data/HotPointTableCsv.h).
// Trois lignes, une par version de la partie : FACILE, MOYEN, DUR (fiche T08a, élément A16).

#pragma once

#include "CoreMinimal.h"
#include "Prison/HotPointLigneArrestation.h"

class FHotPointTableCsv;

namespace HotPointTableArrestation
{
	FHotPointTableCsv& Table();

	/** La version par défaut d'une partie */
	inline FName VersionParDefaut() { return TEXT("MOYEN"); }

	/** Les trois versions, de la plus facile à la plus dure pour le bandit */
	TArray<FName> Versions();

	/** Vrai si `Version` est une des trois lignes */
	bool EstVersion(FName Version);

	/** La ligne d'une version ; renvoie faux (et l'écrit dans le journal) si elle manque */
	bool Trouver(FName Version, FHotPointLigneArrestation& LigneOut);
}
