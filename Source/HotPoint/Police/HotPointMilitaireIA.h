// Un militaire IA (S10, fiche TASKS/T07s-swat-militaires.md, éléments M1 à M4 ; GAME_DESIGN §1) : le contrôleur d'un personnage du jeu,
// créé par l'état-major (UHotPointForces) à 44:00. Il ne tire pas et ne peut pas être vaincu (aucun dégât ne compte) ; il marche sur
// le joueur libre le plus proche (voleur ou policier humain), à 75 % du sprint d'un joueur : on lui échappe en courant tant qu'on a
// de l'endurance, en voiture, par les ruelles et les toits (il ne grimpe pas). À moins de 3 m pendant 2 s sans interruption, le
// joueur est arrêté : hors de la partie (UHotPointForces::ServeurArreterParMilitaires).
//
// Le serveur décide : un contrôleur IA n'existe que sur le serveur ; les clients ne reçoivent que le personnage et son allure.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Police/HotPointForcesDonnees.h"
#include "HotPointMilitaireIA.generated.h"

class APawn;
class UHotPointForces;

UCLASS()
class AHotPointMilitaireIA : public AAIController
{
	GENERATED_BODY()

public:
	AHotPointMilitaireIA();

	/** Sa ligne (MILITAIRE de PoliceForces.csv) : marche, distance et durée de l'arrestation */
	void DefinirLigne(const FHotPointLigneForce& NouvelleLigne);
	const FHotPointLigneForce& GetLigne() const { return Ligne; }

	/** Le joueur qu'il poursuit (nul : personne de libre) */
	APawn* GetCible() const { return Cible.Get(); }

	/** Impose une cible (état-major à l'apparition, essais) */
	void DefinirCible(APawn* NouvelleCible);

	/** Depuis combien de temps sa cible est à moins de la distance d'arrestation [s] */
	float GetContactS() const { return ContactS; }

	/** Arrestations faites (essais) */
	int32 GetNbArrestations() const { return NbArrestations; }

	/** Retire ce militaire (le personnage et le contrôleur disparaissent) */
	void Retirer();

	//~ Begin AController interface
	virtual void OnPossess(APawn* Pion) override;
	//~ End AController interface

	//~ Begin AActor interface
	virtual void Tick(float DeltaTime) override;
	//~ End AActor interface

private:
	void Avancer(float DeltaS);
	void AppliquerMarche();
	/** Le joueur libre le plus proche (à vol d'oiseau) */
	APawn* ChoisirCible() const;
	/** Où il faut aller pour atteindre ce joueur : sa voiture s'il est dedans, sinon lui */
	static const AActor* CorpsDe(const APawn* Joueur);
	UHotPointForces* EtatMajor() const;

	FHotPointLigneForce Ligne;
	bool bLigne = false;
	bool bMarcheAppliquee = false;
	TWeakObjectPtr<APawn> Cible;
	float ContactS = 0.f;
	float ProchainChoixS = 0.f;
	float ProchainCheminS = 0.f;
	/** Le chemin a échoué (pas de maillage de navigation) : il marche droit sur la cible */
	bool bToutDroit = false;
	int32 NbArrestations = 0;
};
