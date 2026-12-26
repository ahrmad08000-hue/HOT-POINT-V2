// La caméra de la voiture (la caméra 20/20) : voir HotPointCameraVoiture.h

#include "Vehicles/Voiture/HotPointCameraVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Camera/PlayerCameraManager.h"
#include "Player/HotPointJoueurPack.h"
#include "UI/HotPointMenusPack.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace HotPointCameraVoiturePrive
{
	/** Lissage du champ de vision [1/s] et rayon de la sonde anti-mur [cm] */
	constexpr float LissageChamp = 3.f;
	constexpr float RayonSonde = 12.f;
	/** Glisse de l'arrière [degrés] où le retard commence à s'allonger, et où il est plein */
	constexpr float GlisseDebutDeg = 6.f;
	constexpr float GlissePleineDeg = 12.f;
}

FHotPointReglagesCameraLibre HotPointCameraVoitureCalcul::ReglagesSouris()
{
	FHotPointReglagesCameraLibre Reglages;
	Reglages.SensibiliteDeg = 1.52f;
	Reglages.AttenteS = 3.5f;
	Reglages.RetourS = 0.55f;
	Reglages.TangageHautDeg = 40.f;
	Reglages.TangageBasDeg = 8.f;
	return Reglages;
}

UHotPointCameraVoiture* UHotPointCameraVoiture::Assurer(APlayerController* Joueur)
{
	APlayerCameraManager* Camera = Joueur ? Joueur->PlayerCameraManager.Get() : nullptr;
	if (!Camera)
	{
		return nullptr;
	}
	if (UHotPointCameraVoiture* Existant = Cast<UHotPointCameraVoiture>(Camera->FindCameraModifierByClass(UHotPointCameraVoiture::StaticClass())))
	{
		return Existant;
	}
	return Cast<UHotPointCameraVoiture>(Camera->AddNewCameraModifier(UHotPointCameraVoiture::StaticClass()));
}

void UHotPointCameraVoiture::Reinitialiser()
{
	Souris.Reinitialiser();
	bInitialise = false;
	VoitureSuivie.Reset();
}

bool UHotPointCameraVoiture::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	using namespace HotPointCameraVoiturePrive;
	using namespace HotPointCameraVoitureCalcul;

	APlayerController* Joueur = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
	AHotPointVoiture* Voiture = Joueur ? Cast<AHotPointVoiture>(Joueur->GetPawn()) : nullptr;
	if (!Voiture || !Voiture->IsLocallyControlled())
	{
		if (bInitialise)
		{
			Reinitialiser();
		}
		bEnService = false;
		return false;
	}
	if (Voiture != VoitureSuivie.Get())
	{
		Reinitialiser();
		VoitureSuivie = Voiture;
	}

	// vitesses et caps [km/h, degrés]
	const FVector Vitesse = Voiture->GetVelocity();
	const float KmhHorizontal = static_cast<float>(Vitesse.Size2D()) * 0.036f;
	const float KmhAvant = Voiture->GetVitesseKmh();
	const float CapVoiture = static_cast<float>(Voiture->GetActorRotation().Yaw);
	const float CapTrajectoire = KmhHorizontal > 1.f ? FMath::RadiansToDegrees(static_cast<float>(FMath::Atan2(Vitesse.Y, Vitesse.X))) : CapVoiture;
	const float EcartTrajectoire = FMath::FindDeltaAngleDegrees(CapVoiture, CapTrajectoire);

	// Même délai à l'arrêt, en marche arrière et en roulant. Les menus suspendent le délai.
	if (!Joueur->bShowMouseCursor && !Joueur->IsLookInputIgnored() && !UHotPointMenusPack::EstOuvert(Joueur->GetWorld()))
	{
		float X = 0.f, Y = 0.f;
		Joueur->GetInputMouseDelta(X, Y);
		FHotPointReglagesCameraLibre Reglages = ReglagesSouris();
		Reglages.SensibiliteDeg *= HotPointReglages::Sensibilite();
		Souris.MettreAJour(DeltaTime, X, HotPointReglages::InverserVertical() ? -Y : Y, true, Reglages);
	}

	// le cap visé : le nez, une part de la trajectoire, la souris ; puis un seul retard (plus long quand l'arrière glisse)
	const float Part = PartTrajectoire(KmhAvant, KmhHorizontal);
	const float LacetVise = CapVoiture + Part * EcartTrajectoire;
	const float Glisse = KmhHorizontal > 10.f && KmhAvant > 0.f ? FMath::Abs(EcartTrajectoire) : 0.f;
	const float Retard = FMath::Lerp(RetardS, RetardGlisseS, FMath::SmoothStep(GlisseDebutDeg, GlissePleineDeg, Glisse));
	const float ChampVise = ChampVoulu(KmhAvant);
	if (!bInitialise)
	{
		LacetAffiche = LacetVise;
		ChampAffiche = ChampVise;
		bInitialise = true;
	}
	else
	{
		const float PartPas = FMath::Clamp(DeltaTime / FMath::Max(Retard, 0.01f), 0.f, 1.f);
		LacetAffiche = FRotator::NormalizeAxis(LacetAffiche + FMath::FindDeltaAngleDegrees(LacetAffiche, LacetVise) * PartPas);
		ChampAffiche = FMath::FInterpTo(ChampAffiche, ChampVise, DeltaTime, LissageChamp);
	}

	// la place : un pivot au-dessus du sol sous le centre de la voiture (HauteurSolCm), la caméra à la demi-longueur de la voiture
	// + ReculArriereM de ce pivot ; la souris la fait tourner autour
	const FVector Centre = Voiture->GetActorTransform().TransformPositionNoScale(Voiture->GetSolSousCentreLocal());
	const FVector Pivot = Centre + FVector(0.f, 0.f, HauteurSolCm);
	// Le retard ne concerne que le véhicule. La main commande directement le tour de caisse.
	const float LacetCamera = FRotator::NormalizeAxis(LacetAffiche + Souris.GetLacetDeg());
	const FRotator Bras(-Souris.GetTangageDeg(), LacetCamera, 0.f);
	FVector Place = Pivot - Bras.Vector() * (Voiture->GetDemiLongueurCm() + ReculArriereM * 100.f);

	// pas à travers les murs : la caméra s'arrête devant l'obstacle (la voiture et ce qui y est attaché sont ignorés)
	if (UWorld* Monde = Voiture->GetWorld())
	{
		FCollisionQueryParams Parametres(SCENE_QUERY_STAT(HotPointCameraVoiture), false, Voiture);
		TArray<AActor*> Attaches;
		Voiture->GetAttachedActors(Attaches, true, true);
		Parametres.AddIgnoredActors(Attaches);
		FHitResult Obstacle;
		if (Monde->SweepSingleByChannel(Obstacle, Pivot, Place, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(RayonSonde), Parametres)
			&& !Obstacle.bStartPenetrating)
		{
			Place = Obstacle.Location;
		}
	}

	InOutPOV.Location = Place;
	InOutPOV.Rotation = FRotator(Bras.Pitch - PlongeeDeg, LacetCamera, 0.f);
	InOutPOV.FOV = ChampAffiche;
	bEnService = true;
	return false;
}
