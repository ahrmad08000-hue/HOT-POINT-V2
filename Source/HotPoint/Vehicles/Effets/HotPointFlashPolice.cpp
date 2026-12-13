// Le flash à l'écran quand la police est proche : voir HotPointFlashPolice.h

#include "Vehicles/Effets/HotPointFlashPolice.h"
#include "Vehicles/Effets/HotPointEffetsCalcul.h"
#include "Vehicles/Effets/HotPointEffetsVoiture.h"
#include "Vehicles/Effets/HotPointTracesPneus.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Scene.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace HotPointFlashPolicePrive
{
	/** Place dans la chaîne des modificateurs : après la 20/20 (127) et les caméras du pack (130) ; il ne touche pas au point de vue */
	constexpr uint8 Priorite = 131;
	/** Le mélange remplace ce qui est en dessous en entier (poids), comme PoliceFlashInstance dans le pack (poids 1,0) */
	constexpr float Poids = 1.f;

	/** Paramètres de M_FlashPolice */
	const FName ParamForce(TEXT("Force"));
	const FName ParamCouleur(TEXT("Couleur"));
	const FName ParamRayonMasque(TEXT("RayonMasque"));
	const FName ParamDensiteMasque(TEXT("DensiteMasque"));
	const FName ParamVitesse(TEXT("Vitesse"));
}

UHotPointFlashPolice::UHotPointFlashPolice(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Priority = HotPointFlashPolicePrive::Priorite;
}

UHotPointFlashPolice* UHotPointFlashPolice::Assurer(APlayerController* Joueur)
{
	APlayerCameraManager* Camera = Joueur ? Joueur->PlayerCameraManager.Get() : nullptr;
	if (!Camera)
	{
		return nullptr;
	}
	if (UHotPointFlashPolice* Existant = Cast<UHotPointFlashPolice>(Camera->FindCameraModifierByClass(UHotPointFlashPolice::StaticClass())))
	{
		return Existant;
	}
	return Cast<UHotPointFlashPolice>(Camera->AddNewCameraModifier(UHotPointFlashPolice::StaticClass()));
}

UHotPointFlashPolice* UHotPointFlashPolice::Trouver(const APlayerController* Joueur)
{
	APlayerCameraManager* Camera = Joueur ? Joueur->PlayerCameraManager.Get() : nullptr;
	return Camera ? Cast<UHotPointFlashPolice>(Camera->FindCameraModifierByClass(UHotPointFlashPolice::StaticClass())) : nullptr;
}

bool UHotPointFlashPolice::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	using namespace HotPointFlashPolicePrive;
	Force = 0.f;
	bApplique = false;

	// la voiture que ce joueur conduit, la force calculée par son composant d'effets (0 à pied, sans effets, ou loin de la police)
	APlayerController* Joueur = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
	const AHotPointVoiture* Voiture = Joueur ? Cast<AHotPointVoiture>(Joueur->GetPawn()) : nullptr;
	const UHotPointEffetsVoiture* Effets = Voiture && Voiture->IsLocallyControlled() ? Voiture->GetEffets() : nullptr;
	if (!Effets || !Effets->EstPret())
	{
		return false;
	}
	Force = Effets->GetForceFlash();
	if (Force <= 0.f)
	{
		return false;
	}
	const FHotPointLigneEffets& E = Effets->GetReglages();
	const FLinearColor Couleur = HotPointEffetsCalcul::CouleurGyrophare(E);
	const UHotPointTracesPneus* Monde = UHotPointTracesPneus::Get(Voiture);
	UMaterialInterface* Matiere = Monde ? Monde->GetMatiereFlash() : nullptr;

	FPostProcessSettings Reglages;
	bAvecMatiere = Matiere != nullptr;
	if (bAvecMatiere)
	{
		// M_FlashPolice : sa force (le reste vient de Data/Effets.csv), dans les mélanges pondérés, poids 1
		if (!MatiereDynamique || MatiereDynamique->Parent != Matiere)
		{
			MatiereDynamique = UMaterialInstanceDynamic::Create(Matiere, this);
		}
		if (!MatiereDynamique)
		{
			return false;
		}
		MatiereDynamique->SetScalarParameterValue(ParamForce, Force);
		MatiereDynamique->SetVectorParameterValue(ParamCouleur, Couleur);
		MatiereDynamique->SetScalarParameterValue(ParamRayonMasque, E.flash_masque_rayon);
		MatiereDynamique->SetScalarParameterValue(ParamDensiteMasque, E.flash_masque_densite);
		MatiereDynamique->SetScalarParameterValue(ParamVitesse, E.flash_vitesse);
		Reglages.WeightedBlendables.Array.Add(FWeightedBlendable(Poids, MatiereDynamique));
	}
	else
	{
		// repli sans asset : l'image teintée vers la couleur des gyrophares
		Reglages.bOverride_SceneColorTint = true;
		Reglages.SceneColorTint = FMath::Lerp(FLinearColor::White, Couleur, FMath::Clamp(Force * E.flash_masque_densite, 0.f, 1.f));
	}
	// le gestionnaire de caméra vide ces mélanges à chaque image (ApplyCameraModifiers) ; le point de vue n'est pas touché
	CameraOwner->AddCachedPPBlend(Reglages, Poids);
	bApplique = true;
	return false;
}
