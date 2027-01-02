// La santé d'un personnage (T05a, module Weapons ; GAME_DESIGN §6 « Santé » et « Mise à terre »).
//   - 100 points (Joueur.csv) ; à zéro, le personnage est MIS À TERRE, pas mort : il ne marche plus, ne frappe plus, ne monte plus en voiture.
//     S5 (11/11, fiche T08a « Blessés ») : il RAMPE lentement (vitesses d'Arrestation.csv, décidées par le composant de mouvement de Prison),
//     et son corps joue les gestes du pack IRAP (Prison/HotPointBlessure) : plus de mannequin pivoté de 90° ni de déplacement coupé ici.
//   - Un allié (même camp) le relève en maintenant E 5 s ; sans aide, personne ne se relève seul : agonie (2 min 30) puis mort ;
//     un policier hors joueur de la base réapparaît après 30 s (prototype : au point de départ). Chiffres : Data/Sante.csv.
//
// Le serveur décide (ARCHITECTURE.md §2) : seul le serveur écrit la santé et l'état « à terre » (RecevoirDegats, ServeurRelever) ;
// les clients les reçoivent par la réplication ; les gestes et le ramper se lisent dans l'état répliqué (Prison/HotPointBlessure, HotPointMouvement).
// Le composant diffuse « mis à terre » et « relevé » sur le canal Core ; il ne connaît ni Heat, ni Crime, ni Police.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/HotPointLignesJeu.h"
#include "Player/HotPointInteractif.h"
#include "HotPointSante.generated.h"

UCLASS(ClassGroup = (HotPoint))
class UHotPointSante : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointSante();

	float GetSante() const { return Sante; }
	/** Avec ce que ses compétences ajoutent (T13) */
	float GetSanteMax() const;
	bool EstATerre() const { return bATerre; }
	const FHotPointLigneSante& GetLigne() const { return Ligne; }

	/** S5 : fin de l'agonie (mort) ou de l'attente du policier (réapparition), en heure du serveur ; 0 debout. Répliqué : le geste de soin
	 *  (SelfHeal) se joue juste avant, et l'écran peut afficher le compte à rebours */
	double GetFinATerre() const { return FinATerreS; }

	/** S5 : intouchable (menotté sur place : « il ne peut plus être frappé », GAME_DESIGN §8) : les dégâts ne comptent plus */
	bool EstIntouchable() const { return bIntouchable; }

	/** Un allié (même camp, debout) peut-il relever ce personnage ? Faux s'il est debout, si un camp est inconnu ou s'ils diffèrent */
	bool PeutEtreRelevePar(const AActor* Sauveur) const;

	/** Ce que ferait E d'un autre personnage sur celui-ci : « E — Relever » (à maintenir) pour un allié d'un personnage à terre ; rien sinon */
	FHotPointInfoInteraction InfoReleve(const AActor* Autre) const;

	// ---- Serveur seulement ----

	/** Retire des points de santé ; à zéro, met à terre. Sans effet sur un client, sur un personnage déjà à terre, ou pour des dégâts nuls.
	 *  Le gilet encaisse d'abord (GAME_DESIGN §6 « Armure », Equipement/HotPointArmure) : seul ce qu'il laisse passer touche la santé.
	 *  `bSansGilet` : les points vont droit à la santé (une mort décidée ailleurs, que le gilet ne doit pas retarder) */
	void RecevoirDegats(float Degats, AActor* Auteur, bool bSansGilet = false);

	/** Un allié relève le personnage (fin du maintien de E) ; renvoie faux si ce n'est pas possible */
	bool ServeurRelever(AActor* Sauveur);

	/**
	 * S5 : remet debout sans « relevé » (aucun événement) : un bandit à terre qu'on menotte passe à genoux (Prison) ; un arrêté libéré
	 * repart avec `NouvelleSante`. Coupe le délai à terre. Sans effet sur un client.
	 */
	void ServeurRemettreDebout(float NouvelleSante, AActor* Sauveur, bool bDiffuserReleve);

	/** S5 : rend intouchable ou non (serveur), pour une raison (12/11, note de S10 : menottes « MENOTTE », protection du commissariat,
	 *  militaires…) : il le reste tant qu'une raison tient ; sans raison donnée : « AUTRE » */
	void ServeurDefinirIntouchable(bool bOui, FName Raison = NAME_None);

	/** S5 (12/11) : un soin réussi (pansement, auto-injecteur, trousse : Prison/HotPointSoins) rend des points, sans dépasser le maximum.
	 *  Sans effet à terre (on se relève, on ne se soigne pas), sur un client, ou pour des points nuls ; renvoie les points vraiment rendus */
	float ServeurSoigner(float Points, AActor* Source = nullptr);

	/**
	 * 02.2 (30/11) « une seule vie » : le joueur de la base de déplacement passe en mode AGONIE (serveur, à sa pose) : à zéro il est à
	 * terre, ne se relève pas seul, ne se déplace plus (le ramper viendra avec la n° 6 de la fiche 02) ; au bout de `agonie_s`
	 * (Data/Sante.csv, réglage d'essai HotPoint.Sante.AgonieS) il MEURT : EstMort, intouchable, plus relevable, OnMort annoncé une fois.
	 * Remplace l'ancien « pas de relève seule, la mort de la base joue » (TJ1, 15/11) : la mort de la base est coupée.
	 */
	void ServeurDefinirAgonie(bool bOui) { bAgonie = bOui; }
	bool EstEnModeAgonie() const { return bAgonie; }

	/** 02.2 : mort au bout de l'agonie (répliqué) ; faux dès qu'il est remis debout */
	bool EstMort() const { return bMort; }

	/** 02.2 : le délai d'agonie en vigueur [s] (la table, ou le réglage d'essai s'il est positif) */
	float GetDelaiAgonie() const;

	/** 02.6 : l'heure du serveur de la mise à terre (répliquée ; 0 debout) : le bandeau et la permission d'abandonner en partent */
	double GetDebutATerre() const { return DebutATerreS; }

	/**
	 * 02.7 (serveur) : un geste commence ou finit sur ce corps (relève). Le compteur ne s'arrête jamais, mais un geste commencé avant
	 * la fin va au bout (arbre B3, L3) : si le délai tombe pendant un geste, la mort attend sa fin ; s'il est coupé, la mort tombe aussitôt.
	 */
	void ServeurGesteCommence();
	void ServeurGesteFini();
	int32 GetNbGestesEnCours() const { return NbGestesEnCours; }
	/** 02.7 : le délai est écoulé, la mort attend la fin d'un geste commencé */
	bool EstMortDifferee() const { return bMortDifferee; }

	/** 02.8 (serveur) : « Abandonner » (X tenue 3 s, permission jugée par HotPointATerrePack) : la mort tout de suite ; faux si impossible */
	bool ServeurAbandonner();
	/** 02.8 : la dernière mort venait d'un abandon (lu par qui écoute OnMort, pour la cause de la vie perdue) */
	bool EstMortParAbandon() const { return bMortParAbandon; }

	/** 02.2 (serveur) : la mort au bout de l'agonie, annoncée une seule fois ; l'auteur est celui qui l'a mis à terre (peut être nul) */
	DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurMortSante, UHotPointSante* /*Sante*/, AActor* /*Auteur*/);
	FHotPointSurMortSante OnMort;
	/** T37 (serveur) : quelqu'un vient de le toucher, même si le gilet a tout pris */
	FHotPointSurMortSante OnTouche;

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UActorComponent interface

private:
	void MettreATerre(AActor* Auteur);
	void Relever(AActor* Sauveur, float NouvelleSante);
	FTimerHandle RegenerationCivil;
	void RestaurerCivil();

	/** Le délai à terre est écoulé : mort à la fin de l'agonie ; un policier hors joueur de la base réapparaît */
	void SurDelaiATerre();
	void Reapparaitre();
	/** 02.2 : fin de l'agonie (serveur) */
	void Mourir();

	/** Rend le déplacement s'il était coupé (S5 : à terre, on rampe ; plus de mannequin pivoté) : chez tout le monde */
	void AppliquerPosture();

	UFUNCTION()
	void OnRep_ATerre();

	/** Mis à terre en l'air (saut d'une voiture) : la posture s'applique à l'atterrissage */
	UFUNCTION()
	void SurAtterrissage(const FHitResult& Touche);

	UPROPERTY(Replicated)
	float Sante = 100.f;

	UPROPERTY(ReplicatedUsing = OnRep_ATerre)
	bool bATerre = false;

	UPROPERTY(Replicated)
	double FinATerreS = 0.0;

	UPROPERTY(Replicated)
	bool bAgonie = false;

	/** Serveur : ce corps agonise puis meurt (tout le monde, sauf le policier hors joueur de la base) */
	bool Agonise() const;

	UPROPERTY(Replicated)
	bool bMort = false;

	UPROPERTY(Replicated)
	double DebutATerreS = 0.0;

	int32 NbGestesEnCours = 0;
	bool bMortDifferee = false;
	bool bMortParAbandon = false;

	TWeakObjectPtr<AActor> AuteurATerre;

	bool bIntouchable = false;
	TSet<FName> RaisonsIntouchable;

	float SanteMax = 100.f;
	FHotPointLigneSante Ligne;
	FTimerHandle DelaiATerre;
};
