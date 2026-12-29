// L'animation des armes, écrite en C++ : voir HotPointAnimArmes.h

#include "Weapons/HotPointAnimArmes.h"
#include "Police/HotPointPoseSecours.h"
#include "Player/HotPointPersonnage.h"
#include "Prison/HotPointBlessure.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimationAsset.h"
#include "Animation/BlendSpace.h"
#include "AnimationRuntime.h"
#include "Weapons/HotPointArmes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"

const FName UHotPointAnimArmes::CreneauArmes(TEXT("Armes"));

namespace
{
	const FName CreneauDefaut(TEXT("DefaultSlot"));

	/** Le poids de la tenue de l'arme pour un os du haut du corps (0 : jambes et bassin) */
	float PoidsHaut(const FReferenceSkeleton& Ref, int32 IndexMaillage)
	{
		// on remonte jusqu'à la colonne : spine_01 à moitié, spine_02 aux trois quarts, au-dessus (bras, cou, tête) en entier
		int32 I = IndexMaillage;
		while (I != INDEX_NONE)
		{
			const FName Nom = Ref.GetBoneName(I);
			if (Nom == TEXT("spine_01"))
			{
				return I == IndexMaillage ? 0.4f : 1.f;
			}
			if (Nom == TEXT("spine_02") && I == IndexMaillage)
			{
				return 0.7f;
			}
			if (Nom == TEXT("pelvis") || Nom == TEXT("root"))
			{
				return 0.f;
			}
			I = Ref.GetParentIndex(I);
		}
		return 0.f;
	}
}

/** Le proxy : copié depuis l'instance au début de chaque mise à jour (fil du jeu), puis mis à jour et évalué sur le fil d'animation */
struct FHotPointAnimArmesProxy : public FAnimInstanceProxy
{
	explicit FHotPointAnimArmesProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	// copiés au début de la mise à jour
	TArray<FTransform> PoseSource;
	/** os du maillage animé → os du maillage source (-1 : absent) */
	TArray<int32> VersSource;
	TWeakObjectPtr<const USkeletalMesh> MaillageAnime;
	TWeakObjectPtr<const USkeletalMesh> MaillageSource;
	UAnimSequenceBase* Pose = nullptr;
	UBlendSpace* Visee = nullptr;
	float Poids = 0.f;
	float Tangage = 0.f;
	bool bHautSeulement = true;
	double TempsPose = 0.0;
	FVector ContactSecours = FVector(0., 75., 29.);
	float PoidsSecours = 0.f;
	float TempsSecours = 0.f;

	// tenus sur le fil d'animation
	struct FPoidsCreneau
	{
		float Creneau = 0.f;
		float Source = 1.f;
		float Total = 0.f;
	};
	FPoidsCreneau Armes;
	FPoidsCreneau Defaut;
	TArray<float> PoidsOs;
	TArray<FBlendSampleData> Echantillons;
	int32 TriangleCache = INDEX_NONE;
	int32 AxeTangage = -1;

	virtual void Initialize(UAnimInstance* InAnimInstance) override
	{
		FAnimInstanceProxy::Initialize(InAnimInstance);
		RegisterSlotNodeWithAnimInstance(UHotPointAnimArmes::CreneauArmes);
		RegisterSlotNodeWithAnimInstance(CreneauDefaut);
	}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
		const UHotPointAnimArmes* Instance = CastChecked<UHotPointAnimArmes>(InAnimInstance);
		if (Instance->Pose != Pose)
		{
			TempsPose = 0.0;
		}
		Pose = Instance->Pose;
		if (Instance->Visee != Visee)
		{
			Echantillons.Reset();
			TriangleCache = INDEX_NONE;
			AxeTangage = -1;
		}
		Visee = Instance->Visee;
		Poids = Instance->Poids;
		Tangage = Instance->Tangage;
		bHautSeulement = Instance->bHautSeulement;
		TempsPose += DeltaSeconds;

		// la pose du corps source (son animation a été évaluée avant : prérequis de tic posé par l'affichage des armes)
		PoseSource.Reset();
		USkeletalMeshComponent* Src = Instance->Source.Get();
		const USkeletalMeshComponent* Anime = InAnimInstance->GetSkelMeshComponent();
		// L’agent et le blessé sont déjà répliqués. Seul leur lien est transmis au début du soin.
		const AHotPointPersonnage* Agent = Cast<AHotPointPersonnage>(InAnimInstance->GetOwningActor());
		const UHotPointBlessure* Geste = Agent && Agent->GetMesh() == Anime ? Agent->GetBlessure() : nullptr;
		const ACharacter* Blesse = Geste ? Geste->GetCivilSecouru() : nullptr;
		const bool bSoigne = Blesse && Blesse->GetMesh() && !Geste->EstMort() && !Geste->EstATerre();
		if (bSoigne)
		{
			static const FName Thorax(TEXT("spine_03"));
			const FVector P = Anime->GetComponentTransform().InverseTransformPosition(Blesse->GetMesh()->GetSocketLocation(Thorax));
			// Tolérer les premières images de chute ou un squelette non rafraîchi hors champ.
			ContactSecours = FVector(FMath::Clamp(P.X, -24., 24.), FMath::Clamp(P.Y, 54., 96.), FMath::Clamp(P.Z + 8., 20., 32.));
		}
		if (bSoigne || PoidsSecours > 0.f)
		{
			PoidsSecours = FMath::FInterpConstantTo(PoidsSecours, bSoigne ? 1.f : 0.f, DeltaSeconds, bSoigne ? 2.4f : 4.f);
			TempsSecours = PoidsSecours > 0.f ? TempsSecours + DeltaSeconds : 0.f;
		}
		if (Src && Anime && Src->GetSkeletalMeshAsset() && Anime->GetSkeletalMeshAsset())
		{
			const TArrayView<const FTransform> Vue = Src->GetBoneSpaceTransformsView();
			PoseSource.Append(Vue.GetData(), Vue.Num());
			if (MaillageAnime.Get() != Anime->GetSkeletalMeshAsset() || MaillageSource.Get() != Src->GetSkeletalMeshAsset())
			{
				MaillageAnime = Anime->GetSkeletalMeshAsset();
				MaillageSource = Src->GetSkeletalMeshAsset();
				const FReferenceSkeleton& RefA = Anime->GetSkeletalMeshAsset()->GetRefSkeleton();
				const FReferenceSkeleton& RefS = Src->GetSkeletalMeshAsset()->GetRefSkeleton();
				VersSource.SetNum(RefA.GetNum());
				for (int32 I = 0; I < RefA.GetNum(); ++I)
				{
					VersSource[I] = RefS.FindBoneIndex(RefA.GetBoneName(I));
				}
			}
		}
	}

	virtual void UpdateAnimationNode(const FAnimationUpdateContext& InContext) override
	{
		GetSlotWeight(UHotPointAnimArmes::CreneauArmes, Armes.Creneau, Armes.Source, Armes.Total);
		UpdateSlotNodeWeight(UHotPointAnimArmes::CreneauArmes, Armes.Creneau, InContext.GetFinalBlendWeight());
		GetSlotWeight(CreneauDefaut, Defaut.Creneau, Defaut.Source, Defaut.Total);
		UpdateSlotNodeWeight(CreneauDefaut, Defaut.Creneau, InContext.GetFinalBlendWeight());
	}

	/** Le poids de chaque os (dans l'ordre de la pose compacte) pour la tenue du haut du corps */
	void PreparerPoidsOs(const FBoneContainer& Os, int32 NbOs)
	{
		if (PoidsOs.Num() == NbOs)
		{
			return;
		}
		PoidsOs.SetNumZeroed(NbOs);
		const FReferenceSkeleton& Ref = Os.GetReferenceSkeleton();
		for (int32 I = 0; I < NbOs; ++I)
		{
			PoidsOs[I] = PoidsHaut(Ref, Os.MakeMeshPoseIndex(FCompactPoseBoneIndex(I)).GetInt());
		}
	}

	/** Mélange `Dessus` sur `Dessous` : en entier, ou sur le haut du corps seulement, au poids donné */
	void Melanger(FPoseContext& Dessous, FPoseContext& Dessus, float P)
	{
		if (P <= ZERO_ANIMWEIGHT_THRESH)
		{
			return;
		}
		FPoseContext Resultat(Dessous);
		if (bHautSeulement)
		{
			const int32 NbOs = Dessous.Pose.GetNumBones();
			PreparerPoidsOs(Dessous.Pose.GetBoneContainer(), NbOs);
			TArray<float> Poids2;
			Poids2.SetNumUninitialized(NbOs);
			for (int32 I = 0; I < NbOs; ++I)
			{
				Poids2[I] = PoidsOs[I] * P;
			}
			FAnimationPoseData A(Dessous);
			FAnimationPoseData B(Dessus);
			FAnimationPoseData R(Resultat);
			FAnimationRuntime::BlendTwoPosesTogetherPerBone(A, B, Poids2, R);
		}
		else if (P >= 1.f - ZERO_ANIMWEIGHT_THRESH)
		{
			Resultat = Dessus;
		}
		else
		{
			FAnimationPoseData A(Dessous);
			FAnimationPoseData B(Dessus);
			FAnimationPoseData R(Resultat);
			FAnimationRuntime::BlendTwoPosesTogether(A, B, 1.f - P, R);
		}
		Dessous = Resultat;
	}

	/** Joue le créneau sur une pose (sans rien si aucun montage n'y joue) */
	void Creneau(FName Nom, const FPoidsCreneau& W, FPoseContext& Pose_)
	{
		if (W.Creneau <= ZERO_ANIMWEIGHT_THRESH)
		{
			return;
		}
		FPoseContext Sortie(Pose_);
		FAnimationPoseData Entree(Pose_);
		FAnimationPoseData Res(Sortie);
		SlotEvaluatePose(Nom, Entree, W.Source, Res, W.Creneau, W.Total);
		Pose_ = Sortie;
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		// 1. la base : la pose du corps source, os par os (sinon la pose de référence, déjà là)
		const FBoneContainer& Os = Output.Pose.GetBoneContainer();
		if (PoseSource.Num() > 0 && VersSource.Num() > 0)
		{
			for (FCompactPoseBoneIndex I : Output.Pose.ForEachBoneIndex())
			{
				const int32 IndexMaillage = Os.MakeMeshPoseIndex(I).GetInt();
				const int32 IndexSource = VersSource.IsValidIndex(IndexMaillage) ? VersSource[IndexMaillage] : INDEX_NONE;
				if (PoseSource.IsValidIndex(IndexSource))
				{
					Output.Pose[I] = PoseSource[IndexSource];
				}
			}
		}

		// 2. la tenue de l'arme (pose + visée verticale + créneau « Armes »), sur le haut du corps ou en entier
		if (Pose && Poids > ZERO_ANIMWEIGHT_THRESH)
		{
			FPoseContext Tenue(this);
			Tenue.ResetToRefPose();
			const double Duree = FMath::Max(0.001, static_cast<double>(Pose->GetPlayLength()));
			FAnimationPoseData DonneesTenue(Tenue);
			Pose->GetAnimationPose(DonneesTenue, FAnimExtractContext(FMath::Fmod(TempsPose, Duree), false, FDeltaTimeRecord(), true));
			if (Visee)
			{
				// l'axe du tangage : celui sur lequel les échantillons de la visée varient (haut, centre, bas)
				if (AxeTangage < 0)
				{
					float MinX = 0.f, MaxX = 0.f, MinY = 0.f, MaxY = 0.f;
					for (const FBlendSample& E : Visee->GetBlendSamples())
					{
						MinX = FMath::Min(MinX, static_cast<float>(E.SampleValue.X));
						MaxX = FMath::Max(MaxX, static_cast<float>(E.SampleValue.X));
						MinY = FMath::Min(MinY, static_cast<float>(E.SampleValue.Y));
						MaxY = FMath::Max(MaxY, static_cast<float>(E.SampleValue.Y));
					}
					AxeTangage = (MaxY - MinY) >= (MaxX - MinX) ? 1 : 0;
				}
				const FVector Entree = AxeTangage == 1 ? FVector(0.0, Tangage, 0.0) : FVector(Tangage, 0.0, 0.0);
				if (Visee->GetSamplesFromBlendInput(Entree, Echantillons, TriangleCache, false))
				{
					FPoseContext Additif(this, true);
					Additif.ResetToAdditiveIdentity();
					Visee->GetAnimationPose(Echantillons, TArrayView<FPoseLink>(), FAnimExtractContext(), Additif);
					FAnimationPoseData DonneesAdditif(Additif);
					FAnimationRuntime::AccumulateMeshSpaceRotationAdditiveToLocalPose(DonneesTenue, DonneesAdditif, 1.f);
				}
			}
			Creneau(UHotPointAnimArmes::CreneauArmes, Armes, Tenue);
			Melanger(Output, Tenue, Poids);
		}
		else if (Armes.Creneau > ZERO_ANIMWEIGHT_THRESH)
		{
			// aucune tenue (couteau vu des autres) : le geste joue sur la base, haut du corps seulement
			FPoseContext Geste(this);
			Geste = Output;
			Creneau(UHotPointAnimArmes::CreneauArmes, Armes, Geste);
			Melanger(Output, Geste, 1.f);
		}

		// 3. les gestes des blessés (S5) par-dessus tout, sur tout le corps
		Creneau(CreneauDefaut, Defaut, Output);
		if (PoidsSecours > ZERO_ANIMWEIGHT_THRESH)
		{
			HotPointPoseSecours::Appliquer(Output.Pose, ContactSecours, FMath::SmoothStep(0.f, 1.f, PoidsSecours), TempsSecours);
		}
		return true;
	}
};

FAnimInstanceProxy* UHotPointAnimArmes::CreateAnimInstanceProxy()
{
	return new FHotPointAnimArmesProxy(this);
}

void UHotPointAnimArmes::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FHotPointAnimArmesProxy*>(InProxy);
}

void UHotPointAnimArmes::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	// les gestes se jouent sur place : c'est le serveur qui déplace le personnage (comme les gestes de S5)
	RootMotionMode = ERootMotionMode::IgnoreRootMotion;
}

void UHotPointAnimArmes::DefinirTenue(UAnimSequenceBase* InPose, UBlendSpace* InVisee, float InPoidsCible)
{
	if (InPose)
	{
		Pose = InPose;
		Visee = InVisee;
	}
	PoidsCible = InPose ? FMath::Clamp(InPoidsCible, 0.f, 1.f) : 0.f;
}

void UHotPointAnimArmes::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	// un corps qui n'a pas d'armes (la vitrine de création du personnage copie la classe d'animation du joueur) : on lui fait son
	// corps source caché, avec l'animation d'origine du mannequin, pour qu'il marche et respire comme avant
	USkeletalMeshComponent* Corps = GetSkelMeshComponent();
	if (!Source.IsValid() && bHautSeulement && !bSourceCherchee && Corps && Corps->GetOwner() && !UHotPointArmes::De(Corps->GetOwner()))
	{
		bSourceCherchee = true;
		if (UClass* Origine = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C")))
		{
			USkeletalMeshComponent* Cache = NewObject<USkeletalMeshComponent>(Corps->GetOwner());
			Cache->SetupAttachment(Corps->GetAttachParent());
			Cache->SetRelativeTransform(Corps->GetRelativeTransform());
			Cache->SetSkeletalMeshAsset(Corps->GetSkeletalMeshAsset());
			Cache->SetAnimInstanceClass(Origine);
			Cache->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			Cache->SetVisibility(false);
			Cache->SetHiddenInGame(true);
			Cache->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Cache->RegisterComponent();
			Corps->AddTickPrerequisiteComponent(Cache);
			Source = Cache;
		}
	}
	Poids = FMath::FInterpConstantTo(Poids, PoidsCible, DeltaSeconds, VitesseTenue);
	if (Poids <= 0.f && PoidsCible <= 0.f)
	{
		Pose = nullptr;
		Visee = nullptr;
	}
}
