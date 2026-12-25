// La brique « piège » et l'alerte du lieu exact (atelier B, chose 6 ; lot 04 n° 3 et 4 ; règles : TASKS/PRODUCTION-AAA/04_lieux-securites-butin.md
// R2, R3 ; socle H, L21).
//
//   - AHotPointPiege : un piège posé dans un lieu (contact de porte, caméra, détecteur, faisceaux, alarme silencieuse…), son type dans
//     Data/Dispositifs.csv (délai propre, durée de coupure, genre d'alerte). États : Actif → Alerte (son délai propre : 3 bips du
//     détecteur, 20 s d'une alarme silencieuse crochetée) → Declenche ; Coupe (coffret, peinture, brouilleur) pendant coupure_s.
//     Envoyé seulement aux joueurs à moins de `sommeil_m` (150 m) : la distance de pertinence du réseau (NetCullDistanceSquared).
//     Le décor (maillage, voyant) est à poser par le lot 04/08 sur un Blueprint enfant ; ici, la règle seule.
//   - UHotPointPieges : les délais (heure de partie), et l'ALERTE DU LIEU EXACT : une par lieu et par visite ; tout de suite, au lieu
//     exact, à tous les paliers (signalement PIEGE_LIEU ou ALARME_SILENCIEUSE de la piste, sans délai du central) ; bandeau
//     « La police sait : {lieu} » aux policiers ET au voleur, au même instant ; sauf l'alarme silencieuse (et les pièges muets) :
//     rien chez le voleur, seul le voyant du piège passe au rouge (bVoyantRouge, répliqué : il peut le voir s'il regarde).
// Le client n'envoie que des intentions par les systèmes de jeu (touche E du lot 05) ; il ne peut ni déclencher, ni couper, ni dire
// qu'il n'a rien touché : toutes les fonctions « Serveur… » sont refusées hors de l'autorité. Une force de l'ordre ne déclenche rien (N1).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointPiege.generated.h"

class APlayerState;

UENUM()
enum class EHotPointEtatPiege : uint8
{
	Actif,
	/** Déclenché, son délai propre court (bips, compte à rebours) : on peut encore le couper ou l'éviter */
	Alerte,
	/** L'alerte est partie */
	Declenche,
	/** Coupé (coffret, peinture, brouilleur) jusqu'à FinEtatA */
	Coupe
};

/** Une alerte de lieu, telle que la police la reçoit */
USTRUCT()
struct FHotPointAlerteLieu
{
	GENERATED_BODY()

	UPROPERTY()
	FName Lieu;
	/** Le nom du lieu à l'écran (« Bijouterie du Centre ») */
	UPROPERTY()
	FString NomLieu;
	UPROPERTY()
	FName Dispositif;
	UPROPERTY()
	FVector Position = FVector::ZeroVector;
	UPROPERTY()
	TObjectPtr<APlayerState> Voleur;
	/** Muette (alarme silencieuse, faisceaux) : rien chez le voleur */
	UPROPERTY()
	bool bMuette = false;
	/** Ce qui a été vu (tenue notée par une caméra) */
	UPROPERTY()
	FString Description;
	UPROPERTY()
	float HeureS = 0.f;
};

UCLASS()
class AHotPointPiege : public AActor
{
	GENERATED_BODY()

public:
	AHotPointPiege();

	/** Le type (ligne de Data/Dispositifs.csv) ; envoyé aux clients (dessin, étiquette) */
	UPROPERTY(EditAnywhere, Replicated, Category = "Piège")
	FName Dispositif;

	/** Le lieu (code de Data/Lieux.csv : BIJOUTERIE_1…) : une alerte par lieu et par visite */
	UPROPERTY(EditAnywhere, Replicated, Category = "Piège")
	FName Lieu;

	/** Le nom du lieu à l'écran ; vide : le code du lieu */
	UPROPERTY(EditAnywhere, Replicated, Category = "Piège")
	FString NomLieu;

	EHotPointEtatPiege GetEtat() const { return Etat; }
	float GetFinEtatA() const { return FinEtatA; }
	bool VoyantRouge() const { return bVoyantRouge; }

	// ---- Serveur ----

	/** Un voleur le déclenche (porte forcée, vitrine brisée, faisceau touché…) ; bForce : forcé plutôt que crocheté (alarme
	 *  silencieuse : alerte tout de suite) ; faux si refusé (pas un voleur, pas actif, client) */
	bool ServeurDeclencher(APlayerState* Voleur, bool bForce = false, const FString& Description = FString());
	/** Coupé (coffret, peinture, brouilleur) pendant DureeS (< 0 : coupure_s de la table) ; annule une alerte en cours */
	bool ServeurCouper(APlayerState* Auteur, float DureeS = -1.f);
	/** Le voleur a évité l'alerte pendant le délai (détecteur : il a ralenti) */
	bool ServeurAnnulerAlerte();
	/** Essais : actif de nouveau, sans attendre la fin de la coupure */
	void RetablirPourTest() { if (HasAuthority()) { Definir(EHotPointEtatPiege::Actif, 0.f); } }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;

private:
	friend class UHotPointPieges;

	void Definir(EHotPointEtatPiege NouvelEtat, float Fin);

	UPROPERTY(Replicated)
	EHotPointEtatPiege Etat = EHotPointEtatPiege::Actif;

	UPROPERTY(Replicated)
	float FinEtatA = 0.f;

	UPROPERTY(Replicated)
	bool bVoyantRouge = false;

	TWeakObjectPtr<APlayerState> Declencheur;
	FString DescriptionEnCours;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurAlerteLieu, const FHotPointAlerteLieu& /*Alerte*/);

UCLASS()
class UHotPointPieges : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointPieges* Get(const UObject* Contexte);

	/** L'alerte du lieu exact (les pièges l'appellent ; les alarmes existantes des lieux peuvent l'appeler aussi) ; faux si ce lieu a
	 *  déjà donné l'alerte pendant cette visite */
	bool ServeurAlerterLieu(const FHotPointAlerteLieu& Alerte);

	/** Ce lieu a-t-il déjà donné l'alerte pendant la visite en cours ? */
	bool AlerteDonnee(FName Lieu) const;

	/** Serveur : une alerte de lieu est partie (carte et fil radio de la police : lots 03 et 07 ; chaleur ALARME_N2 : lot 03) */
	FHotPointSurAlerteLieu OnAlerteLieu;

	void Inscrire(AHotPointPiege* Piege);
	void Retirer(AHotPointPiege* Piege);
	int32 NbPieges() const { return Pieges.Num(); }

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End

private:
	friend class AHotPointPiege;
	void SurAvance(float Avant, float Apres);
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);
	void Alerter(AHotPointPiege& Piege, float Heure);

	TArray<TWeakObjectPtr<AHotPointPiege>> Pieges;
	TMap<FName, float> DerniereAlerte;
	FDelegateHandle HAvance, HMoment;
};

namespace HotPointPiegesDonnees
{
	struct FDispositif
	{
		FName Nom;
		int32 NiveauMin = 1;
		float VueM = 6.f;
		float CouperS = 0.f;
		float CoupureS = 0.f;
		/** SONORE, CAMERA, MUETTE, AUCUNE, TRACEUR */
		FName Alerte;
		float DelaiS = 0.f;
		float RevientS = 0.f;
	};
	const FDispositif* Dispositif(FName Nom);
	float Reglage(const TCHAR* Nom, float ParDefaut);
	void Recharger();
	bool Verifier(TArray<FString>& Erreurs);
}
