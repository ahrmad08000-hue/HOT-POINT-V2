// Accès à la table des véhicules : voir HotPointTableVehicules.h

#include "Data/HotPointTableVehicules.h"
#include "Data/HotPointTableCsv.h"

namespace
{
	/** La table des véhicules : Data/Vehicules.csv, importée dans /Game/Vehicules/DT_Vehicules */
	FHotPointTableCsv& TableVehicules()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Vehicules/DT_Vehicules.DT_Vehicules"), TEXT("Data/Vehicules.csv"), &FHotPointLigneVehicule::StaticStruct);
		return Instance;
	}
}

const TCHAR* HotPointTableVehicules::CheminTable()
{
	return TableVehicules().CheminTable();
}

FString HotPointTableVehicules::CheminCsv()
{
	return TableVehicules().CheminCsv();
}

const UDataTable* HotPointTableVehicules::Charger()
{
	return TableVehicules().Charger();
}

bool HotPointTableVehicules::TrouverLigne(FName NomLigne, FHotPointLigneVehicule& LigneOut)
{
	return TableVehicules().TrouverLigne(NomLigne, &LigneOut);
}

#if WITH_EDITOR
bool HotPointTableVehicules::MettreAJourTableLivree(FString& Erreur)
{
	return TableVehicules().MettreAJourTableLivree(Erreur);
}
#endif
