// Le message de la touche E, au bas de l'écran : « E — Monter », « E (maintenir) — Voler la voiture », avec une barre de
// progression pour une action longue (T02c). Il LIT seulement l'état (module UI) : personne ne dépend de lui.

#pragma once

#include "CoreMinimal.h"

class SWidget;
class APlayerController;

class FHotPointMessageInteraction : public TSharedFromThis<FHotPointMessageInteraction>
{
public:
	/** Crée le message dans la fenêtre de jeu (caché tant qu'on ne l'affiche pas) */
	void Creer();

	/** Retire le message de la fenêtre de jeu */
	void Retirer();

	/** Affiche ce message ; Progression de 0 à 1 montre la barre, une valeur négative la cache */
	void Afficher(const FText& Message, float Progression);

	/** Cache le message */
	void Masquer();

	bool EstVisible() const { return bVisible; }
	const FText& GetMessage() const { return Message; }
	float GetProgression() const { return Progression; }

private:
	TSharedPtr<SWidget> Contenu;
	FText Message;
	float Progression = -1.f;
	bool bVisible = false;
};
