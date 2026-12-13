// Ligne de Data/Vehicules.csv : les points de vie des voitures (T03 ; la règle « moteur cassé » de T02h s'y branchera).
// Le CSV est la source de vérité ; les noms de colonnes sont ceux des champs (ARCHITECTURE.md §6).
//
// T02z (24/10, base blanche) : les réglages de conduite sont sortis de ce tableau (une seule conduite : depuis le 30/10, le plugin DriftVehicleKit, ses tableaux et Data/VoitureDVK.csv). Il ne
// garde que les points de vie des 10 voitures (5 de police, 5 de bandits) ; GAME_DESIGN.md §6 : un seul chiffre pour toutes.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HotPointLigneVehicule.generated.h"

/** Une voiture du jeu, par exemple POLICE, POLICE_RHINO, CIVILE_SPORT ou BANDIT_FOURGON (nom de la ligne = nom de la voiture) */
USTRUCT(BlueprintType)
struct FHotPointLigneVehicule : public FTableRowBase
{
	GENERATED_BODY()

	/** Points de vie de la voiture (T03). L'échelle est libre : les balles retirent un pourcentage de cette vie (Armes.csv) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicule")
	float vie_max = 1000.f;
};
