#pragma once

#include "CoreMinimal.h"
class UUserWidget;
class UWidget;

class UGameViewportClient;
class ULocalPlayer;
class FSceneView;

/** Préférences locales, utilisables sur le fil de jeu. Aucun réglage ne part au serveur. */
namespace HotPointOptionsTC4
{
	bool ModeConfort();
	float VolumeMusique();
	bool MusiqueChargement();
	float Flou();
	float Camera();
	float Suivi();
	float Secousses();
	float ArretImpact();
	bool Contraste();
	bool Relance();
	bool FreinDerive();
	bool DoubleGaz();
	/** Entrées brutes de la manette uniquement, avant mélange avec le clavier. */
	float DirectionManette(float Brut);
	float PedaleManette(float Brut);

	void SuivreMenu(UGameViewportClient& Fenetre, float DeltaTime);
	void SuivreOuverture(bool bOuvert);
	bool RenduPersonnalise();
	bool Expliquer(FName Classe, const FString& Cle, FString& Titre, FString& Aide, FString& Valeur);
	bool BarreVideoAjoutee(FName Cle);
	bool CompleterPanneau(UUserWidget* Panneau);
	int32 NombreBarres();
	const TCHAR* CleBarre(int32 I);
	int32 ValeurBarre(int32 I);
	void ActualiserBarre(UWidget* W, int32 I);
	bool ChangerBarre(int32 I, int32 Valeur);
	void FinaliserVue(ULocalPlayer* Local, FSceneView& Vue);
}
