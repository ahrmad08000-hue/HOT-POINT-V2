// La caméra de la voiture (la caméra 20/20) : voir HotPointCameraVoiture.h

#include "Vehicles/Voiture/HotPointCameraVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Camera/PlayerCameraManager.h"
#include "Player/HotPointJoueurPack.h"
#include "UI/HotPointMenusPack.h"
#include "UI/HotPointOptionsTC4.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"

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
	Reglages.TangageHautDeg = 82.f;
	Reglages.TangageBasDeg = 24.f;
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
	Orbite = {};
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

	// Le regard reste libre à l’arrêt et en marche arrière. Les menus gardent la priorité.
	float X = 0.f, Y = 0.f, Zoom = 0.f;
	bool bRecentrer = false;
	FHotPointReglagesCameraLibre Reglages = ReglagesSouris();
	Reglages.SensibiliteDeg *= HotPointReglages::Sensibilite();
	if (!Joueur->bShowMouseCursor && !Joueur->IsLookInputIgnored() && !UHotPointMenusPack::EstOuvert(Joueur->GetWorld()))
	{
		Joueur->GetInputMouseDelta(X, Y);
		const auto Axe = [Joueur, DeltaTime](const FKey& Cle)
		{
			const float Brut = Joueur->PlayerInput ? Joueur->PlayerInput->GetRawKeyValue(Cle) : 0.f;
			const float Course = FMath::Clamp((FMath::Abs(Brut) - 0.18f) / 0.82f, 0.f, 1.f);
			return FMath::Sign(Brut) * Course * Course * 125.f * DeltaTime;
		};
		X += Axe(EKeys::Gamepad_RightX);
		Y += Axe(EKeys::Gamepad_RightY);
		if (HotPointReglages::InverserVertical()) { Y = -Y; }
		Zoom = Joueur->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
		bRecentrer = Joueur->WasInputKeyJustPressed(EKeys::MiddleMouseButton) ||
			Joueur->WasInputKeyJustPressed(EKeys::Gamepad_RightThumbstick);
	}

	// le cap visé : le nez, une part de la trajectoire, la souris ; puis un seul retard (plus long quand l'arrière glisse)
	const float Stabilite = FMath::SmoothStep(6.f, 26.f, FMath::Abs(EcartTrajectoire));
	const float Part = PartTrajectoire(KmhAvant, KmhHorizontal) * HotPointOptionsTC4::Suivi()
		* (1.f + 0.75f * Stabilite) * (1.f - FMath::SmoothStep(60.f, 90.f, FMath::Abs(EcartTrajectoire)));
	const float LacetVise = CapVoiture + FMath::Clamp(Part * EcartTrajectoire, -32.f, 32.f);
	const float Glisse = KmhHorizontal > 10.f && KmhAvant > 0.f ? FMath::Abs(EcartTrajectoire) : 0.f;
	const float Retard = FMath::Lerp(RetardS, 0.18f, FMath::SmoothStep(GlisseDebutDeg, GlissePleineDeg, Glisse));
	const float Echelle = HotPointReglages::ChampDeVision() / HotPointReglages::ChampDefaut;
	const float ChampVise = Echelle * (ChampArretDeg + HotPointOptionsTC4::Camera() *
		(ChampVoulu(KmhHorizontal) - ChampArretDeg + (Voiture->GetTableau().bTurbo ? 2.f : 0.f)));
	if (!bInitialise)
	{
		LacetAffiche = LacetVise;
		ChampAffiche = ChampVise;
		bInitialise = true;
	}
	else
	{
		const float PartPas = 1.f - FMath::Exp(-DeltaTime / Retard);
		if (!Orbite.bLibre || bRecentrer)
		{
			LacetAffiche = FRotator::NormalizeAxis(LacetAffiche + FMath::FindDeltaAngleDegrees(LacetAffiche, LacetVise) * PartPas);
		}
		ChampAffiche = FMath::Lerp(ChampAffiche, ChampVise, 1.f - FMath::Exp(-LissageChamp * DeltaTime));
	}

	// la place : un pivot au-dessus du sol sous le centre de la voiture (HauteurSolCm), la caméra à la demi-longueur de la voiture
	// + ReculArriereM de ce pivot ; la souris la fait tourner autour
	const FVector Centre = Voiture->GetActorTransform().TransformPositionNoScale(Voiture->GetSolSousCentreLocal());
	const FVector Pivot = Centre + FVector(0.f, 0.f, HauteurSolCm);
	// Le retard ne concerne que le véhicule. La main commande directement le tour de caisse.
	const float LacetCamera = Orbite.Actualiser(DeltaTime, LacetAffiche, X, Y, Zoom, bRecentrer, Reglages);
	const FRotator Bras(-Orbite.Regard.GetTangageDeg(), LacetCamera, 0.f);
	const float Distance = Voiture->GetDemiLongueurCm() + Orbite.ReculCm;
	const FVector AxeBras = Bras.Vector();
	float Libre = Distance;

	// pas à travers les murs : la caméra s'arrête devant l'obstacle (la voiture et ce qui y est attaché sont ignorés)
	if (UWorld* Monde = Voiture->GetWorld())
	{
		FCollisionQueryParams Parametres(SCENE_QUERY_STAT(HotPointCameraVoiture), false, Voiture);
		TArray<AActor*> Attaches;
		Voiture->GetAttachedActors(Attaches, true, true);
		Parametres.AddIgnoredActors(Attaches);
		FHitResult Obstacle;
		if (Monde->SweepSingleByChannel(Obstacle, Pivot, Pivot - AxeBras * Distance, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(RayonSonde), Parametres))
		{
			Libre = Obstacle.bStartPenetrating ? 0.f : Distance * Obstacle.Time;
		}
	}

	InOutPOV.Location = Pivot - AxeBras * Orbite.ReculDisponible(DeltaTime, Distance, Libre);
	InOutPOV.Rotation = FRotator(Bras.Pitch - PlongeeDeg, LacetCamera, 0.f);
	InOutPOV.FOV = ChampAffiche;
	InOutPOV.PostProcessBlendWeight = 1.f;
	InOutPOV.PostProcessSettings.bOverride_MotionBlurAmount = true;
	InOutPOV.PostProcessSettings.MotionBlurAmount = 0.15f * FMath::SmoothStep(42.f, 240.f, KmhHorizontal);
	float Sens = 0.f;
	const float Impact = Voiture->ImpactTC4(Sens) * HotPointOptionsTC4::Secousses();
	if (Impact > 0.f)
	{
		const double Phase = Voiture->GetWorld()->GetTimeSeconds() * 63.;
		InOutPOV.Rotation.Pitch += FMath::Sin(Phase) * Impact * 0.75;
		InOutPOV.Rotation.Yaw += FMath::Cos(Phase * 0.79) * Impact * Sens * 1.;
	}
	bEnService = true;
	return false;
}
