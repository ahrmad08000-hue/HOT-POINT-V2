// Le clavier qui s'adapte tout seul à la disposition du joueur (fiche T02x ; demande du créateur, 21/10 : « ZQSD ne fonctionne
// pas ; il faudrait des paramètres qui s'adaptent automatiquement au clavier de la personne qui lance le jeu »).
//
// Les touches du pack Drivable Cars et du jeu sont écrites pour un clavier QWERTY : W A S D. Sur un clavier AZERTY, la touche
// placée là où le QWERTY a son W porte la lettre Z : Windows l'envoie comme « Z » et la voiture n'avance pas.
// FHotPointClavier ramène chaque touche reçue à la touche QWERTY qui occupe la même PLACE sur le clavier, pour le bloc de la
// main gauche seulement (Q W E A S D Z X C : ces touches servent par leur place, pour avancer et tourner). Les autres lettres
// gardent leur nom : E pour sortir, L pour les phares, M pour le menu se trouvent par leur lettre.
// Exemples : AZERTY : Z → W, Q → A, A → Q, W → Z ; QWERTZ (allemand) : Y → Z, Z → Y ; QWERTY : rien ne change.
// La disposition est relue dans Windows à chaque appui (un appel très court) et la table refaite seulement quand elle change
// (Alt+Maj en pleine partie). Hors Windows, rien ne change. Branché dans la fenêtre du jeu (UHotPointGameViewportClient) :
// toutes les touches du jeu passent par là, celles des Blueprints du pack comme celles du C++.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Engine/EngineBaseTypes.h"

class FHotPointClavier
{
public:
	/** La disposition de clavier active (Windows : celle du fil de jeu, qui reçoit les touches) ; 0 hors Windows */
	static uint64 DispositionActive();

	/** Les dispositions installées sur ce PC (pour les essais) ; vide hors Windows */
	static TArray<uint64> DispositionsInstallees();

	/** Les touches à traduire pour une disposition : touche reçue → touche QWERTY à la même place ; vide pour un QWERTY */
	static TMap<FKey, FKey> ConstruireTable(uint64 Disposition);

	/**
	 * La touche à donner au jeu pour une touche reçue (la même s'il n'y a rien à changer : souris, manette, autres lettres).
	 * Une touche relâchée ou répétée reçoit la traduction de son appui, même si la disposition a changé entre-temps (pas de
	 * touche coincée).
	 */
	FKey Traduire(const FKey& Recue, EInputEvent Evenement);

	/** Pour les essais : impose une disposition (0 : celle de Windows) */
	void ImposerDisposition(uint64 Disposition) { DispositionImposee = Disposition; }

	/** La table en service (pour les essais) */
	const TMap<FKey, FKey>& GetTable() const { return Table; }

private:
	/** Relit la disposition et refait la table si elle a changé */
	void Actualiser();

	uint64 DispositionImposee = 0;
	uint64 DispositionTable = 0;
	bool bTablePrete = false;
	TMap<FKey, FKey> Table;
	/** Les touches enfoncées qui ont été traduites, et leur traduction */
	TMap<FKey, FKey> Enfoncees;
};
