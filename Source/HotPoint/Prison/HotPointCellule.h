// T133 (02/01/2027, GDD maître §5 et §8) : la cellule du commissariat. Menotté et pas libéré à temps, le voleur n'est plus
// éliminé : il part en cellule (cellule_s, Data/Arrestation.csv). Un complice maintient E sur la grille (forcer_cellule_s) : elle
// s'ouvre et tous les détenus sortent sur place ; sinon chacun sort à la fin de sa peine, à une planque, fiché (reconnu de plus
// loin). Le serveur décide ; la porte est répliquée. Les grilles sont modélisées avec bob (Tools/bob/modeles/cellule_*.pipe), les
// collisions sont des boîtes posées ici (les maillages n'en ont pas). Posée par UHotPointCommissariat (rôle CELLULE des points).
// Évasion (lot 2, sans bruit) : E — attendre le clic — E (le Geste net, mêmes fenêtres), cinq goupilles, sans se faire voir de la
// ronde (Data/Mecaniques/Crochet.csv). Seul le crocheteur sort, la porte reste fermée ; la police l'apprend à la ronde suivante.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/HotPointInteractif.h"
#include "HotPointCellule.generated.h"

class ACharacter;
class APlayerState;
class UBoxComponent;
class UStaticMeshComponent;
enum class EHotPointMomentPartie : uint8;

UCLASS()
class AHotPointCellule : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointCellule();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---- E sur la grille (le voleur libre) ----

	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Acteur) const override;
	virtual void Interagir(APawn* Acteur) override;
	virtual void DebutMaintien(APawn* Acteur) override;

	// ---- Serveur ----

	/** Ce voleur arrive en cellule ; faux si ce n'est pas possible (pas de composant d'arrestation, client) */
	bool ServeurEnfermer(APawn* Bandit);

	/** La grille est forcée : tous les détenus sortent sur place, la porte reste ouverte un moment */
	void ServeurEvasion(APawn* Liberateur);

	/** Le détenu appuie pour crocheter, à l'heure serveur `HeureS` vue chez lui */
	void ServeurCrocheter(APawn* Detenu, double HeureS);

	/** La ronde à cette heure : 0 personne, 1 des pas approchent, 2 le gardien est devant la grille */
	static int32 Ronde(double HeureS);
	static float ReglageCrochet(const TCHAR* Nom, float Defaut);

	/** Personne dedans (début ou fin de manche) */
	void ServeurVider();

#if WITH_DEV_AUTOMATION_TESTS
	/** Essais : les peines et la porte vieillissent de `Secondes`, puis la cellule fait un pas */
	void EssaiAvancer(double Secondes);
#endif

	int32 GetNbDetenus() const { return NbDetenus; }
	bool EstPorteOuverte() const { return bPorteOuverte; }

	/** La porte, devant la grille [monde] : là où un complice la force */
	FVector LieuPorte() const;

	/** Demi-côté de la cage [cm] : les détenus restent à l'intérieur */
	static constexpr float DemiCoteCm = 135.f;

private:
	UFUNCTION()
	void OnRep_Porte();

	/** Une fois par demi-seconde (serveur) : peines finies, détenus revenus après une déconnexion, porte refermée */
	void SurAvance();
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);

	bool Placer(ACharacter* Perso) const;
	/** Il sort : à la fin de sa peine (vers une planque) ou par la grille forcée (sur place) */
	void Sortir(APawn* Pion, APlayerState* Joueur, bool bEvasion);
	void DefinirPorte(bool bOuverte);
	double HeureServeur() const;
	float DureePorte() const;

	struct FDetenu
	{
		TWeakObjectPtr<APlayerState> Joueur;
		FString Identite;
		TWeakObjectPtr<APawn> Pion;
		double FinS = 0.0;
	};
	TArray<FDetenu> Detenus;

	UPROPERTY(VisibleAnywhere, Category = "HotPoint")
	TObjectPtr<USceneComponent> Racine;

	/** Les gonds de la porte : ils tournent quand elle s'ouvre */
	UPROPERTY(VisibleAnywhere, Category = "HotPoint")
	TObjectPtr<USceneComponent> Gonds;

	UPROPERTY(VisibleAnywhere, Category = "HotPoint")
	TObjectPtr<UStaticMeshComponent> Porte;

	UPROPERTY(VisibleAnywhere, Category = "HotPoint")
	TObjectPtr<UBoxComponent> BoitePorte;

	/** Les quatre faces : le fond, les deux côtés et la façade (avec l'ouverture) */
	UPROPERTY(VisibleAnywhere, Category = "HotPoint")
	TArray<TObjectPtr<UStaticMeshComponent>> Parois;

	UPROPERTY(ReplicatedUsing = OnRep_Porte)
	bool bPorteOuverte = false;

	UPROPERTY(Replicated)
	uint8 NbDetenus = 0;

	FTimerHandle Minuteur;
	FDelegateHandle HMoment;
	double FermetureS = 0.0;
	/** Heure où la ronde trouvera la place vide après un crochetage (0 : rien) */
	double DecouverteS = 0.0;
};
