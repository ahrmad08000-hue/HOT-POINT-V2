// Un lieu gris (supérette, maison, armurerie, planque, point d'extraction…) posé par le serveur (T06a, E1, E5, E6, E9, E10, E12, E13).
// Toujours envoyé à tous les joueurs (bAlwaysRelevant, Actor.h l.333) et endormi entre deux changements ; chaque machine
// construit ses murs d'après les tables (aucune géométrie envoyée). Le lieu tient l'alarme, la visite, la recharge, les crimes,
// la vue de la police et les planques ; ses points de fouille (AHotPointObjectif) le préviennent.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "Core/HotPointTypes.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "HotPointLieu.generated.h"

class AHotPointObjectif;
class APlayerState;
class UStaticMesh;
class UStaticMeshComponent;
struct FHotPointLignePolice;

UCLASS(NotBlueprintable)
class AHotPointLieu : public AActor
{
	GENERATED_BODY()

public:
	AHotPointLieu();

	/** Serveur : pose le lieu d'après sa ligne, construit ses murs et pose ses points de fouille aux repères */
	void Initialiser(const HotPointLieuxGeometrie::FHotPointLieuPose& InPose);

	FName GetNomLieu() const { return NomLieu; }
	bool EstPoseConnue() const { return bPoseConnue; }
	const HotPointLieuxGeometrie::FHotPointLieuPose& GetPose() const { return Pose; }
	/** Serveur seulement (les clients trouvent les points par leur lieu répliqué) */
	const TArray<TObjectPtr<AHotPointObjectif>>& GetObjectifs() const { return Objectifs; }
	int32 GetNombreMurs() const { return Murs.Num(); }

	/** L'alarme sonne (ou, muette, court sans son ni lampe) ; temps du serveur de son début */
	bool AlarmeSonne() const { return GetAlarmeDepuisS() >= 0.0; }
	bool EstAlarmeMuette() const { return bAlarmeMuette; }
	double GetAlarmeDepuisS() const { return HasAuthority() ? AlarmeDepuisS : SonnerieDepuisS; }
	/** Le lieu a-t-il une alarme qui sonne quand on force (colonne alarme de Lieux.csv) */
	bool ASonAlarme() const { return Pose.Ligne.alarme != 0; }

	bool EstEnVisite() const { return RechargeFinS >= 0.0; }
	double GetRechargeFinS() const { return RechargeFinS; }
	bool EstVisiteOuverte() const { return bVisiteOuverte; }

	/** Durée d'une fouille dans ce lieu : forcer (Maj + E) ou crocheter (E), valeurs effectives de la ligne et du type */
	float DureeFouille(bool bForce) const;

	/** Un point est-il disponible maintenant (colonne disponible_si, heures d'ouverture ; E14) */
	bool ObjectifDisponible(const AHotPointObjectif* Objectif) const;

	/** Le lieu est-il « ouvert » au sens de disponible_si : dans les heures, et pas pendant une visite commencée fermé (E14) */
	bool EstOuvertFouille() const;

	// Serveur : appelés par les points de fouille
	void SurDebutFouille(AHotPointObjectif* Objectif, APawn* Bandit, bool bForce);
	void SurFinFouille(AHotPointObjectif* Objectif, APawn* Bandit, bool bForce);
	void SurFouilleCoupee(AHotPointObjectif* Objectif, APawn* Bandit, bool bForce);

	/** Essais : d'autres réglages que Fouille.csv (alarme courte) */
	void SetReglagesPourTest(const FHotPointLigneFouille& InReglages);

	/** Serveur : un contrôle tout de suite (essais) */
	void ControlerMaintenantPourTest() { ControlerLieu(); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_NomLieu();

	/** Chaque machine : retrouve sa pose dans les tables (si elle ne l'a pas) et construit sol et murs */
	void LireReglagesLieu();
	void PreparerLieu();
	void ConstruireMursLieu();
	void AjouterBlocLieu(const FVector& CentreLocalCm, const FVector& TailleCm);
	void PoserObjectifsLieu();

	double TempsServeurLieu() const;
	void ChangerLieu();
	friend class AHotPointSuperette;
	void DemarrerAlarmeLieu(bool bMuette);
	void FinirAlarmeLieu();
	void OuvrirVisiteLieu();
	void FinirVisiteLieu();
	void DiffuserCrimeLieu(EHotPointTypeCrime Type, APawn* Auteur, FName Acte, float ValeurButin);
	void SurCrimeDuMonde(const FHotPointCrime& Crime);
	void SurActeurDetruitLieu(AActor* Acteur);
	void DonnerCambriolageLieu(APawn* Bandit);
	void MesurerFouilleLieu(const AHotPointObjectif* Objectif, APawn* Bandit, bool bForce, bool bTerminee, int32 Pieces, int32 NombreObjets);

	/** Serveur, toutes les test_positions_s : vue de la police (E6), planques (E12) */
	void ControlerLieu();
	void ControlerVuePolice(float DeltaS);
	void ControlerPlanque();
	bool PoliceVoitLieu(const APawn* Policier, const APawn* Bandit, const FHotPointLignePolice& LignePolice, float& DistanceCmOut) const;
	bool EstPlanque() const;

	UPROPERTY(ReplicatedUsing = OnRep_NomLieu)
	FName NomLieu;

	/** Début de l'alarme, muette ou non (temps du serveur), −1 sinon ; serveur seulement */
	double AlarmeDepuisS = -1.0;
	/** La même, envoyée à tous, seulement si elle sonne : la machine d'un voleur ne sait rien d'une alarme muette */
	UPROPERTY(Replicated)
	double SonnerieDepuisS = -1.0;

	/** Alarme muette (bouton de l'employé, alarme silencieuse) : ni son ni lampe ; serveur seulement */
	bool bAlarmeMuette = false;

	/** Fin de la recharge de la visite en cours (temps du serveur), −1 hors visite */
	UPROPERTY(Replicated)
	double RechargeFinS = -1.0;

	/** L'état de la visite : le lieu était-il ouvert à son début (E14, colonne quand de Butin.csv) */
	UPROPERTY(Replicated)
	bool bVisiteOuverte = true;

	UPROPERTY(VisibleAnywhere, Category = "Fouille")
	TObjectPtr<USceneComponent> Racine;

	UPROPERTY()
	TArray<TObjectPtr<AHotPointObjectif>> Objectifs;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Murs;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Cube;

	HotPointLieuxGeometrie::FHotPointLieuPose Pose;
	bool bPoseConnue = false;
	FHotPointLigneFouille Reglages;
	bool bReglagesPourTest = false;
	/** disponible_si lu : type d'objectif → OUVERT, FERME ou TOUJOURS */
	TMap<FName, FName> DisponibleSi;

	// Serveur : ce que chaque bandit a reçu dans la visite (chaleur une fois par visite, E3, E4)
	TSet<TWeakObjectPtr<APawn>> RecuCambriolage;
	TSet<TWeakObjectPtr<APawn>> RecuDiscret;
	TSet<TWeakObjectPtr<APawn>> VusPendantFouille;
	bool bAlarmeDeLaVisite = false;
	bool bMuetteDeLaVisite = false;
	bool bDiffusionEnCours = false;

	// Serveur : jauge de vue de chaque couple (policier, bandit) (E6) et joueurs dans la planque (E12)
	TMap<TPair<TWeakObjectPtr<APawn>, TWeakObjectPtr<APawn>>, float> JaugesVue;
	TSet<TWeakObjectPtr<APlayerState>> DansPlanque;

	FRandomStream Hasard;
	FTimerHandle MinuterieControle;
	FTimerHandle MinuterieAlarme;
	FTimerHandle MinuterieRecharge;
	FDelegateHandle AbonnementCrime;
	FDelegateHandle AbonnementDestruction;
	double DernierControleS = -1.0;
};
