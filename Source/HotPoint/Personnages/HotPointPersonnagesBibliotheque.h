// Personnalisation des joueurs (TP1) : les fonctions appelables par script (Python d'Unreal), pour les outils de
// Tools/personnages/ (photos.py : les personnages habillés par le code du jeu, posés dans une carte d'essai de l'éditeur).

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HotPointPersonnagesBibliotheque.generated.h"

class USkeletalMeshComponent;

UCLASS()
class UHotPointPersonnagesBibliotheque : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Habille ce corps meneur (il devient Manny) avec cette tenue, cette peau (0 à 7), cette corpulence (0 mince à 255 fort),
	 *  cette coupe et cette barbe (None : rasé) et cette couleur de cheveux (0 à 7), exactement comme en partie
	 *  (HotPointAssemblage::Habiller) ; renvoie le nombre de pièces */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Personnages")
	static int32 Habiller(USkeletalMeshComponent* Meneur, FName Tenue, int32 Peau, int32 Corpulence, FName Cheveux, FName Barbe, int32 CouleurCheveux);
};
