// Accès aux tables du sac : voir HotPointSacTables.h

#include "Sac/HotPointSacTables.h"
#include "Data/HotPointTableCsv.h"
#include "HAL/PlatformTime.h"
#include "HotPoint.h"

namespace
{
	FHotPointLigneSac GSacReglages;
	double GSacReglagesLusS = -1.0;
	bool GSacReglagesValides = false;
	TMap<FName, FHotPointLigneSacObjet> GSacObjets;
	double GSacObjetsLusS = -1.0;

	/** Relire au plus une fois par seconde (dans l'éditeur, une lecture vérifie la date du CSV) */
	constexpr double SacRelectureS = 1.0;
}

FHotPointTableCsv& HotPointSacTables::TableSac()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_Sac.DT_Sac"), TEXT("Data/Sac.csv"), &FHotPointLigneSac::StaticStruct);
	return Instance;
}

FHotPointTableCsv& HotPointSacTables::TableObjets()
{
	static FHotPointTableCsv Instance(TEXT("/Game/Donnees/DT_SacObjets.DT_SacObjets"), TEXT("Data/SacObjets.csv"), &FHotPointLigneSacObjet::StaticStruct);
	return Instance;
}

const FHotPointLigneSac& HotPointSacTables::Reglages()
{
	const double Maintenant = FPlatformTime::Seconds();
	if (GSacReglagesLusS < 0.0 || Maintenant - GSacReglagesLusS > SacRelectureS)
	{
		FHotPointLigneSac Lue;
		const bool bLue = TableSac().TrouverLigne(TEXT("SAC"), &Lue);
		if (bLue)
		{
			GSacReglages = Lue;
		}
		else if (GSacReglagesValides || GSacReglagesLusS < 0.0)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Sac : ligne SAC de Data/Sac.csv introuvable, réglages par défaut"));
		}
		GSacReglagesValides = bLue;
		GSacReglagesLusS = Maintenant;
	}
	return GSacReglages;
}

bool HotPointSacTables::Objet(FName Nom, FHotPointLigneSacObjet& LigneOut)
{
	if (Nom.IsNone())
	{
		return false;
	}
	const double Maintenant = FPlatformTime::Seconds();
	if (GSacObjetsLusS < 0.0 || Maintenant - GSacObjetsLusS > SacRelectureS)
	{
		GSacObjets.Reset();
		for (const FName Ligne : TableObjets().NomsLignes())
		{
			FHotPointLigneSacObjet Lue;
			if (TableObjets().TrouverLigne(Ligne, &Lue))
			{
				GSacObjets.Add(Ligne, Lue);
			}
		}
		GSacObjetsLusS = Maintenant;
	}
	if (const FHotPointLigneSacObjet* Trouve = GSacObjets.Find(Nom))
	{
		LigneOut = *Trouve;
		return true;
	}
	return false;
}

TArray<FName> HotPointSacTables::NomsObjets()
{
	return TableObjets().NomsLignes();
}

void HotPointSacTables::Oublier()
{
	GSacReglagesLusS = -1.0;
	GSacObjetsLusS = -1.0;
}
