// L'affichage des armes d'un personnage : voir HotPointArmesVisuel.h

#include "Weapons/HotPointArmesVisuel.h"
#include "Personnages/HotPointAssemblage.h"
#include "Weapons/HotPointAnimArmes.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointSante.h"
#include "Weapons/HotPointViseur.h"
#include "Data/HotPointTablesJeu.h"
#include "Player/HotPointPersonnage.h"
#include "Prison/HotPointBlessure.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/BlendSpace.h"
#include "AnimationRuntime.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraDataInterfaceArrayFunctionLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

namespace
{
	const FName EtiquetteArmes(TEXT("HotPointArmes"));

	/** Une famille d'arme vue par l'animation : un pistolet se tient d'une main avancée, un fusil épaulé */
	bool EstFamilleFeu(FName Famille)
	{
		return Famille == TEXT("PISTOLET") || Famille == TEXT("FUSIL");
	}

	void PreparerComposantArme(UPrimitiveComponent* C)
	{
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetGenerateOverlapEvents(false);
		C->ComponentTags.AddUnique(EtiquetteArmes);
	}
}

UHotPointArmesVisuel::UHotPointArmesVisuel()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	SetIsReplicatedByDefault(false);
}

ACharacter* UHotPointArmesVisuel::Perso() const
{
	return Cast<ACharacter>(GetOwner());
}

UHotPointArmes* UHotPointArmesVisuel::Armes() const
{
	return UHotPointArmes::De(GetOwner());
}

bool UHotPointArmesVisuel::EstJoueurLocal() const
{
	const APawn* Pion = Cast<APawn>(GetOwner());
	return Pion && Pion->IsLocallyControlled() && Pion->IsPlayerControlled();
}

UCameraComponent* UHotPointArmesVisuel::Camera() const
{
	if (const AHotPointPersonnage* P = Cast<AHotPointPersonnage>(GetOwner()))
	{
		return P->GetCamera();
	}
	return GetOwner() ? GetOwner()->FindComponentByClass<UCameraComponent>() : nullptr;
}

template <typename T>
T* UHotPointArmesVisuel::Charger(const FString& Chemin)
{
	if (Chemin.IsEmpty())
	{
		return nullptr;
	}
	if (TWeakObjectPtr<UObject>* Trouve = Cache.Find(Chemin))
	{
		if (Trouve->IsValid())
		{
			return Cast<T>(Trouve->Get());
		}
	}
	if (Introuvables.Contains(Chemin))
	{
		return nullptr;
	}
	UObject* Objet = LoadObject<UObject>(nullptr, *Chemin, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Objet)
	{
		Introuvables.Add(Chemin);
		UE_LOG(LogHotPoint, Warning, TEXT("Armes : asset introuvable '%s' (Data/Armes_*.csv)"), *Chemin);
		return nullptr;
	}
	Cache.Add(Chemin, Objet);
	Garde.AddUnique(Objet);
	return Cast<T>(Objet);
}

void UHotPointArmesVisuel::BeginPlay()
{
	Super::BeginPlay();
	PreparerCorps();
	Lumiere = NewObject<UPointLightComponent>(GetOwner(), TEXT("ArmesEclairLumiere"));
	Lumiere->SetupAttachment(GetOwner()->GetRootComponent());
	Lumiere->SetIntensity(0.f);
	Lumiere->SetCastShadows(false);
	Lumiere->SetVisibility(false);
	Lumiere->RegisterComponent();
}

void UHotPointArmesVisuel::EndPlay(const EEndPlayReason::Type Raison)
{
	if (Viseur.IsValid())
	{
		UWorld* Monde = GetWorld();
		if (Monde && Monde->GetGameViewport() && JoueurViseur.IsValid())
		{
			Monde->GetGameViewport()->RemoveViewportWidgetForPlayer(JoueurViseur.Get(), Viseur.ToSharedRef());
		}
		Viseur.Reset();
	}
	// la vue première personne de la caméra rendue telle quelle
	if (bChampModifie)
	{
		if (UCameraComponent* Cam = Camera())
		{
			Cam->SetFieldOfView(ChampBase);
		}
	}
	Super::EndPlay(Raison);
}

// ============================================================================================================
// Le corps vu des autres : l'animation copiée d'un corps caché, la tenue de l'arme par-dessus
// ============================================================================================================

void UHotPointArmesVisuel::PreparerCorps()
{
	ACharacter* P = Perso();
	USkeletalMeshComponent* Corps = P ? P->GetMesh() : nullptr;
	if (!Corps || CorpsSource)
	{
		return;
	}
	ClasseOrigine = Corps->GetAnimClass();
	if (!ClasseOrigine || ClasseOrigine == UHotPointAnimArmes::StaticClass())
	{
		ClasseOrigine = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"));
	}
	CorpsSource = NewObject<USkeletalMeshComponent>(GetOwner(), TEXT("ArmesCorpsSource"));
	CorpsSource->SetupAttachment(Corps->GetAttachParent());
	CorpsSource->SetRelativeTransform(Corps->GetRelativeTransform());
	CorpsSource->SetSkeletalMeshAsset(Corps->GetSkeletalMeshAsset());
	CorpsSource->SetAnimInstanceClass(ClasseOrigine);
	CorpsSource->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	CorpsSource->bEnableUpdateRateOptimizations = false;
	CorpsSource->SetVisibility(false);
	CorpsSource->SetHiddenInGame(true);
	CorpsSource->SetCastShadow(false);
	PreparerComposantArme(CorpsSource);
	CorpsSource->RegisterComponent();

	Corps->SetAnimInstanceClass(UHotPointAnimArmes::StaticClass());
	Corps->AddTickPrerequisiteComponent(CorpsSource);
}

void UHotPointArmesVisuel::MettreAJourAnimations(float Dt)
{
	ACharacter* P = Perso();
	UHotPointArmes* A = Armes();
	USkeletalMeshComponent* Corps = P ? P->GetMesh() : nullptr;
	if (!Corps || !A || !CorpsSource)
	{
		return;
	}
	// quelqu'un a remis une autre animation au corps (apparence, gestes) : elle devient celle du corps caché, la nôtre reprend le corps
	if (Corps->GetAnimClass() != UHotPointAnimArmes::StaticClass())
	{
		ClasseOrigine = Corps->GetAnimClass();
		CorpsSource->SetAnimInstanceClass(ClasseOrigine);
		Corps->SetAnimInstanceClass(UHotPointAnimArmes::StaticClass());
	}
	if (CorpsSource->GetSkeletalMeshAsset() != Corps->GetSkeletalMeshAsset())
	{
		CorpsSource->SetSkeletalMeshAsset(Corps->GetSkeletalMeshAsset());
	}
	CorpsSource->SetRelativeTransform(Corps->GetRelativeTransform());

	const AHotPointPersonnage* HP = Cast<AHotPointPersonnage>(P);
	const bool bNeutralise = (HP && (HP->EstNeutralise() || HP->EstEnVoiture())) || P->IsHidden();
	const FArmeAffichee* EnMain = ArmeEnMain();
	const bool bTenue = EnMain && !bNeutralise && EstFamilleFeu(EnMain->V.famille) && !EnMain->V.anim_pose.IsEmpty();
	UAnimSequenceBase* Pose = bTenue ? Charger<UAnimSequenceBase>(EnMain->V.anim_pose) : nullptr;
	UBlendSpace* Visee = bTenue ? Charger<UBlendSpace>(EnMain->V.anim_visee) : nullptr;
	const float Tangage = FRotator::NormalizeAxis(P->GetBaseAimRotation().Pitch);

	if (UHotPointAnimArmes* Anim = Cast<UHotPointAnimArmes>(Corps->GetAnimInstance()))
	{
		Anim->DefinirSource(CorpsSource);
		Anim->DefinirHautSeulement(true);
		Anim->DefinirTenue(Pose, Visee, bTenue ? 1.f : 0.f);
		Anim->DefinirTangage(Tangage);
	}
	if (BrasFP)
	{
		if (UHotPointAnimArmes* AnimBras = Cast<UHotPointAnimArmes>(BrasFP->GetAnimInstance()))
		{
			// les bras : la pose de l'arme en entier (couteau : la pose du pistolet, bras gauche caché), sans visée verticale (caméra)
			UAnimSequenceBase* PoseBras = nullptr;
			if (EnMain && !EnMain->V.anim_pose.IsEmpty())
			{
				PoseBras = Charger<UAnimSequenceBase>(EnMain->V.anim_pose);
			}
			AnimBras->DefinirSource(nullptr);
			AnimBras->DefinirHautSeulement(false);
			AnimBras->DefinirVitesseTenue(20.f);
			AnimBras->DefinirTenue(PoseBras, nullptr, PoseBras ? 1.f : 0.f);
			AnimBras->DefinirTangage(0.f);
		}
	}
}

// ============================================================================================================
// Les armes portées : en main (point HandGrip_R), à l'étui, dans le dos
// ============================================================================================================

const UHotPointArmesVisuel::FArmeAffichee* UHotPointArmesVisuel::ArmeEnMain() const
{
	for (const FArmeAffichee& A : Emplacements)
	{
		if (A.bEnMain && !A.Nom.IsNone())
		{
			return &A;
		}
	}
	return nullptr;
}

USceneComponent* UHotPointArmesVisuel::GetArmeEnMainTP() const
{
	const FArmeAffichee* A = ArmeEnMain();
	if (!A)
	{
		return nullptr;
	}
	return A->Squelette.IsValid() ? static_cast<USceneComponent*>(A->Squelette.Get()) : static_cast<USceneComponent*>(A->Statique.Get());
}

USceneComponent* UHotPointArmesVisuel::GetArmeEtuiTP() const
{
	for (const FArmeAffichee& A : Emplacements)
	{
		if (!A.bEnMain && !A.Nom.IsNone())
		{
			return A.Squelette.IsValid() ? static_cast<USceneComponent*>(A.Squelette.Get()) : static_cast<USceneComponent*>(A.Statique.Get());
		}
	}
	return nullptr;
}

void UHotPointArmesVisuel::CalculerPointsArme(FArmeAffichee& A, USkeletalMesh* Maillage)
{
	A.Bouche = FVector::ZeroVector;
	A.Ejection = FVector::ZeroVector;
	if (!Maillage)
	{
		return;
	}
	const FReferenceSkeleton& Ref = Maillage->GetRefSkeleton();
	const auto PositionOs = [&Ref](const TCHAR* Nom, FVector& Sortie)
	{
		const int32 I = Ref.FindBoneIndex(FName(Nom));
		if (I == INDEX_NONE)
		{
			return false;
		}
		Sortie = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, I).GetLocation();
		return true;
	};
	FVector Prise = FVector::ZeroVector;
	FVector Canon = FVector::ZeroVector;
	const bool bPrise = PositionOs(TEXT("Grip"), Prise);
	const bool bCanon = PositionOs(TEXT("Barrel"), Canon) || PositionOs(TEXT("Handguard"), Canon);
	// la bouche : au bout de l'arme montée, sur l'axe le plus long, du côté du canon (os Barrel ou Handguard), à la hauteur du canon
	const FBox Boite = HotPointArmesDonnees::BoiteArme(Maillage, A.V.pieces);
	const FVector Taille = Boite.GetSize();
	const int32 Axe = (Taille.X >= Taille.Y && Taille.X >= Taille.Z) ? 0 : (Taille.Y >= Taille.Z ? 1 : 2);
	const double Sens = (bCanon && bPrise) ? FMath::Sign((Canon - Prise)[Axe] == 0.0 ? 1.0 : (Canon - Prise)[Axe]) : 1.0;
	A.Bouche = bCanon ? Canon : Boite.GetCenter();
	A.Bouche[Axe] = Sens > 0.0 ? Boite.Max[Axe] : Boite.Min[Axe];
	FVector Ejecte;
	A.Ejection = PositionOs(TEXT("Eject_Casing"), Ejecte) ? Ejecte : (bCanon ? Canon : Boite.GetCenter());
}

void UHotPointArmesVisuel::DetruireArme(FArmeAffichee& A)
{
	if (A.Squelette.IsValid())
	{
		HotPointArmesDonnees::DemonterPieces(A.Squelette.Get());
		A.Squelette->DestroyComponent();
	}
	if (A.Statique.IsValid())
	{
		A.Statique->DestroyComponent();
	}
	if (A.Etui.IsValid())
	{
		A.Etui->DestroyComponent();
	}
	A = FArmeAffichee();
}

// La tenue et les armes peuvent arriver dans les deux ordres sur un client.
void UHotPointArmesVisuel::ActualiserEtuis()
{
	for (FArmeAffichee& A : Emplacements)
	{
		USkeletalMeshComponent* Etui = Cast<USkeletalMeshComponent>(A.Etui.Get());
		if (!Etui || !Etui->GetAttachParent()) { continue; }
		const bool bSurCeinturon = Etui->GetAttachParent()->GetAttachChildren().ContainsByPredicate([Etui](const USceneComponent* Enfant)
		{
			const USkeletalMeshComponent* Piece = Cast<USkeletalMeshComponent>(Enfant);
			return Piece && Piece->ComponentHasTag(HotPointAssemblage::EtiquettePiece()) && Piece->GetSkeletalMeshAsset() == Etui->GetSkeletalMeshAsset();
		});
		Etui->SetVisibility(!bSurCeinturon);
	}
}

void UHotPointArmesVisuel::ConstruireArme(FArmeAffichee& A, FName Nom, int32 Index)
{
	DetruireArme(A);
	A.Nom = Nom;
	ACharacter* P = Perso();
	USkeletalMeshComponent* Corps = P ? P->GetMesh() : nullptr;
	if (Nom.IsNone() || !Corps || !HotPointArmesDonnees::TrouverVisuel(Nom, A.V))
	{
		return;
	}
	HotPointArmesDonnees::TrouverTir(Nom, A.T);
	UObject* Modele = Charger<UObject>(A.V.maillage);
	if (USkeletalMesh* Squelette = Cast<USkeletalMesh>(Modele))
	{
		USkeletalMeshComponent* C = NewObject<USkeletalMeshComponent>(GetOwner());
		C->SetSkeletalMeshAsset(Squelette);
		PreparerComposantArme(C);
		C->SetupAttachment(Corps);
		C->RegisterComponent();
		HotPointArmesDonnees::MonterPieces(C, A.V.pieces, [](UPrimitiveComponent* Piece) { PreparerComposantArme(Piece); });
		A.Squelette = C;
		CalculerPointsArme(A, Squelette);
	}
	else if (UStaticMesh* Statique = Cast<UStaticMesh>(Modele))
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(GetOwner());
		C->SetStaticMesh(Statique);
		PreparerComposantArme(C);
		C->SetupAttachment(Corps);
		C->RegisterComponent();
		A.Statique = C;
	}
	// l'étui (holster de la cuisse : un suiveur du corps ; fourreau du couteau : au point d'étui)
	if (UObject* ModeleEtui = Charger<UObject>(A.V.maillage_etui))
	{
		if (USkeletalMesh* EtuiSquelette = Cast<USkeletalMesh>(ModeleEtui))
		{
			USkeletalMeshComponent* E = NewObject<USkeletalMeshComponent>(GetOwner());
			E->SetSkeletalMeshAsset(EtuiSquelette);
			PreparerComposantArme(E);
			E->SetupAttachment(Corps);
			E->RegisterComponent();
			E->SetLeaderPoseComponent(Corps);
			A.Etui = E;
			ActualiserEtuis();
		}
		else if (UStaticMesh* EtuiStatique = Cast<UStaticMesh>(ModeleEtui))
		{
			UStaticMeshComponent* E = NewObject<UStaticMeshComponent>(GetOwner());
			E->SetStaticMesh(EtuiStatique);
			PreparerComposantArme(E);
			E->SetupAttachment(Corps, A.V.point_etui);
			E->RegisterComponent();
			E->SetRelativeLocationAndRotation(FVector(A.V.etui_x, A.V.etui_y, A.V.etui_z), FRotator(A.V.etui_tangage, A.V.etui_lacet, A.V.etui_roulis));
			A.Etui = E;
		}
	}
	A.bEnMain = false;
	PlacerArme(A, false);
}

void UHotPointArmesVisuel::PlacerArme(FArmeAffichee& A, bool bEnMain)
{
	ACharacter* P = Perso();
	USkeletalMeshComponent* Corps = P ? P->GetMesh() : nullptr;
	USceneComponent* C = A.Squelette.IsValid() ? static_cast<USceneComponent*>(A.Squelette.Get()) : static_cast<USceneComponent*>(A.Statique.Get());
	if (!Corps || !C)
	{
		return;
	}
	A.bEnMain = bEnMain;
	// la poignée de l'arme (os Grip) tombe sur le point ; le réglage fin du CSV s'ajoute
	const FName Point = bEnMain ? A.V.point_main : A.V.point_etui;
	const FRotator Rot = bEnMain ? FRotator(A.V.main_tangage, A.V.main_lacet, A.V.main_roulis) : FRotator(A.V.etui_tangage, A.V.etui_lacet, A.V.etui_roulis);
	const FVector Decalage = bEnMain ? FVector(A.V.main_x, A.V.main_y, A.V.main_z) : FVector(A.V.etui_x, A.V.etui_y, A.V.etui_z);
	FVector Prise = FVector::ZeroVector;
	if (const USkeletalMeshComponent* S = A.Squelette.Get())
	{
		const int32 I = S->GetSkeletalMeshAsset() ? S->GetSkeletalMeshAsset()->GetRefSkeleton().FindBoneIndex(TEXT("Grip")) : INDEX_NONE;
		if (I != INDEX_NONE)
		{
			Prise = FAnimationRuntime::GetComponentSpaceTransformRefPose(S->GetSkeletalMeshAsset()->GetRefSkeleton(), I).GetLocation();
		}
	}
	C->AttachToComponent(Corps, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Point);
	C->SetRelativeLocationAndRotation(Decalage - Rot.RotateVector(Prise), Rot);
	// une arme longue dans le dos, un pistolet à la cuisse : visibles ; le couteau rangé est dans son fourreau (visible)
	if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(C))
	{
		Prim->SetVisibility(bEnMain || A.V.etui != TEXT("AUCUN"));
	}
}

void UHotPointArmesVisuel::MettreAJourEmplacements()
{
	UHotPointArmes* A = Armes();
	if (!A)
	{
		return;
	}
	// Les clients ont l’état du bot et le geste répliqué, mais pas son contrôleur IA.
	// Laisser les mains libres durant le secours sans modifier son inventaire ni sa sélection.
	const AHotPointPersonnage* Agent = Cast<AHotPointPersonnage>(GetOwner());
	const bool bSecours = Agent && Agent->GetBlessure() && Agent->GetBlessure()->GetGesteMains() == EHotPointGesteMains::Relever
		&& (Agent->GetBlessure()->GetCivilSecouru() || (Agent->GetPlayerState() && Agent->GetPlayerState()->IsABot()));
	const FName EnMain = bSecours ? NAME_None : A->GetArmeAffichee();
	for (int32 I = 0; I < 2; ++I)
	{
		const FName Nom = A->GetEmplacement(I);
		if (Emplacements[I].Nom != Nom)
		{
			ConstruireArme(Emplacements[I], Nom, I);
		}
		const bool bEnMain = !Nom.IsNone() && Nom == EnMain;
		if (Emplacements[I].bEnMain != bEnMain && !Nom.IsNone())
		{
			PlacerArme(Emplacements[I], bEnMain);
		}
	}
	// le geste de sortie (vu des autres) quand l'arme en main change
	if (EnMain != ArmeVue)
	{
		const bool bPremiere = ArmeVue.IsNone();
		ArmeVue = EnMain;
		const FArmeAffichee* M = ArmeEnMain();
		if (!bPremiere && M && !EstJoueurLocal())
		{
			JouerMontage(M->V.anim_sortie, M->T.sortie_s, true, false);
			JouerSon(M->V.son_sortie, GetOwner()->GetActorLocation(), 0.6f, 1.f, 15.f, ++GraineSons);
		}
	}
	// vue des autres seulement (le joueur voit ses bras) ; à la 3e personne (et menotté, succombé), il se voit lui-même
	const AHotPointPersonnage* HP = Cast<AHotPointPersonnage>(GetOwner());
	const bool bCacherAuJoueur = bVueAuxYeux && !(HP && HP->EstVueExterieure());
	for (FArmeAffichee& E : Emplacements)
	{
		for (USceneComponent* C : { static_cast<USceneComponent*>(E.Squelette.Get()), static_cast<USceneComponent*>(E.Statique.Get()), E.Etui.Get() })
		{
			HotPointArmesDonnees::PourArmeEtPieces(C, [bCacherAuJoueur](UPrimitiveComponent* Prim)
			{
				if (Prim->bOwnerNoSee != bCacherAuJoueur)
				{
					Prim->SetOwnerNoSee(bCacherAuJoueur);
				}
			});
		}
	}
}

// ============================================================================================================
// La première personne : bras (le maillage, la peau et les vêtements du joueur), arme, balancement, recul, visée
// ============================================================================================================

void UHotPointArmesVisuel::PreparerPremierePersonne()
{
	UCameraComponent* Cam = Camera();
	ACharacter* P = Perso();
	if (BrasFP || !Cam || !P || !P->GetMesh())
	{
		return;
	}
	BrasFP = NewObject<USkeletalMeshComponent>(GetOwner(), TEXT("ArmesBrasFP"));
	BrasFP->SetupAttachment(Cam);
	BrasFP->SetSkeletalMeshAsset(P->GetMesh()->GetSkeletalMeshAsset());
	BrasFP->SetAnimInstanceClass(UHotPointAnimArmes::StaticClass());
	BrasFP->SetOnlyOwnerSee(true);
	BrasFP->SetCastShadow(false);
	BrasFP->bReceivesDecals = false;
	BrasFP->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	BrasFP->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	PreparerComposantArme(BrasFP);
	BrasFP->RegisterComponent();
	BrasFP->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	for (const TCHAR* Os : { TEXT("neck_01"), TEXT("thigh_l"), TEXT("thigh_r") })
	{
		BrasFP->HideBoneByName(FName(Os), PBO_None);
	}
	ArmeFPSquelette = NewObject<USkeletalMeshComponent>(GetOwner(), TEXT("ArmesArmeFP"));
	ArmeFPStatique = NewObject<UStaticMeshComponent>(GetOwner(), TEXT("ArmesArmeFPStatique"));
	for (UPrimitiveComponent* C : { static_cast<UPrimitiveComponent*>(ArmeFPSquelette), static_cast<UPrimitiveComponent*>(ArmeFPStatique) })
	{
		C->SetupAttachment(BrasFP);
		C->SetOnlyOwnerSee(true);
		C->SetCastShadow(false);
		C->bReceivesDecals = false;
		C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
		PreparerComposantArme(C);
		C->RegisterComponent();
	}
	// la caméra : champ de vision et échelle « première personne » (seules nos pièces vues de soi y sont soumises)
	const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
	Cam->SetEnableFirstPersonFieldOfView(true);
	Cam->SetFirstPersonFieldOfView(R.fp_champ_vision_deg);
	Cam->SetEnableFirstPersonScale(true);
	Cam->SetFirstPersonScale(R.fp_echelle);
	if (const AHotPointPersonnage* HP = Cast<AHotPointPersonnage>(P))
	{
		ChampBase = HP->GetLigne().champ_vision_deg;
	}
	RegardPrecedent = P->GetControlRotation();
	SignatureApparence = 0;
	CopierApparence();
	ArmeFPNom = NAME_None;

	// l'écran : réticule, munitions, marqueur de touche
	APlayerController* PC = Cast<APlayerController>(P->GetController());
	UWorld* Monde = GetWorld();
	if (!Viseur.IsValid() && PC && PC->GetLocalPlayer() && Monde && Monde->GetGameViewport())
	{
		Viseur = SNew(SHotPointViseur).Visuel(this);
		JoueurViseur = PC->GetLocalPlayer();
		Monde->GetGameViewport()->AddViewportWidgetForPlayer(PC->GetLocalPlayer(), Viseur.ToSharedRef(), 5);
	}
}

void UHotPointArmesVisuel::CopierApparence()
{
	ACharacter* P = Perso();
	USkeletalMeshComponent* Corps = P ? P->GetMesh() : nullptr;
	if (!BrasFP || !Corps)
	{
		return;
	}
	// une signature de l'apparence (maillages et matières du corps et de ses pièces) : on ne refait les copies que si elle change
	TArray<USkeletalMeshComponent*> Pieces;
	uint32 Signature = GetTypeHash(Corps->GetSkeletalMeshAsset());
	for (int32 M = 0; M < Corps->GetNumMaterials(); ++M)
	{
		Signature = HashCombine(Signature, GetTypeHash(Corps->GetMaterial(M)));
	}
	for (USceneComponent* Enfant : Corps->GetAttachChildren())
	{
		USkeletalMeshComponent* Piece = Cast<USkeletalMeshComponent>(Enfant);
		if (Piece && !Piece->ComponentTags.Contains(EtiquetteArmes) && Piece->LeaderPoseComponent.Get() == Corps && Piece->GetSkeletalMeshAsset())
		{
			Pieces.Add(Piece);
			Signature = HashCombine(Signature, GetTypeHash(Piece->GetSkeletalMeshAsset()));
			for (int32 M = 0; M < Piece->GetNumMaterials(); ++M)
			{
				Signature = HashCombine(Signature, GetTypeHash(Piece->GetMaterial(M)));
			}
		}
	}
	if (Signature == SignatureApparence)
	{
		return;
	}
	SignatureApparence = Signature;
	BrasFP->SetSkeletalMeshAsset(Corps->GetSkeletalMeshAsset());
	for (int32 M = 0; M < Corps->GetNumMaterials(); ++M)
	{
		BrasFP->SetMaterial(M, Corps->GetMaterial(M));
	}
	// changer de maillage réaffiche tous les os (SkinnedMeshComponent.cpp, AllocateTransformData) : on recache tête et jambes
	for (const TCHAR* Os : { TEXT("neck_01"), TEXT("thigh_l"), TEXT("thigh_r") })
	{
		BrasFP->HideBoneByName(FName(Os), PBO_None);
	}
	ArmeFPNom = NAME_None;
	for (USkeletalMeshComponent* Ancien : SuiveursFP)
	{
		if (Ancien)
		{
			Ancien->DestroyComponent();
		}
	}
	SuiveursFP.Reset();
	for (USkeletalMeshComponent* Piece : Pieces)
	{
		USkeletalMeshComponent* Copie = NewObject<USkeletalMeshComponent>(GetOwner());
		Copie->SetSkeletalMeshAsset(Piece->GetSkeletalMeshAsset());
		for (int32 M = 0; M < Piece->GetNumMaterials(); ++M)
		{
			Copie->SetMaterial(M, Piece->GetMaterial(M));
		}
		Copie->SetupAttachment(BrasFP);
		Copie->SetOnlyOwnerSee(true);
		Copie->SetCastShadow(false);
		Copie->bReceivesDecals = false;
		Copie->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
		PreparerComposantArme(Copie);
		Copie->RegisterComponent();
		Copie->SetLeaderPoseComponent(BrasFP);
		for (const TCHAR* Os : { TEXT("neck_01"), TEXT("thigh_l"), TEXT("thigh_r") })
		{
			Copie->HideBoneByName(FName(Os), PBO_None);
		}
		SuiveursFP.Add(Copie);
	}
}

void UHotPointArmesVisuel::MettreAJourArmeFP()
{
	const FArmeAffichee* M = ArmeEnMain();
	const FName Nom = M ? M->Nom : NAME_None;
	if (!BrasFP || Nom == ArmeFPNom)
	{
		return;
	}
	ArmeFPNom = Nom;
	HotPointArmesDonnees::DemonterPieces(ArmeFPSquelette);
	ArmeFPSquelette->SetSkeletalMeshAsset(nullptr);
	ArmeFPStatique->SetStaticMesh(nullptr);
	if (!M)
	{
		return;
	}
	UObject* Modele = Charger<UObject>(M->V.maillage);
	USceneComponent* C = nullptr;
	FVector Prise = FVector::ZeroVector;
	if (USkeletalMesh* Squelette = Cast<USkeletalMesh>(Modele))
	{
		ArmeFPSquelette->SetSkeletalMeshAsset(Squelette);
		HotPointArmesDonnees::MonterPieces(ArmeFPSquelette, M->V.pieces, [](UPrimitiveComponent* Piece)
		{
			PreparerComposantArme(Piece);
			Piece->SetOnlyOwnerSee(true);
			Piece->SetCastShadow(false);
			Piece->bReceivesDecals = false;
			Piece->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
		});
		C = ArmeFPSquelette;
		const int32 I = Squelette->GetRefSkeleton().FindBoneIndex(TEXT("Grip"));
		if (I != INDEX_NONE)
		{
			Prise = FAnimationRuntime::GetComponentSpaceTransformRefPose(Squelette->GetRefSkeleton(), I).GetLocation();
		}
	}
	else if (UStaticMesh* Statique = Cast<UStaticMesh>(Modele))
	{
		ArmeFPStatique->SetStaticMesh(Statique);
		C = ArmeFPStatique;
	}
	if (C)
	{
		const FRotator Rot(M->V.main_tangage, M->V.main_lacet, M->V.main_roulis);
		C->AttachToComponent(BrasFP, FAttachmentTransformRules::SnapToTargetNotIncludingScale, M->V.point_main);
		C->SetRelativeLocationAndRotation(FVector(M->V.main_x, M->V.main_y, M->V.main_z) - Rot.RotateVector(Prise), Rot);
	}
	// le couteau se tient de la main droite seule : le bras gauche est caché
	const bool bCouteau = M->V.famille == TEXT("COUTEAU");
	for (USkeletalMeshComponent* S : SuiveursFP)
	{
		if (S)
		{
			bCouteau ? S->HideBoneByName(TEXT("clavicle_l"), PBO_None) : S->UnHideBoneByName(TEXT("clavicle_l"));
		}
	}
	bCouteau ? BrasFP->HideBoneByName(TEXT("clavicle_l"), PBO_None) : BrasFP->UnHideBoneByName(TEXT("clavicle_l"));
}

void UHotPointArmesVisuel::MettreAJourPremierePersonne(float Dt)
{
	ACharacter* P = Perso();
	UHotPointArmes* A = Armes();
	UCameraComponent* Cam = Camera();
	if (!BrasFP || !P || !A || !Cam)
	{
		return;
	}
	const AHotPointPersonnage* HP = Cast<AHotPointPersonnage>(P);
	const FArmeAffichee* M = ArmeEnMain();
	const bool bLunette = M && M->T.lunette && AlphaVisee > 0.85f;
	const bool bMontrer = M && bVueAuxYeux && !(HP && (HP->EstNeutralise() || HP->EstEnVoiture() || HP->EstVueExterieure())) && !P->IsHidden() && !bLunette;
	BrasFP->SetVisibility(bMontrer, true);
	if (!bMontrer)
	{
		return;
	}
	MettreAJourArmeFP();
	const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();

	// l'ancrage : les yeux du corps des bras sur la caméra (les gestes bougent les bras, pas la vue) ; le cou (la tête est cachée,
	// ses os sont écrasés sur le cou) + la hauteur des yeux au-dessus du cou, vers l'avant du corps (+Y du mannequin)
	const FVector Tete = BrasFP->GetSocketTransform(TEXT("neck_01"), RTS_Component).GetLocation() + FVector(0.f, 9.f, 17.f);
	AncrageTete = bAncrageValide ? FMath::VInterpTo(AncrageTete, Tete, Dt, 20.f) : Tete;
	bAncrageValide = true;
	const FRotator Base(0.f, -90.f, 0.f);

	// à la hanche / en visée (repère de la caméra : avant, droite, haut)
	const FVector Hanche(M->V.fp_hanche_x, M->V.fp_hanche_y, M->V.fp_hanche_z);
	const FVector Visee(M->V.fp_visee_x, M->V.fp_visee_y, M->V.fp_visee_z);
	FVector Decalage = FMath::Lerp(Hanche, Visee, AlphaVisee);

	// les pas : un 8 couché, plus fort en courant, presque rien en visée
	const UCharacterMovementComponent* Mouvement = P->GetCharacterMovement();
	const float Vitesse = Mouvement ? static_cast<float>(Mouvement->Velocity.Size2D()) : 0.f;
	const float V01 = (Mouvement && Mouvement->IsMovingOnGround()) ? FMath::Clamp(Vitesse / 600.f, 0.f, 1.f) : 0.f;
	PhasePas += Dt * (2.f + 9.f * V01);
	TempsRespiration += Dt;
	const float Attenue = FMath::Lerp(1.f, 0.15f, AlphaVisee);
	Decalage.Z += FMath::Sin(PhasePas * 2.f) * R.fp_pas_cm * V01 * Attenue + FMath::Sin(TempsRespiration * 1.6f) * R.fp_respiration_cm * Attenue;
	Decalage.Y += FMath::Cos(PhasePas) * R.fp_pas_cm * 0.7f * V01 * Attenue;

	// le balancement au regard : les bras suivent la souris avec un peu de retard
	const FRotator Regard = P->GetControlRotation();
	const FRotator Delta = (Regard - RegardPrecedent).GetNormalized();
	const float Inv = Dt > KINDA_SMALL_NUMBER ? 1.f / Dt : 0.f;
	const FRotator Cible(FMath::Clamp(-Delta.Pitch * Inv * R.fp_regard_deg, -R.fp_regard_max_deg, R.fp_regard_max_deg) * Attenue,
		FMath::Clamp(-Delta.Yaw * Inv * R.fp_regard_deg, -R.fp_regard_max_deg, R.fp_regard_max_deg) * Attenue, 0.f);
	Balancement = FMath::RInterpTo(Balancement, Cible, Dt, 8.f);

	// le recul de l'arme : en arrière et vers le haut, puis retour
	ReculArme = FMath::VInterpTo(ReculArme, FVector::ZeroVector, Dt, 14.f);
	ReculArmeRot = FMath::RInterpTo(ReculArmeRot, FRotator::ZeroRotator, Dt, 12.f);

	const FVector Total = Decalage + ReculArme;
	// repère caméra (X avant, Y droite, Z haut) ; le corps des bras regarde +Y (lacet −90)
	const FQuat RotCam = FQuat(FRotator(Balancement.Pitch + ReculArmeRot.Pitch, Balancement.Yaw, Balancement.Yaw * 0.5f));
	const FQuat RotTotale = RotCam * FQuat(Base);
	BrasFP->SetRelativeLocationAndRotation(RotCam.RotateVector(-Base.RotateVector(AncrageTete)) + Total, RotTotale);

}

bool UHotPointArmesVisuel::MireDansCamera(FVector& Local) const
{
	FVector Monde;
	const UCameraComponent* Cam = Camera();
	if (!Cam || !PointDeMire(Monde))
	{
		return false;
	}
	Local = Cam->GetComponentTransform().InverseTransformPosition(Monde);
	return true;
}

bool UHotPointArmesVisuel::PointDeMire(FVector& Monde) const
{
	if (!ArmeFPSquelette || !ArmeFPSquelette->GetSkeletalMeshAsset())
	{
		return false;
	}
	// une lunette montée (pièce attachée à l'os Scope) : le centre de la lunette
	for (const USceneComponent* Enfant : ArmeFPSquelette->GetAttachChildren())
	{
		const UPrimitiveComponent* Piece = Cast<UPrimitiveComponent>(Enfant);
		if (Piece && Piece->GetAttachSocketName() == TEXT("Scope") && Piece->IsVisible())
		{
			Monde = Piece->Bounds.Origin;
			return true;
		}
	}
	// sinon la mire arrière (os Sight_Rear des armes du pack)
	for (const TCHAR* Os : { TEXT("Sight_Rear"), TEXT("Scope") })
	{
		if (ArmeFPSquelette->GetBoneIndex(FName(Os)) != INDEX_NONE)
		{
			Monde = ArmeFPSquelette->GetSocketLocation(FName(Os));
			return true;
		}
	}
	return false;
}

void UHotPointArmesVisuel::AppliquerSensibilite()
{
	APawn* Pion = Cast<APawn>(GetOwner());
	APlayerController* PC = Pion ? Cast<APlayerController>(Pion->GetController()) : nullptr;
	const FArmeAffichee* M = ArmeEnMain();
	if (!PC || !M || AlphaVisee <= 0.f)
	{
		return;
	}
	const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
	const float Pleine = M->T.lunette ? R.lunette_sensibilite : R.visee_sensibilite;
	const float Sensibilite = FMath::Lerp(1.f, FMath::Clamp(Pleine, 0.05f, 1.f), AlphaVisee);
	if (FMath::IsNearlyEqual(Sensibilite, 1.f))
	{
		return;
	}
	// le mouvement de visée de cette image (depuis la fin de l'image précédente, recul compris) : on n'en garde qu'une part
	const FRotator Actuel = PC->GetControlRotation();
	const FRotator Delta = (Actuel - RegardPrecedent).GetNormalized();
	FRotator Nouveau = RegardPrecedent + Delta * Sensibilite;
	Nouveau.Pitch = FRotator::ClampAxis(Nouveau.Pitch);
	PC->SetControlRotation(Nouveau);
}

void UHotPointArmesVisuel::MettreAJourFlou()
{
	UCameraComponent* Cam = Camera();
	const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
	if (!Cam)
	{
		return;
	}
	// le flou de la caméra des yeux (1re personne) ; la caméra à l'épaule (S16) a ses propres réglages
	const bool bFlou = R.visee_flou_fstop > 0.f && AlphaVisee > 0.5f && !EtatViseur.bLunette && bVueAuxYeux;
	if (bFlouApplique && !bFlou)
	{
		Cam->PostProcessSettings.bOverride_DepthOfFieldFstop = false;
		Cam->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = false;
	}
	if (bFlou)
	{
		// la mise au point sur ce qui est visé (l'arme, tout près, devient floue : le regard est au loin)
		const FVector Oeil = Cam->GetComponentLocation();
		const APawn* Pion = Cast<APawn>(GetOwner());
		const FRotator Regard = Pion ? Pion->GetControlRotation() : Cam->GetComponentRotation();
		FHitResult Vise;
		FCollisionQueryParams Requete(SCENE_QUERY_STAT(FlouVisee), false, GetOwner());
		const bool bTouche = GetWorld()->LineTraceSingleByChannel(Vise, Oeil, Oeil + Regard.Vector() * 15000.f, ECC_Visibility, Requete);
		Cam->PostProcessSettings.bOverride_DepthOfFieldFstop = true;
		Cam->PostProcessSettings.DepthOfFieldFstop = R.visee_flou_fstop;
		Cam->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = true;
		Cam->PostProcessSettings.DepthOfFieldFocalDistance = bTouche ? FMath::Max(100.f, Vise.Distance) : 15000.f;
		bFlouApplique = true;
	}
	else
	{
		bFlouApplique = false;
	}
}

void UHotPointArmesVisuel::MettreAJourVisee(float Dt)
{
	UHotPointArmes* A = Armes();
	UCameraComponent* Cam = Camera();
	const FArmeAffichee* M = ArmeEnMain();
	if (!A || !Cam)
	{
		return;
	}
	const bool bVise = A->EstEnVisee() && !A->EstEnRechargement() && M && EstFamilleFeu(M->V.famille);
	const float Duree = M ? FMath::Max(0.05f, M->T.visee_duree_s) : 0.2f;
	AlphaVisee = FMath::FInterpConstantTo(AlphaVisee, bVise ? 1.f : 0.f, Dt, 1.f / Duree);
	if (AlphaVisee <= 0.f)
	{
		if (bChampModifie)
		{
			Cam->SetFieldOfView(ChampBase);
			bChampModifie = false;
		}
		if (const AHotPointPersonnage* HP = Cast<AHotPointPersonnage>(GetOwner()))
		{
			ChampBase = HP->GetLigne().champ_vision_deg;
		}
		return;
	}
	const float Fov = M ? M->T.visee_fov_deg : ChampBase;
	const float Alpha = FMath::InterpEaseInOut(0.f, 1.f, AlphaVisee, 2.f);
	Cam->SetFieldOfView(FMath::Lerp(ChampBase, Fov, Alpha));
	bChampModifie = true;
}

void UHotPointArmesVisuel::MettreAJourRecul(float Dt)
{
	APawn* Pion = Cast<APawn>(GetOwner());
	APlayerController* PC = Pion ? Cast<APlayerController>(Pion->GetController()) : nullptr;
	if (!PC || !GetWorld())
	{
		return;
	}
	// la montée : appliquée en quelques images (un coup sec, pas un saut d'image)
	FRotator Pas = ReculAAppliquer * FMath::Min(1.f, Dt * 30.f);
	ReculAAppliquer -= Pas;
	ReculApplique += Pas;
	// le retour : quand on cesse de tirer, la visée redescend de ce que le recul a monté (pas de ce que le joueur a corrigé)
	const FArmeAffichee* M = ArmeEnMain();
	const float Retour = M ? FMath::Max(0.05f, M->T.recul_retour_s) : 0.35f;
	if (GetWorld()->GetTimeSeconds() - DernierTirS > (M ? M->T.recul_retour_delai_s : 0.12f))
	{
		const FRotator Rend = ReculApplique * FMath::Min(1.f, Dt / Retour * 2.5f);
		ReculApplique -= Rend;
		Pas -= Rend;
	}
	if (!Pas.IsNearlyZero(0.0001f))
	{
		FRotator Rot = PC->GetControlRotation();
		Rot.Pitch = FRotator::ClampAxis(Rot.Pitch + Pas.Pitch);
		Rot.Yaw += Pas.Yaw;
		PC->SetControlRotation(Rot);
	}
}

// ============================================================================================================
// La vue : la caméra montrée au joueur est-elle à ses yeux ? (3e personne : caméra de S16, GAME_DESIGN §3)
// ============================================================================================================

void UHotPointArmesVisuel::MettreAJourVue()
{
	const APawn* Pion = Cast<APawn>(GetOwner());
	const APlayerController* PC = Pion ? Cast<APlayerController>(Pion->GetController()) : nullptr;
	if (!PC || !PC->PlayerCameraManager || PC->PlayerCameraManager->GetViewTarget() != Pion)
	{
		bVueAuxYeux = true;
		return;
	}
	// quelle que soit la caméra (celle des yeux, celle de l'épaule, la vue extérieure de S5) : à moins de 60 cm de la tête, c'est la 1re personne
	bVueAuxYeux = FVector::DistSquared(PC->PlayerCameraManager->GetCameraLocation(), UHotPointArmes::PointDeTir(Pion)) < FMath::Square(60.0);
}

// ============================================================================================================
// Chaque image
// ============================================================================================================

void UHotPointArmesVisuel::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!GetOwner() || !Armes())
	{
		return;
	}
	MettreAJourEmplacements();
	MettreAJourAnimations(DeltaTime);

	if (EstJoueurLocal())
	{
		PreparerPremierePersonne();
		if (GetWorld()->GetTimeSeconds() >= ProchaineVerifApparence)
		{
			ProchaineVerifApparence = GetWorld()->GetTimeSeconds() + 1.0;
			CopierApparence();
		}
		MettreAJourVisee(DeltaTime);
		MettreAJourVue();
		AppliquerSensibilite();
		MettreAJourPremierePersonne(DeltaTime);
		MettreAJourRecul(DeltaTime);
		MettreAJourFlou();
		MettreAJourViseur(DeltaTime);
		if (const APawn* Pion = Cast<APawn>(GetOwner()))
		{
			RegardPrecedent = Pion->GetControlRotation();
		}
	}
	else if (BrasFP)
	{
		BrasFP->SetVisibility(false, true);
		EtatViseur.bVisible = false;
	}

	// la lumière de l'éclair s'éteint
	if (Lumiere && LumiereRestante > 0.f)
	{
		LumiereRestante -= DeltaTime;
		const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
		const float Part = FMath::Clamp(LumiereRestante / FMath::Max(0.01f, R.eclair_lumiere_s), 0.f, 1.f);
		Lumiere->SetIntensity(R.eclair_lumiere * Part);
		if (LumiereRestante <= 0.f)
		{
			Lumiere->SetVisibility(false);
		}
	}
}

void UHotPointArmesVisuel::MettreAJourViseur(float Dt)
{
	UHotPointArmes* A = Armes();
	const AHotPointPersonnage* HP = Cast<AHotPointPersonnage>(GetOwner());
	const FArmeAffichee* M = ArmeEnMain();
	FHotPointEtatViseur& E = EtatViseur;
	E.bVisible = HP && !HP->EstNeutralise() && !HP->EstEnVoiture() && !HP->IsHidden();
	E.bArmeAFeu = M && EstFamilleFeu(M->V.famille);
	E.bVisee = AlphaVisee > 0.5f;
	E.bLunette = M && M->T.lunette && AlphaVisee > 0.85f;
	E.bRecharge = A->EstEnRechargement();
	if (!E.bRecharge)
	{
		DebutRechargeS = -1.0;
	}
	E.AvancementRecharge = (E.bRecharge && DebutRechargeS >= 0.0 && DureeRecharge > 0.f)
		? FMath::Clamp(static_cast<float>(GetWorld()->GetTimeSeconds() - DebutRechargeS) / DureeRecharge, 0.f, 1.f) : 0.f;
	const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
	E.DispersionPx = A->DispersionActuelle() * R.reticule_px_par_deg * (ChampBase / FMath::Max(10.f, Camera() ? Camera()->FieldOfView : ChampBase));
	E.Chargeur = A->GetChargeurPredit();
	FHotPointLigneArme L;
	E.Reserve = (M && HotPointTablesJeu::TrouverArme(M->Nom, L)) ? A->GetReserveCalibre(L.calibre) : 0;
	E.NomArme = M ? HotPointArmesDonnees::NomAffiche(M->Nom) : FText::GetEmpty();
	for (int32 I = 0; I < 2; ++I)
	{
		E.Emplacements[I] = A->GetEmplacement(I).IsNone() ? FText::GetEmpty() : HotPointArmesDonnees::NomAffiche(A->GetEmplacement(I));
	}
	E.EnMain = A->GetArmeAffichee() == A->GetEmplacement(1) ? 1 : 0;
	E.Marqueur = FMath::Max(0.f, E.Marqueur - Dt / FMath::Max(0.05f, R.marqueur_duree_s));
}

// ============================================================================================================
// Effets et sons
// ============================================================================================================

USoundAttenuation* UHotPointArmesVisuel::Attenuation(float PorteeM)
{
	const int32 Cle = FMath::RoundToInt(PorteeM);
	if (TObjectPtr<USoundAttenuation>* Trouve = Attenuations.Find(Cle))
	{
		return *Trouve;
	}
	USoundAttenuation* Att = NewObject<USoundAttenuation>(this);
	FSoundAttenuationSettings& S = Att->Attenuation;
	S.bAttenuate = true;
	S.bSpatialize = true;
	S.AttenuationShape = EAttenuationShape::Sphere;
	S.AttenuationShapeExtents = FVector(300.f, 0.f, 0.f);
	S.FalloffDistance = FMath::Max(100.f, PorteeM * 100.f);
	S.DistanceAlgorithm = EAttenuationDistanceModel::Logarithmic;
	// au loin, un coup de feu perd ses aigus (on entend « le coup sourd » d'un tir lointain : DayZ, Hunt)
	S.bAttenuateWithLPF = true;
	S.LPFRadiusMin = 2000.f;
	S.LPFRadiusMax = FMath::Max(2500.f, PorteeM * 100.f);
	S.LPFFrequencyAtMin = 20000.f;
	S.LPFFrequencyAtMax = 2500.f;
	// pas de réverbération ajoutée : les coups de feu résonnaient trop (note du créateur, 12/11)
	S.bEnableReverbSend = false;
	Attenuations.Add(Cle, Att);
	return Att;
}

void UHotPointArmesVisuel::JouerSon(const FString& Chemins, const FVector& Ou, float Volume, float Hauteur, float PorteeM, int32 Graine)
{
	USoundBase* Son = Charger<USoundBase>(HotPointArmesDonnees::UnChemin(Chemins, Graine));
	if (!Son || !GetWorld())
	{
		return;
	}
	// une petite variation de hauteur à chaque coup : jamais deux fois le même son (« effet mitraillette »)
	const float Variation = 1.f + (static_cast<float>((Graine * 7919) % 100) / 100.f - 0.5f) * 0.06f;
	UGameplayStatics::PlaySoundAtLocation(this, Son, Ou, FRotator::ZeroRotator, Volume, Hauteur * Variation, 0.f, Attenuation(PorteeM));
	++NbSonsJoues;
}

void UHotPointArmesVisuel::JouerMontage(const FString& Chemin, float Duree, bool bCorps, bool bBras)
{
	UAnimSequenceBase* Anim = Charger<UAnimSequenceBase>(Chemin);
	if (!Anim)
	{
		return;
	}
	const float Longueur = Anim->GetPlayLength();
	const float Cadence = (Duree > 0.05f && Longueur > 0.05f) ? Longueur / Duree : 1.f;
	ACharacter* P = Perso();
	if (bCorps && P && P->GetMesh())
	{
		if (UAnimInstance* I = P->GetMesh()->GetAnimInstance())
		{
			I->PlaySlotAnimationAsDynamicMontage(Anim, UHotPointAnimArmes::CreneauArmes, 0.05f, 0.15f, Cadence);
		}
	}
	if (bBras && BrasFP)
	{
		if (UAnimInstance* I = BrasFP->GetAnimInstance())
		{
			I->PlaySlotAnimationAsDynamicMontage(Anim, UHotPointAnimArmes::CreneauArmes, 0.03f, 0.12f, Cadence);
		}
	}
}

FTransform UHotPointArmesVisuel::BoucheMonde(bool bPremierePersonne) const
{
	const FArmeAffichee* M = ArmeEnMain();
	const USceneComponent* C = nullptr;
	if (bPremierePersonne && BrasFP && BrasFP->IsVisible())
	{
		C = ArmeFPSquelette && ArmeFPSquelette->GetSkeletalMeshAsset() ? static_cast<const USceneComponent*>(ArmeFPSquelette) : nullptr;
	}
	else if (M)
	{
		C = M->Squelette.Get();
	}
	if (!C || !M)
	{
		const AActor* Proprio = GetOwner();
		FVector Oeil;
		FRotator Regard;
		Proprio->GetActorEyesViewPoint(Oeil, Regard);
		return FTransform(Regard, Oeil + Regard.Vector() * 50.f);
	}
	const FTransform T = C->GetComponentTransform();
	const FVector Ou = T.TransformPosition(M->Bouche);
	// l'axe du canon : de la poignée vers la bouche
	FVector Axe = (Ou - T.TransformPosition(M->Ejection)).GetSafeNormal();
	if (Axe.IsNearlyZero())
	{
		Axe = T.GetRotation().GetForwardVector();
	}
	return FTransform(Axe.Rotation(), Ou);
}

FTransform UHotPointArmesVisuel::EjectionMonde(bool bPremierePersonne) const
{
	const FArmeAffichee* M = ArmeEnMain();
	const USceneComponent* C = (bPremierePersonne && BrasFP && BrasFP->IsVisible()) ? static_cast<const USceneComponent*>(ArmeFPSquelette) : (M ? M->Squelette.Get() : nullptr);
	if (!C || !M)
	{
		return BoucheMonde(bPremierePersonne);
	}
	return FTransform(C->GetComponentRotation(), C->GetComponentTransform().TransformPosition(M->Ejection));
}

void UHotPointArmesVisuel::JouerEffetsTir(const FVector& Oeil, const TArray<FVector>& Fins, const TArray<FVector>& Normales, const TArray<uint8>& Surfaces, uint16 Numero, bool bPredit)
{
	const FArmeAffichee* M = ArmeEnMain();
	UWorld* Monde = GetWorld();
	if (!M || !Monde)
	{
		return;
	}
	++NbEffetsTir;
	const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
	const bool bFP = bPredit && BrasFP && BrasFP->IsVisible();
	const FTransform Bouche = BoucheMonde(bFP);

	// l'éclair (et la douille du modèle d'Epic) : collé à l'arme ; vu de soi, rendu « première personne » comme l'arme
	if (UNiagaraSystem* Eclair = Charger<UNiagaraSystem>(M->V.eclair))
	{
		USceneComponent* Support = bFP ? static_cast<USceneComponent*>(ArmeFPSquelette) : (M->Squelette.IsValid() ? static_cast<USceneComponent*>(M->Squelette.Get()) : nullptr);
		UNiagaraComponent* N = nullptr;
		if (Support)
		{
			const FTransform Relatif = Bouche.GetRelativeTransform(Support->GetComponentTransform());
			// vu de soi : hors de la réserve (ses réglages « vu de soi seul » ne doivent pas suivre le composant chez un autre tir)
			N = UNiagaraFunctionLibrary::SpawnSystemAttached(Eclair, Support, NAME_None, Relatif.GetLocation(), Relatif.Rotator(), EAttachLocation::KeepRelativeOffset, true, true, bFP ? ENCPoolMethod::None : ENCPoolMethod::AutoRelease);
		}
		else
		{
			N = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Eclair, Bouche.GetLocation(), Bouche.Rotator(), FVector(1.f), true, true, ENCPoolMethod::AutoRelease);
		}
		if (N)
		{
			N->SetVariableFloat(TEXT("User.Global Scale"), M->V.eclair_taille);
			const bool bDouille = !M->V.maillage_douille.IsEmpty();
			N->SetVariableBool(TEXT("User.Use Bullet Shell"), bDouille);
			if (bDouille)
			{
				const FTransform Ejection = EjectionMonde(bFP);
				N->SetVariableVec3(TEXT("User.Bullet Shell Ofs"), Bouche.InverseTransformPosition(Ejection.GetLocation()));
			}
			if (bFP)
			{
				N->SetOnlyOwnerSee(true);
				N->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
			}
		}
	}

	// la lumière de l'éclair
	if (Lumiere && R.eclair_lumiere > 0.f)
	{
		Lumiere->SetWorldLocation(bFP ? Oeil + (Bouche.GetLocation() - Oeil) * R.fp_echelle : Bouche.GetLocation());
		Lumiere->SetAttenuationRadius(R.eclair_lumiere_rayon_cm);
		Lumiere->SetLightColor(FLinearColor(1.f, 0.75f, 0.45f));
		Lumiere->SetIntensity(R.eclair_lumiere);
		Lumiere->SetVisibility(true);
		LumiereRestante = R.eclair_lumiere_s;
	}

	// les traceurs (tous les N tirs) : de la bouche vue (vu de soi : où l'arme est dessinée) vers chaque impact
	const FVector DepartTraceur = bFP ? Oeil + (Bouche.GetLocation() - Oeil) * R.fp_echelle : Bouche.GetLocation();
	const int32 TousLes = FMath::Max(1, M->T.traceur_tous_les);
	if (UNiagaraSystem* Traceur = (Numero % TousLes == 0) ? Charger<UNiagaraSystem>(M->V.traceur) : nullptr)
	{
		for (const FVector& Fin : Fins)
		{
			if (UNiagaraComponent* N = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Traceur, DepartTraceur, (Fin - DepartTraceur).Rotation(), FVector(1.f), true, true, ENCPoolMethod::AutoRelease))
			{
				N->SetVariableVec3(TEXT("User.SpawnPosition"), DepartTraceur);
				N->SetVariableVec3(TEXT("User.Hit"), Fin);
				N->SetVariableVec3(TEXT("User.MuzzlePosition"), DepartTraceur);
				UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayVector(N, TEXT("User.ImpactPositions"), TArray<FVector>{ Fin });
			}
		}
	}

	// les impacts : effet par matière (pas sur un personnage : pas de sang, STYLE §7), un son par tir au premier impact
	bool bSonImpact = false;
	for (int32 I = 0; I < Fins.Num(); ++I)
	{
		const EHotPointSurfaceBalle Surface = static_cast<EHotPointSurfaceBalle>(Surfaces.IsValidIndex(I) ? Surfaces[I] : 0);
		if (Surface == EHotPointSurfaceBalle::Personnage && !bSonImpact)
		{
			// une balle dans un corps : un son mat, aucun effet visuel (pas de sang, STYLE §7)
			bSonImpact = true;
			JouerSon(R.son_impact_corps, Fins[I], 0.8f, 1.f, 25.f, Numero + I);
		}
		if (Surface == EHotPointSurfaceBalle::Air || Surface == EHotPointSurfaceBalle::Personnage)
		{
			continue;
		}
		const FVector Normale = Normales.IsValidIndex(I) ? Normales[I] : FVector::UpVector;
		const FString& Chemin = Surface == EHotPointSurfaceBalle::Metal ? R.impact_metal : (Surface == EHotPointSurfaceBalle::Bois ? R.impact_bois : (Surface == EHotPointSurfaceBalle::Verre ? R.impact_verre : R.impact_beton));
		if (UNiagaraSystem* Impact = Charger<UNiagaraSystem>(Chemin))
		{
			if (UNiagaraComponent* N = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Impact, Fins[I], Normale.Rotation(), FVector(1.f), true, true, ENCPoolMethod::AutoRelease))
			{
				const FVector Direction = (Fins[I] - Oeil).GetSafeNormal();
				N->SetVariableVec3(TEXT("User.Hit Normal"), Normale);
				N->SetVariableVec3(TEXT("User.Hit Direction"), Direction);
				N->SetVariableVec3(TEXT("User.Hit Velocity"), Direction * 30000.f);
			}
		}
		if (UMaterialInterface* Trou = Charger<UMaterialInterface>(R.impact_trous))
		{
			UGameplayStatics::SpawnDecalAtLocation(this, Trou, FVector(4.f, 6.f, 6.f), Fins[I], (-Normale).Rotation(), 30.f);
		}
		if (!bSonImpact)
		{
			bSonImpact = true;
			const FString& Son = Surface == EHotPointSurfaceBalle::Metal ? R.son_impact_metal : (Surface == EHotPointSurfaceBalle::Verre ? R.son_impact_verre : R.son_impact_beton);
			JouerSon(Son, Fins[I], 0.7f, 1.f, 30.f, Numero + I);
		}
	}

	// les sons du tir : le coup (proche) et sa queue (lointaine)
	const FVector OuSon = bFP ? Oeil : Bouche.GetLocation();
	JouerSon(M->V.son_tir, OuSon, M->V.son_volume, M->V.son_hauteur, M->V.son_portee_m, Numero);
	JouerSon(M->V.son_queue, OuSon, M->V.son_volume * 0.8f, M->V.son_hauteur, R.queue_portee_m, Numero + 3);

	// les gestes : le corps (vu des autres) et les bras (vus de soi)
	JouerMontage(M->V.anim_tir, 0.f, true, bFP);

	// les douilles qui tombent au sol, un peu après le tir, aux pieds du tireur
	if (!M->V.maillage_douille.IsEmpty() && !R.son_douille.IsEmpty())
	{
		FTimerHandle Douille;
		const FString Chemins = R.son_douille;
		const int32 Graine = Numero;
		TWeakObjectPtr<UHotPointArmesVisuel> Moi(this);
		Monde->GetTimerManager().SetTimer(Douille, FTimerDelegate::CreateWeakLambda(this, [Moi, Chemins, Graine]()
		{
			if (UHotPointArmesVisuel* V = Moi.Get())
			{
				if (const AActor* Proprio = V->GetOwner())
				{
					V->JouerSon(Chemins, Proprio->GetActorLocation() - FVector(0.f, 0.f, 80.f), 0.45f, 1.f, 12.f, Graine);
				}
			}
		}), FMath::Max(0.05f, R.douille_son_delai_s), false);
	}
}

void UHotPointArmesVisuel::TirPredit(const FVector& Oeil, const TArray<FVector>& Directions, float PorteeCm, uint16 Numero)
{
	UWorld* Monde = GetWorld();
	const FArmeAffichee* M = ArmeEnMain();
	if (!Monde || !M)
	{
		return;
	}
	// où vont les balles (pour l'affichage seulement) : ce que le joueur voit, personnages compris
	TArray<FVector> Fins;
	TArray<FVector> Normales;
	TArray<uint8> Surfaces;
	// comme au serveur : la caméra choisit le point (à partir du plan de la tête), un obstacle entre la tête et ce point arrête la balle
	UHotPointArmes::TracerBalles(Monde, GetOwner(), Oeil, Directions, PorteeCm, Fins, Normales, Surfaces);
	JouerEffetsTir(Oeil, Fins, Normales, Surfaces, Numero, true);

	// le recul : caméra (le motif de l'arme : montée, côté, un peu de hasard), arme à l'écran
	FHotPointLigneArme LigneJeu;
	const float Cadence = HotPointTablesJeu::TrouverArme(M->Nom, LigneJeu) ? LigneJeu.cadence_par_s : 1.f;
	ReculAAppliquer += MotifRecul.Tirer(M->T, Cadence, Monde->GetTimeSeconds(), AlphaVisee, static_cast<int32>(Numero) * 31 + 17);
	ReculArme.X -= M->T.recul_arme_cm * FMath::Lerp(1.f, 0.5f, AlphaVisee);
	ReculArmeRot.Pitch += M->T.recul_arme_deg * FMath::Lerp(1.f, 0.4f, AlphaVisee);
	DernierTirS = Monde->GetTimeSeconds();
}

void UHotPointArmesVisuel::TirVu(const FHotPointTirVu& Vu)
{
	TArray<FVector> Fins;
	TArray<FVector> Normales;
	for (const FVector_NetQuantize& F : Vu.Fins)
	{
		Fins.Add(F);
	}
	for (const FVector_NetQuantizeNormal& N : Vu.Normales)
	{
		Normales.Add(N);
	}
	JouerEffetsTir(Vu.Oeil, Fins, Normales, Vu.Surfaces, Vu.Numero, false);

	// une balle qui passe près de la tête du joueur de cette machine (tirée par un autre) : sifflement au point le plus proche
	const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (PC && PC->GetPawn() != GetOwner() && !R.son_sifflement.IsEmpty() && PC->PlayerCameraManager)
	{
		const FVector Tete = PC->PlayerCameraManager->GetCameraLocation();
		for (const FVector& Fin : Fins)
		{
			const FVector Proche = FMath::ClosestPointOnSegment(Tete, FVector(Vu.Oeil), Fin);
			const double Distance = FVector::Dist(Proche, Tete);
			// la balle a passé la tête (le point le plus proche n'est pas son bout) et elle est passée assez près
			if (Distance <= R.sifflement_distance_cm && FVector::DistSquared(Proche, Fin) > 100.0)
			{
				JouerSon(R.son_sifflement, Proche, 0.9f, 1.f, 15.f, Vu.Numero);
				break;
			}
		}
	}
}

void UHotPointArmesVisuel::CoupLocal()
{
	const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
	const FString Coup = HotPointArmesDonnees::UnChemin(R.anim_couteau_coups, ++GraineSons);
	JouerMontage(Coup, 0.f, true, true);
	JouerSon(R.son_couteau_air, GetOwner()->GetActorLocation(), 0.8f, 1.f, 15.f, GraineSons);
}

void UHotPointArmesVisuel::CoupVu(bool bTouche)
{
	const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
	const FString Coup = HotPointArmesDonnees::UnChemin(R.anim_couteau_coups, ++GraineSons);
	JouerMontage(Coup, 0.f, true, false);
	JouerSon(bTouche ? R.son_couteau_touche : R.son_couteau_air, GetOwner()->GetActorLocation(), 0.8f, 1.f, 15.f, GraineSons);
}

void UHotPointArmesVisuel::CoupTouche()
{
	const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
	JouerSon(R.son_couteau_touche, GetOwner()->GetActorLocation(), 0.8f, 1.f, 15.f, ++GraineSons);
}

void UHotPointArmesVisuel::RechargeVue(float Duree)
{
	const FArmeAffichee* M = ArmeEnMain();
	if (!M || !GetWorld())
	{
		return;
	}
	DebutRechargeS = GetWorld()->GetTimeSeconds();
	DureeRecharge = Duree;
	JouerMontage(M->V.anim_recharge, Duree, true, EstJoueurLocal());
	JouerSon(M->V.son_recharge, GetOwner()->GetActorLocation(), 0.7f, 1.f, 20.f, ++GraineSons);
	// le chargeur mis et la culasse, aux trois quarts du rechargement
	if (!M->V.son_recharge_fin.IsEmpty())
	{
		const FString Chemins = M->V.son_recharge_fin;
		const int32 Graine = ++GraineSons;
		TWeakObjectPtr<UHotPointArmesVisuel> Moi(this);
		GetWorld()->GetTimerManager().SetTimer(FinRecharge, FTimerDelegate::CreateWeakLambda(this, [Moi, Chemins, Graine]()
		{
			UHotPointArmesVisuel* V = Moi.Get();
			if (V && V->GetOwner() && V->Armes() && V->Armes()->EstEnRechargement())
			{
				V->JouerSon(Chemins, V->GetOwner()->GetActorLocation(), 0.7f, 1.f, 20.f, Graine);
			}
		}), FMath::Max(0.05f, Duree * 0.75f), false);
	}
}

void UHotPointArmesVisuel::Vide()
{
	const FArmeAffichee* M = ArmeEnMain();
	if (M)
	{
		JouerSon(M->V.son_vide, GetOwner()->GetActorLocation(), 0.6f, 1.4f, 10.f, ++GraineSons);
	}
}

void UHotPointArmesVisuel::SortieLocale(FName Nom)
{
	FHotPointLigneArmeVisuel V;
	FHotPointLigneArmeTir T;
	if (!HotPointArmesDonnees::TrouverVisuel(Nom, V))
	{
		return;
	}
	HotPointArmesDonnees::TrouverTir(Nom, T);
	ArmeFPNom = NAME_None;
	JouerMontage(V.anim_sortie, T.sortie_s, false, true);
	JouerSon(V.son_sortie, GetOwner()->GetActorLocation(), 0.6f, 1.f, 15.f, ++GraineSons);
}

void UHotPointArmesVisuel::Touche(bool bATerre)
{
	EtatViseur.Marqueur = 1.f;
	EtatViseur.bMarqueurATerre = bATerre;
	const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
	const FString& Chemins = (bATerre && !R.son_touche_a_terre.IsEmpty()) ? R.son_touche_a_terre : R.son_touche;
	if (USoundBase* Son = Charger<USoundBase>(HotPointArmesDonnees::UnChemin(Chemins, ++GraineSons)))
	{
		UGameplayStatics::PlaySound2D(this, Son, bATerre ? 0.9f : 0.7f, 1.f);
		++NbSonsJoues;
	}
}
