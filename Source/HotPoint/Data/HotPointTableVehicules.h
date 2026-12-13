// Accès à la table des véhicules : Data/Vehicules.csv (source de vérité), importé dans /Game/Vehicules/DT_Vehicules.
// Les points de vie des voitures (T03, T02h) ; la conduite a ses propres tableaux (ceux du plugin DriftVehicleKit et Data/VoitureDVK.csv, T02z).

#pragma once

#include "CoreMinimal.h"
#include "HotPointLigneVehicule.h"

class UDataTable;

namespace HotPointTableVehicules
{
	/** Chemin de la table importée, celle du jeu livré */
	const TCHAR* CheminTable();

	/** Chemin complet de Data/Vehicules.csv */
	FString CheminCsv();

	/** La table à utiliser : le CSV lu directement dans l'éditeur (pris en compte à la prochaine lecture), DT_Vehicules dans le jeu livré */
	const UDataTable* Charger();

	/** Cherche une ligne dans la table ; renvoie faux (et écrit dans le journal) si elle manque */
	bool TrouverLigne(FName NomLigne, FHotPointLigneVehicule& LigneOut);

#if WITH_EDITOR
	/** Recopie Data/Vehicules.csv dans la table livrée DT_Vehicules et l'enregistre (éditeur seulement) */
	bool MettreAJourTableLivree(FString& Erreur);
#endif

}
