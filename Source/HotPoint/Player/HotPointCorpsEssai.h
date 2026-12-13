// BANC D'ESSAI DU CORPS (TJ1, 15/11, demande du chef après la note du créateur : « les sauts ne sont pas naturels »).
//
// But : savoir, par la mesure, si le saut « cible » (sommet à 1 m environ en 0,36 s, descente plus rapide que la montée, 0,66 s en l'air)
// s'atteint sur le personnage du pack sans toucher à ses graphes ni à ses animations. Trois réglages, passés en jeu par F6, lus dans
// Data/Corps.csv : « d'origine » (les valeurs du pack, relevées telles quelles), « entre-deux », « cible ».
//
// Rien du pack n'est modifié : le composant écrit les valeurs du déplacement standard d'Unreal (UCharacterMovementComponent) que le pack
// utilise, sur CHAQUE machine qui simule ce joueur (son client et le serveur), pour que la prédiction reste d'accord. La gravité plus
// forte à la descente est posée image par image (une classe fille du déplacement, la façon propre, demanderait de changer le parent du
// Blueprint du pack) : l'essai à deux clients dit si cela tient en réseau (corrections du serveur).
//
// Il MESURE aussi chaque saut, sur chaque machine qui voit ce joueur : hauteur, temps de montée, temps en l'air, distance.
// Aucun code de tir ni de visée n'est touché. C'est un outil d'essai : à retirer ou à garder selon la décision du créateur.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HotPointCorpsEssai.generated.h"

class UCharacterMovementComponent;

/** Une ligne de Data/Corps.csv ; une valeur négative veut dire « garder celle du pack » */
struct FHotPointReglageCorps
{
	FString Nom;
	float SautCmS = -1.f;
	float Gravite = -1.f;
	/** La gravité à la descente, en multiple de celle de la montée (1 : la même) */
	float GraviteDescente = 1.f;
	float ControleEnLAir = -1.f;
	float FreinageChuteCmS2 = -1.f;
	/** Le contrôle en l'air doublé à basse vitesse par le moteur (2 par défaut) ; 1 pour le couper */
	float BoostControle = -1.f;
};

/** La mesure d'un saut (règle pure, essais) : on lui donne la hauteur et la place à chaque image, il rend le sommet et les durées */
struct FHotPointMesureSaut
{
	bool bEnCours = false;
	double DebutS = 0.0;
	double SommetS = 0.0;
	float Z0 = 0.f;
	float ZMax = 0.f;
	FVector2D Depart = FVector2D::ZeroVector;
	float VitesseDepart = 0.f;

	void Commencer(double MaintenantS, const FVector& Place, float VitesseVerticale)
	{
		bEnCours = true;
		DebutS = SommetS = MaintenantS;
		Z0 = ZMax = static_cast<float>(Place.Z);
		Depart = FVector2D(Place.X, Place.Y);
		VitesseDepart = VitesseVerticale;
	}

	void Suivre(double MaintenantS, const FVector& Place)
	{
		if (bEnCours && Place.Z > ZMax)
		{
			ZMax = static_cast<float>(Place.Z);
			SommetS = MaintenantS;
		}
	}

	float HauteurCm() const { return ZMax - Z0; }
	float MonteeS() const { return static_cast<float>(SommetS - DebutS); }
	float EnLAirS(double MaintenantS) const { return static_cast<float>(MaintenantS - DebutS); }
	float DistanceCm(const FVector& Place) const { return static_cast<float>(FVector2D::Distance(Depart, FVector2D(Place.X, Place.Y))); }
};

/**
 * La cadence de lecture de l'animation de saut pour qu'elle suive un saut plus court (règle pure, essai HotPoint.TJ1.CadenceSaut).
 * L'animation de saut du pack est une horloge : elle est faite pour le saut d'origine (vitesse de départ `V0Origine`, gravité
 * `GOrigine`). Pour un autre réglage, son temps est multiplié par « durée attendue par l'animation / durée réelle » :
 *   en montée   : (V0Origine / GOrigine) / (V0 / G) ;
 *   en descente : racine(2 h d'origine / GOrigine) / racine(2 h / (G x MultipleDescente)), avec h = V0² / (2 G) : c'est la cadence
 *                 de montée multipliée par racine(MultipleDescente).
 * Avec le réglage d'origine les deux valent exactement 1. Les gravités sont des échelles (1 = la gravité du monde).
 */
struct FHotPointCadenceSaut
{
	static float Montee(float V0Origine, float GOrigine, float V0, float G)
	{
		if (V0Origine <= 0.f || GOrigine <= 0.f || V0 <= 0.f || G <= 0.f)
		{
			return 1.f;
		}
		return FMath::Clamp((V0Origine / GOrigine) / (V0 / G), 0.5f, 2.5f);
	}

	static float Descente(float V0Origine, float GOrigine, float V0, float G, float MultipleDescente)
	{
		if (V0Origine <= 0.f || GOrigine <= 0.f || V0 <= 0.f || G <= 0.f)
		{
			return 1.f;
		}
		const float Multiple = MultipleDescente > 0.f ? MultipleDescente : 1.f;
		return FMath::Clamp((V0Origine / GOrigine) / (V0 / G) * FMath::Sqrt(Multiple), 0.5f, 2.5f);
	}
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointCorpsEssai : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointCorpsEssai();

	static UHotPointCorpsEssai* De(const AActor* Acteur);

	/** Les réglages de Data/Corps.csv (lus une fois) ; le premier est toujours « d'origine » */
	static const TArray<FHotPointReglageCorps>& Reglages();

	int32 GetReglage() const { return Reglage; }
	/** Le nom du réglage en service, pour l'écran ; vide si le banc n'a qu'un réglage */
	FString NomDuReglage() const;

	/** Le joueur local demande un réglage (F6 passe au suivant) : appliqué chez lui tout de suite, demandé au serveur */
	void Choisir(int32 Numero);

	/** Demande un réglage pour l'image suivante (commande de développement, sondes) : voir le commentaire de la commande */
	void Demander(int32 Numero, const FString& Titre) { DemandeEnAttente = Numero; TitreDemande = Titre; }

	UFUNCTION(Server, Reliable)
	void ServeurChoisir(uint8 Numero);

	/** Écrit au journal les valeurs du déplacement de ce joueur, telles que cette machine les a (relevé) */
	void EcrireValeurs(const FString& Titre) const;

	//~ Begin UActorComponent interface
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UActorComponent interface

private:
	UFUNCTION()
	void OnRep_Reglage();

	/** À la fin de CHAQUE pas de déplacement de ce joueur (ACharacter::OnCharacterMovementUpdated) : pose la gravité du pas suivant,
	 *  celle de la montée ou celle de la descente. Le joueur et le serveur rejouent les mêmes pas : ils posent donc la même gravité au
	 *  même pas, ce qu'une écriture « à chaque image » ne garantit pas (mesuré : une correction de 2 à 3 cm par saut) */
	UFUNCTION()
	void SurPasDeDeplacement(float DeltaSeconds, FVector AnciennePlace, FVector AncienneVitesse);

	/** Pose les valeurs du réglage sur le déplacement de ce joueur (chaque machine) ; garde celles du pack la première fois */
	void Appliquer();

	UPROPERTY(ReplicatedUsing = OnRep_Reglage)
	uint8 Reglage = 0;

	/** Les valeurs du pack, relevées avant le premier changement */
	bool bOrigineRelevee = false;
	FHotPointReglageCorps Origine;
	/** La gravité du réglage en service (montée) et son multiple à la descente */
	float GraviteMontee = 1.f;
	float MultipleDescente = 1.f;

	/** Pose la cadence du graphe d'animation de tous les corps animés de ce joueur. N'écrit JAMAIS la cadence d'un geste (recharge, tir...) */
	void PoserCadence(ACharacter* Perso, float Voulue);
	/** Vrai si un geste (recharge, changement d'arme, tir...) est joué par-dessus le corps de ce joueur : la cadence reste alors à 1 */
	static bool GesteEnCours(const ACharacter* Perso);

	/** La cadence de l'animation en l'air pour le réglage en service (FHotPointCadenceSaut), et celle posée sur le corps en ce moment */
	float CadenceMontee = 1.f;
	float CadenceDescente = 1.f;
	float CadencePosee = 1.f;
	/** Pendant le saut en cours : le temps passé en l'air avec la cadence du saut, et le temps passé avec un geste joué par-dessus */
	float SautCadenceS = 0.f;
	float SautGesteS = 0.f;

	FHotPointMesureSaut Mesure;
	/** La dernière place et le dernier instant où ce joueur touchait le sol : le départ du saut (une image plus tôt que le décollage vu) */
	FVector PlaceAuSol = FVector::ZeroVector;
	double TempsAuSol = 0.0;
	bool bEnLAirVu = false;
	bool bF6Vue = false;
	bool bF7Vue = false;
	bool bPasSuivi = false;
	bool bDefautPose = false;
	int32 DemandeEnAttente = -1;
	FString TitreDemande;
};
