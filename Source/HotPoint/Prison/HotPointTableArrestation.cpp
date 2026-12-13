// Accès à Data/Arrestation.csv : voir HotPointTableArrestation.h

#include "Prison/HotPointTableArrestation.h"
#include "Data/HotPointTableCsv.h"

FHotPointTableCsv& HotPointTableArrestation::Table()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Arrestation.DT_Arrestation"), TEXT("Data/Arrestation.csv"), &FHotPointLigneArrestation::StaticStruct);
	return Instance;
}

TArray<FName> HotPointTableArrestation::Versions()
{
	return { TEXT("FACILE"), TEXT("MOYEN"), TEXT("DUR") };
}

bool HotPointTableArrestation::EstVersion(FName Version)
{
	return Versions().Contains(Version);
}

bool HotPointTableArrestation::Trouver(FName Version, FHotPointLigneArrestation& LigneOut)
{
	return Table().TrouverLigne(Version, &LigneOut);
}
