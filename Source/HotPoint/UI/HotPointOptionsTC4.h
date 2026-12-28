#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class UGameViewportClient;
class ULocalPlayer;
class FSceneView;

/** Préférences locales, utilisables sur le fil de jeu. Aucun réglage ne part au serveur. */
namespace HotPointOptionsTC4
{
	float VolumeMusique();
	float Flou();
	float Camera();
	float Suivi();
	float Secousses();
	float ArretImpact();
	bool Contraste();
	bool Relance();
	bool FreinDerive();
	bool DoubleGaz();

	void SuivreMenu(UGameViewportClient& Fenetre, float DeltaTime);
	bool TraiterTouche(const FKey& Touche);
	void FinaliserVue(ULocalPlayer* Local, FSceneView& Vue);
}
