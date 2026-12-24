// 02.5 (30/11) : un voleur prend le gilet de service d'un policier à terre en maintenant E (GAME_DESIGN §6 « Armure » ; fiche
// TASKS/PRODUCTION-AAA/02_combat-arrestation.md, section 02.5). Chiffres : Data/PriseGilet.csv.
//
// Le client DEMANDE seulement : « je commence sur ce corps » (E pressée), « j'arrête » (E relâchée). Le serveur vérifie la règle
// (Verifier : une règle pure, essayée seule) à la demande puis à chaque image, compte lui-même la durée, coupe la prise si la touche est
// relâchée, si la règle ne tient plus ou si le voleur est touché ; au bout : le policier perd son gilet, le voleur porte le gilet de
// police récupéré (+50, objet illégal : UHotPointArmure le signale). Le policier en retrouve un neuf à sa réapparition.
// Chez le joueur local : la cible visée, l'invite « E (maintenir) — Prendre le gilet de police » et la barre (début décidé par le serveur).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/HotPointTypes.h"
#include "HotPointPriseGilet.generated.h"

/** La ligne PRISE de Data/PriseGilet.csv */
struct FHotPointLignePriseGilet
{
	float DureeS = 4.f;
	float PorteeCm = 200.f;
	float MargeReseauCm = 100.f;
	float ConeDeg = 40.f;
	float ArmureSuffisante = 50.f;
	FName GiletPris = TEXT("GILET_SERVICE");
	FName GiletDonne = TEXT("GILET_POLICE_RECUP");
};

/** Ce que le serveur sait des deux joueurs au moment de juger (règle pure, pour les essais) */
struct FHotPointCasPriseGilet
{
	EHotPointEquipe CampDemandeur = EHotPointEquipe::Aucune;
	bool bDemandeurATerre = false;
	bool bDemandeurEnVoiture = false;
	float ArmureDemandeur = 0.f;
	bool bCible = false;
	EHotPointEquipe CampCible = EHotPointEquipe::Aucune;
	bool bCibleATerre = false;
	bool bCibleMorte = false;
	FName GiletCible;
	float DistanceCm = 0.f;
	/** T49 : il n'a pas encore de clé de menottes, et de la place pour elle : déjà protégé, il ne prend qu'elle */
	bool bCleUtile = false;
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointPriseGilet : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointPriseGilet();

	static UHotPointPriseGilet* De(const AActor* Acteur);
	static const FHotPointLignePriseGilet& Ligne();

	/** La règle : vide si la prise est permise, sinon la raison du refus. `MargeCm` : tolérance de réseau (serveur) */
	static FString Verifier(const FHotPointCasPriseGilet& Cas, const FHotPointLignePriseGilet& L, float MargeCm);

	/** Le cas lu sur les deux personnages (toute machine) */
	static FHotPointCasPriseGilet LireCas(const AActor* Demandeur, const AActor* Cible);

	// ---- L'état (répliqué) ----

	/** Le corps dont la prise est en cours (nul : aucune) */
	AActor* GetCibleEnCours() const { return CibleEnCours; }
	/** Avancement de la prise en cours, 0 à 1 ; -1 sans prise */
	float GetAvancement() const;

	// ---- Joueur local ----

	/** Un corps est visé (la touche E sert alors à la prise, pas à la voiture) */
	bool AUneCible() const { return CibleVisee.IsValid(); }
	FString Invite;
	float InviteAvancee = -1.f;

	UFUNCTION(Server, Reliable)
	void ServeurCommencer(AActor* Cible);

	UFUNCTION(Server, Reliable)
	void ServeurArreter();

	// ---- Serveur ----

	/** Commence une prise (faux, raison au journal, si refusée) */
	bool ServeurDemarrer(AActor* Cible, FString* Raison = nullptr);
	/** Arrête la prise en cours sans rien donner */
	void ServeurCouper(const TCHAR* Raison);
	/** Le temps passe (appelé par TickComponent chez le serveur ; directement par les essais) */
	void ServeurAvancer(float Dt);

	/** Essai du tricheur (HotPoint.Gilet.Triche) : la demande à envoyer telle quelle, sans vérification locale */
	TWeakObjectPtr<AActor> CibleTriche;

	int32 GetNbReussies() const { return NbReussies; }
	int32 GetNbRefus() const { return NbRefus; }
	int32 GetNbCoupees() const { return NbCoupees; }

	// ---- Sondes des essais réseau (Python) ----

	/** Le gilet porté par ce personnage (vide : aucun) */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Essais")
	static FString NomGiletDe(const AActor* Acteur);

	/** L'invite de la prise affichée chez ce joueur local (vide : aucune) */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Essais")
	static FString InviteDe(const AActor* Acteur);

	/** Le camp de ce personnage : 0 aucun, 1 police, 2 bandit (EHotPointEquipe) */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Essais")
	static int32 CampDe(const AActor* Acteur);

	//~ Begin UActorComponent interface
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UActorComponent interface

private:
	void TickLocal(float DeltaTime);
	double HeureServeur() const;

	UPROPERTY(Replicated)
	TObjectPtr<AActor> CibleEnCours;

	/** Début de la prise en heure du serveur (pour la barre) */
	UPROPERTY(Replicated)
	double DebutS = 0.0;

	/** Serveur : temps compté, et santé + armure du voleur au début (un coup coupe la prise) */
	float Ecoule = 0.f;
	float ProtectionDebut = 0.f;
	int32 NbReussies = 0;
	int32 NbRefus = 0;
	int32 NbCoupees = 0;

	/** Joueur local : le corps visé, et « E envoyée, attendre qu'elle soit relâchée » */
	TWeakObjectPtr<AActor> CibleVisee;
	float ProchaineRecherche = 0.f;
	bool bDemandeEnvoyee = false;
};
