// Le pont de la touche E (20/12, fiche TASKS/T26b-pont-touche-e.md) : ce qu'un lieu, un commerce ou un objet a le droit de savoir du
// joueur qui agit, quel que soit son corps : l'ancien personnage (AHotPointPersonnage) ou le joueur à pied actuel (AHotPointJoueurFPS).

#pragma once

#include "CoreMinimal.h"

class AActor;
class AHotPointVoiture;
class APawn;

namespace HotPointActeur
{
	/** Le corps d'un joueur ou d'une IA de jeu (ni civil, ni voiture) ; nul sinon */
	APawn* Joueur(const AActor* Acteur);
	/** Il demande à forcer (Maj tenue) : chez le serveur, la valeur envoyée avec sa demande */
	bool ForcageDemande(const APawn* Acteur);
	bool EnVoiture(const APawn* Acteur);
	/** Celui qui tient le volant, quel que soit son corps (AHotPointVoiture::GetConducteur ne connaît que l'ancien personnage) ; nul sinon */
	APawn* Conducteur(const AHotPointVoiture* Voiture);
	/** Rien de solide entre ses yeux et la chose (un comptoir n'en cache que le bas) ; `bLarge`, le jugement du serveur : 30 cm de part et d'autre */
	bool Voit(const APawn* Acteur, const AActor* Chose, bool bLarge);
	bool Neutralise(const APawn* Acteur);
	bool ATerre(const APawn* Acteur);
	/** Ce sur quoi il tient E (serveur) ; CouperMaintien le lui fait lâcher */
	AActor* CibleTenue(const APawn* Acteur);
	void CouperMaintien(APawn* Acteur);
	/** L'arme en main (ligne de Data/Armes.csv), vide si ses mains sont libres */
	FName Arme(const APawn* Acteur);
	bool ArmeAFeu(const APawn* Acteur);
	bool ArmeVide(const APawn* Acteur);
	/** Il met quelqu'un en joue : le joueur actuel a presque toujours son arme en main, il doit viser (clic droit) */
	bool EnJoue(const APawn* Acteur);
	/** L'instant où il voyait sa cible quand il a appuyé */
	double TempsVue(const APawn* Acteur);
	/** La boîte d'une chose qui réagit à E : ce qu'on voit ou qui bloque */
	FBox Boite(const AActor* Acteur, const FTransform& Repere = FTransform::Identity);
}
