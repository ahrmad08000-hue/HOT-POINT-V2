#include "Player/HotPointJoueurFPS.h"
#include "Vehicles/Habillage/HotPointGestesVoiture.h"
#include "Weapons/HotPointContact.h"
#include "Competences/HotPointCompetences.h"
#include "Partie/Filieres/HotPointSortieJoueur.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Core/HotPointEtatJoueur.h"
#include "Police/HotPointProcedure.h"
#include "Prison/HotPointTableArrestation.h"
#include "Components/CapsuleComponent.h"

#include "HotPoint.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Engine/StaticMesh.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "InputMappingContext.h"
#include "ModeleArme/HotPointTireurPersonnage.h"
#include "ModeleArme/HotPointTirModele.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "Net/UnrealNetwork.h"
#include "Player/HotPointATerrePack.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointTouches.h"
#include "Prison/HotPointSoins.h"
#include "Reseau/HotPointPiloteReseau.h"
#include "UI/HotPointMenusPack.h"
#include "UI/HotPointOptionsTC4.h"
#include "UI/HotPointTextes.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "Weapons/HotPointArmesMains.h"
#include "Weapons/HotPointMods.h"
#include "Components/SpotLightComponent.h"
#include "NiagaraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Weapons/HotPointReculCamera.h"
#include "UObject/StructOnScope.h"
#include "Weapons/HotPointSante.h"

namespace
{
	const TCHAR* ClasseCorpsFPS = TEXT("/Game/MultiplayerFPSKIT/Blueprints/BP_BaseCharacter.BP_BaseCharacter_C");

	/** Une propriété du pack par son nom : cherchée une fois par classe, pas à chaque image (l'éditeur peut refaire la classe : pas de mémoire là) */
	FProperty* ProprieteFPS(const UClass* Classe, FName Nom)
	{
		if (GIsEditor) { return FindFProperty<FProperty>(Classe, Nom); }
		static TMap<TPair<TWeakObjectPtr<const UClass>, FName>, FProperty*> Vues;
		const TPair<TWeakObjectPtr<const UClass>, FName> Cle(Classe, Nom);
		if (FProperty* const* Vue = Vues.Find(Cle)) { return *Vue; }
		return Vues.Add(Cle, FindFProperty<FProperty>(Classe, Nom));
	}

	float ValeurPackFPS(const UObject* Objet, FName Nom, float Defaut)
	{
		const FProperty* P = ProprieteFPS(Objet->GetClass(), Nom);
		if (const auto* F = CastField<FFloatProperty>(P)) { return F->GetPropertyValue_InContainer(Objet); }
		if (const auto* D = CastField<FDoubleProperty>(P)) { return float(D->GetPropertyValue_InContainer(Objet)); }
		return Defaut;
	}

	constexpr float CadenceGlisseFPS = 1.47f; // ABP_Manny
	const FName PistoletFPS(TEXT("PISTOLET"));
	const FName FusilFPS(TEXT("FUSIL_ASSAUT"));
	/** Ce que l'habillage d'une arme ajoute à l'objet du pack ; ce qu'il cache ; ses trois repères */
	const FName EtiquetteHabillageFPS(TEXT("HP_Habillage"));
	const FName EtiquetteCacheFPS(TEXT("HP_Cache"));
	const FName EtiquetteHausseFPS(TEXT("HP_Hausse"));
	const FName EtiquetteGuidonFPS(TEXT("HP_Guidon"));
	const FName EtiquetteBoucheFPS(TEXT("HP_Bouche"));

	FTransform OsAuReposFPS(const USkeletalMeshComponent* M, FName Os)
	{
		const USkeletalMesh* Maillage = M ? M->GetSkeletalMeshAsset() : nullptr;
		const int32 I = Maillage ? Maillage->GetRefSkeleton().FindBoneIndex(Os) : INDEX_NONE;
		return I == INDEX_NONE ? FTransform::Identity : FAnimationRuntime::GetComponentSpaceTransformRefPose(Maillage->GetRefSkeleton(), I);
	}
}

bool HotPointChoisirJoueurFPS(AGameModeBase& Mode, FString& Refus)
{
	Mode.DefaultPawnClass = LoadClass<AHotPointJoueurFPS>(nullptr, ClasseCorpsFPS);
	const UWorld* Monde = Mode.GetWorld();
	if (!Mode.DefaultPawnClass || (Monde && Monde->GetNetDriver() && !Cast<UHotPointPiloteReseau>(Monde->GetNetDriver())))
	{
		Mode.DefaultPawnClass = nullptr;
		Refus = TEXT("Joueur FPS absent, non préparé ou pilote réseau incompatible");
		return false;
	}
	return true;
}

void AHotPointModeFPS::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	if (!HotPointChoisirJoueurFPS(*this, ErrorMessage))
	{
		UE_LOG(LogHotPoint, Error, TEXT("%s"), *ErrorMessage);
	}
}

void AHotPointJoueurFPS::ProcessEvent(UFunction* F, void* P)
{
	// Le Blueprint d'origine lance le salon, le chargement de sauvegarde et un
	// deuxième circuit de dégâts. Couper leurs entrées aussi en jeu local.
	if (F && !F->HasAnyFunctionFlags(FUNC_Native))
	{
		const FName Nom = F->GetFName();
		if (Nom == TEXT("ReceiveBeginPlay") || Nom == TEXT("ReceiveTick") ||
			Nom == TEXT("ReceiveAnyDamage") || Nom == TEXT("OnRep_Health") ||
			Nom == TEXT("OnRep_IsDead") || Nom == TEXT("OnRep_PlayerRespawnTransform") ||
			Nom.ToString().StartsWith(TEXT("InpActEvt_")))
		{
			return;
		}
	}
	Super::ProcessEvent(F, P);
}

void AHotPointJoueurFPS::BeginPlay()
{
	Super::BeginPlay();
	for (UActorComponent* C : GetComponents())
	{
		const FName Type = C->GetClass()->GetFName();
		if (Type == TEXT("AC_Interaction_C") || Type == TEXT("AC_HealthStamina_C"))
		{
			C->Deactivate();
			C->SetComponentTickEnabled(false);
		}
	}
	FHotPointLigneJoueur L;
	HotPointTableJoueur::Trouver(L);
	MarcheFPS = L.vitesse_marche_cm_s;
	AccroupiFPS = GetCharacterMovement()->MaxWalkSpeedCrouched;
	CourseFPS = L.vitesse_course_cm_s;
	GetCharacterMovement()->MaxWalkSpeed = MarcheFPS;
	GetCharacterMovement()->JumpZVelocity = L.saut_cm_s;
	GetCharacterMovement()->AirControl = L.controle_en_l_air;
	GetCharacterMovement()->MaxAcceleration = L.acceleration_marche_cm_s2;
	GetCharacterMovement()->BrakingDecelerationWalking = L.freinage_marche_cm_s2;
	// La friction latérale donne du répondant en changeant de direction. Le freinage
	// est moins brutal au lâcher, surtout après un sprint. Même calcul client/serveur.
	GetCharacterMovement()->GroundFriction = 8.f;
	GetCharacterMovement()->BrakingFrictionFactor = 0.65f;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	JumpMaxCount = 1;
	if (GetNetMode() != NM_DedicatedServer && GetMesh()->GetAnimInstance())
	{
		AnimationArmeeFPS = GetMesh()->GetAnimInstance()->GetClass();
		AnimationLibreFPS = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"));
	}
	MarcheViseeFPS = FMath::Clamp(ValeurPackFPS(this, TEXT("AimWalkSpeed"), AccroupiFPS), 1.f, MarcheFPS);
	FovViseeFPS = FMath::Clamp(ValeurPackFPS(this, TEXT("AimFOV"), 80.f), 1.f, 90.f);
	GlisseFPS = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Character/Animations/Anim_Character_SlidingDown.Anim_Character_SlidingDown"));
	if (GetNetMode() != NM_DedicatedServer)
	{
		DepartSautFPS = LoadObject<USoundBase>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Audio/Character/Jump/SoundCue_Jump.SoundCue_Jump"));
		ReceptionFPS = LoadObject<USoundBase>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Audio/Character/Jump/SoundCue_Land.SoundCue_Land"));
		SonGlisseFPS = LoadObject<USoundBase>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Audio/Character/Slide/SoundCue_Slide.SoundCue_Slide"));
		FinSonGlisseFPS = LoadObject<USoundBase>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Audio/Character/Slide/SoundCue_SlideStop.SoundCue_SlideStop"));
		PorteeGlisseFPS = LoadObject<USoundAttenuation>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Demo/Lyra_Content/Audio/AttenuationPresets/ATT_Foley.ATT_Foley"));
		for (const TCHAR* Nom : { TEXT("CS_Walk"), TEXT("CS_Run"), TEXT("CS_Landing") })
		{
			const FString Classe = FString::Printf(TEXT("/Game/MultiplayerFPSKIT/Blueprints/CameraShakes/%s.%s_C"), Nom, Nom);
			CamerasFPS.Add(LoadClass<UCameraShakeBase>(nullptr, *Classe));
		}
		for (const TCHAR* Nom : { TEXT("Rifle/Anim_Arms_AmericanRifle_Fire"), TEXT("Rifle/Anim_Arms_AmericanRifle_Reload"),
			TEXT("Pistol/Anim_Arms_Pistol_Fire"), TEXT("Pistol/Anim_Arms_Pistol_Reload"),
			TEXT("Rifle/Anim_Arms_AmericanRifle_ReloadEmpty"), TEXT("Pistol/Anim_Arms_Pistol_ReloadEmpty") })
		{
			const FString Chemin = FString(TEXT("/Game/MultiplayerFPSKIT/Character/Animations/WeaponAnims/")) + Nom;
			GestesFPS.Add(LoadObject<UAnimSequence>(nullptr, *(Chemin + TEXT(".") + FPaths::GetCleanFilename(Chemin))));
		}
	}
	UE_LOG(LogHotPoint, Display, TEXT("FPS JOUEUR %s mode=%d mouvement=%d"), *GetName(), int32(GetNetMode()), IsReplicatingMovement());
}

void AHotPointJoueurFPS::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointJoueurFPS, EmplacementFPS);
	DOREPLIFETIME(AHotPointJoueurFPS, ArmePrincipaleFPS);
	DOREPLIFETIME(AHotPointJoueurFPS, bViseeFPS);
	DOREPLIFETIME(AHotPointJoueurFPS, bCourseFPS);
	DOREPLIFETIME(AHotPointJoueurFPS, CaseRechargeFPS);
	DOREPLIFETIME(AHotPointJoueurFPS, FinGlisseFPS);
}

void AHotPointJoueurFPS::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	UEnhancedInputComponent* E = CastChecked<UEnhancedInputComponent>(Input);
	ContexteFPS = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Input/IMC_Player.IMC_Player"));
	if (!ensure(ContexteFPS)) { return; }
	TSet<const UInputAction*> Vues;
	for (const FEnhancedActionKeyMapping& M : ContexteFPS->GetMappings())
	{
		const UInputAction* A = M.Action.Get();
		if (!A || Vues.Contains(A)) { continue; }
		Vues.Add(A);
		const FName Nom = A->GetFName();
		if (Nom == TEXT("IA_Move")) { E->BindAction(A, ETriggerEvent::Triggered, this, &ThisClass::BougerFPS); }
		if (Nom == TEXT("IA_Look")) { E->BindAction(A, ETriggerEvent::Triggered, this, &ThisClass::RegarderFPS); }
		if (Nom == TEXT("IA_Jump"))
		{
			E->BindAction(A, ETriggerEvent::Started, this, &ThisClass::SautFPS);
			E->BindAction(A, ETriggerEvent::Completed, this, &ThisClass::StopJumping);
		}
		if (Nom == TEXT("IA_Run"))
		{
			E->BindAction(A, ETriggerEvent::Started, this, &ThisClass::CourirFPS);
			E->BindAction(A, ETriggerEvent::Completed, this, &ThisClass::RelacherCourseFPS);
			E->BindAction(A, ETriggerEvent::Canceled, this, &ThisClass::RelacherCourseFPS);
		}
		if (Nom == TEXT("IA_FireMode")) { E->BindAction(A, ETriggerEvent::Started, this, &ThisClass::ChangerModeFPS); }
		if (Nom == TEXT("IA_Crouch")) { E->BindAction(A, ETriggerEvent::Started, this, &ThisClass::AccroupirFPS); }
		if (Nom == TEXT("IA_Reload")) { E->BindAction(A, ETriggerEvent::Started, this, &ThisClass::RechargerFPS); }
		if (Nom == TEXT("IA_Aim"))
		{
			E->BindAction(A, ETriggerEvent::Started, this, &ThisClass::ViserFPS);
			E->BindAction(A, ETriggerEvent::Completed, this, &ThisClass::RelacherFPS);
			E->BindAction(A, ETriggerEvent::Canceled, this, &ThisClass::RelacherFPS);
		}
		if (Nom == TEXT("IA_Shoot"))
		{
			E->BindAction(A, ETriggerEvent::Started, this, &ThisClass::DebutTirFPS);
			E->BindAction(A, ETriggerEvent::Completed, this, &ThisClass::FinTirFPS);
			E->BindAction(A, ETriggerEvent::Canceled, this, &ThisClass::FinTirFPS);
		}
	}
	UE_LOG(LogHotPoint, Display, TEXT("FPS ENTREES %s : %d actions"), *GetName(), Vues.Num());
}

void AHotPointJoueurFPS::PawnClientRestart()
{
	Super::PawnClientRestart();
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC && ContexteFPS)
	{
		if (auto* S = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			JoueurLocalFPS = PC->GetLocalPlayer();
			S->AddMappingContext(ContexteFPS, 0);
			HotPointTouches::AppliquerAuJoueur(GetWorld());
		}
	}
}

void AHotPointJoueurFPS::RetirerEntreesFPS()
{
	FinTirFPS();
	if (auto* S = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(JoueurLocalFPS.Get()))
	{
		if (ContexteFPS) { S->RemoveMappingContext(ContexteFPS); }
	}
	JoueurLocalFPS.Reset();
	bActionCourseFPS = bActionViseeFPS = bViseeDemandeeFPS = bCourseDemandeeFPS = false;
	SuivreCameraFPS(false);
}

void AHotPointJoueurFPS::UnPossessed()
{
	RetirerEntreesFPS();
	RegarderDansLaLunetteFPS();
	if (HasAuthority()) { bCourseServeurFPS = bViseeServeurFPS = false; AppliquerPostureFPS(false, false); }
	Super::UnPossessed();
}

void AHotPointJoueurFPS::EndPlay(const EEndPlayReason::Type Raison)
{
	RetirerEntreesFPS();
	RegarderDansLaLunetteFPS();
	if (GlissementAudioFPS.IsValid()) { GlissementAudioFPS->Stop(); }
	if (HasAuthority() && Raison == EEndPlayReason::Destroyed)
	{
		if (AActor* Objet = ObjetFPS()) { Objet->Destroy(); }
	}
	Super::EndPlay(Raison);
}

bool AHotPointJoueurFPS::PeutUtiliserFPS() const
{
	return IsPlayerControlled() && !IsHidden() && FindComponentByClass<UHotPointSante>() &&
		!UHotPointATerrePack::EstNeutralise(this) && !UHotPointPackJoueur::VoitureDe(this) && !(UHotPointSortieJoueur::De(this) && UHotPointSortieJoueur::De(this)->EstSonne()) &&
		!UHotPointContact::EstEtourdi(this);
}

void AHotPointJoueurFPS::BougerFPS(const FInputActionValue& Valeur)
{
	if (!Controller || UHotPointMenusPack::EstOuvert(GetWorld())) { return; }
	const FVector2D V = Valeur.Get<FVector2D>().GetClampedToMaxSize(1.0);
	const FRotationMatrix Axes(FRotator(0, Controller->GetControlRotation().Yaw, 0));
	AddMovementInput(Axes.GetUnitAxis(EAxis::Y), V.X);
	AddMovementInput(Axes.GetUnitAxis(EAxis::X), V.Y);
}

void AHotPointJoueurFPS::RegarderFPS(const FInputActionValue& Valeur)
{
	if (UHotPointMenusPack::EstOuvert(GetWorld())) { return; }
	// fiche 02 (m) : la souris tourne d'autant moins que l'image est grossie, au rapport des tangentes (même ressenti à l'écran)
	ImageRegardFPS = GFrameCounter;
	OrienterFPS(Valeur.Get<FVector2D>());
}

void AHotPointJoueurFPS::OrienterFPS(FVector2D Mouvement)
{
	const FVector2D V = Mouvement * HotPointReglages::Sensibilite() * RapportSensibiliteFPS;
	AddControllerYawInput(V.X);
	AddControllerPitchInput(HotPointReglages::InverserVertical() ? -V.Y : V.Y);
}

bool AHotPointJoueurFPS::CanJumpInternal_Implementation() const
{
	return PeutUtiliserFPS() && Super::CanJumpInternal_Implementation();
}

void AHotPointJoueurFPS::CheckJumpInput(float DeltaTime)
{
	// Le moteur vérifie l'espace libre avant de redresser le personnage.
	// Injecter l'appui au pas où le saut devient autorisé, même après un appui bref.
	if (SautEnAttenteFPS > 0. && IsLocallyControlled() && !bClientUpdating)
	{
		if (GetWorld()->GetTimeSeconds() > SautEnAttenteFPS || !PeutUtiliserFPS() || UHotPointMenusPack::EstOuvert(GetWorld()))
			SautEnAttenteFPS = 0.;
		else if (!bIsCrouched && GetCharacterMovement()->IsMovingOnGround() && CanJump())
			Jump();
	}
	Super::CheckJumpInput(DeltaTime);
	if (bWasJumping) SautEnAttenteFPS = 0.;
}

void AHotPointJoueurFPS::SautFPS()
{
	if (!PeutUtiliserFPS() || UHotPointMenusPack::EstOuvert(GetWorld())) { return; }
	// UnCrouch ne redresse la capsule qu'au pas suivant, après le contrôle du plafond.
	if (bIsCrouched || GetCharacterMovement()->bWantsToCrouch)
	{
		UnCrouch();
		SautEnAttenteFPS = GetWorld()->GetTimeSeconds() + 0.22;
	}
	else if (GetCharacterMovement()->IsFalling())
	{
		SautEnAttenteFPS = GetWorld()->GetTimeSeconds() + 0.12;
	}
	else
	{
		FVector Arrivee;
		float DureeS = 0.f;
		if (FranchitFPS()) { return; }
		if (!TrouverFranchissementFPS(Arrivee, DureeS)) { Jump(); return; }
		// chez lui tout de suite ; le serveur revérifie et suit
		if (!HasAuthority()) { DemarrerFranchissementFPS(Arrivee, DureeS); }
		ServeurFranchirFPS();
	}
}

bool AHotPointJoueurFPS::TrouverFranchissementFPS(FVector& Arrivee, float& DureeS) const
{
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const UWorld* Monde = GetWorld();
	FHotPointLigneArrestation L;
	if (!Monde || !GetCharacterMovement()->IsMovingOnGround() || bIsCrouched || !HotPointTableArrestation::Trouver(HotPointTableArrestation::VersionParDefaut(), L))
	{
		return false;
	}
	const float Rayon = Capsule->GetScaledCapsuleRadius();
	const float Demi = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Centre = GetActorLocation();
	const FVector Pieds = Centre - FVector(0.0, 0.0, Demi);
	const FVector Devant = GetActorForwardVector().GetSafeNormal2D();
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(HotPointFranchir), false, this);
	FCollisionObjectQueryParams Decor;
	Decor.AddObjectTypesToQuery(ECC_WorldStatic);
	Decor.AddObjectTypesToQuery(ECC_WorldDynamic);
	// 1. un mur face à lui ; 2. son dessus, plat, à la bonne hauteur ; 3. la place pour monter puis pour s'y tenir
	const FVector A = Pieds + FVector(0.0, 0.0, L.grimper_hauteur_min_cm * 0.5);
	FHitResult Mur;
	if (!Monde->LineTraceSingleByObjectType(Mur, A, A + Devant * (Rayon + L.grimper_portee_cm), Decor, Requete)
		|| FVector::DotProduct(Mur.ImpactNormal.GetSafeNormal2D(), -Devant) < 0.5)
	{
		return false;
	}
	// le dessus, à la distance du mur où il tiendrait ; rien : le mur est mince, on passe de l'autre côté
	FHitResult Dessus;
	const auto ChercherDessus = [&](double Recul)
	{
		const FVector Bord = Mur.ImpactPoint + Devant * Recul;
		return Monde->LineTraceSingleByObjectType(Dessus, FVector(Bord.X, Bord.Y, Pieds.Z + L.grimper_hauteur_max_cm + 5.0),
			FVector(Bord.X, Bord.Y, Pieds.Z + L.grimper_hauteur_min_cm - 5.0), Decor, Requete) && !Dessus.bStartPenetrating && Dessus.ImpactNormal.Z >= 0.7;
	};
	bool bMince = false;
	if (!ChercherDessus(Rayon + 10.0))
	{
		bMince = true;
		if (!ChercherDessus(6.0)) { return false; }
	}
	const float Hauteur = static_cast<float>(Dessus.ImpactPoint.Z - Pieds.Z);
	if (Hauteur < L.grimper_hauteur_min_cm || Hauteur > L.grimper_hauteur_max_cm) { return false; }
	const FCollisionShape Forme = FCollisionShape::MakeCapsule(Rayon, Demi);
	const FVector Sur = bMince ? Mur.ImpactPoint + Devant * (2.0 * Rayon + 40.0) : Dessus.ImpactPoint;
	Arrivee = FVector(Sur.X, Sur.Y, Dessus.ImpactPoint.Z + Demi + 2.0);
	const FVector Monte(Centre.X, Centre.Y, Arrivee.Z);
	FHitResult Gene;
	if (Monde->OverlapBlockingTestByChannel(Arrivee, FQuat::Identity, ECC_Pawn, Forme, Requete)
		|| Monde->OverlapBlockingTestByChannel(Monte, FQuat::Identity, ECC_Pawn, Forme, Requete)
		|| Monde->SweepSingleByChannel(Gene, Monte, Arrivee, FQuat::Identity, ECC_Pawn, Forme, Requete))
	{
		return false;
	}
	// un muret se passe vite, un grand mur plus lentement
	DureeS = static_cast<float>(FMath::GetMappedRangeValueClamped(FVector2D(L.grimper_hauteur_min_cm, L.grimper_hauteur_max_cm), FVector2D(0.45, L.grimper_duree_s), static_cast<double>(Hauteur)));
	return true;
}

void AHotPointJoueurFPS::ServeurFranchirFPS_Implementation()
{
	FVector Arrivee;
	float DureeS = 0.f;
	if (FranchitFPS() || !PeutUtiliserFPS() || !TrouverFranchissementFPS(Arrivee, DureeS)) { return; }
	if (UHotPointEnduranceJoueur* E = FindComponentByClass<UHotPointEnduranceJoueur>()) { E->ServeurPayerFranchissement(); }
	DemarrerFranchissementFPS(Arrivee, DureeS);
}

void AHotPointJoueurFPS::DemarrerFranchissementFPS(const FVector& Arrivee, float DureeS)
{
	UCharacterMovementComponent* M = GetCharacterMovement();
	DepartFranchiFPS = GetActorLocation();
	ArriveeFranchiFPS = Arrivee;
	DureeFranchiFPS = FMath::Max(0.1f, DureeS);
	DebutFranchiFPS = GetWorld()->GetTimeSeconds();
	VitesseVolAvantFPS = M->MaxFlySpeed;
	M->MaxFlySpeed = 0.f;
	M->StopMovementImmediately();
	M->SetMovementMode(MOVE_Flying);
	// le serveur accepte les positions de ce joueur le temps du mouvement, qu'il a lui-même vérifié
	M->bIgnoreClientMovementErrorChecksAndCorrection = M->bServerAcceptClientAuthoritativePosition = HasAuthority() && !IsLocallyControlled();
}

void AHotPointJoueurFPS::SuivreFranchissementFPS()
{
	if (!FranchitFPS()) { return; }
	UCharacterMovementComponent* M = GetCharacterMovement();
	const double Age = GetWorld()->GetTimeSeconds() - DebutFranchiFPS;
	const bool bMene = IsLocallyControlled();
	// mis à terre, plaqué, étourdi en plein mouvement : il s'arrête là
	const bool bCoupe = !PeutUtiliserFPS();
	if (bMene && !bCoupe)
	{
		// d'abord monter, puis passer par-dessus
		const double T = FMath::Clamp(Age / DureeFranchiFPS, 0.0, 1.0);
		const FVector Monte(DepartFranchiFPS.X, DepartFranchiFPS.Y, ArriveeFranchiFPS.Z);
		SetActorLocation(T < 0.55 ? FMath::InterpEaseInOut(DepartFranchiFPS, Monte, static_cast<float>(T / 0.55), 2.f)
			: FMath::InterpEaseInOut(Monte, ArriveeFranchiFPS, static_cast<float>((T - 0.55) / 0.45), 2.f), false, nullptr, ETeleportType::TeleportPhysics);
		M->Velocity = FVector::ZeroVector;
	}
	// le serveur attend un peu plus (le trajet des messages)
	if (!bCoupe && Age < DureeFranchiFPS + (bMene ? 0.0 : 0.25)) { return; }
	if (!bMene && !bCoupe && FVector::Dist(GetActorLocation(), ArriveeFranchiFPS) > 150.0) { SetActorLocation(ArriveeFranchiFPS, false, nullptr, ETeleportType::TeleportPhysics); }
	DebutFranchiFPS = -1.;
	M->MaxFlySpeed = VitesseVolAvantFPS;
	M->bIgnoreClientMovementErrorChecksAndCorrection = M->bServerAcceptClientAuthoritativePosition = false;
	if (M->MovementMode == MOVE_Flying) { M->SetMovementMode(MOVE_Walking); }
}

void AHotPointJoueurFPS::AccroupirFPS()
{
	if (!PeutUtiliserFPS() || UHotPointMenusPack::EstOuvert(GetWorld())) { return; }
	if (bIsCrouched) { UnCrouch(); } else { Crouch(); }
}

void AHotPointJoueurFPS::AppliquerPostureFPS(bool Course, bool Visee)
{
	const bool bLibre = PeutUtiliserFPS();
	bViseeFPS = bLibre && Visee && EmplacementFPS >= 0;
	bCourseFPS = bLibre && Course && !bViseeFPS && !bIsCrouched &&
		!UHotPointPackJoueur::EstEpuise(this) && UHotPointPackJoueur::PeutCourir(this);
}

void AHotPointJoueurFPS::ServeurPostureFPS_Implementation(bool Course, bool Visee)
{
	bCourseServeurFPS = Course;
	bViseeServeurFPS = Visee;
	AppliquerPostureFPS(Course, Visee);
}

void AHotPointJoueurFPS::CalcCamera(float DeltaTime, FMinimalViewInfo& Vue)
{
	Super::CalcCamera(DeltaTime, Vue);
	// fiche 02 (m) : le grossissement et la durée de la mise en joue viennent de l'arme (Data/Armes_Tir.csv : visee_fov_deg pour une
	// vue à 90°, visee_duree_s ; Black Ops 7 : 245 ms au fusil d'assaut) ; repli : le réglage du pack
	const FName Ligne = LigneFPS();
	if (Ligne != LigneVueFPS)
	{
		LigneVueFPS = Ligne;
		FHotPointLigneArmeTir T;
		const bool bTable = !Ligne.IsNone() && HotPointArmesDonnees::TrouverTir(Ligne, T);
		ChampViseeFPS = bTable && T.visee_fov_deg > 1.f ? T.visee_fov_deg : FovViseeFPS;
		DureeViseeFPS = bTable && T.visee_duree_s > 0.01f ? T.visee_duree_s : 0.2f;
	}
	// T16 : le viseur monté change la durée et le champ de la mise en joue ; une lunette grossit pour de vrai (× par rapport à la hanche)
	const FHotPointEffetsMods Mods = HotPointMods::DuPersonnage(this, Ligne);
	ZoomFPS = FMath::FInterpConstantTo(ZoomFPS, bViseeFPS ? 1.f : 0.f, DeltaTime, 1.f / FMath::Max(0.05f, DureeViseeFPS * Mods.MiseEnJoue));
	Vue.Rotation = GetViewRotation();
	// caméra de la mort : la vue se tourne vers l'endroit d'où venait le coup, puis rend la main
	FVector OrigineMort;
	if (VueMortFPS(&OrigineMort))
	{
		const float Depuis = float(GetWorld()->GetTimeSeconds() - VueMortDebutFPS);
		const float Part = FMath::SmoothStep(0.f, 0.5f, Depuis) * FMath::SmoothStep(0.f, 0.4f, SensationTir(TEXT("vue_mort_s"), 3.f) - Depuis);
		Vue.Rotation = FQuat::Slerp(Vue.Rotation.Quaternion(), (OrigineMort - GetPawnViewLocation()).Rotation().Quaternion(), Part).Rotator();
	}
	const float Hanche = HotPointReglages::ChampDeVision();
	float Champ = ChampViseeFPS + Mods.ChampDeg;
	if (Mods.Zoom > 1.f)
	{
		Champ = 2.f * FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Hanche * 0.5f)) / Mods.Zoom)) * 90.f / FMath::Max(Hanche, 1.f);
	}
	Vue.FOV = Hanche * FMath::Lerp(1.f, Champ / 90.f, FMath::SmoothStep(0.f, 1.f, ZoomFPS));
	const float VitesseCourse = FMath::SmoothStep(MarcheFPS, CourseFPS, float(GetVelocity().Size2D()));
	const float CibleCourse = VitesseCourse * (bGlisseVueFPS ? 5.f : 4.f);
	OuvertureCourseFPS += (CibleCourse - OuvertureCourseFPS) * (1.f - FMath::Exp(-7.f * DeltaTime));
	const float Ouverture = OuvertureCourseFPS * (1.f - ZoomFPS) * HotPointOptionsTC4::Camera();
	Vue.FOV += Ouverture;
	RapportSensibiliteFPS = FMath::Tan(FMath::DegreesToRadians(Vue.FOV * 0.5f)) / FMath::Tan(FMath::DegreesToRadians(FMath::Max(Hanche, 1.f) * 0.5f));
	const FVector Oeil = GetPawnViewLocation();
	// Le modificateur de caméra du jeu anime ensuite le passage à la première
	// personne. Il ne déplace que le rendu local, jamais la capsule réseau.
	// Vue plongeante à courte distance : le décalage d'épaule plaçait une cible
	// centrée à 84 cm hors du cône d'interaction de 40 degrés. Recentrer la vue
	// sans changer les angles ni les portées des règles du jeu.
	const float Angle = FMath::Abs(FRotator::NormalizeAxis(Vue.Rotation.Pitch));
	const float Epaule = 58.f * (1.f - FMath::SmoothStep(15.f, 55.f, Angle));
	const FVector Fin = Oeil + Vue.Rotation.RotateVector(FVector(-334.f - Ouverture * 4.f, Epaule, 8.f));
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointCameraFPS), false, this);
	Params.AddIgnoredActor(ObjetFPS());
	FHitResult Hit;
	Vue.Location = GetWorld()->SweepSingleByChannel(Hit, Oeil, Fin, FQuat::Identity, ECC_Camera,
		FCollisionShape::MakeSphere(12.f), Params) ? Hit.Location : Fin;
	ReculCameraFPS = static_cast<float>(FVector::Distance(Oeil, Vue.Location));
	// fiche 02 (m) : le coup visible de chaque balle et le sursaut du touché, sur l'image seulement (la visée, donc les balles, ne
	// bougent pas) ; ressort amorti critique, solution exacte : le même à toutes les cadences d'image, revient exactement à zéro
	const float W = FMath::Max(SensationTir(TEXT("vue_raideur"), 32.f), 1.f);
	const float E = FMath::Exp(-W * DeltaTime);
	auto Ressort = [&](float& X, float& Vit)
	{
		const float B = Vit + W * X;
		const float NX = (X + B * DeltaTime) * E;
		Vit = (Vit - B * W * DeltaTime) * E;
		X = NX;
	};
	Ressort(CoupVuePitch, VitesseVuePitch);
	Ressort(CoupVueRoulis, VitesseVueRoulis);
	const float Force = HotPointOptionsTC4::Secousses();
	Vue.Rotation.Pitch += CoupVuePitch * Force;
	Vue.Rotation.Roll += (CoupVueRoulis + Appuis.Inclinaison * (1.f - ZoomFPS)) * Force;
}

void AHotPointJoueurFPS::CoupVue(float Pitch, float Roulis)
{
	// une impulsion de vitesse : le ressort critique atteint son sommet (Pitch) en 1/raideur secondes, puis revient
	const float W = FMath::Max(SensationTir(TEXT("vue_raideur"), 32.f), 1.f);
	VitesseVuePitch += Pitch * W * UE_EULERS_NUMBER;
	VitesseVueRoulis += Roulis * W * UE_EULERS_NUMBER;
}

void AHotPointJoueurFPS::SursautFPS(const FVector& Origine, float Degats)
{
	if (!IsLocallyControlled() || IsHidden() || UHotPointPackJoueur::VoitureDe(this)) { return; }
	const FVector VersTir = (Origine - GetActorLocation()).GetSafeNormal2D();
	const float Cote = float(FVector::DotProduct(VersTir, GetActorRightVector()));
	const float S = SensationTir(TEXT("sursaut_deg"), 1.4f) * FMath::Sqrt(FMath::Clamp(Degats / 40.f, 0.f, 1.5f));
	CoupVue(S, -0.7f * Cote * S);
}

bool AHotPointJoueurFPS::VueMortFPS(FVector* Origine) const
{
	const UWorld* Monde = GetWorld();
	const UHotPointSante* Sante = FindComponentByClass<UHotPointSante>();
	const bool bEnCours = Monde && Sante && Sante->EstATerre() && Monde->GetTimeSeconds() - VueMortDebutFPS < SensationTir(TEXT("vue_mort_s"), 3.f);
	if (bEnCours && Origine) { *Origine = VueMortOrigineFPS; }
	return bEnCours;
}

void AHotPointJoueurFPS::ClientVueMortFPS_Implementation(FVector_NetQuantize Origine)
{
	VueMortOrigineFPS = Origine;
	VueMortDebutFPS = GetWorld()->GetTimeSeconds();
}

void AHotPointJoueurFPS::SurToucheFPS(UHotPointSante*, AActor* Auteur)
{
	// l'endroit du coup, figé : la caméra de la mort ne suit pas celui qui a tiré
	if (!Auteur || Auteur == this) { return; }
	const APawn* Pion = Cast<APawn>(Auteur);
	OrigineCoupSubiFPS = Pion ? Pion->GetPawnViewLocation() : Auteur->GetActorLocation();
}

void AHotPointJoueurFPS::SuivreVueMortFPS()
{
	UHotPointSante* Sante = SanteSuivieFPS.Get();
	if (!Sante)
	{
		Sante = FindComponentByClass<UHotPointSante>();
		if (!Sante) { return; }
		SanteSuivieFPS = Sante;
		Sante->OnTouche.AddUObject(this, &AHotPointJoueurFPS::SurToucheFPS);
	}
	const bool bATerre = Sante->EstATerre();
	if (bATerre && !bATerreVuFPS && !OrigineCoupSubiFPS.IsZero()) { ClientVueMortFPS(OrigineCoupSubiFPS); }
	if (!bATerre && bATerreVuFPS) { OrigineCoupSubiFPS = FVector::ZeroVector; }
	bATerreVuFPS = bATerre;
}

float AHotPointJoueurFPS::SensationTir(const TCHAR* Nom, float Defaut)
{
	static TMap<FString, float> Valeurs;
	static bool bLu = false;
	if (!bLu)
	{
		bLu = true;
		TArray<TMap<FString, FString>> L;
		if (!HotPointUI::LireCsv(TEXT("Data/SensationTir.csv"), L))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Data/SensationTir.csv introuvable : réglages par défaut"));
		}
		for (const TMap<FString, FString>& R : L)
		{
			const FString N = HotPointUI::Chaine(R, TEXT("Name")).TrimStartAndEnd();
			if (!N.IsEmpty()) { Valeurs.Add(N, HotPointUI::Nombre(R, TEXT("valeur"))); }
		}
	}
	const float* V = Valeurs.Find(Nom);
	return V ? *V : Defaut;
}

FName AHotPointJoueurFPS::LigneFPS() const
{
	return EmplacementFPS == 0 ? ArmePrincipaleFPS : EmplacementFPS == 1 ? PistoletFPS : NAME_None;
}

bool AHotPointJoueurFPS::CorpsLibreFPS() const
{
	return AnimationLibreFPS && GetMesh()->GetAnimClass() == AnimationLibreFPS.Get();
}

bool AHotPointJoueurFPS::PoingFPS() const
{
	const FHotPointArmeMains* A = HotPointArmesMains::Trouver(LigneFPS());
	return A && A->bPoing;
}

void AHotPointJoueurFPS::SuivreArmePrincipaleFPS(bool bLibre)
{
	const UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(this);
	if (!HasAuthority() || !Mu) { return; }
	// la dernière arme principale reçue : celle du lobby remplace le fusil du kit
	FName Voulue;
	for (const FHotPointBallesMunitions& C : Mu->GetEtat().Chargeurs)
	{
		const FHotPointArmeMains* A = HotPointArmesMains::Trouver(C.Nom);
		if (A && A->Case == 0) { Voulue = C.Nom; }
	}
	if (Voulue != ArmePrincipaleFPS)
	{
		ArmePrincipaleFPS = Voulue;
		ForceNetUpdate();
	}
	if (bLibre && EmplacementFPS == 0 && ArmeEquipeeFPS != ArmePrincipaleFPS)
	{
		EquiperFPS(ArmePrincipaleFPS.IsNone() ? 1 : 0);
	}
}

int32 AHotPointJoueurFPS::CaseSuivanteFPS(int32 Sens) const
{
	// -1 mains vides, 0 arme principale (sautée s'il n'en a pas), 1 pistolet
	int32 C = CaseFPS();
	do { C = C + Sens > 1 ? -1 : C + Sens < -1 ? 1 : C + Sens; } while (C == 0 && ArmePrincipaleFPS.IsNone());
	return C;
}

AActor* AHotPointJoueurFPS::ObjetFPS() const
{
	static const FName NomObjet(TEXT("SpawnedItem"));
	const FObjectPropertyBase* P = CastField<FObjectPropertyBase>(ProprieteFPS(GetClass(), NomObjet));
	return P ? Cast<AActor>(P->GetObjectPropertyValue_InContainer(this)) : nullptr;
}

void AHotPointJoueurFPS::DemanderCaseFPS(int32 Indice)
{
	if (!PeutUtiliserFPS() || Indice < -1 || Indice > 1 || UHotPointMenusPack::EstOuvert(GetWorld())) { return; }
	bCoupDuFPS = false;
	FinTirFPS();
	ServeurCaseFPS(Indice);
}

void AHotPointJoueurFPS::ServeurCaseFPS_Implementation(int32 Indice)
{
	if (Indice >= -1 && Indice <= 1 && PeutUtiliserFPS() && GetWorld()->GetTimeSeconds() >= ProchaineCaseFPS)
	{
		bMainsVidesFPS = false;
		EquiperFPS(Indice);
	}
}

void AHotPointJoueurFPS::EquiperFPS(int32 Indice)
{
	const FName Arme = Indice == 0 ? ArmePrincipaleFPS : Indice == 1 ? PistoletFPS : NAME_None;
	if (!HasAuthority() || (Indice == EmplacementFPS && Arme == ArmeEquipeeFPS)) { return; }
	UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(this);
	if (!Mu) { return; }
	if (Indice >= 0)
	{
		const FHotPointArmeMains* Tenue = HotPointArmesMains::Trouver(Arme);
		if (!Tenue || !Mu->GetEtat().Chargeurs.ContainsByPredicate(
			[Arme](const FHotPointBallesMunitions& C) { return C.Nom == Arme; })) { return; }
		// Réutiliser la pose en main du pack seulement en appel interne serveur.
		// Le client ne transmet ni classe, ni objet, ni quantité.
		UClass* Classe = LoadClass<AActor>(nullptr, *Tenue->Classe);
		UFunction* F = FindFunction(TEXT("ROS_SpawnItemOnHand"));
		FClassProperty* Param = F ? FindFProperty<FClassProperty>(F, TEXT("Class")) : nullptr;
		if (!ensure(Classe && Param && Classe->IsChildOf(Param->MetaClass))) { return; }
		FStructOnScope Memoire(F);
		Param->SetObjectPropertyValue_InContainer(Memoire.GetStructMemory(), Classe);
		ProcessEvent(F, Memoire.GetStructMemory());
		if (!IsValid(ObjetFPS()) || !ObjetFPS()->IsA(Classe))
		{
			UE_LOG(LogHotPoint, Error, TEXT("FPS équipement manquant %s"), *Classe->GetName());
			return;
		}
		ObjetFPS()->SetReplicates(true);
		ObjetFPS()->SetOwner(this);
		ObjetFPS()->SetActorEnableCollision(false);
		ObjetFPS()->ForceNetUpdate();
	}
	else
	{
		if (AActor* Ancien = ObjetFPS(); IsValid(Ancien)) { Ancien->Destroy(); }
		bViseeFPS = false;
	}
	EmplacementFPS = static_cast<int8>(Indice);
	ArmeEquipeeFPS = Arme;
	ProchaineCaseFPS = GetWorld()->GetTimeSeconds() + 0.25;
	Mu->ServeurSuivre();
	ForceNetUpdate();
	UE_LOG(LogHotPoint, Display, TEXT("FPS EQUIPE %s %s"), *GetName(), *LigneFPS().ToString());
}

int32 AHotPointJoueurFPS::VersionMunitionsFPS() const
{
	const auto* Mu = UHotPointMunitionsJoueur::De(this);
	return Mu ? Mu->GetEtat().Version : -1;
}

void AHotPointJoueurFPS::LireBallesFPS(int32& Chargeur, int32& Max, int32& Reserve, float& Recharge) const
{
	Chargeur = Max = Reserve = 0;
	Recharge = -1.f;
	const UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(this);
	FHotPointLigneArme L;
	const FName Ligne = LigneFPS();
	if (!Mu || Ligne.IsNone() || !HotPointTablesJeu::TrouverArme(Ligne, L)) { return; }
	const FHotPointEtatMunitions& E = Mu->GetEtat();
	const FHotPointEffetsMods Mods = HotPointMods::DuPersonnage(this, Ligne);
	Max = HotPointMods::Chargeur(L.chargeur, Mods);
	for (const auto& C : E.Chargeurs) { if (C.Nom == Ligne) { Chargeur = C.Balles; } }
	for (const auto& C : E.Reserve) { if (C.Nom == L.calibre) { Reserve = C.Balles; } }
	if (E.ArmeEnRecharge == Ligne && L.rechargement_s > 0)
	{
		const AGameStateBase* Partie = GetWorld()->GetGameState();
		const double T = Partie ? Partie->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
		Recharge = FMath::Clamp(1.0 - (E.FinRechargeS - T) / (HotPointCompetences::Reduire(this, TEXT("RECHARGEMENT"), L.rechargement_s) * Mods.Recharge), 0.0, 1.0);
	}
}

void AHotPointJoueurFPS::RechargerFPS()
{
	if (UHotPointMenusPack::EstOuvert(GetWorld()) || !PeutUtiliserFPS() || LigneFPS().IsNone()) { return; }
	bCoupDuFPS = false;
	FinTirFPS();
	if (UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(this))
	{
		// un second appui pendant la recharge : le geste net
		if (Mu->GetEtat().ArmeEnRecharge == LigneFPS() && Mu->GetEtat().ClicRechargeS > 0.f) { GesteNetFPS(*Mu); return; }
		Mu->ServerRecharger(LigneFPS());
	}
}

bool AHotPointJoueurFPS::CourtFPS() const
{
	const bool bCourse = HasAuthority() ? bCourseFPS : bCourseDemandeeFPS && !bViseeDemandeeFPS;
	return bCourse && !bIsCrouched && GetVelocity().Size2D() > MarcheFPS * 1.05f;
}

double AHotPointJoueurFPS::HeureServeurFPS() const
{
	const AGameStateBase* Partie = GetWorld()->GetGameState();
	return Partie ? Partie->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

void AHotPointJoueurFPS::SonClicFPS(float Hauteur)
{
	if (!ClicFPS) { ClicFPS = LoadObject<USoundBase>(nullptr, TEXT("/Game/HotPoint/Audio/HP_Clic.HP_Clic")); }
	if (ClicFPS) { UGameplayStatics::PlaySound2D(this, ClicFPS, 1.f, Hauteur); }
}

void AHotPointJoueurFPS::SuivreClicFPS()
{
	const UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(this);
	if (!Mu) { return; }
	const FHotPointEtatMunitions& E = Mu->GetEtat();
	if (E.ArmeEnRecharge == LigneFPS() && E.ClicRechargeS > 0.f && E.ClicRechargeS != ClicJoueFPS && HeureServeurFPS() >= E.ClicRechargeS)
	{
		ClicJoueFPS = E.ClicRechargeS;
		SonClicFPS(1.f);
	}
}

void AHotPointJoueurFPS::GesteNetFPS(UHotPointMunitionsJoueur& Munitions)
{
	const float Clic = Munitions.GetEtat().ClicRechargeS;
	const double Heure = HeureServeurFPS();
	// trop tôt (le double appui du début) : rien, l'essai reste libre ; ensuite un seul essai
	if (Clic == GesteFaitFPS || Heure < Clic - FHotPointRegistreMunitions::ReglageGeste(TEXT("appui_avant_s"), 0.3f)) { return; }
	GesteFaitFPS = Clic;
	Munitions.ServerGesteRecharge(static_cast<float>(Heure));
	// le retour, tout de suite et chez lui : le même calcul que le serveur ; bien et parfait ont chacun leur son
	const int32 Note = FHotPointRegistreMunitions::JugerGeste(Heure, Clic);
	if (Note > 0) { SonClicFPS(Note == 2 ? 1.6f : 1.25f); }
	if (Note == 2) { CoupVue(SensationTir(TEXT("vue_coup_fusil_deg"), 0.45f), 0.f); }
}

void AHotPointJoueurFPS::DebutTirFPS()
{
	ImageTirFPS = GFrameCounter;
	bTirTenuFPS = true;
	bCoupDuFPS = false;
	// GDD maître §9 : au sortir de la course, l'arme remonte avant de tirer (ModeleArme.csv, course_vers_tir_s, 0,15 s au plus)
	FHotPointLigneModeleArme M;
	if (HotPointModeleArme::Ligne(LigneFPS(), M) && GetWorld()->GetTimeSeconds() < FinCourseFPS + M.CourseVersTirS)
	{
		ProchainCoupFPS = FMath::Max(ProchainCoupFPS, FinCourseFPS + M.CourseVersTirS);
		bCoupDuFPS = true;
	}
	TirerFPS();
}

void AHotPointJoueurFPS::FinTirFPS()
{
	bTirDirectFPS = false;
	bTirTenuFPS = false;
}

void AHotPointJoueurFPS::TirerFPS()
{
	if (const auto* Agent = AHotPointEtatJoueur::De(this); Agent && Agent->EstCivil()) { return; }
	const APlayerController* Joueur = Cast<APlayerController>(GetController());
	if ((!bTirTenuFPS && !bCoupDuFPS) || FranchitFPS() || !Joueur || Joueur->bShowMouseCursor || !IsLocallyControlled() || !PeutUtiliserFPS() || UHotPointMenusPack::EstOuvert(GetWorld()))
	{
		bCoupDuFPS = false;
		FinTirFPS();
		return;
	}
	const double T = GetWorld()->GetTimeSeconds();
	if (T < ProchainCoupFPS) { return; }
	UHotPointTirModele* Modele = UHotPointTirModele::De(this);
	UHotPointTireurPersonnage* Tireur = FindComponentByClass<UHotPointTireurPersonnage>();
	int32 Chargeur, Max, Reserve;
	float Recharge;
	LireBallesFPS(Chargeur, Max, Reserve, Recharge);
	FHotPointLigneArme L;
	if (!Modele || !Tireur || !UHotPointPackJoueur::TirParLeModele(this) || Chargeur <= 0 ||
		Recharge >= 0 || !HotPointTablesJeu::TrouverArme(LigneFPS(), L) || L.cadence_par_s <= 0)
	{
		bCoupDuFPS = false;
		FinTirFPS();
		return;
	}
	Tireur->Suivre();
	FHotPointResultatTir R;
	// La confirmation du dernier coup peut arriver après plusieurs images.
	// Ne pas envoyer de coups en trop pendant cet aller-retour.
	if (CasePrevueFPS != CaseFPS() || T >= RevoirPrevisionFPS)
	{
		CasePrevueFPS = CaseFPS();
		BallesPrevuesFPS = Chargeur;
	}
	if (BallesPrevuesFPS <= 0) { bCoupDuFPS = false; FinTirFPS(); return; }
	bCoupDuFPS = false;
	PasDeCourseFPS = T + SensationTir(TEXT("course_reprise_s"), 0.35f);
	if (Modele->TirerLocal(R))
	{
		UHotPointPackJoueur::JournaliserTir(this, R, GetViewRotation().Vector());
		// fiche 02 (m) : le recul part AVEC la balle (avant : quand le chargeur reçu du serveur baissait, en retard et par à-coups) ;
		// le coup de la visée est celui que le modèle d'arme vient de calculer (même motif, même tirage que le serveur)
		const bool bPoing = PoingFPS();
		if (UHotPointReculCamera* Recul = UHotPointReculCamera::Pour(this)) { Recul->Coup(LigneFPS(), R.Recul * (1.f - HotPointCompetences::Bonus(this, TEXT("RECUL")) / 100.f)); }
		const float Part = FMath::Lerp(1.f, SensationTir(TEXT("vue_part_visee"), 0.55f), ZoomFPS);
		CoupVue(SensationTir(bPoing ? TEXT("vue_coup_pistolet_deg") : TEXT("vue_coup_fusil_deg"), bPoing ? 0.9f : 0.45f) * Part,
			((++NumeroCoupVue % 2) ? 1.f : -1.f) * SensationTir(TEXT("vue_roulis_deg"), 0.35f) * Part);
		const APlayerController* PCTir = Cast<APlayerController>(GetController());
		if (UHotPointChampDeVision* Champ = PCTir && PCTir->PlayerCameraManager ? Cast<UHotPointChampDeVision>(
			PCTir->PlayerCameraManager->FindCameraModifierByClass(UHotPointChampDeVision::StaticClass())) : nullptr)
		{
			Champ->CoupDArme(bPoing);
		}
		BallesPrevuesFPS = FMath::Min(Chargeur, BallesPrevuesFPS) - 1;
		RevoirPrevisionFPS = T + 0.8;
		JouerGesteFPS(false);
		const double Pas = 1.0 / L.cadence_par_s;
		ProchainCoupFPS = (ProchainCoupFPS > T - Pas * 0.5 ? ProchainCoupFPS : T) + Pas;
		// T11 : en rafale seulement les armes automatiques (Data/Armes_Tir.csv, mode AUTO) ; B les met au coup par coup
		FHotPointLigneArmeTir Regles;
		if (bCoupParCoupFPS || !HotPointArmesDonnees::TrouverTir(LigneFPS(), Regles) || !HotPointArmesDonnees::EstAuto(Regles)) { FinTirFPS(); }
	}
}

void AHotPointJoueurFPS::JouerGesteFPS(bool Recharge)
{
	const FName Ligne = LigneFPS();
	const FHotPointArmeMains* Tenue = HotPointArmesMains::Trouver(Ligne);
	if (!Tenue || GetNetMode() == NM_DedicatedServer) { return; }
	bool bVide = false;
	if (Recharge && IsLocallyControlled())
	{
		int32 Chargeur, Max, Reserve;
		float Progression;
		LireBallesFPS(Chargeur, Max, Reserve, Progression);
		bVide = Chargeur == 0 && Max > 0;
	}
	if (!Recharge)
	{
		EffetsVisuelsFPS();
		SonDuCoupFPS();
	}
	UAnimInstance* Corps = GetMesh()->GetAnimInstance();
	if (!Corps) { return; }
	FHotPointLigneArme L;
	FHotPointLigneArmeTir Regles;
	HotPointTablesJeu::TrouverArme(Ligne, L);
	HotPointArmesDonnees::TrouverTir(Ligne, Regles);
	UAnimSequenceBase* Anim = nullptr;
	int32 Boucles = 1;
	if (Ligne == FusilFPS || Ligne == PistoletFPS)
	{
		const int32 I = Recharge && bVide ? 4 + CaseFPS() : 2 * CaseFPS() + (Recharge ? 1 : 0);
		Anim = GestesFPS.IsValidIndex(I) ? GestesFPS[I].Get() : nullptr;
	}
	else if (!Recharge)
	{
		Anim = Tenue->GesteTir.IsEmpty() ? GesteObjetFPS(TEXT("Character_Fire")) : LoadObject<UAnimSequenceBase>(nullptr, *Tenue->GesteTir);
	}
	else
	{
		Anim = GesteObjetFPS(bVide ? TEXT("Character_ReloadEmpty") : TEXT("Character_Reload"));
		if (!Anim)
		{
			// le fusil à pompe : une cartouche par geste, répété le temps de la recharge ; vide : la première dans la chambre
			Anim = GesteObjetFPS(bVide ? TEXT("Character_ReloadEmptyBegin") : TEXT("Character_ReloadLoop"));
			if (Anim && !bVide && Anim->GetPlayLength() > 0.1f) { Boucles = FMath::Max(1, FMath::RoundToInt(L.rechargement_s / Anim->GetPlayLength())); }
		}
	}
	if (!Anim) { return; }
	float Vitesse = 1.f;
	if (Recharge) { Vitesse = L.rechargement_s > 0.f ? Boucles * Anim->GetPlayLength() / (HotPointCompetences::Reduire(this, TEXT("RECHARGEMENT"), L.rechargement_s) * HotPointMods::DuPersonnage(this, Ligne).Recharge) : 1.f; }
	// la pompe et la culasse sont dans le geste du tir : il doit être fini quand le coup suivant est permis
	else if (Regles.mode == TEXT("POMPE") || Regles.mode == TEXT("VERROU")) { Vitesse = FMath::Max(1.f, Anim->GetPlayLength() * L.cadence_par_s); }
	RelierGestesFPS(Recharge);
	Corps->PlaySlotAnimationAsDynamicMontage(Anim, TEXT("DefaultSlot"), 0.04f, 0.08f, Vitesse, Boucles);
}

void AHotPointJoueurFPS::RelierGestesFPS(bool bRelier) const
{
	// Le schéma des bras (ABP_FP_ArmsProcedural), branché après celui du corps, repose les mains sur l'arme : sans ce lien, un geste joué
	// sur le corps n'y arrive jamais et le rechargement était invisible (mesuré le 27/12 : 1 cm de mouvement des mains).
	// Le tir n'est pas relié : sa sensation, notée par le créateur, reste celle d'avant.
	for (UAnimInstance* Lie : static_cast<const USkeletalMeshComponent*>(GetMesh())->GetLinkedAnimInstances())
	{
		if (Lie) { Lie->SetUseMainInstanceMontageEvaluationData(bRelier); }
	}
}

UAnimSequenceBase* AHotPointJoueurFPS::GesteObjetFPS(const TCHAR* Nom) const
{
	const AActor* Objet = ObjetFPS();
	const FObjectPropertyBase* P = IsValid(Objet) ? FindFProperty<FObjectPropertyBase>(Objet->GetClass(), Nom) : nullptr;
	return P ? Cast<UAnimSequenceBase>(P->GetObjectPropertyValue_InContainer(Objet)) : nullptr;
}

USceneComponent* AHotPointJoueurFPS::RepereObjetFPS(FName Etiquette) const
{
	const AActor* Objet = ObjetFPS();
	return IsValid(Objet) ? Objet->FindComponentByTag<USceneComponent>(Etiquette) : nullptr;
}

void AHotPointJoueurFPS::SonDuCoupFPS()
{
	const FName Ligne = LigneFPS();
	const FHotPointArmeMains* Tenue = HotPointArmesMains::Trouver(Ligne);
	if (!Tenue || Tenue->SonTir.IsEmpty() || !IsValid(ObjetFPS())) { return; }
	TObjectPtr<USoundBase>& Son = SonsTirFPS.FindOrAdd(Ligne);
	if (!Son) { Son = LoadObject<USoundBase>(nullptr, *Tenue->SonTir); }
	TObjectPtr<USoundAttenuation>& Portee = PorteesTirFPS.FindOrAdd(Ligne);
	if (!Portee)
	{
		Portee = NewObject<USoundAttenuation>(this);
		Portee->Attenuation.AttenuationShapeExtents = FVector(400.f);
		Portee->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
		Portee->Attenuation.dBAttenuationAtMax = -60.f;
	}
	if (Son)
	{
		// T16 : bruit ×0,25 au silencieux : deux fois moins fort chez soi, entendu quatre fois moins loin, un peu plus sec
		const float Bruit = HotPointMods::DuPersonnage(this, Ligne).Bruit;
		Portee->Attenuation.FalloffDistance = FMath::Max(500.f, Tenue->SonPorteeM * 100.f * Bruit);
		UGameplayStatics::PlaySoundAtLocation(this, Son, ObjetFPS()->GetActorLocation(), FRotator::ZeroRotator, Tenue->SonVolume * FMath::Sqrt(FMath::Max(0.f, Bruit)),
			Tenue->SonHauteur * (Bruit < 0.9f ? 1.18f : 1.f), 0.f, Portee);
	}
}

void AHotPointJoueurFPS::RetirerHabillageFPS(AActor* Objet)
{
	if (!IsValid(Objet)) { return; }
	TInlineComponentArray<USceneComponent*> Tout(Objet);
	for (USceneComponent* C : Tout)
	{
		if (C->ComponentTags.Remove(EtiquetteCacheFPS) > 0) { C->SetHiddenInGame(false); }
	}
	for (USceneComponent* C : Tout)
	{
		if (C->ComponentTags.Contains(EtiquetteHabillageFPS)) { C->DestroyComponent(); }
	}
}

void AHotPointJoueurFPS::HabillerObjetFPS()
{
	AActor* Objet = ObjetFPS();
	const FName Ligne = LigneFPS();
	const double T = GetWorld()->GetTimeSeconds();
	if (!IsValid(Objet)) { ObjetHabilleFPS.Reset(); return; }
	const UHotPointAccessoires* Accessoires = UHotPointAccessoires::De(this);
	const int32 VersionMods = Accessoires ? Accessoires->GetVersion() : 0;
	if (ObjetHabilleFPS.Get() == Objet && LigneHabilleeFPS == Ligne && VersionModsFPS == VersionMods && (RehabillerFPS <= 0. || T < RehabillerFPS)) { return; }
	VersionModsFPS = VersionMods;
	// une 2e fois un peu après : le Blueprint du pack pose ses accessoires dans les images qui suivent sa naissance
	RehabillerFPS = ObjetHabilleFPS.Get() == Objet && LigneHabilleeFPS == Ligne ? 0. : T + 0.3;
	ObjetHabilleFPS = Objet;
	LigneHabilleeFPS = Ligne;
	RetirerHabillageFPS(Objet);
	LampeFPS = nullptr;
	PointLaserFPS = nullptr;
	const FHotPointArmeMains* A = HotPointArmesMains::Trouver(Ligne);
	USkeletalMeshComponent* Base = nullptr;
	for (USkeletalMeshComponent* M : TInlineComponentArray<USkeletalMeshComponent*>(Objet))
	{
		if (M->GetFName() == TEXT("SkeletalMesh")) { Base = M; }
	}
	const TArray<FName> Montes = HotPointMods::PortesPar(this, Ligne);
	if (!A || !Base || (A->Corps.IsEmpty() && A->Pieces.Num() == 0 && !A->bMire && !A->bBouche && Montes.Num() == 0)) { return; }
	// T16 : un viseur monté remplace les organes de visée d'origine (ils passeraient devant la lentille)
	const HotPointMods::FMod* Viseur = nullptr;
	for (const FName Nom : Montes)
	{
		const HotPointMods::FMod* M = HotPointMods::Trouver(Nom);
		if (M && M->Emplacement == HotPointMods::EEmplacement::Optique && !M->Maillage.IsEmpty()) { Viseur = M; }
	}
	HotPointMods::FPlaces Places;
	const bool bPlaces = Montes.Num() > 0 && HotPointMods::Places(Ligne, Places);

	const auto Poser = [&](USceneComponent* C, USceneComponent* Parent, const FTransform& Place, FName Os, FName Etiquette)
	{
		C->ComponentTags.Add(EtiquetteHabillageFPS);
		if (!Etiquette.IsNone()) { C->ComponentTags.Add(Etiquette); }
		if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(C))
		{
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			P->SetGenerateOverlapEvents(false);
			P->SetCanEverAffectNavigation(false);
		}
		C->SetupAttachment(Parent, Os);
		C->SetRelativeTransform(Place);
		C->RegisterComponent();
		Objet->AddInstanceComponent(C);
	};
	// le repère du modèle (Y le canon, Z le haut) dans celui de l'objet du pack
	const FTransform Modele(FQuat::Identity, A->CorpsPlace, FVector(A->Echelle));
	USkeletalMeshComponent* Corps = Base;
	if (!A->Corps.IsEmpty())
	{
		USkeletalMesh* Maillage = LoadObject<USkeletalMesh>(nullptr, *A->Corps);
		if (!Maillage) { UE_LOG(LogHotPoint, Warning, TEXT("FPS ARME : modele introuvable %s"), *A->Corps); return; }
		// l'objet du fusil reste là, caché : il porte l'animation (main, chargeur) ; son modèle est remplacé
		for (UPrimitiveComponent* P : TInlineComponentArray<UPrimitiveComponent*>(Objet))
		{
			if (!P->bHiddenInGame) { P->ComponentTags.Add(EtiquetteCacheFPS); P->SetHiddenInGame(true); }
		}
		Base->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		Corps = NewObject<USkeletalMeshComponent>(Objet, NAME_None, RF_Transient);
		Corps->SetSkeletalMeshAsset(Maillage);
		Poser(Corps, Base, Modele, NAME_None, NAME_None);
	}
	if (A->Corps.IsEmpty() && (A->bMire || (Viseur && bPlaces)))
	{
		// sa propre lunette : les organes de visée d'origine dépassaient dedans
		for (UStaticMeshComponent* P : TInlineComponentArray<UStaticMeshComponent*>(Objet))
		{
			const FName Nom = P->GetFName();
			if ((Nom == TEXT("FrontSight") || Nom == TEXT("RearSight") || Nom == TEXT("OpticSight")) && !P->bHiddenInGame)
			{
				P->ComponentTags.Add(EtiquetteCacheFPS);
				P->SetHiddenInGame(true);
			}
		}
	}
	for (const FHotPointPieceMains& Piece : A->Pieces)
	{
		if (Viseur && Piece.Maillage.Contains(TEXT("_Sight_"))) { continue; }
		UStaticMesh* Maillage = LoadObject<UStaticMesh>(nullptr, *Piece.Maillage);
		if (!Maillage) { UE_LOG(LogHotPoint, Warning, TEXT("FPS ARME : piece introuvable %s"), *Piece.Maillage); continue; }
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Objet, NAME_None, RF_Transient);
		C->SetStaticMesh(Maillage);
		static const FName OsChargeur(TEXT("w_magazine"));
		if (Piece.Os == TEXT("Magazine") && Corps != Base && Base->GetBoneIndex(OsChargeur) != INDEX_NONE)
		{
			// le chargeur suit celui du fusil caché : la main le retire et le remet pendant la recharge
			const FTransform Place = OsAuReposFPS(Corps, Piece.Os) * Modele;
			Poser(C, Base, Place.GetRelativeTransform(OsAuReposFPS(Base, OsChargeur)), OsChargeur, NAME_None);
		}
		else { Poser(C, Corps, FTransform(Piece.Place), Piece.Os, NAME_None); }
	}
	const FTransform Repere = Corps != Base ? Modele : FTransform::Identity;
	if (Viseur && bPlaces)
	{
		// la ligne de mire passe par le centre de la lentille du viseur monté
		const FVector Lentille = Places.Optique + FVector(0.f, 0.f, 2.8f * Viseur->Echelle.Z);
		const FTransform VersBase = Corps != Base ? Modele : FTransform::Identity;
		Poser(NewObject<USceneComponent>(Objet, NAME_None, RF_Transient), Base, FTransform(VersBase.TransformPosition(Lentille - FVector(0.f, 4.f, 0.f))), NAME_None, EtiquetteHausseFPS);
		Poser(NewObject<USceneComponent>(Objet, NAME_None, RF_Transient), Base, FTransform(VersBase.TransformPosition(Lentille + FVector(0.f, 12.f, 0.f))), NAME_None, EtiquetteGuidonFPS);
	}
	else if (A->bMire)
	{
		Poser(NewObject<USceneComponent>(Objet, NAME_None, RF_Transient), Base, FTransform(Repere.TransformPosition(A->Hausse)), NAME_None, EtiquetteHausseFPS);
		Poser(NewObject<USceneComponent>(Objet, NAME_None, RF_Transient), Base, FTransform(Repere.TransformPosition(A->Guidon)), NAME_None, EtiquetteGuidonFPS);
	}
	if (A->bBouche)
	{
		Poser(NewObject<USceneComponent>(Objet, NAME_None, RF_Transient), Base,
			FTransform(Base->GetSocketTransform(TEXT("Muzzle"), RTS_Component).GetRotation(), Repere.TransformPosition(A->Bouche)), NAME_None, EtiquetteBoucheFPS);
	}
	// T16 : les accessoires montés, posés sur le modèle de l'arme (Data/Mods_Places.csv)
	if (bPlaces)
	{
		for (const FName Nom : Montes)
		{
			const HotPointMods::FMod* M = HotPointMods::Trouver(Nom);
			if (!M) { continue; }
			const FVector Ou = M->Emplacement == HotPointMods::EEmplacement::Bouche ? Places.Bouche
				: M->Emplacement == HotPointMods::EEmplacement::Optique ? Places.Optique
				: (M->bLaser || M->LampeM > 0.f) ? Places.Cote : Places.Dessous;
			if (!M->Maillage.IsEmpty())
			{
				if (UStaticMesh* Maillage = LoadObject<UStaticMesh>(nullptr, *M->Maillage))
				{
					UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Objet, NAME_None, RF_Transient);
					C->SetStaticMesh(Maillage);
					Poser(C, Corps, FTransform(FRotator::ZeroRotator, Ou, M->Echelle), NAME_None, NAME_None);
				}
				else
				{
					UE_LOG(LogHotPoint, Warning, TEXT("FPS ARME : accessoire introuvable %s"), *M->Maillage);
				}
			}
			if (M->LampeM > 0.f)
			{
				USpotLightComponent* Lampe = NewObject<USpotLightComponent>(Objet, NAME_None, RF_Transient);
				Lampe->SetIntensityUnits(ELightUnits::Candelas);
				// à l'échelle des phares des voitures (165 cd) : de nuit, plus fort éblouit tout à deux mètres
				Lampe->SetIntensity(220.f);
				Lampe->SetSpecularScale(0.2f);
				Lampe->SetAttenuationRadius(M->LampeM * 100.f);
				Lampe->SetInnerConeAngle(10.f);
				Lampe->SetOuterConeAngle(24.f);
				Lampe->SetLightColor(FLinearColor(1.f, 0.96f, 0.88f));
				Lampe->SetCastShadows(false);
				// Y est le canon dans le repère de l'arme : le faisceau (X) est tourné vers lui. La source est devant la
				// bouche, silencieux compris : sinon elle éblouit l'arme elle-même
				const FVector Devant(Ou.X, FMath::Max(Places.Bouche.Y, Ou.Y) + 26.f, Ou.Z);
				Poser(Lampe, Corps, FTransform(FRotator(0.f, 90.f, 0.f), Devant), NAME_None, NAME_None);
				LampeFPS = Lampe;
			}
			if (M->bLaser)
			{
				// le point : une petite bille rouge qui brille, comme les halos des voitures de police (la matière
				// à projeter du pack ne s'affiche pas, même agrandie vingt fois)
				UStaticMesh* Bille = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
				UMaterialInterface* Brillant = LoadObject<UMaterialInterface>(nullptr,
					TEXT("/Engine/EngineDebugMaterials/M_SimpleUnlitTranslucent.M_SimpleUnlitTranslucent"));
				if (Bille && Brillant)
				{
					UStaticMeshComponent* Point = NewObject<UStaticMeshComponent>(Objet, NAME_None, RF_Transient);
					UMaterialInstanceDynamic* Rouge = UMaterialInstanceDynamic::Create(Brillant, Point);
					Rouge->SetVectorParameterValue(TEXT("Color"), FLinearColor(10.f, 0.f, 0.f, 1.f));
					Point->SetStaticMesh(Bille);
					Point->SetMaterial(0, Rouge);
					Point->SetCastShadow(false);
					Point->SetHiddenInGame(true);
					Point->SetUsingAbsoluteLocation(true);
					Point->SetUsingAbsoluteRotation(true);
					Point->SetUsingAbsoluteScale(true);
					Poser(Point, Corps, FTransform::Identity, NAME_None, NAME_None);
					PointLaserFPS = Point;
				}
			}
		}
	}
	UE_LOG(LogHotPoint, Display, TEXT("FPS ARME %s : %s habille en %s (%d accessoires)"), *GetName(), *Objet->GetName(), *Ligne.ToString(), Montes.Num());
}

void AHotPointJoueurFPS::SuivreLaserFPS()
{
	UStaticMeshComponent* Point = PointLaserFPS.Get();
	UWorld* Monde = GetWorld();
	if (!Point || !Monde) { return; }
	// le point est là où le porteur regarde, jusqu'à 60 m : les autres le voient sur le mur, ou sur eux
	const FVector Depart = GetPawnViewLocation();
	const FVector Fin = Depart + GetBaseAimRotation().Vector() * 6000.f;
	FCollisionQueryParams Sans(SCENE_QUERY_STAT(HotPointLaser), false, this);
	if (AActor* Objet = ObjetFPS()) { Sans.AddIgnoredActor(Objet); }
	FHitResult Touche;
	const bool bTouche = PeutUtiliserFPS() && Monde->LineTraceSingleByChannel(Touche, Depart, Fin, ECC_Visibility, Sans);
	Point->SetHiddenInGame(!bTouche);
	if (bTouche)
	{
		// un point de 2,4 cm de près, grossi avec la distance pour rester visible (la bille du moteur mesure 100 cm)
		const float Large = 2.4f + FMath::Clamp(Touche.Distance / 6000.f, 0.f, 1.f) * 7.f;
		Point->SetWorldLocation(Touche.ImpactPoint + Touche.ImpactNormal * (Large * 0.3f));
		Point->SetWorldScale3D(FVector(Large / 100.f));
	}
}

void AHotPointJoueurFPS::RegarderDansLaLunetteFPS()
{
	FHotPointLigneArmeTir Regles;
	const FName Ligne = LigneFPS();
	APlayerController* PC = Cast<APlayerController>(GetController());
	const bool bDedans = PC && PC->IsLocalController() && PC->GetViewTarget() == this && bViseeFPS && ZoomFPS > 0.85f && PeutUtiliserFPS()
		&& HotPointArmesDonnees::TrouverTir(Ligne, Regles) && (Regles.lunette != 0 || HotPointMods::DuPersonnage(this, Ligne).Zoom > 1.f);
	bLunetteFPS = bDedans;
	// 24/12 : le dos au mur, la caméra se rapproche jusqu'à entrer dans le corps : il n'est plus dessiné tant qu'elle est trop près
	const bool bTropPres = PC && PC->IsLocalController() && PC->GetViewTarget() == this && !HotPointReglages::VuePremierePersonne() && !bViseeFPS
		&& ReculCameraFPS < (bCorpsCacheFPS ? 95.f : 75.f);
	const bool bCacher = bDedans || bTropPres;
	if (bCacher == bCorpsCacheFPS && (!bCacher || ObjetCacheFPS.Get() == ObjetFPS())) { return; }
	// son propre corps et son arme ne sont pas dessinés chez lui (les autres les voient toujours)
	if (APlayerController* Avant = LunetteChezFPS.Get())
	{
		Avant->HiddenActors.Remove(this);
		if (AActor* O = ObjetCacheFPS.Get()) { Avant->HiddenActors.Remove(O); }
	}
	LunetteChezFPS.Reset();
	ObjetCacheFPS.Reset();
	if (bCacher)
	{
		LunetteChezFPS = PC;
		ObjetCacheFPS = ObjetFPS();
		PC->HiddenActors.AddUnique(this);
		if (AActor* O = ObjetFPS()) { PC->HiddenActors.AddUnique(O); }
	}
	bCorpsCacheFPS = bCacher;
}

void AHotPointJoueurFPS::ConfirmerCoupFPS(FName ArmeValidee)
{
	if (!HasAuthority()) { return; }
	UHotPointPackJoueur::DeclarerTir(this, ArmeValidee, GetWorld()->GetTimeSeconds());
	// revenu depuis peu : il attaque, il n'est plus protégé
	if (auto* Reap = UHotPointReapparitionPartie::Get(this)) { Reap->ServeurSignalerTir(GetPlayerState()); }
	if (ArmeValidee == LigneFPS())
	{
		int32 Chargeur, Max, Reserve;
		float Recharge;
		LireBallesFPS(Chargeur, Max, Reserve, Recharge);
		if (Chargeur == 0 && Reserve > 0 && Recharge < 0.f)
		{
			if (auto* Mu = UHotPointMunitionsJoueur::De(this)) { Mu->ServeurDemanderRecharge(ArmeValidee); }
		}
	}
	if (LigneFPS() == ArmeValidee) { EffetCoupFPS(); }
}

void AHotPointJoueurFPS::EffetCoupFPS_Implementation()
{
	if (!IsLocallyControlled()) { JouerGesteFPS(false); }
}

void AHotPointJoueurFPS::ChoisirAllureFPS()
{
	if (!AnimationArmeeFPS || !AnimationLibreFPS || IsHidden()) return;
	// À mains vides, la marche, le sprint et la réception du mannequin libèrent les épaules.
	// L'arme conserve son propre graphe avec visée, recul et rechargement.
	const bool Libre = EmplacementFPS < 0 && !UHotPointATerrePack::EstNeutralise(this) &&
		(!bIsCrouched || bGlisseVueFPS || FinGlisseFPS > 0. || bCourseFPS);
	UClass* Voulue = Libre ? AnimationLibreFPS.Get() : AnimationArmeeFPS.Get();
	if (GetMesh()->GetAnimClass() == Voulue) return;
	if (auto* G = UHotPointGestesVoiture::De(this); G && G->JoueUnMontage()) return;
	GetMesh()->SetAnimInstanceClass(Voulue);
	if (!GetMesh()->GetAnimInstance())
	{
		AnimationLibreFPS = nullptr;
		GetMesh()->SetAnimInstanceClass(AnimationArmeeFPS);
	}
}

void AHotPointJoueurFPS::ActualiserAnimationsFPS()
{
	// Le graphe d'animation du pack lit ces propriétés sur chaque copie du corps.
	const auto Ecrire = [this](const TCHAR* Nom, bool Valeur)
	{
		if (FBoolProperty* P = CastField<FBoolProperty>(ProprieteFPS(GetClass(), Nom)))
		{
			P->SetPropertyValue_InContainer(this, Valeur);
		}
	};
	Ecrire(TEXT("IsAim"), bViseeFPS);
	Ecrire(TEXT("IsRun"), bCourseFPS);
	Ecrire(TEXT("Crouched"), bIsCrouched);
	Ecrire(TEXT("IsSliding"), bGlisseVueFPS);
	const bool bRecharge = RechargeFPS();
	if (bRecharge) { CasePrevueFPS = -1; }
	if (!bRecharge && bRechargeVueFPS && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->StopSlotAnimation(0.08f, TEXT("DefaultSlot"));
	}
	if (bRecharge && !bRechargeVueFPS) { JouerGesteFPS(true); }
	bRechargeVueFPS = bRecharge;
}

static TAutoConsoleVariable<FString> CVarTenueArmeFPS(TEXT("HotPoint.FPS.TenueArme"), TEXT(""),
	TEXT("Essais : place de l'arme sur le corps vu de l'extérieur, « x y z tangage lacet roulis » ; vide : Data/Armes_Mains.csv"));

void AHotPointJoueurFPS::PlacerArmeFPS(float DeltaTime)
{
	// Le pack envoie cette place par ROS_PoseLocRot, message d'un client que l'on refuse (n'importe quelle pose passerait). Sans elle,
	// le fusil restait à zéro, c'est-à-dire dans la tête (la place se mesure depuis elle). Chaque machine l'écrit elle-même d'après l'arme répliquée : rien ne circule.
	// Dans sa propre vue par les yeux (ou en visée), l'arme est déjà placée devant l'œil par la caméra : la place du pack reste nulle.
	const bool bYeux = IsLocallyControlled() && (HotPointReglages::VuePremierePersonne() || bViseeFPS);
	PartDehorsFPS = FMath::FInterpConstantTo(PartDehorsFPS, bYeux ? 0.f : 1.f, DeltaTime, 5.f);
	FVector Lieu = FVector::ZeroVector;
	FRotator Tour = FRotator::ZeroRotator;
	if (const FHotPointArmeMains* Tenue = LigneFPS().IsNone() ? nullptr : HotPointArmesMains::Trouver(LigneFPS()))
	{
		Lieu = Tenue->TenueLieu;
		Tour = Tenue->TenueTour;
	}
	const FString Essai = CVarTenueArmeFPS.GetValueOnGameThread();
	TArray<FString> V;
	if (!Essai.IsEmpty() && Essai.ParseIntoArray(V, TEXT(" "), true) == 6)
	{
		Lieu = FVector(FCString::Atof(*V[0]), FCString::Atof(*V[1]), FCString::Atof(*V[2]));
		Tour = FRotator(FCString::Atof(*V[3]), FCString::Atof(*V[4]), FCString::Atof(*V[5]));
	}
	const float Part = FMath::SmoothStep(0.f, 1.f, PartDehorsFPS);
	if (!bViseeFPS && !RechargeFPS() && !Lieu.IsZero())
	{
		// Repère de l'arme du pack : X vers le haut, Z vers la droite.
		Lieu += FVector(Appuis.MainsCm.Z, Appuis.MainsCm.X, Appuis.MainsCm.Y);
		Tour.Roll += Appuis.Inclinaison;
	}
	Lieu *= Part;
	Tour = FQuat::Slerp(FQuat::Identity, Tour.Quaternion(), Part).Rotator();
	const auto Ecrire = [](UObject* Objet, const TCHAR* Nom, const UScriptStruct* Type, const void* Valeur)
	{
		const FStructProperty* P = Objet ? CastField<FStructProperty>(ProprieteFPS(Objet->GetClass(), Nom)) : nullptr;
		if (P && P->Struct == Type) { P->CopyCompleteValue(P->ContainerPtrToValuePtr<void>(Objet), Valeur); }
	};
	const UScriptStruct* V3 = TBaseStructure<FVector>::Get();
	const UScriptStruct* R3 = TBaseStructure<FRotator>::Get();
	// Le schéma d'animation lit deux endroits : le composant du pack pour son propre corps, ces variables du joueur pour les autres
	Ecrire(this, TEXT("BaseLocRep"), V3, &Lieu);
	Ecrire(this, TEXT("BaseRotRep"), R3, &Tour);
	// En joue, vu des autres : l'arme monte à l'œil droit (X vers le haut, Z vers la droite), à la même distance
	const FVector EnJoue = Lieu.IsZero() ? Lieu : FVector(-2.f, Lieu.Y, 4.f);
	Ecrire(this, TEXT("AimLocRep"), V3, &EnJoue);
	Ecrire(this, TEXT("AimRotRep"), R3, &Tour);
	if (IsLocallyControlled())
	{
		if (!TenueFPS.IsValid())
		{
			for (UActorComponent* C : GetComponents())
			{
				if (C && C->GetClass()->GetName() == TEXT("AC_ProceduralAnimation_C")) { TenueFPS = C; break; }
			}
		}
		for (const TCHAR* Nom : {TEXT("HandLocation"), TEXT("HandTargetLocation")}) { Ecrire(TenueFPS.Get(), Nom, V3, &Lieu); }
		for (const TCHAR* Nom : {TEXT("HandRotation"), TEXT("HandTargetRotation")}) { Ecrire(TenueFPS.Get(), Nom, R3, &Tour); }
	}
}

void AHotPointJoueurFPS::ChangerModeFPS()
{
	FHotPointLigneArmeTir Regles;
	if (!HotPointArmesDonnees::TrouverTir(LigneFPS(), Regles) || !HotPointArmesDonnees::EstAuto(Regles) || !PeutUtiliserFPS() || UHotPointMenusPack::EstOuvert(GetWorld())) { return; }
	FinTirFPS();
	bCoupParCoupFPS = !bCoupParCoupFPS;
	UE_LOG(LogHotPoint, Display, TEXT("FPS MODE %s"), bCoupParCoupFPS ? TEXT("simple") : TEXT("auto"));
}

void AHotPointJoueurFPS::EffetsVisuelsFPS()
{
	const FName Ligne = LigneFPS();
	const FHotPointArmeMains* Tenue = HotPointArmesMains::Trouver(Ligne);
	AActor* Objet = ObjetFPS();
	const float Flamme = HotPointMods::DuPersonnage(this, Ligne).Flash;
	if (!IsValid(Objet) || !Tenue || Tenue->Eclair.IsEmpty() || Flamme <= 0.01f) { return; }
	TObjectPtr<UNiagaraSystem>& Eclair = EclairsArmesFPS.FindOrAdd(Ligne);
	if (!Eclair) { Eclair = LoadObject<UNiagaraSystem>(nullptr, *Tenue->Eclair); }
	if (!Eclair) { return; }
	// cache-flamme : la même flamme, réduite
	const auto Reduire = [Flamme](UNiagaraComponent* N) { if (N && Flamme < 0.99f) { N->SetRelativeScale3D(FVector(FMath::Max(0.3f, Flamme))); } };
	if (USceneComponent* Bouche = RepereObjetFPS(EtiquetteBoucheFPS))
	{
		Reduire(UNiagaraFunctionLibrary::SpawnSystemAttached(Eclair, Bouche, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true));
		return;
	}
	TInlineComponentArray<USkeletalMeshComponent*> Pieces(Objet);
	for (USkeletalMeshComponent* Piece : Pieces)
	{
		if (Piece && Piece->IsVisible() && Piece->DoesSocketExist(TEXT("Muzzle")))
		{
			Reduire(UNiagaraFunctionLibrary::SpawnSystemAttached(Eclair, Piece, TEXT("Muzzle"),
				FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true));
			break;
		}
	}
}

void AHotPointJoueurFPS::SuivreCameraFPS(bool bActif)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	APlayerCameraManager* Cam = PC ? PC->PlayerCameraManager.Get() : nullptr;
	const float Intensite = bActif && Cam ? HotPointOptionsTC4::Secousses() : 0.f;
	const bool bMarche = bActif && Intensite > 0.f && Cam && Cam->GetViewTarget() == this && !bViseeFPS && !bGlisseVueFPS &&
		GetCharacterMovement()->IsMovingOnGround() && GetVelocity().SizeSquared2D() > 1.;
	const int32 Allure = bMarche ? (bCourseFPS ? 1 : 0) : -1;
	if (Allure != AllureCameraFPS || Cam != CameraLocaleFPS.Get())
	{
		if (CameraLocaleFPS.IsValid() && BalancementFPS.IsValid())
		{
			CameraLocaleFPS->StopCameraShake(BalancementFPS.Get(), !bActif || bViseeFPS || Intensite <= 0.f);
		}
		CameraLocaleFPS = Cam;
		AllureCameraFPS = Allure;
		BalancementFPS.Reset();
	}
	if (Cam && CamerasFPS.IsValidIndex(Allure) && CamerasFPS[Allure])
	{
		const float Vitesse = FMath::Max(1.f, bCourseFPS ? CourseFPS : MarcheFPS);
		const float Force = ValeurPackFPS(this, bCourseFPS ? TEXT("RunCameraShake") : TEXT("WalkCameraShake"), 0.f)
			* Intensite * FMath::SmoothStep(0.f, Vitesse, float(GetVelocity().Size2D()));
		if (!BalancementFPS.IsValid() || BalancementFPS->IsFinished())
			BalancementFPS = Cam->StartCameraShake(CamerasFPS[Allure], Force);
		else BalancementFPS->ShakeScale = Force;
	}
}

void AHotPointJoueurFPS::Landed(const FHitResult& Hit)
{
	const float Reception = FHotPointAppuis::Reception(GetVelocity(), Hit.ImpactNormal, GetCharacterMovement()->JumpZVelocity);
	Super::Landed(Hit);
	if (GetNetMode() == NM_DedicatedServer || Reception <= 0.f) return;
	Appuis.Compression = Reception;
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC && PC->IsLocalController() && PC->PlayerCameraManager && PC->GetViewTarget() == this &&
		PeutUtiliserFPS() && !bViseeFPS && CamerasFPS.IsValidIndex(2) && CamerasFPS[2])
	{
		const float Force = ValeurPackFPS(this, TEXT("LandCameraShake"), 0.f) * Reception * HotPointOptionsTC4::Secousses();
		if (Force > 0.f) PC->PlayerCameraManager->StartCameraShake(CamerasFPS[2], Force);
	}
}

void AHotPointJoueurFPS::ActualiserGlisseFPS(bool bLibre)
{
	const AGameStateBase* Partie = GetWorld()->GetGameState();
	const double T = Partie ? Partie->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	const float Duree = GlisseFPS ? GlisseFPS->GetPlayLength() / CadenceGlisseFPS : 0.9f;
	if (Duree <= 0.f) { return; }
	UCharacterMovementComponent* Mouvement = GetCharacterMovement();
	if (bLibre && Mouvement->IsMovingOnGround() && bCourseFPS && !bIsCrouched && GetVelocity().Size2D() > MarcheFPS * 1.18f)
	{
		DernierElanFPS = T;
		ElanFPS = FMath::Min(CourseFPS, float(GetVelocity().Size2D()));
	}
	if (HasAuthority())
	{
		const auto* Soins = FindComponentByClass<UHotPointSoins>();
		const auto* Mu = UHotPointMunitionsJoueur::De(this);
		const bool Permise = bLibre && bIsCrouched && Mouvement->IsMovingOnGround() && !bViseeServeurFPS &&
			(!Soins || !Soins->GetIndexMouvement()) && Mu && Mu->GetEtat().ArmeEnRecharge.IsNone();
		// On conserve uniquement l'élan de course déjà observé par le serveur.
		// Aucun décalage d'acteur, la capsule reste soumise aux collisions du moteur.
		if (!Permise || FinGlisseFPS <= T) { FinGlisseFPS = 0.; }
		if (Permise && !bEtaitAccroupiFPS && T >= ProchaineGlisseFPS && T - DernierElanFPS <= 0.14 && GetVelocity().Size2D() > MarcheFPS)
		{
			FinGlisseFPS = T + Duree;
			ProchaineGlisseFPS = FinGlisseFPS + 0.35;
			ForceNetUpdate();
		}
		bEtaitAccroupiFPS = bIsCrouched;
	}
	const bool Active = bLibre && FinGlisseFPS > T && bIsCrouched && Mouvement->IsMovingOnGround();
	if (Active && bLibre)
	{
		const float Reste = FMath::Clamp(float(FinGlisseFPS - T) / Duree, 0.f, 1.f);
		Mouvement->MaxWalkSpeedCrouched = FMath::Lerp(AccroupiFPS, FMath::Max(MarcheFPS, ElanFPS), FMath::SmoothStep(0.f, 1.f, Reste));
	}
	if (bGlisseVueFPS == Active) { return; }
	bGlisseVueFPS = Active;
	if (Active)
	{
		FrictionAvantGlisseFPS = Mouvement->GroundFriction;
		FreinAvantGlisseFPS = Mouvement->BrakingDecelerationWalking;
		FacteurAvantGlisseFPS = Mouvement->BrakingFrictionFactor;
		Mouvement->BrakingFrictionFactor = 2.f;
		Mouvement->GroundFriction = 0.55f;
		Mouvement->BrakingDecelerationWalking = 320.f;
	}
	else
	{
		Mouvement->GroundFriction = FrictionAvantGlisseFPS;
		Mouvement->BrakingDecelerationWalking = FreinAvantGlisseFPS;
		Mouvement->BrakingFrictionFactor = FacteurAvantGlisseFPS;
		if (bLibre && (HasAuthority() || IsLocallyControlled())) { UnCrouch(); }
	}
	if (!GlisseFPS) { return; }
	if (GetNetMode() == NM_DedicatedServer) { return; }
	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		const FName Creneau = Anim->GetClass() == AnimationLibreFPS.Get() ? TEXT("DefaultSlot") : TEXT("Slide");
		if (Active)
		{
			Anim->PlaySlotAnimationAsDynamicMontage(GlisseFPS, Creneau, 0.06f, 0.12f, CadenceGlisseFPS);
		}
		else if (Anim->DynamicMontage_IsPlayingFrom(GlisseFPS))
		{
			Anim->StopSlotAnimation(0.1f, Creneau);
		}
	}
	if (GlissementAudioFPS.IsValid()) { GlissementAudioFPS->FadeOut(0.08f, 0.f); }
	USoundBase* Son = Active ? SonGlisseFPS.Get() : FinSonGlisseFPS.Get();
	if (Son && PorteeGlisseFPS && !IsHidden())
	{
		const float Allure = FMath::Clamp(float(GetVelocity().Size2D()) / FMath::Max(1.f, CourseFPS), 0.f, 1.f);
		GlissementAudioFPS = UGameplayStatics::SpawnSoundAttached(Son, GetRootComponent(), NAME_None,
			FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true,
			FMath::Lerp(0.35f, 1.f, Allure), FMath::Lerp(0.92f, 1.04f, Allure), 0.f, PorteeGlisseFPS);
	}
	UE_LOG(LogHotPoint, Display, TEXT("FPS GLISSE %s %d"), *GetName(), Active);
}

// Essais de T11 : donner une arme principale (jamais dans un jeu livré ; seul le serveur ou la partie seul peut la donner)
#if !UE_BUILD_SHIPPING
namespace
{
	int32 DonnerArmeATousFPS(UWorld* Monde, FName Arme)
	{
		int32 N = 0;
		FHotPointLigneArme L;
		if (!Monde || Monde->GetNetMode() == NM_Client || !HotPointArmesMains::Trouver(Arme) || !HotPointTablesJeu::TrouverArme(Arme, L)) { return 0; }
		for (TActorIterator<AHotPointJoueurFPS> It(Monde); It; ++It)
		{
			UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(*It);
			if (Mu && Mu->ServeurDonnerArme(Arme)) { Mu->ServeurDonner(L.calibre, L.chargeur * 2); ++N; }
		}
		UE_LOG(LogHotPoint, Warning, TEXT("T11 ARMES : %s donnee a %d joueurs"), *Arme.ToString(), N);
		return N;
	}

	FAutoConsoleCommandWithWorldAndArgs CmdDonnerArmeFPS(TEXT("HotPoint.ArmesMains.Donner"), TEXT("T11, essais, serveur : donne cette arme (Data/Armes.csv) à tous les joueurs"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde) { if (Args.Num()) { DonnerArmeATousFPS(Monde, FName(*Args[0])); } }));

	FAutoConsoleCommandWithWorldAndArgs CmdCaseFPS(TEXT("HotPoint.ArmesMains.Case"), TEXT("Essais : comme la touche du joueur d'ici : -1 mains vides, 0 arme principale, 1 pistolet"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			const APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			if (AHotPointJoueurFPS* J = PC && Args.Num() ? Cast<AHotPointJoueurFPS>(PC->GetPawn()) : nullptr) { J->DemanderCaseFPS(FCString::Atoi(*Args[0])); }
		}));

	TAutoConsoleVariable<float> CVarTournerArmesFPS(TEXT("HotPoint.ArmesMains.Tourner"), 0.f,
		TEXT("T11, essais, serveur : quand deux joueurs sont là, donne une arme nouvelle toutes les N secondes (0 : jamais)"));

	void TournerArmesFPS(UWorld* Monde)
	{
		static double Prochaine = 0.;
		static int32 Rang = 0;
		static const TCHAR* Armes[] = { TEXT("PISTOLET_LOURD"), TEXT("MITRAILLETTE"), TEXT("FUSIL_POMPE"), TEXT("FUSIL_PRECISION"), TEXT("MITRAILLEUSE") };
		const float Pas = CVarTournerArmesFPS.GetValueOnGameThread();
		if (Pas <= 0.f || !Monde || !Monde->IsGameWorld() || Monde->GetNetMode() == NM_Client || Rang >= UE_ARRAY_COUNT(Armes)) { return; }
		int32 N = 0;
		for (TActorIterator<AHotPointJoueurFPS> It(Monde); It; ++It) { N += It->GetController() ? 1 : 0; }
		const double T = Monde->GetTimeSeconds();
		if (N < 2) { Prochaine = T + 12.; return; }
		if (T >= Prochaine && DonnerArmeATousFPS(Monde, Armes[Rang]) > 0) { ++Rang; Prochaine = T + Pas; }
	}
}
#endif

void AHotPointJoueurFPS::Tick(float Dt)
{
	Super::Tick(Dt);
	SuivreFranchissementFPS();
	const bool bLibre = PeutUtiliserFPS();
	ChoisirAllureFPS();
	ActualiserGlisseFPS(bLibre);
	if (SautEnAttenteFPS > 0. && !bIsCrouched && bLibre && IsLocallyControlled() &&
		GetWorld()->GetTimeSeconds() <= SautEnAttenteFPS && GetCharacterMovement()->IsMovingOnGround() &&
		!UHotPointMenusPack::EstOuvert(GetWorld()) && CanJump())
	{
		// Inscrit aussi l'appui dans le mouvement envoyé au serveur.
		Jump();
	}
	if (HasAuthority())
	{
		if (!bKitInitialFPS && bLibre && UHotPointMunitionsJoueur::De(this))
		{
			bKitInitialFPS = true;
			SuivreArmePrincipaleFPS(false);
			// T60 : l'arme en main dehors rend recherché ; un voleur commence donc les mains vides, l'arme se sort par choix
			const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(this);
			bMainsVidesFPS = Etat && Etat->GetEquipe() != EHotPointEquipe::Police;
			if (!bMainsVidesFPS) { EquiperFPS(ArmePrincipaleFPS.IsNone() ? 1 : 0); }
			else if (UHotPointProcedure* Ecran = UHotPointProcedure::De(this)) { Ecran->ServeurDire(TEXT("1 OU 2 : SORTIR TON ARME. DEHORS, ELLE TE REND RECHERCHÉ"), 8.f); }
		}
		else if (bMainsVidesFPS && bLibre && AHotPointEtatJoueur::De(this) && AHotPointEtatJoueur::De(this)->GetEquipe() == EHotPointEquipe::Police)
		{
			bMainsVidesFPS = false;
			EquiperFPS(ArmePrincipaleFPS.IsNone() ? 1 : 0);
		}
#if !UE_BUILD_SHIPPING
		TournerArmesFPS(GetWorld());
#endif
		if (const auto* Agent = AHotPointEtatJoueur::De(this); Agent && Agent->EstCivil()) { bMainsVidesFPS = true; }
		SuivreArmePrincipaleFPS(bLibre);
		SuivreVueMortFPS();
		AppliquerPostureFPS(bCourseServeurFPS, bViseeServeurFPS);
		const auto* Mu = UHotPointMunitionsJoueur::De(this);
		CaseRechargeFPS = bLibre && Mu && Mu->GetEtat().ArmeEnRecharge == LigneFPS() ? EmplacementFPS : -1;
		if (AActor* Objet = ObjetFPS(); IsValid(Objet) && Objet->IsHidden() == bLibre)
		{
			Objet->SetActorHiddenInGame(!bLibre);
		}
	}
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC && PC->IsLocalController())
	{
		const bool bActif = bLibre && !PC->bShowMouseCursor && !UHotPointMenusPack::EstOuvert(GetWorld());
		if (auto* EtatLocal = AHotPointEtatJoueur::De(this); bActif && EtatLocal) { EtatLocal->NaviguerGuichet(PC); }
		// Au retour du lobby ou du véhicule, un contexte peut manquer un événement.
		// Garder les actions du pack prioritaires et ne jamais compter la souris deux fois.
		if (bActif && ImageRegardFPS != GFrameCounter && !PC->IsLookInputIgnored())
		{
			float X = 0.f, Y = 0.f;
			PC->GetInputMouseDelta(X, Y);
			if (X != 0.f || Y != 0.f) { OrienterFPS(FVector2D(X, Y)); }
		}
		const FKey Tir = HotPointTouches::Touche(TEXT("Tirer"));
		if (!bActif || (bTirDirectFPS && !PC->IsInputKeyDown(Tir))) { FinTirFPS(); }
		else if (!bTirTenuFPS && ImageTirFPS != GFrameCounter && PC->WasInputKeyJustPressed(Tir))
		{
			DebutTirFPS();
			bTirDirectFPS = bTirTenuFPS;
		}
		// tirer coupe la course (GDD maître §9) ; elle reprend seule un instant après le dernier coup
		const double Heure = GetWorld()->GetTimeSeconds();
		if (!bActif) { bCoupDuFPS = false; }
		else if (bTirTenuFPS || bCoupDuFPS) { PasDeCourseFPS = Heure + SensationTir(TEXT("course_reprise_s"), 0.35f); }
		const bool Course = bActif && Heure >= PasDeCourseFPS && (bActionCourseFPS || PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Courir"))));
		const bool Visee = bActif && (bActionViseeFPS || PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Viser"))));
		if (Course != bCourseDemandeeFPS || Visee != bViseeDemandeeFPS)
		{
			bCourseDemandeeFPS = Course;
			bViseeDemandeeFPS = Visee;
			ServeurPostureFPS(Course, Visee);
		}
		if (Course && !Visee && !bIsCrouched && GetVelocity().Size2D() > MarcheFPS * 1.05f) { FinCourseFPS = Heure; }
		if (bActif)
		{
			if (HotPointTouches::JustePressee(PC, TEXT("Arme1"))) { DemanderCaseFPS(0); }
			else if (HotPointTouches::JustePressee(PC, TEXT("Arme2"))) { DemanderCaseFPS(1); }
			else if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) { DemanderCaseFPS(CaseSuivanteFPS(1)); }
			else if (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)) { DemanderCaseFPS(CaseSuivanteFPS(-1)); }
		}
		SuivreCameraFPS(bActif);
		SuivreClicFPS();
		if (bTirTenuFPS || bCoupDuFPS) { TirerFPS(); }
	}
	else if (JoueurLocalFPS.IsValid()) { RetirerEntreesFPS(); }
	if (UHotPointContact::EstEtourdi(this))
	{
		// T38 : étourdi : il traîne les pieds, ou ne bouge plus (taser)
		GetCharacterMovement()->MaxWalkSpeed = MarcheFPS * UHotPointContact::PartVitesse(this);
		GetCharacterMovement()->MaxWalkSpeedCrouched = FMath::Min(GetCharacterMovement()->MaxWalkSpeed, AccroupiFPS);
	}
	if (bLibre)
	{
		const auto* Soins = FindComponentByClass<UHotPointSoins>();
		const uint8 Soin = Soins ? Soins->GetIndexMouvement() : 0;
		float Vitesse = Soin ? MarcheFPS * UHotPointSoins::FacteurVitesseIndex(Soin)
			: bCourseFPS ? HotPointCompetences::Augmenter(this, TEXT("COURSE"), CourseFPS) : MarcheFPS;
		// T11 : une arme lourde ralentit son porteur (Data/Armes.csv, vitesse_porteur_pct ; mitrailleuse 70 %)
		FHotPointLigneArme Poids;
		if (!LigneFPS().IsNone() && HotPointTablesJeu::TrouverArme(LigneFPS(), Poids) && Poids.vitesse_porteur_pct > 0.f) { Vitesse *= Poids.vitesse_porteur_pct / 100.f; }
		if (bViseeFPS) { Vitesse = FMath::Min(Vitesse, MarcheViseeFPS); }
		GetCharacterMovement()->MaxWalkSpeed = Vitesse;
		if (!bGlisseVueFPS) { GetCharacterMovement()->MaxWalkSpeedCrouched = FMath::Min(Vitesse, AccroupiFPS); }
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		const UCharacterMovementComponent* Pas = GetCharacterMovement();
		if (bLibre && (IsLocallyControlled() || WasRecentlyRendered(0.25f)))
			Appuis.Avancer(Dt, GetVelocity(), GetActorQuat(), Pas->CurrentFloor.HitResult.ImpactNormal,
				MarcheFPS, CourseFPS, Pas->MaxAcceleration, Pas->IsMovingOnGround(), bIsCrouched);
		else Appuis = FHotPointAppuis();
		HabillerObjetFPS();
		RegarderDansLaLunetteFPS();
		PlacerArmeFPS(Dt);
		SuivreLaserFPS();
	}
	ActualiserAnimationsFPS();
}
