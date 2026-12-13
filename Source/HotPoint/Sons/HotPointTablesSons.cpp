// Les deux tables des sons d'interaction : voir HotPointTablesSons.h

#include "Sons/HotPointTablesSons.h"
#include "Sons/HotPointLignesSons.h"
#include "Data/HotPointTableCsv.h"

FHotPointTableCsv& HotPointTablesSons::Interaction()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_SonsInteraction.DT_SonsInteraction"), TEXT("Data/SonsInteraction.csv"),
		&FHotPointLigneSonInteraction::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointTablesSons::Mesures()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_SonsInteraction_Mesures.DT_SonsInteraction_Mesures"),
		TEXT("Data/SonsInteraction_Mesures.csv"), &FHotPointLigneMesureSon::StaticStruct);
	return Instance;
}

UScriptStruct* HotPointTablesSons::StructureInteraction()
{
	return FHotPointLigneSonInteraction::StaticStruct();
}

UScriptStruct* HotPointTablesSons::StructureMesures()
{
	return FHotPointLigneMesureSon::StaticStruct();
}
