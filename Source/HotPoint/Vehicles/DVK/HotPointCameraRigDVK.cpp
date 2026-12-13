// Les vues du rig de caméra du PluginPackage derrière la touche K : voir HotPointCameraRigDVK.h

#include "Vehicles/DVK/HotPointCameraRigDVK.h"
#include "Vehicles/DVK/HotPointPresentationDVK.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

namespace HotPointCameraRigDVKPrive
{
	/** Place dans la chaîne des modificateurs : après la 20/20 (127) et les vues du pack de T02q (130) ; ordre, pas un réglage */
	constexpr uint8 PrioriteApresLePack = 131;

	/** L'ordre de la touche K (les vues de poursuite d'abord, comme le cycle de C de T02q) */
	const EDVKCameraMode Ordre[] = {
		EDVKCameraMode::Back, EDVKCameraMode::BackStatic, EDVKCameraMode::FarBack, EDVKCameraMode::GoPro, EDVKCameraMode::Eyes,
		EDVKCameraMode::Dashboard, EDVKCameraMode::Hood, EDVKCameraMode::Bumper, EDVKCameraMode::Roof, EDVKCameraMode::SideSkirt };
}

UHotPointCameraRigDVK::UHotPointCameraRigDVK(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Priority = HotPointCameraRigDVKPrive::PrioriteApresLePack;
}

UHotPointCameraRigDVK* UHotPointCameraRigDVK::Assurer(APlayerController* Joueur)
{
	APlayerCameraManager* Camera = Joueur ? Joueur->PlayerCameraManager.Get() : nullptr;
	if (!Camera)
	{
		return nullptr;
	}
	if (UHotPointCameraRigDVK* Existant = Cast<UHotPointCameraRigDVK>(Camera->FindCameraModifierByClass(UHotPointCameraRigDVK::StaticClass())))
	{
		return Existant;
	}
	return Cast<UHotPointCameraRigDVK>(Camera->AddNewCameraModifier(UHotPointCameraRigDVK::StaticClass()));
}

UHotPointCameraRigDVK* UHotPointCameraRigDVK::Trouver(const APlayerController* Joueur)
{
	APlayerCameraManager* Camera = Joueur ? Joueur->PlayerCameraManager.Get() : nullptr;
	return Camera ? Cast<UHotPointCameraRigDVK>(Camera->FindCameraModifierByClass(UHotPointCameraRigDVK::StaticClass())) : nullptr;
}

int32 UHotPointCameraRigDVK::NombreModes()
{
	return UE_ARRAY_COUNT(HotPointCameraRigDVKPrive::Ordre);
}

EDVKCameraMode UHotPointCameraRigDVK::ModeNumero(int32 Index)
{
	return HotPointCameraRigDVKPrive::Ordre[FMath::Clamp(Index, 0, NombreModes() - 1)];
}

const TCHAR* UHotPointCameraRigDVK::NomMode(EDVKCameraMode Mode)
{
	switch (Mode)
	{
	case EDVKCameraMode::Back: return TEXT("poursuite");
	case EDVKCameraMode::BackStatic: return TEXT("poursuite fixe");
	case EDVKCameraMode::FarBack: return TEXT("éloignée");
	case EDVKCameraMode::GoPro: return TEXT("GoPro");
	case EDVKCameraMode::Eyes: return TEXT("yeux");
	case EDVKCameraMode::Dashboard: return TEXT("tableau de bord");
	case EDVKCameraMode::Hood: return TEXT("capot");
	case EDVKCameraMode::Bumper: return TEXT("pare-chocs");
	case EDVKCameraMode::Roof: return TEXT("toit");
	case EDVKCameraMode::SideSkirt: return TEXT("bas de caisse");
	default: return TEXT("?");
	}
}

EDVKCameraMode UHotPointCameraRigDVK::GetMode() const
{
	return ModeNumero(FMath::Max(IndexMode, 0));
}

const TCHAR* UHotPointCameraRigDVK::GetNomMode() const
{
	return EstEnService() ? NomMode(GetMode()) : TEXT("arrêt");
}

void UHotPointCameraRigDVK::ModeSuivant()
{
	IndexMode = IndexMode + 1 >= NombreModes() ? -1 : IndexMode + 1;
	bCoupureAFaire = true;
}

void UHotPointCameraRigDVK::Arreter()
{
	if (EstEnService())
	{
		IndexMode = -1;
		bCoupureAFaire = true;
	}
}

bool UHotPointCameraRigDVK::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	bVuePosee = false;
	// la vue saute (K : une autre vue du rig, l'arrêt ; C pendant le rig) : une coupure de caméra, à cette image seulement (ni
	// l'historique de l'anticrénelage ni le flou de mouvement ne mélangent l'ancienne vue à la nouvelle)
	if (bCoupureAFaire)
	{
		bCoupureAFaire = false;
		if (CameraOwner)
		{
			CameraOwner->SetGameCameraCutThisFrame();
		}
		++Coupures;
	}
	if (!EstEnService() || !CameraOwner)
	{
		return false;
	}
	// seulement le joueur de cette machine au volant d'une voiture du jeu qu'il regarde ; sinon la vue reste telle quelle
	APlayerController* Joueur = CameraOwner->GetOwningPlayerController();
	AHotPointVoiture* Voiture = Joueur ? Cast<AHotPointVoiture>(Joueur->GetPawn()) : nullptr;
	if (!Voiture || CameraOwner->GetViewTarget() != Voiture || !UHotPointPresentationDVK::EstConduiteIci(Voiture))
	{
		return false;
	}
	UHotPointPresentationDVK* Presentation = Voiture->GetPresentationDVK();
	bVuePosee = Presentation && Presentation->PoseRig(GetMode(), DeltaTime, InOutPOV);
	// toujours faux : les modificateurs suivants passent (PlayerCameraManager.cpp:302)
	return false;
}
