// La touche ÉCHAP et l'enregistrement des réglages : voir HotPointMenuPause.h

#include "UI/HotPointMenuPause.h"

#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointTouches.h"
#include "UI/HotPointEcranLobby.h"
#include "UI/HotPointMenusPack.h"

// ============================================================================================================
// Le filtre de touches (avant le jeu)
// ============================================================================================================

class FHotPointFiltreEchap : public IInputProcessor
{
public:
	explicit FHotPointFiltreEchap(UHotPointMenuPause* InMenu) : Menu(InMenu) {}

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}

	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& Evenement) override
	{
		UHotPointMenuPause* M = Menu.Get();
		// page Touches du menu : la touche attendue est pour nous, le menu ne la voit pas
		if (M && M->GetWorld() && UHotPointMenusPack::CaptureEnCours(M->GetWorld()))
		{
			if (!Evenement.IsRepeat())
			{
				UHotPointMenusPack::RecevoirTouche(M->GetWorld(), Evenement.GetKey());
			}
			return true;
		}
		if (M && !Evenement.IsRepeat() && Evenement.GetKey() == EKeys::F8 && UHotPointMenusPack::EstOuvert(M->GetWorld()))
		{
			return UHotPointMenusPack::MontrerPage(M->GetWorld(),
				TEXT("/Game/UltimateMenu/UserInterface/Examples/InGame/WB_PausedVideoSettings.WB_PausedVideoSettings_C"));
		}
		return M && !Evenement.IsRepeat() && M->TraiterTouche(Evenement.GetKey());
	}

	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& Evenement) override
	{
		UHotPointMenuPause* M = Menu.Get();
		if (M && M->GetWorld() && UHotPointMenusPack::CaptureEnCours(M->GetWorld()))
		{
			UHotPointMenusPack::RecevoirTouche(M->GetWorld(), Evenement.GetEffectingButton());
			return true;
		}
		return false;
	}

	virtual const TCHAR* GetDebugName() const override { return TEXT("HotPointMenuPause"); }

private:
	TWeakObjectPtr<UHotPointMenuPause> Menu;
};

namespace
{
	FAutoConsoleCommandWithWorld CommandeMenu(TEXT("HotPoint.Menu"), TEXT("Ouvre le menu Échap (dans l'éditeur, ÉCHAP arrête l'essai)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			if (UHotPointMenuPause* Menu = UHotPointMenuPause::De(Monde))
			{
				Menu->TraiterTouche(EKeys::Escape);
			}
		}));
}

// ============================================================================================================
// Le sous-système
// ============================================================================================================

UHotPointMenuPause* UHotPointMenuPause::De(const UWorld* Monde)
{
	const ULocalPlayer* Joueur = Monde ? Monde->GetFirstLocalPlayerFromController() : nullptr;
	return Joueur ? Joueur->GetSubsystem<UHotPointMenuPause>() : nullptr;
}

void UHotPointMenuPause::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// dans l'éditeur, ÉCHAP arrête l'essai : on ne la prend que dans le jeu lancé (Tools\Jouer.bat)
	if (!GIsEditor && FSlateApplication::IsInitialized())
	{
		Filtre = MakeShared<FHotPointFiltreEchap>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(Filtre);
	}
}

void UHotPointMenuPause::Deinitialize()
{
	if (Filtre.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(Filtre);
	}
	Filtre.Reset();
	Super::Deinitialize();
}

APlayerController* UHotPointMenuPause::Controleur() const
{
	const ULocalPlayer* Joueur = GetLocalPlayer();
	return Joueur ? Joueur->GetPlayerController(Joueur->GetWorld()) : nullptr;
}

bool UHotPointMenuPause::TraiterTouche(const FKey& Touche)
{
	const APlayerController* PC = Controleur();
	UWorld* Monde = PC ? PC->GetWorld() : nullptr;
	if (!Monde || !Monde->IsGameWorld())
	{
		return false;
	}
	const bool bEchap = Touche == EKeys::Escape || Touche == EKeys::Gamepad_Special_Right;
	if (!bEchap)
	{
		return false;
	}
	// TL3 (19/12) : au lobby et pendant l'entrée en ville, ÉCHAP est au lobby (son menu a Réglages et Quitter)
	const UHotPointEcranLobby* Lobby = GetLocalPlayer()->GetSubsystem<UHotPointEcranLobby>();
	if (Lobby && (Lobby->GetVue() == EHotPointVueLobby::Lobby || Lobby->GetVue() == EHotPointVueLobby::EntreeEnVille))
	{
		return false;
	}
	if (!UHotPointMenusPack::Disponible(Monde))
	{
		// le pack de menus n'est pas dans ce projet (copie hors Git absente) : rien à ouvrir
		static bool bDit = false;
		if (!bDit)
		{
			bDit = true;
			UE_LOG(LogHotPoint, Warning, TEXT("Menu ÉCHAP : le pack de menus (Content/UltimateMenu) est absent ou désactivé, aucun menu à ouvrir"));
		}
		return false;
	}
	// ÉCHAP ouvre le menu ; une fois ouvert, le pack traite lui-même ses touches (retour d'une page, fermeture)
	return !UHotPointMenusPack::EstOuvert(Monde) && UHotPointMenusPack::Ouvrir(Monde);
}

void UHotPointMenuPause::Enregistrer()
{
	HotPointReglages::Enregistrer();
	HotPointTouches::Enregistrer();
	// les réglages d'image (page Image) sont ceux du moteur
	if (UGameUserSettings* Affichage = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		Affichage->SaveSettings();
	}
}
