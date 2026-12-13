// Le système d'interaction du jeu : UNE touche, E, pour tout (T02c).
// Tout ce qui réagit à E implémente cette interface : une voiture (monter, voler), une porte (ouvrir), et plus tard un point
// de fouille (T06), un bandit à terre ou des menottes (T08)... Le joueur à pied regarde la chose à moins de ~2 m, lit le message
// (« E — Monter ») ; E exécute l'action côté SERVEUR (le client ne fait que demander).

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HotPointInteractif.generated.h"

class AHotPointPersonnage;

/** Ce que ferait la touche E sur une cible, pour l'affichage et pour le serveur */
struct FHotPointInfoInteraction
{
	/** Faux : E ne fait rien ici (voiture fermée, par exemple) : aucun message */
	bool bDisponible = false;

	/** Le message affiché à l'écran, par exemple « E — Monter » */
	FText Message;

	/** 0 = instantané ; plus que 0 = il faut maintenir E pendant cette durée [s] (barre de progression) */
	float DureeMaintienS = 0.f;
};

/**
 * L'état « sonore » d'une cible, lu sur chaque machine par la bibliothèque des sons d'interaction (S7, Source/HotPoint/Sons,
 * fiche TASKS/TS-sons-interaction.md). Le serveur décide de l'état (répliqué par la cible) ; chaque machine qui a un joueur joue
 * le son elle-même quand l'état change : la ligne « Objet.Etat » de Data/SonsInteraction.csv à l'entrée dans l'état, et, quand
 * un état minuté (FinS > 0) arrive à son terme, la ligne « Objet.<Etat>_FINI ». Un état qui dure (crochetage, forçage) est rejoué
 * toutes les `repeter_s` secondes jusqu'à sa fin. Un joueur qui arrive pendant un état minuté l'entend pour le temps qui reste.
 */
struct FHotPointEtatSonore
{
	/** Le type d'objet (colonne Name avant le point) : PORTE, PORTE_AVANT, CAISSE, COFFRE... ; NAME_None = muet */
	FName Objet;

	/** L'état : OUVERTE, FERMEE, CROCHETAGE, FORCAGE, REPOS... */
	FName Etat;

	/** Le joueur qui agit, s'il y en a un (les sons « ACTEUR » ne sont entendus que chez lui) */
	const AActor* Acteur = nullptr;

	/** Fin de l'état en temps du serveur (AGameStateBase::GetServerWorldTimeSeconds) ; 0 = sans fin */
	double FinS = 0.0;

	bool EstMuet() const { return Objet.IsNone() || Etat.IsNone(); }
	bool operator==(const FHotPointEtatSonore& Autre) const { return Objet == Autre.Objet && Etat == Autre.Etat && Acteur == Autre.Acteur; }
};

namespace HotPointSons
{
	/**
	 * Serveur : la ligne « Objet.Action » de Data/SonsInteraction.csv part chez chaque joueur à portée (ou chez l'acteur seul,
	 * colonne `ecoute` = ACTEUR), au lieu de la source (ou au lieu donné). Pour un événement sans état répliqué (touche d'un
	 * distributeur, menottes posées...). Rien sur un client (le client ne fait que demander : il n'envoie aucun son aux autres).
	 */
	HOTPOINT_API void JouerPourTous(const UObject* Source, FName Objet, FName Action, const AActor* Acteur = nullptr, const FVector* Lieu = nullptr);
}

UINTERFACE(MinimalAPI)
class UHotPointInteractif : public UInterface
{
	GENERATED_BODY()
};

class IHotPointInteractif
{
	GENERATED_BODY()

public:
	/** Que ferait E pour ce joueur ? (appelé par le client pour l'affichage et par le serveur pour vérifier) */
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const = 0;

	/** Fait l'action. Appelé sur le serveur seulement, après vérification de la portée et de la disponibilité. */
	virtual void Interagir(AHotPointPersonnage* Acteur) = 0;

	/**
	 * Un joueur commence à maintenir E sur cette cible (serveur seulement), pour une action qui dure (DureeMaintienS > 0),
	 * juste après la vérification de la demande. Sert à une cible qui ne peut être tenue que par un joueur à la fois
	 * (point de fouille, corps fouillé : T06a E4). Par défaut : rien (portes, voitures, personnages n'ont rien à changer).
	 */
	virtual void DebutMaintien(AHotPointPersonnage* Acteur) {}

	/**
	 * Le maintien de ce joueur sur cette cible s'arrête (serveur seulement). Appelé une fois, et une seule, pour chaque
	 * DebutMaintien. bTermine vrai : la durée est atteinte, Interagir vient d'être appelé juste avant. bTermine faux : le
	 * maintien est coupé (E relâché, nouvelle cible qui remplace celle-ci, joueur neutralisé, monté en voiture, détruit
	 * ou déconnecté). Par défaut : rien.
	 */
	virtual void FinMaintien(AHotPointPersonnage* Acteur, bool bTermine) {}

	/**
	 * Les sons (S7) : l'état sonore de la cible, lu à chaque image sur chaque machine qui a un joueur (voir FHotPointEtatSonore).
	 * À rendre d'après l'état répliqué seulement (le client ne décide rien). Par défaut : muet ; les portes (AHotPointPorte) et
	 * les points de fouille (AHotPointObjectif) sont branchés par la bibliothèque elle-même (Sons/HotPointSonsBranchements.cpp).
	 */
	virtual FHotPointEtatSonore DonnerEtatSonore() const { return FHotPointEtatSonore(); }

	/** Serveur : joue un son d'événement de cette cible chez les joueurs à portée (HotPointSons::JouerPourTous) */
	void JouerSonInteraction(FName Objet, FName Action, const AActor* Acteur = nullptr) const
	{
		// Cast d'une interface vers son objet (Templates/Casts.h l.88-110 ; _getUObject est déprécié en 5.8)
		HotPointSons::JouerPourTous(Cast<UObject>(this), Objet, Action, Acteur);
	}
};
