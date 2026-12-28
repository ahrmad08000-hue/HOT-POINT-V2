#include "Player/HotPointGameViewportClient.h"

#include "InputKeyEventArgs.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "GameFramework/PlayerController.h"
#include "Player/HotPointJoueurFPS.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "UI/HotPointMenusPack.h"
#include "UI/HotPointOptionsTC4.h"
#include "Widgets/SWindow.h"
#include "Engine/Console.h"
#include "UnrealClient.h"

void UHotPointGameViewportClient::RemapControllerInput(FInputKeyEventArgs& Args)
{
	Super::RemapControllerInput(Args);
	// Une souris sans utilisateur est sinon écartée avant même Enhanced Input.
	// Ne pas déplacer les entrées d'un autre joueur, ni toucher aux manettes.
	if (Args.IsGamepad() || Args.bIsTouchEvent ||
		(!Args.Key.IsMouseButton() && Args.Key != EKeys::MouseX && Args.Key != EKeys::MouseY &&
		 Args.Key != EKeys::Mouse2D && Args.Key != EKeys::MouseWheelAxis)) return;
	const UGameInstance* Session = GetGameInstance();
	if (!Session || Session->GetNumLocalPlayers() != 1) return;
	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	const ULocalPlayer* Local = Session->GetFirstGamePlayer();
	if (Local && (!Args.InputDevice.IsValid() || !Mapper.GetUserForInputDevice(Args.InputDevice).IsValid()))
	{
		const FInputDeviceId Defaut = Mapper.GetDefaultInputDevice();
		if (Mapper.GetUserForInputDevice(Defaut) == Local->GetPlatformUserId()) Args.InputDevice = Defaut;
	}
}

void UHotPointGameViewportClient::FinalizeViews(FSceneViewFamily* ViewFamily, const TMap<ULocalPlayer*, FSceneView*>& PlayerViewMap)
{
	Super::FinalizeViews(ViewFamily, PlayerViewMap);
	for (const auto& Paire : PlayerViewMap)
	{
		if (Paire.Value) { HotPointOptionsTC4::FinaliserVue(Paire.Key, *Paire.Value); }
	}
}

void UHotPointGameViewportClient::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	HotPointOptionsTC4::SuivreMenu(*this, DeltaTime);
	// Après le lobby ou Alt-Tab, Slate peut rendre le clavier avant la souris.
	// Ne jamais reprendre la main à une autre fenêtre, à la console ou à un menu.
	if (GIsEditor || !Viewport || IgnoreInput() || Viewport->HasMouseCapture() || !Viewport->HasFocus())
	{
		AttenteCapture = 0.f;
		return;
	}
	AttenteCapture -= DeltaTime;
	if (AttenteCapture > 0.f) { return; }
	AttenteCapture = 0.35f;
	const TSharedPtr<SWindow> Fenetre = GetWindow();
	if (!Fenetre || !Fenetre->IsActive() || (ViewportConsole && ViewportConsole->ConsoleActive())) { return; }
	UWorld* Monde = GetWorld();
	APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->IsLocalController() || PC->bShowMouseCursor || PC->IsLookInputIgnored() ||
		(!Cast<AHotPointJoueurFPS>(PC->GetPawn()) && !Cast<AHotPointVoiture>(PC->GetPawn())) ||
		Monde->IsPaused() || UHotPointMenusPack::EstOuvert(Monde)) { return; }
	const EMouseCaptureMode Mode = GetMouseCaptureMode();
	if (Mode == EMouseCaptureMode::CapturePermanently || Mode == EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown)
	{
		PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
	}
}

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
