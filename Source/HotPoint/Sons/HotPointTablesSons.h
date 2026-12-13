// Les deux tables des sons d'interaction (S7) : Data/SonsInteraction.csv et Data/SonsInteraction_Mesures.csv, livrées dans
// /Game/Donnees/DT_SonsInteraction et /Game/Donnees/DT_SonsInteraction_Mesures (dossier toujours cuit, Config/DefaultGame.ini).
// Lecture par FHotPointTableCsv (Data/HotPointTableCsv.h) : le CSV dans l'éditeur, la table livrée dans le jeu.

#pragma once

#include "CoreMinimal.h"

class FHotPointTableCsv;
class UScriptStruct;

namespace HotPointTablesSons
{
	FHotPointTableCsv& Interaction();
	FHotPointTableCsv& Mesures();

	UScriptStruct* StructureInteraction();
	UScriptStruct* StructureMesures();
}
