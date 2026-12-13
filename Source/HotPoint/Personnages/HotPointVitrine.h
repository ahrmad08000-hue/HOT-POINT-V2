// Personnalisation des joueurs (TP1) : la vitrine de l'écran de création.
//
// Un personnage local (jamais envoyé par le réseau), posé devant le personnage du joueur, avec le même mannequin et la même
// animation ; une caméra le regarde. Les pièces y sont construites comme sur un vrai joueur (HotPointAssemblage), si bien que ce
// qu'on voit dans la vitrine est exactement ce que les autres verront.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "HotPointVitrine.generated.h"

class ACameraActor;
class UPrimitiveComponent;
class APlayerController;

UCLASS(NotPlaceable, Transient)
class AHotPointVitrine : public ACharacter
{
	GENERATED_BODY()

public:
	AHotPointVitrine();

	/** Pose la vitrine devant le personnage de ce joueur local et regarde-la ; nul si le joueur n'a pas de personnage */
	static AHotPointVitrine* Ouvrir(APlayerController* Joueur);

	/** Rend la vue au personnage du joueur, retire la caméra et la vitrine */
	void Fermer();

	/** Construit cette apparence sur la vitrine ; renvoie le nombre de pièces */
	int32 Montrer(const FHotPointApparence& Apparence);

	/** Tourne la vitrine sur elle-même [degrés] */
	void Tourner(float Degres);

	const FHotPointApparence& GetApparence() const { return Apparence; }

	virtual void Tick(float Delta) override;

private:
	/** Les composants du personnage du joueur cachés chez lui pendant l'écran (la caméra n'est plus la sienne : ses pièces
	 *  « vues par les autres » redeviendraient visibles et pourraient masquer la vitrine) */
	TArray<TWeakObjectPtr<UPrimitiveComponent>> CachesChezMoi;

	TWeakObjectPtr<ACameraActor> Camera;
	TWeakObjectPtr<APlayerController> Joueur;
	FHotPointApparence Apparence;
};
