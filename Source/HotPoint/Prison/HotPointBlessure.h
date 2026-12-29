// Les blessés (S5 blessés-menottes, 11/11 ; fiche TASKS/T08a-arrestation.md, éléments B1 à B9 et L1 à L6) : ce que le corps d'un
// personnage montre quand il est touché, à terre, qu'il rampe, se relève, relève un autre, menotte, libère, est menotté ou succombe.
//
// Deux moitiés :
//   1. L'ÉTAT, décidé par le serveur et répliqué à tous (et aux joueurs qui arrivent en cours de partie) : sur le dos ou sur le ventre
//      (d'où venait le coup), le début de la chute, la fin du geste de se relever, le geste des mains (relever, dose de relevage,
//      menotter, libérer), « tenu » (quelqu'un maintient E sur lui : il ne rampe plus), mort, et une variante tirée au hasard pour que
//      tous les écrans montrent la même chute. Le composant de mouvement de Prison le lit pour décider du ramper (prédit et corrigé).
//   2. Les GESTES, joués sur chaque machine qui affiche (jamais sur un serveur dédié) d'après cet état et l'heure du serveur : les 39
//      animations du pack IRAP reciblées sur Manny (/Game/Animations/Reciblees/IRAP, pnj-civils le 08/11), en montages dynamiques sur le
//      créneau « DefaultSlot » de l'animation du personnage (ABP_Unarmed en a un : vérifié dans le fichier le 11/11) :
//        UAnimInstance::PlaySlotAnimationAsDynamicMontage (Engine/Classes/Animation/AnimInstance.h l.591), Montage_SetPlayRate (l.683),
//        StopSlotAnimation (l.603), SetRootMotionMode (l.1066). On joue les copies « _RM » (mouvement racine activé) avec le mode
//        « IgnoreRootMotion » : la racine reste sous la capsule (le geste est sur place) et c'est le serveur qui déplace le personnage ;
//        la cadence suit la vitesse décidée par le serveur (vitesses propres mesurées le 11/11 : Tools/arrestation/irap_releve.py).
//      La mort : poupée de chiffon Chaos (PA_Mannequin) — le pack n'a aucune animation de mort (demandée dans DEMANDES-ASSETS.txt).
//
// Utilisable par tout personnage au squelette de Manny : joueurs et policiers IA (AHotPointPersonnage, avec la santé et l'arrestation)
// et civils (pnj-civils : sans santé ni arrestation, par ServeurPnjATerre, ServeurPnjRelever et ServeurMourir).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "HotPointBlessure.generated.h"

class ACharacter;
class UAnimSequenceBase;
class UAnimMontage;

/** Ce que font les mains d'un personnage debout pour un autre (E maintenu) */
UENUM()
enum class EHotPointGesteMains : uint8
{
	Aucun,
	/** Relever un allié à terre (5 s) : Revive_Normal */
	Relever,
	/** Relever avec une dose de relevage (2 s) : Revive_Injection */
	Dose,
	/** Menotter (policier, 4 s) : Revive_Normal, penché sur le bandit */
	Menotter,
	/** Libérer un arrêté (voleur, 5 s) : Revive_Normal, accroupi derrière lui */
	Liberer
};

/** Le geste joué en ce moment (lisible par les essais et l'écran) */
UENUM()
enum class EHotPointGesteCorps : uint8
{
	Aucun,
	Chute,
	ATerre,
	Rampe,
	Soin,
	Relever,
	Menotte,
	Mains,
	Mort
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointBlessure : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointBlessure();

	// ---- L'état (toutes les machines) ----

	bool EstSurLeDos() const { return bSurLeDos; }
	EHotPointGesteMains GetGesteMains() const { return GesteMains; }
	bool EstTenu() const { return bTenu; }
	bool EstMort() const { return bMort; }
	uint8 GetVariante() const { return Variante; }
	double GetDebutChute() const { return DebutChuteS; }
	double GetFinRelevement() const { return FinRelevementS; }

	/** À terre : par la santé (joueur, policier) ou, pour un civil sans santé, par ServeurPnjATerre */
	bool EstATerre() const;

	/** En train de tomber (début de la mise à terre ou du plaquage) */
	bool EstEnChute() const;

	/** En train de se relever (le geste, immobile) */
	bool EstEnRelevement() const;

	/**
	 * Ne doit ni se déplacer ni tourner maintenant : il tombe, se relève, est tenu par un autre, ou a les mains occupées (relever,
	 * menotter, libérer). Lu par le composant de mouvement chez le joueur ET sur le serveur.
	 */
	bool EstFige() const;

	/** Le geste joué en ce moment sur cette machine, et l'animation (essais) */
	EHotPointGesteCorps GetGesteCorps() const { return GesteCorps; }
	const UAnimSequenceBase* GetAnimationJouee() const { return AnimationJouee.Get(); }
	float GetCadenceJouee() const { return CadenceJouee; }

	/** L'heure du serveur (chez un client : son estimation) */
	double HeureServeur() const;

	// ---- Serveur seulement ----

	/** Le personnage tombe (mis à terre ou plaqué) : sur le dos si `Auteur` est devant lui, sur le ventre sinon (ou sans auteur) */
	void ServeurChute(const AActor* Auteur);

	/** Le personnage se relève (seul, relevé, fin d'un plaquage, libéré) : le geste dure blesse_relever_s, immobile */
	void ServeurRelevement(bool bDepuisLesGenoux);

	/** Les mains de ce personnage commencent ou finissent un geste pour un autre */
	void ServeurDefinirGesteMains(EHotPointGesteMains Geste, ACharacter* Secouru = nullptr);
	ACharacter* GetCivilSecouru() const;

	/** Quelqu'un maintient E sur ce personnage (relever, menotter, libérer) : il ne rampe plus */
	void ServeurDefinirTenu(bool bOui);

	/** Il meurt (arrêté qui succombe, civil tué) : poupée de chiffon sur chaque écran, capsule sans collision */
	void ServeurMourir();
	/** Élan purement visuel du dernier impact validé. Ne déplace pas la capsule. */
	void ServeurImpact(const FVector& Direction, float VitesseCmS, bool bTete);

	/**
	 * 02.9 (30/11 soir) : le joueur de la base garde le même personnage à sa réapparition. Avec `bOui`, sa mort laisse un CORPS
	 * SÉPARÉ sur chaque écran (copie de ses mailles dans sa dernière pose, `corps_s` d'Arrestation.csv) ; lui est caché, sans collision,
	 * jusqu'à ServeurRessusciter.
	 */
	void ServeurDefinirCorpsSepare(bool bOui) { if (EstServeur()) { bCorpsSepare = bOui; } }
	bool AUnCorpsSepare() const { return bCorpsSepare; }
	/** 02.9 : il revient (même personnage) : visible, capsule et déplacement rendus, aucun geste */
	void ServeurRessusciter();
	/** 02.9 : le corps laissé sur cet écran (nul : aucun ; essais et sondes) */
	AActor* GetCorpsSepare() const { return CorpsSepare.Get(); }

	/** Civil (pnj-civils) : touché et à terre, puis relevé (il fuit) */
	void ServeurPnjATerre(const AActor* Auteur);
	void ServeurPnjRelever();

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UActorComponent interface

	/** Les chemins des gestes (essais : chacun existe et se charge) */
	static TArray<FString> CheminsGestes();

private:
	bool EstServeur() const;

	/** Le geste voulu maintenant d'après l'état ; remplit l'animation, la cadence, le départ dans l'animation et la boucle */
	EHotPointGesteCorps ChoisirGeste(UAnimSequenceBase*& Anim, float& Cadence, float& Depart, bool& bBoucle, float& Fondu) const;

	/** Joue (ou garde) l'animation voulue sur le créneau du personnage */
	void Jouer(EHotPointGesteCorps Geste, UAnimSequenceBase* Anim, float Cadence, float Depart, bool bBoucle, float Fondu);

	void PasserEnPoupee();

	/** Les abonnements du serveur (Core) : mise à terre, relevé */
	void SurMisATerre(AActor* Victime, AActor* Auteur);
	void SurReleve(AActor* Victime, AActor* Sauveur);
	/** S4 scène de crime : le drap couvre ce corps : la poupée de chiffon disparaît (le drap la remplace) */
	void SurCorpsCouvert(AActor* Mort);
	FDelegateHandle HCorpsCouvert;

	UFUNCTION()
	void OnRep_Mort();

	UPROPERTY(Replicated)
	bool bSurLeDos = false;

	UPROPERTY(Replicated)
	double DebutChuteS = 0.0;

	UPROPERTY(Replicated)
	double FinRelevementS = 0.0;

	UPROPERTY(Replicated)
	bool bRelevementDepuisGenoux = false;

	UPROPERTY(Replicated)
	float DureeRelevementS = 2.f;

	UPROPERTY(Replicated)
	double DebutGesteS = 0.0;

	UPROPERTY(Replicated)
	EHotPointGesteMains GesteMains = EHotPointGesteMains::Aucun;

	UPROPERTY(Replicated)
	TWeakObjectPtr<ACharacter> CivilSecouru;

	UPROPERTY(Replicated)
	bool bTenu = false;

	UPROPERTY(ReplicatedUsing = OnRep_Mort)
	bool bMort = false;
	UPROPERTY(Replicated)
	FVector_NetQuantize10 ElanMort = FVector::ZeroVector;
	UPROPERTY(Replicated)
	bool bImpactHaut = false;
	FVector ElanImpact = FVector::ZeroVector;
	double DernierImpactS = -1.;
	bool bImpactTete = false;
	void TransmettreElan(class USkeletalMeshComponent* Corps) const;

	UPROPERTY(Replicated)
	bool bCorpsSepare = false;

	/** 02.9 : pose le corps séparé sur cet écran, cache le personnage et ce qu'il porte */
	void PoserCorpsSepare();
	void RendreVisible();
	TWeakObjectPtr<AActor> CorpsSepare;
	TArray<TWeakObjectPtr<AActor>> CachesALaMort;
	/** 02.6 : le montage joué par chaque animation du corps (même ordre que BlsAnimations) */
	TArray<TWeakObjectPtr<UAnimMontage>> MontagesJoues;

	/** Civil sans santé : à terre */
	UPROPERTY(Replicated)
	bool bATerrePnj = false;

	UPROPERTY(Replicated)
	uint8 Variante = 0;

	/** Les gestes chargés (ordre : HotPointBlessure.cpp, BlsGestes) ; gardés en mémoire tant que le composant vit */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimSequenceBase>> Gestes;

	/** La ligne d'Arrestation.csv (chiffres du ramper, de la chute, du relevé) */
	bool Ligne(struct FHotPointLigneArrestation& Sortie) const;

	// ---- Machine qui affiche ----
	EHotPointGesteCorps GesteCorps = EHotPointGesteCorps::Aucun;
	TWeakObjectPtr<UAnimSequenceBase> AnimationJouee;
	TWeakObjectPtr<UAnimMontage> MontageJoue;
	float CadenceJouee = 1.f;
	bool bPoupee = false;
	FDelegateHandle HMisATerre;
	FDelegateHandle HReleve;
};
