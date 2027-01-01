// T38 (31/12, fiche TASKS/T38-melee-non-letal.md) : les bras que voit celui qui frappe à mains nues, à la première personne.
// Le corps à mains nues (ABP_Unarmed) garde les mains hors de sa vue (mesuré : 0 % de l'écran pendant tout le coup). Ces bras, à lui
// seul, sont placés sur la vue finale de l'image (après la caméra), montent vite, font le mouvement, redescendent, et restent
// cachés au repos. Une seule pose propre (bras tendus du mannequin) animée autour des épaules : les animations de coup entières
// mettaient le torse et le dos en plein écran (images du 31/12). Les autres voient le corps jouer le geste (UHotPointContact).

#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "HotPointBrasMelee.generated.h"

/** Un geste devant l'œil : préparation, contact, fin du mouvement */
struct FHotPointGesteBras
{
	/** Le bras qu'on ne montre pas : clavicle_l, clavicle_r, ou aucun */
	FName Cache;
	/** La rotation autour des épaules et le déplacement (cm : avant, droite, haut) à ces trois moments */
	FRotator Tour[3];
	FVector Pas[3];
};

UCLASS()
class UHotPointBrasMelee : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	UHotPointBrasMelee();
	/** Le même maillage et les mêmes matières que le corps (à appeler une fois le composant enregistré) */
	void Habiller(const USkeletalMeshComponent* Corps);
	/** Fait ce geste en DureeS */
	void Jouer(const FHotPointGesteBras& Geste, float DureeS);
	void JouerSequence(class UAnimSequenceBase* Sequence, float Age, float DureeS);
	/** L'arrêt à l'impact d'un coup qui touche (réglage du menu) : l'image du geste se fige un court instant */
	void FigerAImpact(float DureeS) { ArretVoulu = DureeS; }
	virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction) override;

private:
	void Placer();
	bool bSequence = false;
	float LongueurSequence = 0.f;
	FHotPointGesteBras Geste;
	float Duree = 0.f, Temps = 0.f, Arret = 0.f, ArretVoulu = 0.f;
};
