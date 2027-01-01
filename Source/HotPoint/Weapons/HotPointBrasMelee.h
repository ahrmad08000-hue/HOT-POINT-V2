// T119 · Bras Blender du joueur à mains nues, calés sur le geste du corps vu en réseau.

#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "HotPointBrasMelee.generated.h"

UCLASS()
class UHotPointBrasMelee : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	UHotPointBrasMelee();
	/** Le même maillage et les mêmes matières que le corps (à appeler une fois le composant enregistré) */
	void Habiller(const USkeletalMeshComponent* Corps);
	void JouerSequence(class UAnimSequenceBase* Sequence, float Age, float DureeS);
	/** L'arrêt à l'impact d'un coup qui touche (réglage du menu) : l'image du geste se fige un court instant */
	void FigerAImpact(float DureeS) { ArretVoulu = DureeS; }
	virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction) override;

private:
	void Placer();
	float LongueurSequence = 0.f;
	float Duree = 0.f, Temps = 0.f, Arret = 0.f, ArretVoulu = 0.f;
};
