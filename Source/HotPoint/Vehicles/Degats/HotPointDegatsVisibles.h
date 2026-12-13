// 08.6 (03/12, session Développement) : le contrat des dégâts visibles (fiche TASKS/PRODUCTION-AAA/08_monde-vehicules-reseau.md, B7,
// « Contrat des dégâts visibles », chef et TC1, 30/11). Six octets répliqués sur AHotPointVoiture, écrits par le serveur seul ; l'image,
// la fumée, le feu et le son les lisent sans rien décider.
#pragma once

#include "CoreMinimal.h"
#include "HotPointDegatsVisibles.generated.h"

USTRUCT(BlueprintType)
struct FHotPointDegatsVisibles
{
	GENERATED_BODY()

	/** Dégâts par côté de la carrosserie : 0 intact … 255 détruit */
	UPROPERTY(BlueprintReadOnly, Category = "HotPoint") uint8 Avant = 0;
	UPROPERTY(BlueprintReadOnly, Category = "HotPoint") uint8 Arriere = 0;
	UPROPERTY(BlueprintReadOnly, Category = "HotPoint") uint8 Gauche = 0;
	UPROPERTY(BlueprintReadOnly, Category = "HotPoint") uint8 Droite = 0;
	/** La vie / 1 000 × 255 (paliers de B7 : fumée blanche sous 60 %, noire sous 30 %, voyant sous 10 %) */
	UPROPERTY(BlueprintReadOnly, Category = "HotPoint") uint8 Vie = 255;
	/** 0 roule, 1 moteur cassé, 2 en feu, 3 épave brûlée */
	UPROPERTY(BlueprintReadOnly, Category = "HotPoint") uint8 Etat = 0;

	bool operator==(const FHotPointDegatsVisibles& O) const
	{
		return Avant == O.Avant && Arriere == O.Arriere && Gauche == O.Gauche && Droite == O.Droite && Vie == O.Vie && Etat == O.Etat;
	}
};
