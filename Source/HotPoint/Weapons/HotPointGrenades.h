// Les grenades, décidées par le serveur (S8 armes-tir, 13/11 ; fiche TASKS/T05c-armes-tir.md, partage avec S16 tranché par le chef :
// S8 le système du serveur, S16 le geste de lancer sur le pion du pack).
//
// Règles (Data/Grenades.csv, une ligne par sorte ; GAME_DESIGN §6 et §12) :
//   - FUMEE : le fumigène du voleur (1 au plus) : un nuage qui coupe la vue (policiers IA compris) pour décrocher (Payday 2, CS2) ;
//   - CHOC  : la grenade du SWAT IA : étourdit (plus de tir, de rechargement ni de changement d'arme ; marche ralentie) (Ready or Not) ;
//   - FRAG  : la grenade des militaires IA (44:00) ; aucune grenade qui tue pour les joueurs (règle de S16 : elle casserait poursuites et
//             arrestations, comme le lance-roquettes écarté par S8).
// Le serveur seul fait tout : il vérifie le lanceur (sorte permise, stock, cadence, œil à portée, pas à terre ni étourdi), crée la
// grenade (acteur répliqué, rebonds), la fait partir à la fin de la mèche, applique dégâts (UHotPointSante, mur entre les deux = rien),
// étourdissement ou nuage. Les clients voient la grenade, l'effet et le son. Aucune donnée du client n'est crue sauf sa visée.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Actor.h"
#include "HotPointGrenades.generated.h"

class FHotPointTableCsv;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;
class UNiagaraComponent;

/** Une sorte de grenade (Data/Grenades.csv) */
USTRUCT(BlueprintType)
struct FHotPointLigneGrenade : public FTableRowBase
{
	GENERATED_BODY()

	/** FRAG (dégâts), FUMEE (nuage qui coupe la vue), CHOC (étourdit) */
	UPROPERTY(EditAnywhere, Category = "Grenade")
	FName mode;

	/** 1 : un joueur peut en porter ; 0 : seulement l'IA (SWAT, militaires) */
	UPROPERTY(EditAnywhere, Category = "Grenade")
	int32 joueurs = 0;

	/** Combien un personnage en porte au plus */
	UPROPERTY(EditAnywhere, Category = "Grenade")
	int32 porteur_max = 1;

	/** Mèche [s] après le lancer ; vitesse du lancer [cm/s] ; vitesse gardée à chaque rebond [%] */
	UPROPERTY(EditAnywhere, Category = "Grenade")
	float meche_s = 2.f;

	UPROPERTY(EditAnywhere, Category = "Grenade")
	float vitesse_cms = 1400.f;

	UPROPERTY(EditAnywhere, Category = "Grenade")
	float rebond_pct = 30.f;

	/** Rayon de l'effet [cm] (dégâts, étourdissement ou nuage) */
	UPROPERTY(EditAnywhere, Category = "Grenade")
	float rayon_cm = 500.f;

	/** Dégâts au centre, et au bord en % du centre (FRAG) */
	UPROPERTY(EditAnywhere, Category = "Grenade")
	float degats_max = 0.f;

	UPROPERTY(EditAnywhere, Category = "Grenade")
	float degats_bord_pct = 20.f;

	/** Durée du nuage [s] (FUMEE) */
	UPROPERTY(EditAnywhere, Category = "Grenade")
	float duree_s = 0.f;

	/** Étourdissement au centre [s] (CHOC ; la moitié au bord) et marche pendant ce temps [% de la normale] */
	UPROPERTY(EditAnywhere, Category = "Grenade")
	float etourdi_s = 0.f;

	UPROPERTY(EditAnywhere, Category = "Grenade")
	float lenteur_pct = 100.f;

	/** Temps entre deux lancers d'un même personnage [s] */
	UPROPERTY(EditAnywhere, Category = "Grenade")
	float cadence_s = 1.f;

	/** Ce qu'on voit et entend (chemins d'assets ; « | » = au hasard) */
	UPROPERTY(EditAnywhere, Category = "Affichage")
	FString maillage;

	UPROPERTY(EditAnywhere, Category = "Affichage")
	FString effet;

	UPROPERTY(EditAnywhere, Category = "Affichage")
	FString son;

	UPROPERTY(EditAnywhere, Category = "Affichage")
	FString effet_fumee;
};

namespace HotPointGrenadesDonnees
{
	FHotPointTableCsv& Table();
	UScriptStruct* Structure();
	bool Trouver(FName Sorte, FHotPointLigneGrenade& LigneOut);
}

/** Le stock d'une sorte de grenade (répliqué au porteur) */
USTRUCT()
struct FHotPointStockGrenade
{
	GENERATED_BODY()

	UPROPERTY()
	FName Sorte;

	UPROPERTY()
	uint8 Nombre = 0;
};

/** Les grenades d'un personnage : stock, lancer, étourdissement (posé par UHotPointArmes, serveur) */
UCLASS(ClassGroup = (HotPoint))
class HOTPOINT_API UHotPointGrenades : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointGrenades();

	static UHotPointGrenades* De(const AActor* Acteur);

	/** Serveur : donne des grenades (salon, armoire du SWAT, essais) ; borné à porteur_max et aux sortes permises au joueur. Renvoie le stock */
	int32 ServeurDonner(FName Sorte, int32 Nombre);
	int32 GetStock(FName Sorte) const;

	/** Serveur : lance une grenade depuis `Oeil` (borné près des yeux du serveur) vers `Direction`. Renvoie la grenade, ou nul si refusé */
	class AHotPointGrenade* ServeurLancer(FName Sorte, const FVector& Oeil, const FVector& Direction);

	/** Joueur : demande au serveur de lancer cette sorte, d'où il regarde (le geste de S16 appelle ceci) */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Grenades")
	void Lancer(FName Sorte);

	/** Serveur : étourdi pendant `DureeS`, marche à `LenteurPct` % (CHOC) */
	void ServeurEtourdir(float DureeS, float LenteurPct);
	bool EstEtourdi() const;
	static bool EstEtourdi(const AActor* Acteur);
	/** La marche pendant l'étourdissement (1 sinon) */
	float GetFacteurVitesse() const;

	/** Un nuage de fumée coupe-t-il la vue entre A et B ? (policiers IA, essais) */
	static bool FumeeEntre(const UWorld* Monde, const FVector& A, const FVector& B);

	int32 GetNbLancers() const { return NbLancers; }
	int32 GetNbRefus() const { return NbRefus; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UFUNCTION(Server, Reliable)
	void ServeurDemandeLancer(FName Sorte, FVector_NetQuantize Oeil, FVector_NetQuantizeNormal Direction);

	UPROPERTY(Replicated)
	TArray<FHotPointStockGrenade> Stock;

	/** Fin de l'étourdissement (temps du serveur) */
	UPROPERTY(Replicated)
	double EtourdiFinS = -1.0;

	UPROPERTY(Replicated)
	float LenteurEtourdi = 1.f;

private:
	void FinEtourdissement();
	FTimerHandle DelaiEtourdi;
	double DernierLancerS = -1.0e9;
	int32 NbLancers = 0;
	int32 NbRefus = 0;
};

/** Une grenade lancée (créée et décidée par le serveur ; vue de tous) */
UCLASS()
class HOTPOINT_API AHotPointGrenade : public AActor
{
	GENERATED_BODY()

public:
	AHotPointGrenade();

	/** Serveur, juste après la création : sorte, lanceur, vitesse de départ */
	void Preparer(FName InSorte, AActor* InLanceur, const FVector& Vitesse);

	FName GetSorte() const { return Sorte; }
	bool AExplose() const { return bExplose; }
	/** Essais : la pose là, immobile (la mèche continue) : un rebond au hasard ne décide pas du résultat d'un essai */
	void PoserPourEssai(const FVector& Lieu);

	/** Les personnages touchés au départ (essais) : dégâts reçus ou étourdis */
	int32 GetNbTouches() const { return NbTouches; }

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> Sphere;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Modele;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProjectileMovementComponent> Mouvement;

	UPROPERTY(ReplicatedUsing = OnRep_Sorte)
	FName Sorte;

	UFUNCTION()
	void OnRep_Sorte();

	/** L'éclatement vu et entendu de tous */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastExplosion(FVector_NetQuantize Lieu);

private:
	void AppliquerApparence();
	/** Serveur, fin de la mèche */
	void Exploser();
	/** La ligne entre le centre et un personnage est-elle libre (aucun mur) ? */
	bool VoitPersonnage(const FVector& Centre, const AActor* Cible) const;

	TWeakObjectPtr<AActor> Lanceur;
	/** Le dernier obstacle vu par VoitPersonnage (journal) */
	mutable FString DernierObstacle;
	FTimerHandle DelaiMeche;
	bool bExplose = false;
	int32 NbTouches = 0;
};

/** Un nuage de fumée (créé par le serveur à l'éclatement d'un fumigène ; il grossit, dure, puis se dissipe) */
UCLASS()
class HOTPOINT_API AHotPointFumee : public AActor
{
	GENERATED_BODY()

public:
	AHotPointFumee();

	void Preparer(FName InSorte);
	/** Le rayon qui coupe la vue maintenant [cm] (0 avant de naître et après la fin) */
	float RayonActuel() const;

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UPROPERTY(Replicated)
	FName Sorte;

	/** Naissance (temps du serveur) */
	UPROPERTY(Replicated)
	double NeeS = 0.0;

private:
	UPROPERTY()
	TObjectPtr<UNiagaraComponent> Effet;

	float Rayon = 450.f;
	float Duree = 18.f;
};
