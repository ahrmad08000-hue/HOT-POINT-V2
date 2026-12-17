// Le recul de la caméra du joueur qui tire une arme de Narrative Pro Arsenal (S8 armes-tir, 13/11 ; fiche TASKS/T05c-armes-tir.md).
//
// Arsenal ne fait que secouer l'arme (RangedWeaponItem.h : RecoilImpulseTranslation) ; la visée ne monte pas. Ce composant, posé sur le
// pion du joueur local à son premier tir (jamais sur le serveur pour un autre joueur), fait monter et dévier sa visée selon le motif de
// l'arme (Data/Armes_Tir.csv : recul_motif_v / recul_motif_h, d'après les courbes du pack TPS/FPS), puis la fait redescendre quand il
// cesse de tirer. C'est la visée du joueur : le tir suivant part de là, le serveur décide toujours ce qu'il touche.
// La même chose que l'ancien affichage (UHotPointArmesVisuel::MettreAJourRecul), pour le pion du pack, qui n'a pas cet affichage.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "HotPointReculCamera.generated.h"

class APawn;

UCLASS(ClassGroup = (HotPoint))
class UHotPointReculCamera : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointReculCamera();

	/** Celui de ce pion (créé au besoin) ; seulement pour un pion tenu par le joueur de cette machine, sinon aucun */
	static UHotPointReculCamera* Pour(APawn* Pion);

	/** Un tir de cette arme (ligne d'Armes.csv) : le coup de recul part dans la visée en quelques images */
	void Tirer(FName Ligne, bool bVisee, int32 Graine);
	/** Un tir dont le coup est déjà calculé (le modèle d'arme du joueur FPS, au départ de la balle ; fiche 02 (m)) */
	void Coup(FName Ligne, const FRotator& LeCoup);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Pour les essais : coups reçus, dernier coup, recul encore dans la visée */
	int32 GetNbCoups() const { return NbCoups; }
	FRotator GetDernierCoup() const { return DernierCoup; }
	FRotator GetReculApplique() const { return ReculApplique; }

private:
	FHotPointMotifRecul Motif;
	FRotator ReculAAppliquer = FRotator::ZeroRotator;
	FRotator ReculApplique = FRotator::ZeroRotator;
	FRotator DernierCoup = FRotator::ZeroRotator;
	float RetourS = 0.35f;
	float DelaiS = 0.12f;
	/** La part du recul qui revient seule (recul_retour_pct de Data/ModeleArme.csv) : le reste, le joueur le corrige lui-même */
	float RetourPart = 1.f;
	bool bRetourPris = false;
	void Regler(FName Ligne);
	int32 NbCoups = 0;
};
