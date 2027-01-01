#include "Weapons/HotPointBrasMelee.h"

#include "Animation/AnimSequenceBase.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointJoueurPack.h"
#include "GameFramework/PlayerController.h"

namespace
{
	/** Le corps debout vu depuis son œil (avant, droite, haut, cm), mesuré en jeu le 31/12 */
	const FVector CorpsVuDeLOeil(-9.f, 0.f, -165.f);
	/** La pose tenue devant l'œil (bras tendus, mains au milieu), son réglage, et le point des épaules autour duquel elle tourne */
	const TCHAR* const Pose = TEXT("/Game/Characters/Mannequins/Anims/Pistol/MF_Pistol_Idle_ADS.MF_Pistol_Idle_ADS");
	const FVector Recul(6.f, 0.f, 5.f), Epaules(-13.f, 0.f, -26.f);
	/** Les bras montent en MonteeS, redescendent en DescenteS ; hors du geste ils sont SousEcranCm plus bas, donc hors de l'écran */
	constexpr float MonteeS = 0.08f, DescenteS = 0.14f, SousEcranCm = 45.f;
}

UHotPointBrasMelee::UHotPointBrasMelee()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	// après la caméra de l'image : sinon les bras traînent d'une image quand il tourne la tête
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	CastShadow = false;
	bReceivesDecals = false;
	bOnlyOwnerSee = true;
	VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	SetVisibleFlag(false);
}

void UHotPointBrasMelee::Habiller(const USkeletalMeshComponent* Corps)
{
	if (!Corps || GetSkeletalMeshAsset() == Corps->GetSkeletalMeshAsset()) { return; }
	SetSkeletalMeshAsset(Corps->GetSkeletalMeshAsset());
	for (int32 i = 0; i < Corps->GetNumMaterials(); ++i) { SetMaterial(i, Corps->GetMaterial(i)); }
	// les bras seuls : la tête et les jambes n'entrent jamais dans sa vue
	for (const TCHAR* Os : { TEXT("neck_01"), TEXT("thigh_l"), TEXT("thigh_r") }) { HideBoneByName(FName(Os), PBO_None); }
	if (UAnimSequenceBase* A = LoadObject<UAnimSequenceBase>(nullptr, Pose))
	{
		SetAnimationMode(EAnimationMode::AnimationSingleNode);
		PlayAnimation(A, false);
		SetPlayRate(0.f);
		SetPosition(0.f, false);
	}
}

void UHotPointBrasMelee::Jouer(const FHotPointGesteBras& G, float DureeS)
{
	if (bSequence)
	{
		if (UAnimSequenceBase* A = LoadObject<UAnimSequenceBase>(nullptr, Pose)) PlayAnimation(A, false);
		SetPlayRate(0.f);
		SetPosition(0.f, false);
		bSequence = false;
	}
	Geste = G;
	Duree = FMath::Max(DureeS, MonteeS + DescenteS);
	Temps = Arret = ArretVoulu = 0.f;
	for (const TCHAR* Os : { TEXT("clavicle_l"), TEXT("clavicle_r") })
	{
		if (G.Cache == FName(Os)) { HideBoneByName(FName(Os), PBO_None); }
		else { UnHideBoneByName(FName(Os)); }
	}
	SetVisibility(true);
	SetComponentTickEnabled(true);
	Placer();
}

void UHotPointBrasMelee::JouerSequence(UAnimSequenceBase* Sequence, float Age, float DureeS)
{
	if (!Sequence || DureeS <= Age) return;
	bSequence = true;
	LongueurSequence = Sequence->GetPlayLength();
	Temps = Age;
	Duree = DureeS;
	Arret = ArretVoulu = 0.f;
	UnHideBoneByName(TEXT("clavicle_l"));
	UnHideBoneByName(TEXT("clavicle_r"));
	PlayAnimation(Sequence, false);
	SetPlayRate(0.f);
	SetVisibility(true);
	SetComponentTickEnabled(true);
	Placer();
}

void UHotPointBrasMelee::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction)
{
	if (Arret > 0.f) { Arret -= Delta; }
	else
	{
		Temps += Delta;
		// l'arrêt tombe au moment du contact ; une réponse tardive du serveur ne fige pas la fin du geste
		if (ArretVoulu > 0.f && Temps >= 0.28f * Duree)
		{
			if (Temps <= 0.65f * Duree) { Arret = ArretVoulu; }
			ArretVoulu = 0.f;
		}
	}
	const auto* Joueur = Cast<AHotPointJoueurFPS>(GetOwner());
	if (Temps >= Duree || (bSequence && (!Joueur || !Joueur->IsLocallyControlled() || Joueur->CaseFPS() >= 0
		|| !HotPointReglages::VuePremierePersonne())))
	{
		SetVisibility(false);
		SetComponentTickEnabled(false);
		return;
	}
	Placer();
	Super::TickComponent(Delta, Type, Fonction);
}

void UHotPointBrasMelee::Placer()
{
	const APawn* P = Cast<APawn>(GetOwner());
	const APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
	if (!PC || !PC->PlayerCameraManager) { return; }
	float Cache = 0.f;
	if (Temps < MonteeS) { Cache = FMath::Square(1.f - Temps / MonteeS); }              // arrive vite puis se pose
	else if (Temps > Duree - DescenteS) { Cache = FMath::SmoothStep(0.f, 1.f, (Temps - Duree + DescenteS) / DescenteS); }
	if (bSequence)
	{
		if (!P->IsLocallyControlled()) { SetVisibility(false); return; }
		SetPosition(LongueurSequence * Temps / Duree, false);
		// Suivre la base du cou pour que la flexion du buste n'envoie pas les bras sous la caméra.
		const FVector Cou = GetSocketTransform(TEXT("spine_05"), RTS_Component).GetLocation();
		const FQuat Axe = FRotator(0.f, -90.f, 0.f).Quaternion();
		const FVector Reperage = FVector(-17., 0., -17. - Cache * SousEcranCm) - Axe.RotateVector(Cou);
		SetWorldTransform(FTransform(Axe, Reperage) * FTransform(PC->PlayerCameraManager->GetCameraRotation(), PC->PlayerCameraManager->GetCameraLocation()));
		return;
	}
	// de 20 % à 65 % du geste : de la préparation au contact puis à la fin du mouvement (l'arrêt à l'impact tombe dedans)
	const float Avance = 2.f * FMath::SmoothStep(0.2f, 0.65f, Temps / Duree);
	const int32 De = Avance < 1.f ? 0 : 1;
	const float Part = FMath::Clamp(Avance - De, 0.f, 1.f);
	const FQuat Tour = FQuat::Slerp(Geste.Tour[De].Quaternion(), Geste.Tour[De + 1].Quaternion(), Part);
	const FVector Pas = FMath::Lerp(Geste.Pas[De], Geste.Pas[De + 1], Part);
	const FTransform Oeil(FRotator(0.f, -90.f, 0.f), CorpsVuDeLOeil + Recul - FVector(0.f, 0.f, Cache * SousEcranCm));
	const FTransform Mouvement = FTransform(-Epaules) * FTransform(Tour, Epaules + Pas);
	SetWorldTransform(Oeil * Mouvement * FTransform(PC->PlayerCameraManager->GetCameraRotation(), PC->PlayerCameraManager->GetCameraLocation()));
}
