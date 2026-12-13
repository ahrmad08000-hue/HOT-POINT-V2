#include "Player/HotPointGameViewportClient.h"

#include "InputKeyEventArgs.h"

bool UHotPointGameViewportClient::InputKey(const FInputKeyEventArgs& EventArgs)
{
	const FKey Traduite = Clavier.Traduire(EventArgs.Key, EventArgs.Event);
	if (Traduite == EventArgs.Key)
	{
		return Super::InputKey(EventArgs);
	}
	FInputKeyEventArgs Copie = EventArgs;
	Copie.Key = Traduite;
	return Super::InputKey(Copie);
}
