#include "Player/HotPointJoueurFPS.h"

#include "HotPoint.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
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
#include "UI/HotPointTextes.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "Weapons/HotPointReculCamera.h"
#include "UObject/StructOnScope.h"
#include "Weapons/HotPointSante.h"

namespace
{
	const TCHAR* ClasseCorpsFPS = TEXT("/Game/MultiplayerFPSKIT/Blueprints/BP_BaseCharacter.BP_BaseCharacter_C");
	const TCHAR* ClassesObjetsFPS[] = {
		TEXT("/Game/MultiplayerFPSKIT/Blueprints/Interactables/BP_WeaponRifle.BP_WeaponRifle_C"),
		TEXT("/Game/MultiplayerFPSKIT/Blueprints/Interactables/BP_WeaponHandgun.BP_WeaponHandgun_C")
	};

	float ValeurPackFPS(const UObject* Objet, FName Nom, float Defaut)
	{
		const FProperty* P = FindFProperty<FProperty>(Objet->GetClass(), Nom);
		if (const auto* F = CastField<FFloatProperty>(P)) { return F->GetPropertyValue_InContainer(Objet); }
		if (const auto* D = CastField<FDoubleProperty>(P)) { return float(D->GetPropertyValue_InContainer(Objet)); }
		return Defaut;
	}

	constexpr float CadenceGlisseFPS = 1.47f; // ABP_Manny
	FName NomCaseFPS(int32 Indice)
	{
		return Indice == 0 ? FName(TEXT("FUSIL_ASSAUT")) : Indice == 1 ? FName(TEXT("PISTOLET")) : NAME_None;
	}
}

void AHotPointModeFPS::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	DefaultPawnClass = LoadClass<AHotPointJoueurFPS>(nullptr, ClasseCorpsFPS);
	if (!DefaultPawnClass || (GetWorld()->GetNetDriver() && !Cast<UHotPointPiloteReseau>(GetWorld()->GetNetDriver())))
	{
		DefaultPawnClass = nullptr;
		ErrorMessage = TEXT("Joueur FPS absent, non préparé ou pilote réseau incompatible");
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
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	JumpMaxCount = 1;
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
		for (const TCHAR* Nom : { TEXT("NS_WeaponFire_MuzzleFlash_Rifle"), TEXT("NS_WeaponPistolFire") })
		{
			const FString Systeme = FString::Printf(TEXT("/Game/MultiplayerFPSKIT/Demo/Lyra_Content/Effects/Particles/Weapons/%s.%s"), Nom, Nom);
			EclairsFPS.Add(LoadObject<UNiagaraSystem>(nullptr, *Systeme));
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
	if (HasAuthority()) { bCourseServeurFPS = bViseeServeurFPS = false; AppliquerPostureFPS(false, false); }
	Super::UnPossessed();
}

void AHotPointJoueurFPS::EndPlay(const EEndPlayReason::Type Raison)
{
	RetirerEntreesFPS();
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
		!UHotPointATerrePack::EstNeutralise(this) && !UHotPointPackJoueur::VoitureDe(this);
}

void AHotPointJoueurFPS::BougerFPS(const FInputActionValue& Valeur)
{
	if (!Controller || UHotPointMenusPack::EstOuvert(GetWorld())) { return; }
	const FVector2D V = Valeur.Get<FVector2D>();
	const FRotationMatrix Axes(FRotator(0, Controller->GetControlRotation().Yaw, 0));
	AddMovementInput(Axes.GetUnitAxis(EAxis::Y), V.X);
	AddMovementInput(Axes.GetUnitAxis(EAxis::X), V.Y);
}

void AHotPointJoueurFPS::RegarderFPS(const FInputActionValue& Valeur)
{
	if (UHotPointMenusPack::EstOuvert(GetWorld())) { return; }
	// fiche 02 (m) : la souris tourne d'autant moins que l'image est grossie, au rapport des tangentes (même ressenti à l'écran)
	const FVector2D V = Valeur.Get<FVector2D>() * HotPointReglages::Sensibilite() * RapportSensibiliteFPS;
	AddControllerYawInput(V.X);
	AddControllerPitchInput(HotPointReglages::InverserVertical() ? -V.Y : V.Y);
}

bool AHotPointJoueurFPS::CanJumpInternal_Implementation() const
{
	return PeutUtiliserFPS() && Super::CanJumpInternal_Implementation();
}

void AHotPointJoueurFPS::SautFPS()
{
	if (PeutUtiliserFPS() && !UHotPointMenusPack::EstOuvert(GetWorld())) { Jump(); }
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
	ZoomFPS = FMath::FInterpConstantTo(ZoomFPS, bViseeFPS ? 1.f : 0.f, DeltaTime, 1.f / DureeViseeFPS);
	Vue.Rotation = GetViewRotation();
	const float Hanche = HotPointReglages::ChampDeVision();
	Vue.FOV = Hanche * FMath::Lerp(1.f, ChampViseeFPS / 90.f, FMath::SmoothStep(0.f, 1.f, ZoomFPS));
	RapportSensibiliteFPS = FMath::Tan(FMath::DegreesToRadians(Vue.FOV * 0.5f)) / FMath::Tan(FMath::DegreesToRadians(FMath::Max(Hanche, 1.f) * 0.5f));
	const FVector Oeil = GetPawnViewLocation();
	// Le modificateur de caméra du jeu anime ensuite le passage à la première
	// personne. Il ne déplace que le rendu local, jamais la capsule réseau.
	// Vue plongeante à courte distance : le décalage d'épaule plaçait une cible
	// centrée à 84 cm hors du cône d'interaction de 40 degrés. Recentrer la vue
	// sans changer les angles ni les portées des règles du jeu.
	const float Angle = FMath::Abs(FRotator::NormalizeAxis(Vue.Rotation.Pitch));
	const float Epaule = 58.f * (1.f - FMath::SmoothStep(15.f, 55.f, Angle));
	const FVector Fin = Oeil + Vue.Rotation.RotateVector(FVector(-290, Epaule, 25));
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointCameraFPS), false, this);
	Params.AddIgnoredActor(ObjetFPS());
	FHitResult Hit;
	Vue.Location = GetWorld()->SweepSingleByChannel(Hit, Oeil, Fin, FQuat::Identity, ECC_Camera,
		FCollisionShape::MakeSphere(12.f), Params) ? Hit.Location : Fin;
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
	Vue.Rotation.Pitch += CoupVuePitch;
	Vue.Rotation.Roll += CoupVueRoulis;
}

void AHotPointJoueurFPS::CoupVue(float Pitch, float Roulis)
{
	// une impulsion de vitesse : le ressort critique atteint son sommet (Pitch) en 1/raideur secondes, puis revient
	const float W = FMath::Max(SensationTir(TEXT("vue_raideur"), 32.f), 1.f);
	VitesseVuePitch += Pitch * W * UE_EULERS_NUMBER;
	VitesseVueRoulis += Roulis * W * UE_EULERS_NUMBER;
}

void AHotPointJoueurFPS::SursautFPS()
{
	if (!IsLocallyControlled()) { return; }
	const float S = SensationTir(TEXT("sursaut_deg"), 1.4f);
	CoupVue(S, ((++NumeroCoupVue % 2) ? 0.5f : -0.5f) * S);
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
	return NomCaseFPS(EmplacementFPS);
}

AActor* AHotPointJoueurFPS::ObjetFPS() const
{
	const FObjectPropertyBase* P = FindFProperty<FObjectPropertyBase>(GetClass(), TEXT("SpawnedItem"));
	return P ? Cast<AActor>(P->GetObjectPropertyValue_InContainer(this)) : nullptr;
}

void AHotPointJoueurFPS::DemanderCaseFPS(int32 Indice)
{
	if (!PeutUtiliserFPS() || Indice < -1 || Indice > 1 || UHotPointMenusPack::EstOuvert(GetWorld())) { return; }
	FinTirFPS();
	ServeurCaseFPS(Indice);
}

void AHotPointJoueurFPS::ServeurCaseFPS_Implementation(int32 Indice)
{
	if (Indice >= -1 && Indice <= 1 && PeutUtiliserFPS() && GetWorld()->GetTimeSeconds() >= ProchaineCaseFPS)
	{
		EquiperFPS(Indice);
	}
}

void AHotPointJoueurFPS::EquiperFPS(int32 Indice)
{
	if (!HasAuthority() || Indice == EmplacementFPS) { return; }
	UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(this);
	if (!Mu) { return; }
	if (Indice >= 0)
	{
		if (Indice >= UE_ARRAY_COUNT(ClassesObjetsFPS) || !Mu->GetEtat().Chargeurs.ContainsByPredicate(
			[Indice](const FHotPointBallesMunitions& C) { return C.Nom == NomCaseFPS(Indice); })) { return; }
		// Réutiliser la pose en main du pack seulement en appel interne serveur.
		// Le client ne transmet ni classe, ni objet, ni quantité.
		UClass* Classe = LoadClass<AActor>(nullptr, ClassesObjetsFPS[Indice]);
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
	Max = L.chargeur;
	for (const auto& C : E.Chargeurs) { if (C.Nom == Ligne) { Chargeur = C.Balles; } }
	for (const auto& C : E.Reserve) { if (C.Nom == L.calibre) { Reserve = C.Balles; } }
	if (E.ArmeEnRecharge == Ligne && L.rechargement_s > 0)
	{
		const AGameStateBase* Partie = GetWorld()->GetGameState();
		const double T = Partie ? Partie->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
		Recharge = FMath::Clamp(1.0 - (E.FinRechargeS - T) / L.rechargement_s, 0.0, 1.0);
	}
}

void AHotPointJoueurFPS::RechargerFPS()
{
	if (UHotPointMenusPack::EstOuvert(GetWorld()) || !PeutUtiliserFPS() || LigneFPS().IsNone()) { return; }
	FinTirFPS();
	if (UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(this))
	{
		Mu->ServerRecharger(LigneFPS());
	}
}

void AHotPointJoueurFPS::DebutTirFPS()
{
	bTirTenuFPS = true;
	TirerFPS();
}

void AHotPointJoueurFPS::FinTirFPS()
{
	bTirTenuFPS = false;
}

void AHotPointJoueurFPS::TirerFPS()
{
	if (!bTirTenuFPS || !IsLocallyControlled() || !PeutUtiliserFPS() || UHotPointMenusPack::EstOuvert(GetWorld()))
	{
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
	if (BallesPrevuesFPS <= 0) { FinTirFPS(); return; }
	if (Modele->TirerLocal(R))
	{
		UHotPointPackJoueur::JournaliserTir(this, R, GetViewRotation().Vector());
		// fiche 02 (m) : le recul part AVEC la balle (avant : quand le chargeur reçu du serveur baissait, en retard et par à-coups) ;
		// le coup de la visée est celui que le modèle d'arme vient de calculer (même motif, même tirage que le serveur)
		const bool bPoing = LigneFPS().ToString().Contains(TEXT("PISTOLET"));
		if (UHotPointReculCamera* Recul = UHotPointReculCamera::Pour(this)) { Recul->Coup(LigneFPS(), R.Recul); }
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
		if (CaseFPS() != 0 || bCoupParCoupFPS) { FinTirFPS(); }
	}
}

void AHotPointJoueurFPS::JouerGesteFPS(bool Recharge)
{
	if (CaseFPS() < 0 || GetNetMode() == NM_DedicatedServer) { return; }
	int32 I = 2 * CaseFPS() + (Recharge ? 1 : 0);
	if (Recharge && IsLocallyControlled())
	{
		int32 Chargeur, Max, Reserve;
		float Progression;
		LireBallesFPS(Chargeur, Max, Reserve, Progression);
		if (Chargeur == 0 && Max > 0) { I = 4 + CaseFPS(); }
	}
	if (!Recharge) { EffetsVisuelsFPS(); }
	if (!GestesFPS.IsValidIndex(I) || !GestesFPS[I] || !GetMesh()->GetAnimInstance()) { return; }
	UAnimSequence* Anim = GestesFPS[I];
	FHotPointLigneArme L;
	const float Vitesse = Recharge && HotPointTablesJeu::TrouverArme(LigneFPS(), L) && L.rechargement_s > 0
		? Anim->GetPlayLength() / L.rechargement_s : 1.f;
	GetMesh()->GetAnimInstance()->PlaySlotAnimationAsDynamicMontage(Anim, TEXT("DefaultSlot"), 0.04f, 0.08f, Vitesse);
}

void AHotPointJoueurFPS::ConfirmerCoupFPS(FName ArmeValidee)
{
	if (!HasAuthority()) { return; }
	UHotPointPackJoueur::DeclarerTir(this, ArmeValidee, GetWorld()->GetTimeSeconds());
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

void AHotPointJoueurFPS::ActualiserAnimationsFPS()
{
	// Le graphe d'animation du pack lit ces propriétés sur chaque copie du corps.
	const auto Ecrire = [this](const TCHAR* Nom, bool Valeur)
	{
		if (FBoolProperty* P = FindFProperty<FBoolProperty>(GetClass(), Nom))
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

void AHotPointJoueurFPS::ChangerModeFPS()
{
	if (CaseFPS() != 0 || !PeutUtiliserFPS() || UHotPointMenusPack::EstOuvert(GetWorld())) { return; }
	FinTirFPS();
	bCoupParCoupFPS = !bCoupParCoupFPS;
	UE_LOG(LogHotPoint, Display, TEXT("FPS MODE %s"), bCoupParCoupFPS ? TEXT("simple") : TEXT("auto"));
}

void AHotPointJoueurFPS::EffetsVisuelsFPS()
{
	const int32 Case = CaseFPS();
	AActor* Objet = ObjetFPS();
	if (!IsValid(Objet) || !EclairsFPS.IsValidIndex(Case) || !EclairsFPS[Case]) { return; }
	TInlineComponentArray<USkeletalMeshComponent*> Pieces(Objet);
	for (USkeletalMeshComponent* Piece : Pieces)
	{
		if (Piece && Piece->IsVisible() && Piece->DoesSocketExist(TEXT("Muzzle")))
		{
			UNiagaraFunctionLibrary::SpawnSystemAttached(EclairsFPS[Case], Piece, TEXT("Muzzle"),
				FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true);
			break;
		}
	}
}

void AHotPointJoueurFPS::SuivreCameraFPS(bool bActif)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	APlayerCameraManager* Cam = PC ? PC->PlayerCameraManager.Get() : nullptr;
	const bool bMarche = bActif && Cam && Cam->GetViewTarget() == this && !bViseeFPS && !bGlisseVueFPS &&
		GetCharacterMovement()->IsMovingOnGround() && GetVelocity().SizeSquared2D() > 1.;
	const int32 Allure = bMarche ? (bCourseFPS ? 1 : 0) : -1;
	if (Allure != AllureCameraFPS || Cam != CameraLocaleFPS.Get())
	{
		if (CameraLocaleFPS.IsValid() && BalancementFPS.IsValid())
		{
			CameraLocaleFPS->StopCameraShake(BalancementFPS.Get(), !bActif || bViseeFPS);
		}
		CameraLocaleFPS = Cam;
		AllureCameraFPS = Allure;
		BalancementFPS.Reset();
	}
	if (Cam && CamerasFPS.IsValidIndex(Allure) && CamerasFPS[Allure] &&
		(!BalancementFPS.IsValid() || BalancementFPS->IsFinished()))
	{
		const float Force = ValeurPackFPS(this, bCourseFPS ? TEXT("RunCameraShake") : TEXT("WalkCameraShake"), 0.f);
		BalancementFPS = Cam->StartCameraShake(CamerasFPS[Allure], Force);
	}
}

void AHotPointJoueurFPS::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC && PC->IsLocalController() && PC->PlayerCameraManager && PC->GetViewTarget() == this &&
		PeutUtiliserFPS() && !bViseeFPS && CamerasFPS.IsValidIndex(2) && CamerasFPS[2])
	{
		PC->PlayerCameraManager->StartCameraShake(CamerasFPS[2], ValeurPackFPS(this, TEXT("LandCameraShake"), 0.f));
	}
}

void AHotPointJoueurFPS::ActualiserGlisseFPS(bool bLibre)
{
	if (!GlisseFPS) { return; }
	const AGameStateBase* Partie = GetWorld()->GetGameState();
	const double T = Partie ? Partie->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	const float Duree = GlisseFPS->GetPlayLength() / CadenceGlisseFPS;
	if (Duree <= 0.f) { return; }
	UCharacterMovementComponent* Mouvement = GetCharacterMovement();
	if (HasAuthority())
	{
		const auto* Soins = FindComponentByClass<UHotPointSoins>();
		const auto* Mu = UHotPointMunitionsJoueur::De(this);
		const bool Permise = bLibre && bIsCrouched && Mouvement->IsMovingOnGround() && !bViseeServeurFPS &&
			(!Soins || !Soins->GetIndexMouvement()) && Mu && Mu->GetEtat().ArmeEnRecharge.IsNone();
		// On conserve uniquement l'élan de course déjà observé par le serveur.
		// Aucun décalage d'acteur, la capsule reste soumise aux collisions du moteur.
		if (!Permise || FinGlisseFPS <= T) { FinGlisseFPS = 0.; }
		if (Permise && !bEtaitAccroupiFPS && bCourseFPS && GetVelocity().Size2D() > MarcheFPS)
		{
			FinGlisseFPS = T + Duree;
			ForceNetUpdate();
		}
		bEtaitAccroupiFPS = bIsCrouched;
	}
	const bool Active = FinGlisseFPS > T && bIsCrouched && Mouvement->IsMovingOnGround();
	if (Active && bLibre)
	{
		const float Reste = FMath::Clamp(float(FinGlisseFPS - T) / Duree, 0.f, 1.f);
		Mouvement->MaxWalkSpeedCrouched = FMath::Lerp(AccroupiFPS, CourseFPS, Reste);
	}
	if (bGlisseVueFPS == Active) { return; }
	bGlisseVueFPS = Active;
	if (GetNetMode() == NM_DedicatedServer) { return; }
	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		if (Active)
		{
			Anim->PlaySlotAnimationAsDynamicMontage(GlisseFPS, TEXT("Slide"), 0.06f, 0.12f, CadenceGlisseFPS);
		}
		else if (Anim->DynamicMontage_IsPlayingFrom(GlisseFPS))
		{
			Anim->StopSlotAnimation(0.1f, TEXT("Slide"));
		}
	}
	if (GlissementAudioFPS.IsValid()) { GlissementAudioFPS->FadeOut(0.08f, 0.f); }
	USoundBase* Son = Active ? SonGlisseFPS.Get() : FinSonGlisseFPS.Get();
	if (Son && PorteeGlisseFPS && !IsHidden())
	{
		GlissementAudioFPS = UGameplayStatics::SpawnSoundAttached(Son, GetRootComponent(), NAME_None,
			FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true, 1.f, 1.f, 0.f, PorteeGlisseFPS);
	}
	UE_LOG(LogHotPoint, Display, TEXT("FPS GLISSE %s %d"), *GetName(), Active);
}

void AHotPointJoueurFPS::Tick(float Dt)
{
	Super::Tick(Dt);
	const bool bLibre = PeutUtiliserFPS();
	ActualiserGlisseFPS(bLibre);
	if (HasAuthority())
	{
		if (!bKitInitialFPS && bLibre && UHotPointMunitionsJoueur::De(this))
		{
			bKitInitialFPS = true;
			EquiperFPS(0);
		}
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
		const bool bActif = bLibre && !UHotPointMenusPack::EstOuvert(GetWorld());
		const bool Course = bActif && (bActionCourseFPS || PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Courir"))));
		const bool Visee = bActif && (bActionViseeFPS || PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Viser"))));
		if (Course != bCourseDemandeeFPS || Visee != bViseeDemandeeFPS)
		{
			bCourseDemandeeFPS = Course;
			bViseeDemandeeFPS = Visee;
			ServeurPostureFPS(Course, Visee);
		}
		if (bActif)
		{
			if (HotPointTouches::JustePressee(PC, TEXT("Arme1"))) { DemanderCaseFPS(0); }
			else if (HotPointTouches::JustePressee(PC, TEXT("Arme2"))) { DemanderCaseFPS(1); }
			else if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) { DemanderCaseFPS(CaseFPS() == 1 ? -1 : CaseFPS()+1); }
			else if (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)) { DemanderCaseFPS(CaseFPS() == -1 ? 1 : CaseFPS()-1); }
		}
		SuivreCameraFPS(bActif);
		if (bTirTenuFPS) { TirerFPS(); }
	}
	else if (JoueurLocalFPS.IsValid()) { RetirerEntreesFPS(); }
	if (bLibre)
	{
		const auto* Soins = FindComponentByClass<UHotPointSoins>();
		const uint8 Soin = Soins ? Soins->GetIndexMouvement() : 0;
		float Vitesse = Soin ? MarcheFPS * UHotPointSoins::FacteurVitesseIndex(Soin)
			: bCourseFPS ? CourseFPS : MarcheFPS;
		if (bViseeFPS) { Vitesse = FMath::Min(Vitesse, MarcheViseeFPS); }
		GetCharacterMovement()->MaxWalkSpeed = Vitesse;
		if (!bGlisseVueFPS) { GetCharacterMovement()->MaxWalkSpeedCrouched = FMath::Min(Vitesse, AccroupiFPS); }
	}
	ActualiserAnimationsFPS();
}
