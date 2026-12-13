// L'animation des armes, écrite en C++ (S8 armes-tir ; fiche TASKS/T05c-armes-tir.md, « Méthode technique »).
//
// Une seule classe d'instance d'animation, sans graphe (aucun outil ne sait éditer un graphe d'animation par MCP) : son « proxy »
// évalue lui-même la pose (FAnimInstanceProxy::Evaluate, Engine/Public/Animation/AnimInstanceProxy.h l.659) :
//   1. la BASE : la pose d'un corps source (le corps caché qui garde l'animation d'origine du personnage, ABP_Unarmed : marche, course,
//      saut), copiée os par os ; sans source (bras à la 1re personne) : la pose de référence ;
//   2. la TENUE de l'arme : une pose (pistolet ou fusil, en boucle) + la visée verticale (AimOffset) au tangage du regard, puis le
//      créneau de montage « Armes » (tir, rechargement, sortie, coup de couteau) par-dessus ; mélangée à la base sur le HAUT DU CORPS
//      seulement (corps vu des autres) ou en entier (bras à la 1re personne), avec un poids qui suit l'arme sortie ;
//   3. le créneau « DefaultSlot » (gestes des blessés de S5 : touché, à terre, menotté…) sur tout le corps, par-dessus le reste.
// Les montages se jouent comme d'habitude (UAnimInstance::PlaySlotAnimationAsDynamicMontage) : les créneaux sont enregistrés auprès du
// proxy (RegisterSlotNodeWithAnimInstance l.450) et leurs poids tenus à jour (GetSlotWeight l.433, UpdateSlotNodeWeight l.442).

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "HotPointAnimArmes.generated.h"

class UAnimSequenceBase;
class UBlendSpace;
class USkeletalMeshComponent;

UCLASS(Transient, NotBlueprintable)
class UHotPointAnimArmes : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Le créneau des gestes d'arme */
	static const FName CreneauArmes;

	/** Le corps dont la pose sert de base (nul : pose de référence) */
	void DefinirSource(USkeletalMeshComponent* InSource) { Source = InSource; }

	/** La tenue de l'arme : la pose (en boucle), la visée verticale, le poids voulu (0 : rangée, 1 : tenue) */
	void DefinirTenue(UAnimSequenceBase* InPose, UBlendSpace* InVisee, float InPoidsCible);

	/** Le tangage du regard [deg], pour la visée verticale (positif vers le haut) */
	void DefinirTangage(float InTangage) { Tangage = InTangage; }

	/** Vrai : la tenue ne recouvre que le haut du corps (corps vu des autres) ; faux : tout (bras à la 1re personne) */
	void DefinirHautSeulement(bool bOui) { bHautSeulement = bOui; }

	/** La vitesse du passage à la tenue [1/s] */
	void DefinirVitesseTenue(float Vitesse) { VitesseTenue = FMath::Max(0.1f, Vitesse); }

	float GetPoids() const { return Poids; }

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

private:
	friend struct FHotPointAnimArmesProxy;

	TWeakObjectPtr<USkeletalMeshComponent> Source;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> Pose;

	UPROPERTY(Transient)
	TObjectPtr<UBlendSpace> Visee;

	float PoidsCible = 0.f;
	float Poids = 0.f;
	float Tangage = 0.f;
	float VitesseTenue = 8.f;
	bool bHautSeulement = true;
	/** Copiée sur un corps sans armes (vitrine de création du personnage) : elle se fait son propre corps source, une fois */
	bool bSourceCherchee = false;
};
