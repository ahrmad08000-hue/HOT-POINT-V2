#include "Player/HotPointJoueurFPS.h"

#include "HotPoint.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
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
#include "UObject/StructOnScope.h"
#include "Weapons/HotPointSante.h"

namespace
{
	const TCHAR* ClasseCorpsFPS = TEXT("/Game/MultiplayerFPSKIT/Blueprints/BP_BaseCharacter.BP_BaseCharacter_C");
	const TCHAR* ClassesObjetsFPS[] = {
		TEXT("/Game/MultiplayerFPSKIT/Blueprints/Interactables/BP_WeaponRifle.BP_WeaponRifle_C"),
		TEXT("/Game/MultiplayerFPSKIT/Blueprints/Interactables/BP_WeaponHandgun.BP_WeaponHandgun_C")
	};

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
	if (GetNetMode() != NM_DedicatedServer)
	{
		for (const TCHAR* Nom : { TEXT("Rifle/Anim_Arms_AmericanRifle_Fire"), TEXT("Rifle/Anim_Arms_AmericanRifle_Reload"),
			TEXT("Pistol/Anim_Arms_Pistol_Fire"), TEXT("Pistol/Anim_Arms_Pistol_Reload") })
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
	bActionViseeFPS = bViseeDemandeeFPS = bCourseDemandeeFPS = false;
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
	const FVector2D V = Valeur.Get<FVector2D>() * HotPointReglages::Sensibilite() * (1.f - ZoomFPS * 0.3f);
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
	ZoomFPS = FMath::FInterpConstantTo(ZoomFPS, bViseeFPS ? 1.f : 0.f, DeltaTime, 5.f);
	Vue.Rotation = GetViewRotation();
	Vue.FOV = HotPointReglages::ChampDeVision() * (1.f - ZoomFPS * 0.3f);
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
		BallesPrevuesFPS = FMath::Min(Chargeur, BallesPrevuesFPS) - 1;
		RevoirPrevisionFPS = T + 0.8;
		JouerGesteFPS(false);
		const double Pas = 1.0 / L.cadence_par_s;
		ProchainCoupFPS = (ProchainCoupFPS > T - Pas * 0.5 ? ProchainCoupFPS : T) + Pas;
		if (CaseFPS() != 0) { FinTirFPS(); }
	}
}

void AHotPointJoueurFPS::JouerGesteFPS(bool Recharge)
{
	const int32 I = 2 * CaseFPS() + (Recharge ? 1 : 0);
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
	const bool bRecharge = RechargeFPS();
	if (bRecharge) { CasePrevueFPS = -1; }
	if (!bRecharge && bRechargeVueFPS && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->StopSlotAnimation(0.08f, TEXT("DefaultSlot"));
	}
	if (bRecharge && !bRechargeVueFPS) { JouerGesteFPS(true); }
	bRechargeVueFPS = bRecharge;
}

void AHotPointJoueurFPS::Tick(float Dt)
{
	Super::Tick(Dt);
	const bool bLibre = PeutUtiliserFPS();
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
		const bool Course = bActif && PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Courir")));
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
		if (bTirTenuFPS) { TirerFPS(); }
	}
	else if (JoueurLocalFPS.IsValid()) { RetirerEntreesFPS(); }
	if (bLibre)
	{
		const auto* Soins = FindComponentByClass<UHotPointSoins>();
		const uint8 Soin = Soins ? Soins->GetIndexMouvement() : 0;
		const float Vitesse = Soin ? MarcheFPS * UHotPointSoins::FacteurVitesseIndex(Soin)
			: bCourseFPS ? CourseFPS : MarcheFPS;
		GetCharacterMovement()->MaxWalkSpeed = Vitesse;
		GetCharacterMovement()->MaxWalkSpeedCrouched = FMath::Min(Vitesse, AccroupiFPS);
	}
	ActualiserAnimationsFPS();
}
