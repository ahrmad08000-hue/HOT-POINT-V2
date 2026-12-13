// Accès aux réglages des effets et des caméras du pack : voir HotPointReglagesEffets.h

#include "Vehicles/Effets/HotPointReglagesEffets.h"
#include "Data/HotPointTableCsv.h"

namespace
{
	FHotPointTableCsv& TableCamerasVoitures()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_CamerasVoitures.DT_CamerasVoitures"), TEXT("Data/CamerasVoitures.csv"), &FHotPointLigneCameraVoiture::StaticStruct);
		return Instance;
	}

	FHotPointTableCsv& TableEffets()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Effets.DT_Effets"), TEXT("Data/Effets.csv"), &FHotPointLigneEffets::StaticStruct);
		return Instance;
	}
}

bool HotPointTableCamerasVoitures::Trouver(FName NomVoiture, FHotPointLigneCameraVoiture& LigneOut, FName* LigneUtiliseeOut)
{
	// une voiture absente du fichier prend DEFAUT sans rien écrire au journal (TrouverLigne y écrirait une erreur)
	const UDataTable* Table = TableCamerasVoitures().Charger();
	const FName Ligne = (Table && !NomVoiture.IsNone() && Table->FindRowUnchecked(NomVoiture)) ? NomVoiture : LigneDefaut();
	if (LigneUtiliseeOut)
	{
		*LigneUtiliseeOut = Ligne;
	}
	return TableCamerasVoitures().TrouverLigne(Ligne, &LigneOut);
}

TArray<FName> HotPointTableCamerasVoitures::NomsLignes()
{
	return TableCamerasVoitures().NomsLignes();
}

FString HotPointTableCamerasVoitures::CheminCsv()
{
	return TableCamerasVoitures().CheminCsv();
}

bool HotPointTableEffets::Trouver(FHotPointLigneEffets& LigneOut)
{
	return TableEffets().TrouverLigne(NomLigne(), &LigneOut);
}

FString HotPointTableEffets::CheminCsv()
{
	return TableEffets().CheminCsv();
}
