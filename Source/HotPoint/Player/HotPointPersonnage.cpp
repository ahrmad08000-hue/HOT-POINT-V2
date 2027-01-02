// Le joueur à pied : voir HotPointPersonnage.h

#include "HotPointPersonnage.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Data/HotPointTableJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Weapons/HotPointSante.h"
#include "Weapons/HotPointArmes.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointBlessure.h"
#include "Prison/HotPointMouvement.h"
#include "Prison/HotPointPrison.h"
#include "Prison/HotPointSoins.h"
#include "Prison/HotPointTableArrestation.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Player/HotPointTouches.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameStateBase.h"
#include "EngineUtils.h"
#include "Core/HotPointEtatJoueur.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/PrimitiveComponent.h"

AHotPointPersonnage::AHotPointPersonnage(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UHotPointMouvement>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	// première personne : le corps tourne avec la souris (le tangage ne concerne que la vue)
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = false;

	// A20 : en se relevant, Unreal reprend la capsule du personnage par défaut (UnCrouch, CharacterMovementComponent.cpp l.3288) :
	// elle doit être celle de Joueur.csv (les valeurs par défaut de la ligne, vérifiées égales au CSV par HotPoint.T08a.Tables)
	{
		const FHotPointLigneJoueur Defaut;
		GetCapsuleComponent()->InitCapsuleSize(Defaut.rayon_capsule_cm, Defaut.demi_hauteur_capsule_cm);
	}

	// la vue : à hauteur des yeux (les valeurs viennent de Data/Joueur.csv, voir AppliquerReglages)
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->bUsePawnControlRotation = true;

	// le mannequin d'Epic : vu par les autres joueurs, jamais par soi (la première personne ne montre pas son propre corps)
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Quinn(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> Animation(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	GetMesh()->SetSkeletalMesh(Quinn.Object);
	GetMesh()->SetAnimInstanceClass(Animation.Class);
	GetMesh()->SetRelativeRotation(FRotator(0.0, -90.0, 0.0));
	// A20 (défaut vu par personnages-joueurs, 07/11) : en s'accroupissant et en se relevant, Unreal replace le maillage d'après celui du
	// personnage par défaut (Character.cpp l.495-524, OnStartCrouch et OnEndCrouch) ; le lissage du réseau aussi (BaseTranslationOffset,
	// mis en cache d'après lui, Character.cpp l.150 et l.192). Il doit donc être déjà à sa place : les pieds au bas de la capsule
	GetMesh()->SetRelativeLocation(FVector(0.0, 0.0, -FHotPointLigneJoueur().demi_hauteur_capsule_cm));
	GetMesh()->SetOwnerNoSee(true);

	// T05a : santé (mise à terre, relevé) et armes (le couteau)
	ComposantSante = CreateDefaultSubobject<UHotPointSante>(TEXT("Sante"));
	Armes = CreateDefaultSubobject<UHotPointArmes>(TEXT("Armes"));

	// T08a : l'arrestation (version des chiffres, objet lourd, arme en main ; plaqué et menottes au lot 2)
	ComposantArrestation = CreateDefaultSubobject<UHotPointArrestation>(TEXT("Arrestation"));

	// S5 : les blessés (gestes du pack IRAP, ramper à terre, poupée de chiffon)
	ComposantBlessure = CreateDefaultSubobject<UHotPointBlessure>(TEXT("Blessure"));

	// S5 (12/11) : les soins du sac (pack First_Aid_Health_Kit)
	ComposantSoins = CreateDefaultSubobject<UHotPointSoins>(TEXT("Soins"));
}

UHotPointMouvement* AHotPointPersonnage::GetMouvement() const
{
	return Cast<UHotPointMouvement>(GetCharacterMovement());
}

EHotPointModeDeplacement AHotPointPersonnage::GetModeDeplacement() const
{
	// chez les autres joueurs : la valeur du serveur ; chez le joueur lui-même et sur le serveur : celle du composant (prédite)
	const UHotPointMouvement* Deplacement = GetMouvement();
	return (GetLocalRole() == ROLE_SimulatedProxy || !Deplacement) ? ModeDeplacementReplique : Deplacement->GetModeDeplacement();
}

const FHotPointEscalade& AHotPointPersonnage::GetEscalade() const
{
	const UHotPointMouvement* Deplacement = GetMouvement();
	return (GetLocalRole() == ROLE_SimulatedProxy || !Deplacement) ? EscaladeReplique : Deplacement->GetEscalade();
}

void AHotPointPersonnage::BasculerAccroupi()
{
	UHotPointMouvement* Deplacement = GetMouvement();
	if (!Deplacement || EstEnVoiture() || EstNeutralise() || Deplacement->EstEnEscalade())
	{
		return;
	}
	// couché : on se redresse à genoux ; accroupi : debout ; debout : accroupi
	if (Deplacement->VeutRamper())
	{
		Deplacement->DefinirVeutRamper(false);
		Crouch();
	}
	else if (bIsCrouched || Deplacement->bWantsToCrouch)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void AHotPointPersonnage::BasculerRamper()
{
	UHotPointMouvement* Deplacement = GetMouvement();
	if (!Deplacement || EstEnVoiture() || EstNeutralise() || Deplacement->EstEnEscalade())
	{
		return;
	}
	// couché : debout ; sinon couché (la capsule accroupie, plus le drapeau du mouvement)
	if (Deplacement->VeutRamper())
	{
		Deplacement->DefinirVeutRamper(false);
		UnCrouch();
	}
	else
	{
		Deplacement->DefinirVeutRamper(true);
		Crouch();
	}
}

// ============================================================================================================
// Réglages
// ============================================================================================================

bool AHotPointPersonnage::ChargerLigne()
{
	bLigneValide = HotPointTableJoueur::Trouver(Ligne);
	return bLigneValide;
}

void AHotPointPersonnage::AppliquerReglages()
{
	UCharacterMovementComponent* Mouvement = GetCharacterMovement();
	Mouvement->MaxWalkSpeed = Ligne.vitesse_marche_cm_s;
	Mouvement->JumpZVelocity = Ligne.saut_cm_s;
	Mouvement->AirControl = Ligne.controle_en_l_air;
	Mouvement->MaxAcceleration = Ligne.acceleration_marche_cm_s2;
	Mouvement->BrakingDecelerationWalking = Ligne.freinage_marche_cm_s2;
	// T08a : la course est décidée par le composant de mouvement (endurance), à la vitesse de Joueur.csv
	if (UHotPointMouvement* Course = GetMouvement())
	{
		Course->DefinirVitesseCourse(Ligne.vitesse_course_cm_s);
	}

	GetCapsuleComponent()->SetCapsuleSize(Ligne.rayon_capsule_cm, Ligne.demi_hauteur_capsule_cm);
	HauteurCameraDebout = Ligne.hauteur_yeux_cm - Ligne.demi_hauteur_capsule_cm;
	Camera->SetRelativeLocation(FVector(0.0, 0.0, HauteurCameraDebout));
	Camera->SetFieldOfView(Ligne.champ_vision_deg);
	GetMesh()->SetRelativeLocation(FVector(0.0, 0.0, -Ligne.demi_hauteur_capsule_cm));
	// le repère du lissage du réseau suit (debout seulement : accroupi ou à terre, Unreal et la santé le gèrent)
	if (!bIsCrouched && !EstATerre())
	{
		CacheInitialMeshOffset(GetMesh()->GetRelativeLocation(), GetMesh()->GetRelativeRotation());
	}
}

void AHotPointPersonnage::PoserCorps(float Decalage)
{
	const FVector Avant = GetMesh()->GetRelativeLocation();
	const double Z = -Ligne.demi_hauteur_capsule_cm + Decalage;
	GetMesh()->SetRelativeLocation(FVector(Avant.X, Avant.Y, Z));
	BaseTranslationOffset.Z = Z;
}

void AHotPointPersonnage::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	// A20 (défaut vu par personnages-joueurs, 07/11) : Unreal replace le corps d'après le maillage du personnage par défaut
	// (Character.cpp l.509-524) : sans placement chez lui, le corps flottait de 90 cm. Le constructeur le place maintenant, mais on
	// ne dépend plus de lui : on replace le corps d'après Joueur.csv, chez tous (serveur, joueur, autres joueurs)
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	PoserCorps(HalfHeightAdjust);
}

void AHotPointPersonnage::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	// même chose en se relevant (Character.cpp l.493-507)
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	PoserCorps(0.f);
}

void AHotPointPersonnage::AppliquerLigne(const FHotPointLigneJoueur& NouvelleLigne)
{
	Ligne = NouvelleLigne;
	bLigneValide = true;
	AppliquerReglages();
}

void AHotPointPersonnage::BeginPlay()
{
	Super::BeginPlay();

	if (ChargerLigne())
	{
		AppliquerReglages();
	}
	else
	{
		UE_LOG(LogHotPoint, Error, TEXT("Personnage '%s' : ligne JOUEUR introuvable (Data/Joueur.csv)"), *GetName());
	}
}

void AHotPointPersonnage::EndPlay(const EEndPlayReason::Type Raison)
{
	// une action maintenue en cours se termine coupée (la cible reçoit sa fin)
	if (HasAuthority() && CibleMaintenue.IsValid())
	{
		AnnulerMaintien(TEXT("AUTRE"));
	}
	Super::EndPlay(Raison);
}

void AHotPointPersonnage::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointPersonnage, VoitureActuelle);
	DOREPLIFETIME(AHotPointPersonnage, ModeDeplacementReplique);
	DOREPLIFETIME(AHotPointPersonnage, EscaladeReplique);
}

void AHotPointPersonnage::OnRep_VoitureActuelle()
{
	// comme sur le serveur (MonterDans, QuitterVoiture) : en voiture, ni collision ni déplacement à pied
	SetActorEnableCollision(VoitureActuelle == nullptr);
	if (VoitureActuelle)
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
	}
}

FVector AHotPointPersonnage::GetPawnViewLocation() const
{
	return Camera ? Camera->GetComponentLocation() : Super::GetPawnViewLocation();
}

// ============================================================================================================
// Entrées
// ============================================================================================================

void AHotPointPersonnage::ActualiserToucheAction()
{
	if (InputComponent && IndexInteraction != INDEX_NONE && InputComponent->KeyBindings.IsValidIndex(IndexInteraction + 1))
	{
		const FKey Agir = HotPointTouches::Touche(TEXT("Agir"));
		InputComponent->KeyBindings[IndexInteraction].Chord.Key = Agir;
		InputComponent->KeyBindings[IndexInteraction + 1].Chord.Key = Agir;
	}
}

void AHotPointPersonnage::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// regard à la souris (la sensibilité vient des réglages d'entrée du projet)
	PlayerInputComponent->BindAxisKey(EKeys::MouseX, this, &APawn::AddControllerYawInput);
	PlayerInputComponent->BindAxisKey(EKeys::MouseY, this, &AHotPointPersonnage::RegarderVerticalement);

#if !UE_BUILD_SHIPPING
	// 12/11 (S8) : V est la vue 1re/3e personne (GAME_DESIGN §3) ; le survol passe sur F7 (F1 à F5 et F9 sont pris par Unreal)
	PlayerInputComponent->BindKey(EKeys::F7, IE_Pressed, this, &AHotPointPersonnage::BasculerSurvol);
#endif

	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AHotPointPersonnage::DebutSaut);
	// A20 : C s'accroupir, X ramper (bascules) ; Espace devant un obstacle : grimper (décidé par le composant de mouvement)
	PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, this, &AHotPointPersonnage::BasculerAccroupi);
	PlayerInputComponent->BindKey(EKeys::X, IE_Pressed, this, &AHotPointPersonnage::BasculerRamper);
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Released, this, &AHotPointPersonnage::FinSaut);

	// la touche E : un seul système pour tout
	IndexInteraction = PlayerInputComponent->KeyBindings.Num();
	PlayerInputComponent->BindKey(HotPointTouches::Touche(TEXT("Agir")), IE_Pressed, this, &AHotPointPersonnage::DebutInteraction);
	PlayerInputComponent->BindKey(HotPointTouches::Touche(TEXT("Agir")), IE_Released, this, &AHotPointPersonnage::FinInteraction);

	// S5 (12/11) : H se soigne avec le meilleur soin du sac (choisi par le serveur), ou arrête le soin en cours
	PlayerInputComponent->BindKey(EKeys::H, IE_Pressed, this, &AHotPointPersonnage::DemanderSoin);
}

void AHotPointPersonnage::DemanderSoin()
{
	if (ComposantSoins && !EstEnVoiture())
	{
		ComposantSoins->DemanderSoin();
	}
}

void AHotPointPersonnage::RegarderVerticalement(float Valeur)
{
	// la souris vers le haut donne une valeur positive ; AddControllerPitchInput positif regarde vers le bas
	AddControllerPitchInput(-Valeur);
}

void AHotPointPersonnage::BasculerSurvol()
{
#if !UE_BUILD_SHIPPING
	// outil d'exploration pour une partie solo ou l'hôte : le serveur décide du mouvement des autres joueurs
	if (!HasAuthority() || EstEnVoiture())
	{
		return;
	}
	bSurvol = !bSurvol;
	UCharacterMovementComponent* Mouvement = GetCharacterMovement();
	if (bSurvol)
	{
		Mouvement->SetMovementMode(MOVE_Flying);
		Mouvement->BrakingDecelerationFlying = 4000.f;
	}
	else
	{
		Mouvement->SetMovementMode(MOVE_Falling);
	}
#endif
}

void AHotPointPersonnage::DebutSaut()
{
	// S5 : succombé, Espace suit l'allié suivant
	if (ComposantArrestation && ComposantArrestation->EstSuccombe())
	{
		DemanderSuivreAllie();
		return;
	}
	Jump();
}

void AHotPointPersonnage::FinSaut()
{
	StopJumping();
}

void AHotPointPersonnage::LireClavier(float& Avant, float& Droite, bool& bCourse) const
{
	Avant = 0.f;
	Droite = 0.f;
	bCourse = false;

	const APlayerController* Controleur = Cast<APlayerController>(GetController());
	if (!Controleur)
	{
		return;
	}
	// AZERTY et QWERTY : Z/W, Q/A, S, D, les flèches
	if (Controleur->IsInputKeyDown(EKeys::Z) || Controleur->IsInputKeyDown(EKeys::W) || Controleur->IsInputKeyDown(EKeys::Up))
	{
		Avant += 1.f;
	}
	if (Controleur->IsInputKeyDown(EKeys::S) || Controleur->IsInputKeyDown(EKeys::Down))
	{
		Avant -= 1.f;
	}
	if (Controleur->IsInputKeyDown(EKeys::D) || Controleur->IsInputKeyDown(EKeys::Right))
	{
		Droite += 1.f;
	}
	if (Controleur->IsInputKeyDown(EKeys::Q) || Controleur->IsInputKeyDown(EKeys::A) || Controleur->IsInputKeyDown(EKeys::Left))
	{
		Droite -= 1.f;
	}
	bCourse = Controleur->IsInputKeyDown(HotPointTouches::Touche(TEXT("Courir")));
}

void AHotPointPersonnage::DefinirEntreesTest(float Avant, float Droite, bool bCourse)
{
	bEntreesTest = true;
	AvantTest = Avant;
	DroiteTest = Droite;
	bCourseTest = bCourse;
}

void AHotPointPersonnage::CesserEntreesTest()
{
	bEntreesTest = false;
	AvantTest = 0.f;
	DroiteTest = 0.f;
	bCourseTest = false;
}

// ============================================================================================================
// Image par image
// ============================================================================================================

void AHotPointPersonnage::Tick(float Delta)
{
	Super::Tick(Delta);

	// serveur : une action longue (voler une voiture) se termine quand le temps est écoulé, mesuré ICI, pas chez le client
	if (HasAuthority() && CibleMaintenue.IsValid())
	{
		AActor* Cible = CibleMaintenue.Get();
		IHotPointInteractif* Interactif = Cast<IHotPointInteractif>(Cible);
		const FHotPointInfoInteraction Info = Interactif ? Interactif->DonnerInfoInteraction(this) : FHotPointInfoInteraction();
		// la marge couvre le retard du réseau ; la cible qui sort de la portée ou qui n'est plus disponible annule l'action
		// T08a : un coup ou une balle reçus pendant des menottes les annulent (réponse 5 b du créateur) ; une action qui change (le bandit
		// relevé : « Menotter » n'est plus proposé) aussi
		// S5 : relever, libérer (et menotter) s'interrompent aussi si l'on est touché (GAME_DESIGN §6, « Soins », et §9)
		if ((bMaintienMenottes || bMaintienSurPersonnage) && GetSante() < SanteDebutMaintien)
		{
			AnnulerMaintien(TEXT("TOUCHE"));
		}
		else if (!EstAPortee(Cible, 80.f))
		{
			AnnulerMaintien(TEXT("ELOIGNE"));
		}
		else if (!Interactif || !Info.bDisponible || ((bMaintienMenottes || bMaintienSurPersonnage) && !Info.Message.ToString().Equals(MessageMaintien)))
		{
			AnnulerMaintien(TEXT("RELEVE"));
		}
		else if (EstEnVoiture() || EstNeutralise())
		{
			AnnulerMaintien(TEXT("AUTRE"));
		}
		else if (GetWorld()->GetTimeSeconds() - DebutMaintienServeur >= DureeMaintienServeur)
		{
			CibleMaintenue.Reset();
			bMaintienMenottes = false;
			bMaintienSurPersonnage = false;
			Interactif->Interagir(this);
			// fin réussie (demande de la fouille) : Interagir d'abord, puis la fin, si la cible existe encore
			if (IsValid(Cible))
			{
				Interactif->FinMaintien(this, true);
			}
		}
	}

	// A20 : le serveur écrit ce que les autres voient du déplacement ; le joueur local baisse sa vue quand il est couché
	if (UHotPointMouvement* Deplacement = GetMouvement())
	{
		if (HasAuthority())
		{
			ModeDeplacementReplique = Deplacement->GetModeDeplacement();
			if (Deplacement->EstEnEscalade())
			{
				EscaladeReplique = Deplacement->GetEscalade();
			}
		}
		if (IsLocallyControlled() && Camera)
		{
			// accroupi, la capsule plus courte baisse déjà la vue ; couché, on la baisse jusqu'à la hauteur des yeux d'Arrestation.csv
			FHotPointLigneArrestation L;
			const bool bCouche = Deplacement->GetModeDeplacement() == EHotPointModeDeplacement::Rampe && HotPointTableArrestation::Trouver(ComposantArrestation ? ComposantArrestation->GetVersion() : HotPointTableArrestation::VersionParDefaut(), L);
			// S5 : à terre, les yeux plus bas encore que couché exprès (blesse_yeux_cm)
			const float Yeux = EstATerre() ? L.blesse_yeux_cm : L.rampe_hauteur_yeux_cm;
			const float Cible = bCouche ? Yeux - L.accroupi_demi_hauteur_cm : HauteurCameraDebout;
			const FVector Ici = Camera->GetRelativeLocation();
			if (!FMath::IsNearlyEqual(static_cast<float>(Ici.Z), Cible, 0.5f))
			{
				Camera->SetRelativeLocation(FVector(Ici.X, Ici.Y, FMath::FInterpTo(static_cast<float>(Ici.Z), Cible, Delta, 8.f)));
			}
		}
	}

	// T08a : plaqué ou menotté : le déplacement reste coupé (la santé le rend quand un allié relève, la posture le recoupe)
	if (ComposantArrestation && ComposantArrestation->EstImmobilise())
	{
		ComposantArrestation->AppliquerPosture();
	}

	// S5 : menotté ou succombé : la vue à la troisième personne (on se voit à genoux, on voit venir les secours)
	if (IsLocallyControlled())
	{
		MettreAJourVue(Delta);
	}

	if (EstEnVoiture() || !bLigneValide)
	{
		return;
	}

	// déplacement : touches du joueur local, ou touches simulées (tests)
	if (IsLocallyControlled() || bEntreesTest)
	{
		float Avant = 0.f;
		float Droite = 0.f;
		bool bCourse = false;
		if (bEntreesTest)
		{
			Avant = AvantTest;
			Droite = DroiteTest;
			bCourse = bCourseTest;
		}
		else
		{
			LireClavier(Avant, Droite, bCourse);
		}

		if (bSurvol)
		{
			// vol : on avance là où on regarde, espace monte, contrôle descend, maj va 5 fois plus vite
			const APlayerController* Controleur = Cast<APlayerController>(GetController());
			const FRotator Regard = GetControlRotation();
			const float Haut = Controleur ? (Controleur->IsInputKeyDown(EKeys::SpaceBar) ? 1.f : 0.f) - (Controleur->IsInputKeyDown(EKeys::LeftControl) ? 1.f : 0.f) : 0.f;
			GetCharacterMovement()->MaxFlySpeed = bCourse ? 15000.f : 3000.f;
			AddMovementInput(Regard.Vector(), Avant);
			AddMovementInput(FRotationMatrix(Regard).GetScaledAxis(EAxis::Y), Droite);
			AddMovementInput(FVector::UpVector, Haut);
			return;
		}

		// T08a : la demande de course part avec chaque mouvement ; le composant de mouvement décide (endurance) chez le joueur et sur le serveur.
		// Un policier IA n'a pas de clavier : c'est son contrôleur (T07b) qui demande la course, on ne l'écrase pas ici.
		UHotPointMouvement* Course = GetMouvement();
		if (Course && (bEntreesTest || Cast<APlayerController>(GetController())))
		{
			Course->DefinirVeutCourir(bCourse);
		}
		if (!FMath::IsNearlyZero(Avant))
		{
			AddMovementInput(GetActorForwardVector(), Avant);
		}
		if (!FMath::IsNearlyZero(Droite))
		{
			AddMovementInput(GetActorRightVector(), Droite);
		}
	}

	// ce que ferait E sur la chose regardée (affiché à l'écran) ; S5 : à terre, menotté ou succombé, son propre état
	if (IsLocallyControlled() && MessageEtat(InfoCible))
	{
		bMaintienLocal = false;
	}
	else if (IsLocallyControlled())
	{
		InfoCible = FHotPointInfoInteraction();
		if (const AActor* Cible = TrouverCibleInteraction())
		{
			if (const IHotPointInteractif* Interactif = Cast<IHotPointInteractif>(Cible))
			{
				InfoCible = Interactif->DonnerInfoInteraction(this);
			}
		}
		if (bMaintienLocal && !InfoCible.bDisponible)
		{
			bMaintienLocal = false;
		}
	}
}

// ============================================================================================================
// Interaction (touche E)
// ============================================================================================================

namespace
{
	/**
	 * La boîte d'une chose qui réagit à E : ses composants qu'on voit ou qui bloquent. Les composants cachés et sans collision
	 * (la réserve de fumée et de traces d'une voiture, au centre du monde tant qu'elle ne sert pas) ne comptent pas.
	 */
	FBox BoiteInteraction(const AActor* Acteur)
	{
		FBox Boite(ForceInit);
		Acteur->ForEachComponent<UPrimitiveComponent>(false, [&Boite](const UPrimitiveComponent* Composant)
		{
			if (Composant->IsRegistered() && (Composant->IsCollisionEnabled() || Composant->IsVisible()))
			{
				Boite += Composant->Bounds.GetBox();
			}
		});
		return Boite;
	}
}

AActor* AHotPointPersonnage::TrouverCibleInteraction() const
{
	if (!bLigneValide || !GetWorld())
	{
		return nullptr;
	}

	const FVector Oeil = Camera->GetComponentLocation();
	const FVector Regard = GetViewRotation().Vector();
	const double CosinusCone = FMath::Cos(FMath::DegreesToRadians(static_cast<double>(Ligne.cone_interaction_deg)));

	// tout ce qui touche une sphère de la taille de la portée autour des yeux...
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(InteractionE), false, this);
	TArray<FOverlapResult> Voisins;
	GetWorld()->OverlapMultiByObjectType(Voisins, Oeil, FQuat::Identity, FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects),
		FCollisionShape::MakeSphere(Ligne.distance_interaction_cm), Requete);

	// ...puis ce qui réagit à E, dans le cône du regard, vue dégagée : la plus proche du centre du regard l'emporte
	AActor* Meilleure = nullptr;
	double MeilleurCosinus = -1.0;
	for (const FOverlapResult& Voisin : Voisins)
	{
		AActor* Acteur = Voisin.GetActor();
		if (!Acteur || Acteur == this || Acteur == Meilleure || !Cast<IHotPointInteractif>(Acteur))
		{
			continue;
		}
		// S5 (11/11) : une chose qui ne propose rien à ce joueur (le sac porté sur le dos d'un autre, un point tenu par un autre) ne cache
		// pas celle qui propose quelque chose derrière elle (plaquer, relever, libérer)
		if (!Cast<IHotPointInteractif>(Acteur)->DonnerInfoInteraction(this).bDisponible)
		{
			continue;
		}

		// le point de la chose le plus proche des yeux (les maillages comptent : le toit d'une voiture est plus haut que sa boîte)
		const FBox Boite = BoiteInteraction(Acteur);
		if (!Boite.IsValid)
		{
			continue;
		}
		const FVector Point = Boite.GetClosestPointTo(Oeil);
		const double Distance = FVector::Distance(Oeil, Point);
		if (Distance > Ligne.distance_interaction_cm)
		{
			continue;
		}
		// S5 : un personnage passe avant un objet posé à ses pieds ; un blessé ou un menotté plus encore (relever, menotter, libérer avant de
		// ramasser le sac tombé sous lui, comme l'invite « Relever » d'Apex ou de PUBG passe avant le butin)
		const AHotPointPersonnage* Autre = Cast<AHotPointPersonnage>(Acteur);
		const double Bonus = !Autre ? 0.0 : ((Autre->EstNeutralise()) ? 0.15 : 0.05);
		const double Cosinus = (Distance < 1.0 ? 1.0 : FVector::DotProduct((Point - Oeil) / Distance, Regard)) + Bonus;
		if (Cosinus < CosinusCone || Cosinus <= MeilleurCosinus)
		{
			continue;
		}

		// un mur entre les yeux et la chose : on ne la voit pas
		FHitResult Obstacle;
		FCollisionQueryParams Vue(SCENE_QUERY_STAT(InteractionEVue), false, this);
		Vue.AddIgnoredActor(Acteur);
		if (Distance > 20.0 && GetWorld()->LineTraceSingleByChannel(Obstacle, Oeil, Point, ECC_Visibility, Vue))
		{
			continue;
		}

		Meilleure = Acteur;
		MeilleurCosinus = Cosinus;
	}
	return Meilleure;
}

bool AHotPointPersonnage::EstAPortee(const AActor* Cible, float Marge) const
{
	if (!Cible || !bLigneValide)
	{
		return false;
	}
	const FBox Boite = BoiteInteraction(Cible);
	return Boite.IsValid && Boite.ComputeSquaredDistanceToPoint(Camera->GetComponentLocation()) <= FMath::Square(Ligne.distance_interaction_cm + Marge);
}

float AHotPointPersonnage::GetProgressionMaintien() const
{
	// S5 : pendant un soin, la barre montre le soin (chronométré par le serveur)
	if (ComposantSoins && !ComposantSoins->GetSoinEffectif().IsNone())
	{
		return ComposantSoins->EstEnSoin() ? ComposantSoins->GetProgression() : 0.f;
	}
	if (!bMaintienLocal || DureeMaintienLocale <= 0.f)
	{
		return -1.f;
	}
	return FMath::Clamp(static_cast<float>(GetWorld()->GetTimeSeconds() - DebutMaintienLocal) / DureeMaintienLocale, 0.f, 1.f);
}

namespace
{
	/** Demande de la fouille : un appui lance l'action maintenue, un second l'arrête (au lieu de tenir E) */
	TAutoConsoleVariable<int32> CVarAppuiSimple(TEXT("HotPoint.Interaction.AppuiSimple"), 0,
		TEXT("1 : un appui sur E lance une action maintenue, un second l'arrête (au lieu de tenir E). 0 : tenir E (par défaut)."));
}

void AHotPointPersonnage::DebutInteraction()
{
	// appui simple : un second appui pendant une action maintenue l'arrête
	if (CVarAppuiSimple.GetValueOnGameThread() != 0 && bMaintienLocal)
	{
		bMaintienLocal = false;
		ServeurFinInteraction();
		return;
	}
	// T133 : en cellule, E crochète
	if (ComposantArrestation && ComposantArrestation->EstEnCellule())
	{
		const AGameStateBase* EtatJeu = GetWorld()->GetGameState();
		ComposantArrestation->ServerCrocheter(EtatJeu ? EtatJeu->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds());
		return;
	}
	// S5 : succombé, E le ramène au QG (il l'a choisi)
	if (ComposantArrestation && ComposantArrestation->EstSuccombe())
	{
		DemanderRetourQG();
		return;
	}
	if (EstEnVoiture() || EstNeutralise() || !bLigneValide || (ComposantSoins && !ComposantSoins->GetSoinEffectif().IsNone()))
	{
		return;
	}

	AActor* Cible = TrouverCibleInteraction();
	const IHotPointInteractif* Interactif = Cast<IHotPointInteractif>(Cible);
	if (!Interactif)
	{
		return;
	}
	const FHotPointInfoInteraction Info = Interactif->DonnerInfoInteraction(this);
	if (!Info.bDisponible)
	{
		return;
	}

	// l'affichage de la barre est local ; le serveur fait son propre chronométrage
	bMaintienLocal = Info.DureeMaintienS > 0.f;
	DebutMaintienLocal = GetWorld()->GetTimeSeconds();
	DureeMaintienLocale = Info.DureeMaintienS;
	// T08a : Maj tenue (forcer, fouille) et l'instant où l'on voit la cible (plaquage, comme un tir de T05b) partent avec la demande
	float Avant = 0.f;
	float Droite = 0.f;
	bool bMaj = false;
	LireClavier(Avant, Droite, bMaj);
	const double TempsVue = Armes ? Armes->TempsVueEstime() : GetWorld()->GetTimeSeconds();
	ServeurDebutInteraction(Cible, bMaj || (bEntreesTest && bCourseTest), TempsVue);
}

void AHotPointPersonnage::FinInteraction()
{
	// appui simple : relâcher E ne fait rien (c'est le second appui qui arrête)
	if (CVarAppuiSimple.GetValueOnGameThread() != 0)
	{
		return;
	}
	bMaintienLocal = false;
	ServeurFinInteraction();
}

bool AHotPointPersonnage::EstForcageDemande() const
{
	// sur le serveur, la réponse vient toujours de la demande reçue : pendant son traitement, pendant le maintien, et pour un invité
	// (défaut trouvé par la fouille le 07/11 : la cible demandait la durée avant que le maintien soit posé)
	if (CibleMaintenue.IsValid() || bTraitementDemande || (HasAuthority() && !IsLocallyControlled()))
	{
		return bForcageServeur;
	}
	float Avant = 0.f;
	float Droite = 0.f;
	bool bMaj = false;
	LireClavier(Avant, Droite, bMaj);
	return bMaj;
}

void AHotPointPersonnage::ServeurDebutInteraction_Implementation(AActor* Cible, bool bForcer, double TempsVue)
{
	IHotPointInteractif* Interactif = Cast<IHotPointInteractif>(Cible);
	// S5 : pendant un soin, les mains sont prises (H l'arrête d'abord)
	if (!Interactif || EstEnVoiture() || EstNeutralise() || !EstAPortee(Cible, 60.f) || (ComposantSoins && ComposantSoins->EstEnSoin()))
	{
		return;
	}

	// la même demande répétée (E martelé, client tricheur) ne relance rien : une seule action, au rythme du premier appui
	if (CibleMaintenue.IsValid() && CibleMaintenue.Get() == Cible)
	{
		return;
	}
	// une nouvelle demande sur une autre cible remplace l'ancienne : l'ancienne est d'abord annulée
	if (CibleMaintenue.IsValid())
	{
		AnnulerMaintien(TEXT("AUTRE"));
	}
	// forcer ne compte qu'au plus à la vitesse de marche (on ne force pas une serrure en courant) ; l'instant vu est borné par qui s'en sert
	bForcageServeur = bForcer && GetVelocity().Size2D() <= Ligne.vitesse_marche_cm_s + 10.f;
	TempsVueInteraction = TempsVue;
	// la cible lit « forcer » pendant tout le traitement (DonnerInfoInteraction, DebutMaintien) : la valeur de la demande
	TGuardValue<bool> GardeTraitement(bTraitementDemande, true);

	const FHotPointInfoInteraction Info = Interactif->DonnerInfoInteraction(this);
	if (!Info.bDisponible)
	{
		return;
	}

	if (Info.DureeMaintienS <= 0.f)
	{
		Interactif->Interagir(this);
		return;
	}

	CibleMaintenue = Cible;
	DebutMaintienServeur = GetWorld()->GetTimeSeconds();
	DureeMaintienServeur = Info.DureeMaintienS;
	MessageMaintien = Info.Message.ToString();
	SanteDebutMaintien = GetSante();
	const AHotPointPersonnage* Autre = Cast<AHotPointPersonnage>(Cible);
	bMaintienMenottes = Autre && Autre->GetArrestation() && Autre->GetArrestation()->PeutEtreMenottePar(this);
	bMaintienSurPersonnage = Autre != nullptr;
	// demande de la fouille : la cible sait qu'une action maintenue commence (une fin suivra toujours)
	Interactif->DebutMaintien(this);
}

void AHotPointPersonnage::ServeurFinInteraction_Implementation()
{
	if (CibleMaintenue.IsValid())
	{
		AnnulerMaintien(TEXT("RELACHE"));
	}
}

void AHotPointPersonnage::CouperMaintien()
{
	if (HasAuthority() && CibleMaintenue.IsValid())
	{
		AnnulerMaintien(TEXT("COUPE"));
	}
}

void AHotPointPersonnage::AnnulerMaintien(FName Raison)
{
	AActor* Cible = CibleMaintenue.Get();
	CibleMaintenue.Reset();
	if (IsValid(Cible))
	{
		if (IHotPointInteractif* Interactif = Cast<IHotPointInteractif>(Cible))
		{
			Interactif->FinMaintien(this, false);
		}
	}
	bMaintienSurPersonnage = false;
	if (bMaintienMenottes)
	{
		bMaintienMenottes = false;
		if (UHotPointPrison* Prison = UHotPointPrison::Get(this))
		{
			Prison->SignalerMenottesAnnulees(Cible, this, Raison);
		}
	}
}

// ============================================================================================================
// Voitures (serveur)
// ============================================================================================================

bool AHotPointPersonnage::MonterDans(AHotPointVoiture* Voiture)
{
	// 08.15 : un joueur du pack au volant n'est pas dans GetConducteur, son contrôleur si ; moteur cassé ou voiture saisie : personne n'y monte
	if (!HasAuthority() || !IsValid(Voiture) || VoitureActuelle || Voiture->GetConducteur() || Voiture->GetController() || Voiture->EstMoteurCasse()
		|| Voiture->EstFermeeA(this) || EstNeutralise())
	{
		return false;
	}
	AController* Controleur = GetController();
	if (!Controleur)
	{
		return false;
	}

	VoitureActuelle = Voiture;
	Voiture->DefinirConducteur(this);
	if (CibleMaintenue.IsValid())
	{
		AnnulerMaintien(TEXT("AUTRE"));
	}
	bMaintienLocal = false;

	// le personnage disparaît (fondu très court : pas d'animation), la voiture est à lui
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	AttachToActor(Voiture, FAttachmentTransformRules::SnapToTargetNotIncludingScale);

	Controleur->Possess(Voiture);

	if (UHotPointEvenements* Evenements = UHotPointEvenements::Get(this))
	{
		Evenements->DiffuserMonte(this, Voiture);
	}
	return true;
}

bool AHotPointPersonnage::TrouverPlaceDeSortie(const AHotPointVoiture* Voiture, FVector& Position, FVector& CoteDeSortie) const
{
	const FVector Centre = Voiture->GetActorLocation();
	const FVector Droite = Voiture->GetActorRightVector();
	const FVector Avant = Voiture->GetActorForwardVector();
	const FVector Demi = Voiture->DemiBoiteCm;
	const float Rayon = Ligne.rayon_capsule_cm;
	const float DemiHauteur = Ligne.demi_hauteur_capsule_cm;

	FCollisionQueryParams Requete(SCENE_QUERY_STAT(SortieVoiture), false, Voiture);
	Requete.AddIgnoredActor(this);
	FCollisionObjectQueryParams Sols;
	Sols.AddObjectTypesToQuery(ECC_WorldStatic);
	Sols.AddObjectTypesToQuery(ECC_WorldDynamic);

	// pose les pieds sur le sol sous la position voulue
	auto SurLeSol = [&](FVector Pos)
	{
		FHitResult Touche;
		if (GetWorld()->LineTraceSingleByObjectType(Touche, Pos + FVector(0.0, 0.0, 200.0), Pos - FVector(0.0, 0.0, 400.0), Sols, Requete))
		{
			Pos.Z = Touche.ImpactPoint.Z + DemiHauteur + 2.0;
		}
		return Pos;
	};
	auto EstLibre = [&](const FVector& Pos)
	{
		return !GetWorld()->OverlapBlockingTestByChannel(Pos, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Rayon, DemiHauteur), Requete);
	};

	// côté conducteur (à gauche), puis l'autre côté
	for (const FVector& Cote : { -Droite, Droite })
	{
		const FVector Pos = SurLeSol(Centre + Cote * (Demi.Y + Ligne.distance_sortie_cm));
		if (EstLibre(Pos))
		{
			Position = Pos;
			CoteDeSortie = Cote;
			return true;
		}
	}

	// puis derrière la voiture, puis au-dessus : le joueur ne reste jamais coincé
	const FVector Derriere = SurLeSol(Centre - Avant * (Demi.X + Rayon + 60.0));
	if (EstLibre(Derriere))
	{
		Position = Derriere;
		CoteDeSortie = -Avant;
		return true;
	}
	Position = Centre + FVector(0.0, 0.0, Demi.Z + DemiHauteur + 30.0);
	CoteDeSortie = -Droite;
	return false;
}

void AHotPointPersonnage::QuitterVoiture()
{
	AHotPointVoiture* Voiture = VoitureActuelle;
	if (!HasAuthority() || !IsValid(Voiture))
	{
		return;
	}

	AController* Controleur = Voiture->GetController();
	FVector Position;
	FVector Cote;
	TrouverPlaceDeSortie(Voiture, Position, Cote);

	const FVector VitesseVoiture = Voiture->GetCorps()->GetPhysicsLinearVelocity();
	const float Kmh = Voiture->GetVitesseSolKmh();
	const float LacetVoiture = Voiture->GetActorRotation().Yaw;

	// le personnage quitte la voiture, qui reste où elle est
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorLocationAndRotation(Position, FRotator(0.0, LacetVoiture, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	GetCharacterMovement()->Velocity = FVector::ZeroVector;
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Voiture->DefinirConducteur(nullptr);
	VoitureActuelle = nullptr;

	// le contrôleur reprend le personnage ; la voiture, laissée sans conducteur, coupe son moteur (frein à main serré)
	if (Controleur)
	{
		Controleur->Possess(this);
		Controleur->SetControlRotation(FRotator(0.0, LacetVoiture, 0.0));
	}

	// au-dessus de la vitesse du CSV : il saute, roule au sol et perd de la santé ; la voiture continue sur sa lancée
	if (Kmh >= Ligne.vitesse_sortie_normale_kmh)
	{
		const FVector Lancer = FVector(VitesseVoiture.X, VitesseVoiture.Y, 0.0) * (Ligne.saut_voiture_part_vitesse_pct / 100.0)
			+ Cote * Ligne.saut_voiture_lateral_cm_s + FVector(0.0, 0.0, Ligne.saut_voiture_vertical_cm_s);
		LaunchCharacter(Lancer, true, true);
		RecevoirDegats(Ligne.sante_perdue_saut);
	}

	if (UHotPointEvenements* Evenements = UHotPointEvenements::Get(this))
	{
		Evenements->DiffuserDescendu(this, Voiture, Kmh >= Ligne.vitesse_sortie_normale_kmh);
	}
}

// ============================================================================================================
// Santé (T05a : le composant décide, sur le serveur)
// ============================================================================================================

float AHotPointPersonnage::GetSante() const
{
	return ComposantSante ? ComposantSante->GetSante() : 0.f;
}

bool AHotPointPersonnage::EstATerre() const
{
	return ComposantSante && ComposantSante->EstATerre();
}

bool AHotPointPersonnage::EstNeutralise() const
{
	return EstATerre() || (ComposantArrestation && ComposantArrestation->EstImmobilise());
}

void AHotPointPersonnage::RecevoirDegats(float Degats)
{
	if (ComposantSante)
	{
		ComposantSante->RecevoirDegats(Degats, nullptr);
	}
}

FHotPointInfoInteraction AHotPointPersonnage::DonnerInfoInteraction(const APawn* Pion) const
{
	const AHotPointPersonnage* Acteur = Cast<AHotPointPersonnage>(Pion);
	// S5 : un corps (succombé) ne répond plus à E
	if (ComposantBlessure && ComposantBlessure->EstMort())
	{
		return FHotPointInfoInteraction();
	}
	// T08a : un policier face à un recherché : « Plaquer » ou « Menotter » ; un voleur face à un arrêté : « Libérer » (S5) ;
	// sinon, un allié à terre : « Relever » (T05a), ou « Dose de relevage » s'il en a une (S5, GAME_DESIGN §6 : 2 s au lieu de 5)
	if (ComposantArrestation)
	{
		const FHotPointInfoInteraction Info = ComposantArrestation->InfoInteraction(Acteur);
		if (Info.bDisponible)
		{
			return Info;
		}
	}
	FHotPointInfoInteraction Info = ComposantSante ? ComposantSante->InfoReleve(Acteur) : FHotPointInfoInteraction();
	const UHotPointPrison* Prison = UHotPointPrison::Get(this);
	FHotPointLigneArrestation L;
	if (Info.bDisponible && Prison && Prison->ADose(Acteur) && HotPointTableArrestation::Trouver(ComposantArrestation ? ComposantArrestation->GetVersion() : HotPointTableArrestation::VersionParDefaut(), L))
	{
		Info.Message = FText::FromString(FString::Printf(TEXT("E — Dose de relevage (%.0f s)"), L.releve_dose_s));
		Info.DureeMaintienS = L.releve_dose_s;
	}
	return Info;
}

void AHotPointPersonnage::Interagir(APawn* Pion)
{
	AHotPointPersonnage* Acteur = Cast<AHotPointPersonnage>(Pion);
	if (ComposantArrestation && Acteur && ComposantArrestation->InfoInteraction(Acteur).bDisponible)
	{
		ComposantArrestation->ServeurInteragir(Acteur, Acteur->GetTempsVueInteraction());
		return;
	}
	if (ComposantSante)
	{
		// S5 : une dose de relevage a servi (le geste d'injection était en cours) : elle est retirée du sac
		const bool bDose = Acteur && Acteur->GetBlessure() && Acteur->GetBlessure()->GetGesteMains() == EHotPointGesteMains::Dose;
		if (ComposantSante->ServeurRelever(Acteur) && bDose)
		{
			if (UHotPointPrison* Prison = UHotPointPrison::Get(this))
			{
				Prison->UtiliserDose(Acteur);
			}
		}
	}
}

void AHotPointPersonnage::DebutMaintien(APawn* Pion)
{
	AHotPointPersonnage* Acteur = Cast<AHotPointPersonnage>(Pion);
	if (!HasAuthority() || !Acteur)
	{
		return;
	}
	EHotPointGesteMains Geste = EHotPointGesteMains::Relever;
	if (ComposantArrestation && ComposantArrestation->PeutEtreMenottePar(Acteur))
	{
		Geste = EHotPointGesteMains::Menotter;
	}
	else if (ComposantArrestation && ComposantArrestation->PeutEtreLiberePar(Acteur, false))
	{
		Geste = EHotPointGesteMains::Liberer;
	}
	else if (const UHotPointPrison* Prison = UHotPointPrison::Get(this))
	{
		Geste = Prison->ADose(Acteur) ? EHotPointGesteMains::Dose : EHotPointGesteMains::Relever;
	}
	if (UHotPointBlessure* Mains = Acteur->GetBlessure())
	{
		Mains->ServeurDefinirGesteMains(Geste);
	}
	if (ComposantBlessure)
	{
		ComposantBlessure->ServeurDefinirTenu(true);
	}
}

void AHotPointPersonnage::FinMaintien(APawn* Pion, bool bTermine)
{
	AHotPointPersonnage* Acteur = Cast<AHotPointPersonnage>(Pion);
	if (!HasAuthority())
	{
		return;
	}
	if (Acteur && Acteur->GetBlessure())
	{
		Acteur->GetBlessure()->ServeurDefinirGesteMains(EHotPointGesteMains::Aucun);
	}
	if (ComposantBlessure)
	{
		ComposantBlessure->ServeurDefinirTenu(false);
	}
}

// ============================================================================================================
// S5 : la vue, le message de son état, le choix après avoir succombé
// ============================================================================================================

void AHotPointPersonnage::FaceRotation(FRotator NewControlRotation, float DeltaTime)
{
	// S5 : à genoux devant la trousse ouverte, le corps ne tourne pas non plus (la vue, si)
	if ((ComposantBlessure && ComposantBlessure->EstFige()) || (ComposantArrestation && ComposantArrestation->EstBloqueSurPlace())
		|| (ComposantSoins && ComposantSoins->EstAGenoux()))
	{
		return;
	}
	Super::FaceRotation(NewControlRotation, DeltaTime);
}

void AHotPointPersonnage::MettreAJourVue(float Delta)
{
	const bool bExterieure = ComposantArrestation && (ComposantArrestation->EstMenotte() || ComposantArrestation->EstSuccombe());
	if (bExterieure != bVueExterieure)
	{
		bVueExterieure = bExterieure;
		// on voit son propre corps à genoux (sinon caché à la première personne)
		GetMesh()->SetOwnerNoSee(!bExterieure);
		if (!bExterieure && Camera)
		{
			Camera->SetRelativeLocation(FVector(0.0, 0.0, HauteurCameraDebout));
		}
	}
	if (!bExterieure || !Camera || !GetWorld())
	{
		return;
	}
	// une caméra derrière soi, qui tourne à la souris, rapprochée par un mur (comme un bras de caméra)
	const FVector Pivot = GetActorLocation() + FVector(0.0, 0.0, 40.0);
	const FVector Recul = GetControlRotation().Vector() * -300.0 + FVector(0.0, 0.0, 60.0);
	FHitResult Mur;
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(VueExterieure), false, this);
	// ce qu'il porte (le sac sur le dos, S6) ne bouche pas la vue
	TArray<AActor*> Portes;
	GetAttachedActors(Portes);
	Requete.AddIgnoredActors(Portes);
	FVector Ou = Pivot + Recul;
	// les murs et le décor seulement : un personnage (le policier qui le garde) ne pousse pas la caméra
	FCollisionObjectQueryParams Decor;
	Decor.AddObjectTypesToQuery(ECC_WorldStatic);
	Decor.AddObjectTypesToQuery(ECC_WorldDynamic);
	if (GetWorld()->SweepSingleByObjectType(Mur, Pivot, Ou, FQuat::Identity, Decor, FCollisionShape::MakeSphere(12.f), Requete))
	{
		Ou = Mur.Location;
	}
	Camera->SetWorldLocation(Ou);
}

bool AHotPointPersonnage::MessageEtat(FHotPointInfoInteraction& Info) const
{
	const UWorld* Monde = GetWorld();
	const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
	const double Maintenant = Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
	auto Minutes = [](double S)
	{
		const int32 Total = FMath::Max(0, FMath::CeilToInt(S));
		return FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60);
	};
	Info = FHotPointInfoInteraction();
	if (ComposantArrestation && ComposantArrestation->EstSuccombe())
	{
		Info.bDisponible = true;
		Info.Message = FText::FromString(TEXT("Tu as succombé — E : retourner au QG · Espace : suivre un allié"));
		return true;
	}
	if (ComposantArrestation && ComposantArrestation->EstMenotte())
	{
		Info.bDisponible = true;
		Info.Message = FText::FromString(FString::Printf(TEXT("Menotté — %s — un voleur peut te libérer"), *Minutes(ComposantArrestation->GetFinSurPlace() - Maintenant)));
		return true;
	}
	if (ComposantArrestation && ComposantArrestation->EstEnCellule())
	{
		Info.bDisponible = true;
		Info.Message = FText::FromString(FString::Printf(TEXT("En cellule — %s — un complice peut forcer la grille"), *Minutes(ComposantArrestation->GetFinCellule() - Maintenant)));
		return true;
	}
	if (EstATerre() && ComposantSante)
	{
		const AHotPointEtatJoueur* EtatJoueur = AHotPointEtatJoueur::De(this);
		const bool bPolicier = EtatJoueur && EtatJoueur->GetEquipe() == EHotPointEquipe::Police;
		const double Reste = ComposantSante->GetFinATerre() - Maintenant;
		Info.bDisponible = true;
		Info.Message = FText::FromString(FString::Printf(TEXT("À terre — %s %s — rampe vers un abri"), bPolicier ? TEXT("réapparition dans") : TEXT("tu te relèves dans"), *Minutes(Reste)));
		return true;
	}
	// S5 : son soin, dès H (le soin prévu, puis celui du serveur)
	if (ComposantSoins && !ComposantSoins->GetSoinEffectif().IsNone())
	{
		const FName Effectif = ComposantSoins->GetSoinEffectif();
		FHotPointLigneSoin Soin;
		UHotPointSoins::TrouverLigne(Effectif, Soin);
		Info.bDisponible = true;
		Info.DureeMaintienS = Soin.duree_s;
		Info.Message = FText::FromString(FString::Printf(TEXT("%s — +%.0f — H : arrêter"), Soin.nom.IsEmpty() ? *Effectif.ToString() : *Soin.nom, Soin.soin_pv));
		return true;
	}
	return false;
}

void AHotPointPersonnage::DemanderRetourQG()
{
	ServeurRetourQG();
}

void AHotPointPersonnage::DemanderSuivreAllie()
{
	ServeurSuivreAllie();
}

void AHotPointPersonnage::ServeurRetourQG_Implementation()
{
	if (!ComposantArrestation || !ComposantArrestation->EstSuccombe())
	{
		return;
	}
	if (UHotPointPrison* Prison = UHotPointPrison::Get(this))
	{
		// le corps reste au sol (corps_s) ; un nouveau personnage à une planque sans policier à moins de 50 m (GAME_DESIGN §9)
		Prison->ReapparaitreApresArrestation(this);
	}
}

void AHotPointPersonnage::ServeurSuivreAllie_Implementation()
{
	APlayerController* Controleur = Cast<APlayerController>(GetController());
	const AHotPointEtatJoueur* Moi = AHotPointEtatJoueur::De(this);
	if (!Controleur || !Moi || !ComposantArrestation || !ComposantArrestation->EstSuccombe())
	{
		return;
	}
	// ses alliés : les joueurs de son camp encore en jeu (pas un corps)
	TArray<APawn*> Allies;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		const AHotPointEtatJoueur* Lui = AHotPointEtatJoueur::De(*It);
		const UHotPointBlessure* Corps = It->FindComponentByClass<UHotPointBlessure>();
		if (*It != this && Lui && Lui->GetEquipe() == Moi->GetEquipe() && It->GetController() && !(Corps && Corps->EstMort()))
		{
			Allies.Add(*It);
		}
	}
	if (Allies.Num() == 0)
	{
		Controleur->SetViewTargetWithBlend(this, 0.5f);
		return;
	}
	IndexAllieSuivi = (IndexAllieSuivi + 1) % Allies.Num();
	// le serveur décide de la vue : la pertinence réseau suit (le client reçoit l'allié suivi, même loin)
	Controleur->SetViewTargetWithBlend(Allies[IndexAllieSuivi], 0.5f);
}
