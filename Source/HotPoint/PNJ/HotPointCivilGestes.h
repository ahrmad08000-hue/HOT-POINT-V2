// Les gestes d'un civil (S11) : joués sur chaque machine qui affiche (jamais sur un serveur dédié), d'après le paquet répliqué
// (AHotPointCivil::GetGeste) et l'heure du serveur.
//
// Méthode (la même que S5 pour les blessés : Prison/HotPointBlessure.h) : montages dynamiques sur le créneau « DefaultSlot »
// d'ABP_Unarmed, UAnimInstance::PlaySlotAnimationAsDynamicMontage (Engine/Classes/Animation/AnimInstance.h l.591),
// Montage_SetPlayRate (l.683), Montage_GetPosition (l.700), StopSlotAnimation (l.603), SetRootMotionMode (l.1066) ;
// les gestes qui avancent (marches, courses, pas de côté, bousculades) sont joués sur place (mouvement racine extrait, pas appliqué).
//
//   - Marche et fuite : la boucle du civil (sa marche à lui : Civils.csv) cadencée sur sa vitesse réelle : cadence = vitesse /
//     vitesse propre de la boucle (mesurée sur son mouvement racine : HotPointPnjTables::VitessePropre) ; à l'arrêt, la pose de repos
//     d'ABP_Unarmed. Une boucle qui n'avance pas (moins de 40 cm/s) est refusée : repli sur la marche détendue.
//   - Activités, réactions, commerçants : un groupe de Gestes.csv joué comme une suite DEBUT, puis des BOUCLES tirées au hasard avec
//     la graine du serveur ; la suite ne dépend que de la graine et du temps écoulé depuis le début : tous les écrans jouent le même
//     geste au même instant, et un joueur qui arrive en cours de partie tombe au bon endroit de la suite.
//   - Contre l'effet clone (critique faite à Cyberpunk 2077) : cadence ±10 % par civil, suites tirées, variantes par groupe.
//   - Pendant un geste de blessé (chute, à terre, relevé, mort) : la main est à HotPointBlessure.
//   - Un geste joué une fois (bousculé, pas de côté, une FIN) se termine et rend la main à la pose de base : jamais rejoué.
//   - Les sons d'un civil (cri en fuyant, appel, supplication, bousculade, coup, coup de feu : Foule.csv) et le pistolet de la riposte
//     sont joués ici, d'après le même paquet (aucun envoi en plus).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PNJ/HotPointPnjTables.h"
#include "HotPointCivilGestes.generated.h"

class UAnimMontage;
class UAnimSequenceBase;
class AHotPointCivil;
class UPointLightComponent;
class USkeletalMeshComponent;

/** La suite d'un groupe déjà tirée jusqu'à un segment : on repart de là (Evaluer en temps constant pendant une longue activité) */
struct FHotPointSuiteGestes
{
	FName Groupe;
	uint8 Graine = 0;
	uint8 GraineCorps = 0;
	bool bValide = false;
	/** Début du segment de boucle en cache (temps écoulé depuis le début des boucles) [s] */
	double Debut = 0.0;
	double Cycle = 0.0;
	int32 Pas = 0;
	int32 Etat = 0;
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointCivilGestes : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointCivilGestes();

	/** Ce qui est joué sur cette machine (essais) : la ligne de Gestes.csv, l'animation, la cadence */
	FName GetGesteJoue() const { return NomJoue; }
	const UAnimSequenceBase* GetAnimationJouee() const { return AnimJouee.Get(); }
	float GetCadenceJouee() const { return CadenceJouee; }

	/** Avance du geste voulu sur le temps écoulé : le suivant est lancé ce temps avant la fin du précédent, en fondu [s] */
	static constexpr double AvanceS = 0.25;

	/** Essais sans écran (rien n'est dessiné) : les gestes sont joués et les poses calculées même hors de la vue */
	static bool bJouerHorsVuePourEssais;

	/** La variation de cadence d'un corps (graine du corps) : de 0,9 à 1,1 */
	static float VariationCadence(uint8 GraineCorps);

	/**
	 * Le geste d'un groupe à jouer après `EcouleS` secondes (fonction pure : même résultat sur toutes les machines).
	 * @param Geste     la ligne à jouer (sortie)
	 * @param Position  la position dans son animation [s] (sortie)
	 * @return faux si le groupe n'a rien à jouer (FIN absente, groupe vide, animation introuvable)
	 */
	static bool Evaluer(const FHotPointGroupeGestes& Groupe, uint8 Graine, uint8 GraineCorps, double EcouleS, bool bFin,
		FHotPointGestePnj& Geste, double& Position, bool* bTermine = nullptr, FHotPointSuiteGestes* Suite = nullptr, FName NomGroupe = NAME_None);

	/** Coût de l'affichage des gestes chez les clients [s], cumulé (essais de charge) */
	static double CoutClientS;

	/** La ligne de locomotion d'un groupe (marche ou fuite) choisie pour ce corps */
	static bool LigneLocomotion(FName NomGroupe, uint8 GraineCorps, FHotPointGestePnj& Geste);

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	//~ End UActorComponent interface

private:
	void JouerGroupe(AHotPointCivil* Civil, class UAnimInstance* Instance);
	void JouerLocomotion(AHotPointCivil* Civil, class UAnimInstance* Instance, FName NomGroupe);
	void Jouer(class UAnimInstance* Instance, const FHotPointGestePnj& Geste, UAnimSequenceBase* Anim, float Cadence, float Debut, float Fondu);
	void Arreter(class UAnimInstance* Instance, float Fondu);
	/** Plus rien n'est à nous sur le créneau (la blessure a pris la main, ou le civil n'est pas vu) */
	void Oublier();
	UAnimSequenceBase* Garder(const FString& Chemin);
	/** Sons et pistolet de la riposte, d'après le paquet (joués même hors de la vue) */
	void SonsEtObjets(AHotPointCivil* Civil);
	void JouerSon(const AHotPointCivil* Civil, const FString& Chemin) const;

	/** Les animations jouées par ce civil, gardées en mémoire tant qu'il vit */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimSequenceBase>> Gardees;

	TWeakObjectPtr<UAnimMontage> MontageJoue;
	TWeakObjectPtr<UAnimSequenceBase> AnimJouee;
	FName NomJoue;
	float CadenceJouee = 1.f;
	/** Le paquet déjà vu (pour savoir quand il change) */
	double DebutVu = -1.0;
	/** La suite du groupe en cours (temps constant) */
	FHotPointSuiteGestes Suite;
	// sons : le paquet déjà entendu, l'état d'avant, les coups déjà joués de la riposte
	double SonDebutVu = -1.0;
	uint8 EtatSonVu = 255;
	int32 CoupsJoues = 0;
	double EclairJusquaS = 0.0;
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Pistolet;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Eclair;
};
