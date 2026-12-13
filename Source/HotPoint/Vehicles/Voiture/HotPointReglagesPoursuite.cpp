// Accès aux réglages de la conduite de poursuite et des IA d'essai : voir HotPointReglagesPoursuite.h

#include "Vehicles/Voiture/HotPointReglagesPoursuite.h"
#include "Data/HotPointTableCsv.h"

namespace
{
	FHotPointTableCsv& TableConduitePoursuite()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_ConduitePoursuite.DT_ConduitePoursuite"), TEXT("Data/ConduitePoursuite.csv"), &FHotPointLigneConduitePoursuite::StaticStruct);
		return Instance;
	}

	FHotPointTableCsv& TablePiloteIA()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_PiloteIA.DT_PiloteIA"), TEXT("Data/PiloteIA.csv"), &FHotPointLignePiloteIA::StaticStruct);
		return Instance;
	}
}

bool HotPointTableConduitePoursuite::Trouver(FHotPointLigneConduitePoursuite& LigneOut)
{
	return TableConduitePoursuite().TrouverLigne(NomLigne(), &LigneOut);
}

bool HotPointTableConduitePoursuite::Trouver(FName Ligne, FHotPointLigneConduitePoursuite& LigneOut)
{
	return TableConduitePoursuite().TrouverLigne(Ligne, &LigneOut);
}

FString HotPointTableConduitePoursuite::CheminCsv()
{
	return TableConduitePoursuite().CheminCsv();
}

bool HotPointTablePiloteIA::Trouver(FName Ligne, FHotPointLignePiloteIA& LigneOut)
{
	return TablePiloteIA().TrouverLigne(Ligne, &LigneOut);
}

FString HotPointTablePiloteIA::CheminCsv()
{
	return TablePiloteIA().CheminCsv();
}
