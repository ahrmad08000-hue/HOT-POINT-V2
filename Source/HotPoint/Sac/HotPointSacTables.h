// Accès aux deux tables du sac : Data/Sac.csv (réglages, ligne SAC) et Data/SacObjets.csv (catalogue), sources de vérité ;
// tables livrées /Game/Donnees/DT_Sac et DT_SacObjets (même contenu, voir Data/HotPointTableCsv.h).
// Les réglages sont relus au plus une fois par seconde (chaque sac les lit à chaque image).

#pragma once

#include "CoreMinimal.h"
#include "Sac/HotPointSacLignes.h"

class FHotPointTableCsv;

namespace HotPointSacTables
{
	FHotPointTableCsv& TableSac();
	FHotPointTableCsv& TableObjets();

	/** Les réglages (ligne SAC) ; les valeurs par défaut de la structure si la table manque (écrit au journal une fois) */
	const FHotPointLigneSac& Reglages();

	/** La ligne d'un objet du catalogue ; faux s'il n'y est pas */
	bool Objet(FName Nom, FHotPointLigneSacObjet& LigneOut);

	/** Tous les noms du catalogue, dans l'ordre du CSV */
	TArray<FName> NomsObjets();

	/** Oublie les réglages gardés (essais qui réécrivent le CSV) */
	void Oublier();
}
