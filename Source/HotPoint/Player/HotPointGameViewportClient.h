// La fenêtre du jeu (fiche T02x) : chaque touche passe par FHotPointClavier avant d'aller au jeu, pour que Z Q S D marchent sur
// un clavier AZERTY comme W A S D sur un QWERTY, sans toucher aux réglages de touches du pack (Player/HotPointClavier.h).
// Branchée dans Config/DefaultEngine.ini (GameViewportClientClassName) : vaut pour le jeu, et pour le jeu lancé dans l'éditeur.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"
#include "Player/HotPointClavier.h"
#include "HotPointGameViewportClient.generated.h"

UCLASS()
class UHotPointGameViewportClient : public UGameViewportClient
{
	GENERATED_BODY()

public:
	virtual bool InputKey(const FInputKeyEventArgs& EventArgs) override;

private:
	FHotPointClavier Clavier;
};
