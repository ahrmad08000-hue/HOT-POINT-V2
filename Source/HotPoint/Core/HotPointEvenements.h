// Le canal d'événements du jeu (ARCHITECTURE.md §3, module Core).
// Les modules ne s'appellent pas entre eux : Player dit « monté », Crime dit « crime commis », Heat écoute et dit « chaleur changée »,
// Police écoute... Chaque événement a un délégué ; on s'y abonne avec AddUObject / AddLambda, on le diffuse avec Diffuser...
//
// Le serveur décide (ARCHITECTURE.md §2) : les événements ne sont diffusés QUE sur le serveur (ou en jeu solo). Sur un client, Diffuser...
// ne fait rien : l'état arrive par la réplication, pas par les événements.
// Les paramètres sont des AActor* et des valeurs simples : Core ne connaît aucun autre module. Les pointeurs ne sont valables que
// pendant l'appel de l'abonné ; s'il doit les garder, il prend un TWeakObjectPtr.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/HotPointTypes.h"
#include "HotPointEvenements.generated.h"

class AActor;

DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurCrime, const FHotPointCrime& /*Crime*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurObjetIllegal, AActor* /*Joueur*/, FName /*Objet*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointSurChaleur, AActor* /*Joueur*/, float /*Ancienne*/, float /*Nouvelle*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurStatutRecherche, AActor* /*Joueur*/, bool /*bRecherche*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurMisATerre, AActor* /*Victime*/, AActor* /*Auteur*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurReleve, AActor* /*Victime*/, AActor* /*Sauveur*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurMonte, AActor* /*Joueur*/, AActor* /*Voiture*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointSurDescendu, AActor* /*Joueur*/, AActor* /*Voiture*/, bool /*bSaut*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurVoitureVolee, AActor* /*Voiture*/, AActor* /*Voleur*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurVoitureSaisie, AActor* /*Voiture*/, AActor* /*Conducteur*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurArrestation, AActor* /*Policier*/, AActor* /*Bandit*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurLiberation, AActor* /*Joueur*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurTrahison, AActor* /*Traitre*/, AActor* /*Victime*/);
// T04 : ce que Heat a besoin de savoir (donné par Police, Crime et Loot) et ce qu'il donne à la police
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointSurZoneRecherche, AActor* /*Joueur*/, const FVector& /*Centre*/, float /*RayonCm*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurVuParPolice, AActor* /*Joueur*/, bool /*bVu*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurPlanque, AActor* /*Joueur*/, bool /*bEnPlanque*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurButinPorte, AActor* /*Joueur*/, bool /*bPorte*/);

UCLASS()
class UHotPointEvenements : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Le canal du monde de `Contexte` (nul si le monde n'en a pas : monde d'éditeur, aperçu) */
	static UHotPointEvenements* Get(const UObject* Contexte);

	/** Un événement n'est diffusé que sur le serveur ou en jeu solo, jamais sur un client */
	static bool DiffuseDans(ENetMode Mode) { return Mode != NM_Client; }

	// ---- Les abonnements ----

	/** Un crime est commis : alarme, tir, coup, objet illégal, butin porté */
	FHotPointSurCrime OnCrime;
	/** Une arme ou un objet illégal est sorti dehors */
	FHotPointSurObjetIllegal OnObjetIllegalSorti;
	/** La chaleur d'un joueur a changé (ancienne et nouvelle valeur, de 0 à 100) */
	FHotPointSurChaleur OnChaleurChangee;
	/** Un joueur devient recherché ou ne l'est plus */
	FHotPointSurStatutRecherche OnStatutRechercheChange;
	/** Un joueur est mis à terre (l'auteur peut être nul) */
	FHotPointSurMisATerre OnMisATerre;
	/** Un joueur à terre est relevé */
	FHotPointSurReleve OnReleve;
	/** Un joueur monte dans une voiture */
	FHotPointSurMonte OnMonte;
	/** Un joueur descend d'une voiture (bSaut : il a sauté d'une voiture en marche) */
	FHotPointSurDescendu OnDescendu;
	/** Une voiture garée est volée */
	FHotPointSurVoitureVolee OnVoitureVolee;
	/** Une voiture est saisie par la police */
	FHotPointSurVoitureSaisie OnVoitureSaisie;
	/** Un policier arrête un bandit */
	FHotPointSurArrestation OnArrestation;
	/** Un joueur est libéré */
	FHotPointSurLiberation OnLiberation;
	/** Un bandit en trahit un autre */
	FHotPointSurTrahison OnTrahison;
	/** La zone de recherche donnée à la police : centre et rayon [cm] (Heat la donne, Police l'écoute) */
	FHotPointSurZoneRecherche OnZoneRecherche;
	/** Un joueur est vu, ou n'est plus vu, par un policier (Police le dit, Heat l'écoute) */
	FHotPointSurVuParPolice OnVuParPolice;
	/** Un joueur entre dans une planque ou en sort (Heat l'écoute) */
	FHotPointSurPlanque OnPlanque;
	/** Un joueur porte un sac de butin, ou le lâche (Loot le dit, Heat l'écoute) */
	FHotPointSurButinPorte OnButinPorte;

	// ---- La diffusion (serveur seulement) ----

	void DiffuserCrime(const FHotPointCrime& Crime);
	void DiffuserObjetIllegalSorti(AActor* Joueur, FName Objet);
	void DiffuserChaleurChangee(AActor* Joueur, float Ancienne, float Nouvelle);
	void DiffuserStatutRechercheChange(AActor* Joueur, bool bRecherche);
	void DiffuserMisATerre(AActor* Victime, AActor* Auteur);
	void DiffuserReleve(AActor* Victime, AActor* Sauveur);
	void DiffuserMonte(AActor* Joueur, AActor* Voiture);
	void DiffuserDescendu(AActor* Joueur, AActor* Voiture, bool bSaut);
	void DiffuserVoitureVolee(AActor* Voiture, AActor* Voleur);
	void DiffuserVoitureSaisie(AActor* Voiture, AActor* Conducteur);
	void DiffuserArrestation(AActor* Policier, AActor* Bandit);
	void DiffuserLiberation(AActor* Joueur);
	void DiffuserTrahison(AActor* Traitre, AActor* Victime);
	void DiffuserZoneRecherche(AActor* Joueur, const FVector& Centre, float RayonCm);
	void DiffuserVuParPolice(AActor* Joueur, bool bVu);
	void DiffuserPlanque(AActor* Joueur, bool bEnPlanque);
	void DiffuserButinPorte(AActor* Joueur, bool bPorte);

	//~ Begin USubsystem interface
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	//~ End USubsystem interface

private:
	/** Vrai sur le serveur et en jeu solo ; faux sur un client (le monde d'un test, sans réseau, diffuse) */
	bool PeutDiffuser() const;
};
