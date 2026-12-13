// Les caméras du pack dans le jeu : voir HotPointCameraPack.h

#include "Vehicles/Effets/HotPointCameraPack.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Vehicles/Voiture/HotPointVoitureDVK.h"
#include "HotPoint.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Engine/Scene.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

namespace HotPointCameraPackJeuPrive
{
	/** Place dans la chaîne des modificateurs : après la 20/20 et les secousses du moteur (127, la valeur du moteur) ; ordre, pas un réglage */
	constexpr uint8 PrioriteApresLa2020 = 130;

	/** Rayon de la sonde anti-mur [cm] : la même que celle de la 20/20 (fiche T02q, point de vigilance 3) ; géométrie, pas un réglage */
	constexpr float RayonSondeCm = 12.f;

	/** Le flou de mouvement remplace celui du jeu en entier dans une vue du pack (poids de mélange) */
	constexpr float PoidsFlou = 1.f;

	/** L'œil de poisson de la vue GoPro, en entier (poids de la matière dans le post-traitement de la caméra) */
	constexpr float PoidsOeilPoisson = 1.f;

	/**
	 * Les lignes de réglages relues au plus une fois par seconde dans une vue du pack [s] : un CSV changé pendant le jeu est pris, une
	 * lecture ratée est reprise ; cadence de lecture (la lecture regarde la date du fichier), pas un réglage
	 */
	constexpr float RelectureS = 1.f;

	/** Notre matière d'œil de poisson (post-traitement, faite dans l'éditeur à la tâche 5) et ses paramètres scalaires */
	const TCHAR* const CheminMatiereOeil = TEXT("/Game/Vehicules/Effets/M_OeilPoisson.M_OeilPoisson");
	const FName ParamDensite(TEXT("Densite"));
	const FName ParamRayon(TEXT("Rayon"));

	/** Essais : toute lecture des lignes ratée ; une matière qui tient lieu de M_OeilPoisson ; M_OeilPoisson comptée comme absente (et le
	 *  numéro de ce réglage : chaque changement fait chercher la matière de nouveau) */
	bool bLectureRateeForcee = false;
	TWeakObjectPtr<UMaterialInterface> OeilPoissonForce;
	bool bOeilPoissonAbsentForce = false;
	int32 RechercheOeilPoissonForcee = 0;

	/** La voiture du pack de cette voiture : sa ligne dans les tableaux du plugin (NomVoiture ; vide : celle du départ) */
	FName VoitureDuPack(const AHotPointVoiture& Voiture)
	{
		return Voiture.GetNomVoiture().IsEmpty() ? HotPointVoitureDVK::VoitureDepart() : FName(*Voiture.GetNomVoiture());
	}
}

UHotPointCameraPack::UHotPointCameraPack(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Priority = HotPointCameraPackJeuPrive::PrioriteApresLa2020;
}

UHotPointCameraPack* UHotPointCameraPack::Assurer(APlayerController* Joueur)
{
	APlayerCameraManager* Camera = Joueur ? Joueur->PlayerCameraManager.Get() : nullptr;
	if (!Camera)
	{
		return nullptr;
	}
	if (UHotPointCameraPack* Existant = Cast<UHotPointCameraPack>(Camera->FindCameraModifierByClass(UHotPointCameraPack::StaticClass())))
	{
		return Existant;
	}
	return Cast<UHotPointCameraPack>(Camera->AddNewCameraModifier(UHotPointCameraPack::StaticClass()));
}

UHotPointCameraPack* UHotPointCameraPack::Trouver(const APlayerController* Joueur)
{
	APlayerCameraManager* Camera = Joueur ? Joueur->PlayerCameraManager.Get() : nullptr;
	return Camera ? Cast<UHotPointCameraPack>(Camera->FindCameraModifierByClass(UHotPointCameraPack::StaticClass())) : nullptr;
}

const TCHAR* UHotPointCameraPack::CheminOeilPoisson()
{
	return HotPointCameraPackJeuPrive::CheminMatiereOeil;
}

void UHotPointCameraPack::ForcerLectureRateePourEssai(bool bRatee)
{
	HotPointCameraPackJeuPrive::bLectureRateeForcee = bRatee;
}

void UHotPointCameraPack::ForcerOeilPoissonPourEssai(UMaterialInterface* Matiere)
{
	HotPointCameraPackJeuPrive::OeilPoissonForce = Matiere;
}

void UHotPointCameraPack::ForcerOeilPoissonAbsentPourEssai(bool bAbsente)
{
	using namespace HotPointCameraPackJeuPrive;
	if (bOeilPoissonAbsentForce != bAbsente)
	{
		bOeilPoissonAbsentForce = bAbsente;
		++RechercheOeilPoissonForcee;
	}
}

void UHotPointCameraPack::VueSuivante()
{
	DefinirVue(HotPointCameraPackCalcul::VueSuivante(Vue));
}

void UHotPointCameraPack::DefinirVue(EHotPointVueCamera NouvelleVue)
{
	// le calcul repart de zéro à chaque changement de vue (aucun retard du bras, secousses en fondu) ; en 20/20, plus rien ne traîne
	Vue = NouvelleVue;
	if (Vue == EHotPointVueCamera::VingtSurVingt)
	{
		Lisse.Reinitialiser();
		bMurTouche = false;
	}
}

void UHotPointCameraPack::Recaler()
{
	// la prochaine image part de la nouvelle place et du nouveau cap de la voiture, sans retard (et c'est une coupure de caméra)
	Lisse.Reinitialiser();
	++Recalages;
}

void UHotPointCameraPack::ChangerDeVoiture(AHotPointVoiture& Voiture)
{
	VoitureSuivie = &Voiture;
	NomVoitureSuivie = Voiture.GetNomVoiture();
	ModeSuivi = static_cast<uint8>(Voiture.GetModeConduite());
	Lisse.Reinitialiser();
	bRepereConnu = false;
	++RemisesAZero;

	// les lignes de cette voiture, lues tout de suite ; tant qu'elles ne le sont pas, la 20/20 reste (reprise au plus une fois par seconde)
	bReglagesLus = false;
	LigneCamera = NAME_None;
	bLectureRateeEcrite = false;
	LireReglages(Voiture);
}

void UHotPointCameraPack::LireReglages(const AHotPointVoiture& Voiture)
{
	using namespace HotPointCameraPackJeuPrive;
	TempsAvantRelecture = RelectureS;
	++Lectures;

	// la lecture regarde la date du fichier (FHotPointTableCsv::Charger) : un CSV changé est relu, sinon rien ne l'est ; une voiture absente
	// du fichier prend DEFAUT sans rien dire
	FHotPointLigneCameraVoiture Camera;
	FHotPointLigneEffets Effets;
	FName Utilisee;
	const bool bCamera = !bLectureRateeForcee && HotPointTableCamerasVoitures::Trouver(VoitureDuPack(Voiture), Camera, &Utilisee);
	const bool bEffets = !bLectureRateeForcee && HotPointTableEffets::Trouver(Effets);
	if (bCamera && bEffets)
	{
		const bool bPremiere = !bReglagesLus;
		ReglagesCamera = Camera;
		ReglagesEffets = Effets;
		LigneCamera = Utilisee;
		bReglagesLus = true;
		bLectureRateeEcrite = false;
		if (bPremiere)
		{
			UE_LOG(LogHotPoint, Display, TEXT("T02q caméras : voiture %s (%s, conduite %s) : ligne de caméra %s"), *Voiture.GetName(), *VoitureDuPack(Voiture).ToString(),
				Voiture.GetModeConduite() == EHotPointModeConduite::Pack ? TEXT("du pack") : TEXT("neuve"), *LigneCamera.ToString());
		}
		return;
	}
	// ratée : les réglages déjà lus pour cette voiture restent (sinon la 20/20 reste) ; reprise à la relecture suivante ; écrit une fois
	if (!bLectureRateeEcrite)
	{
		bLectureRateeEcrite = true;
		UE_LOG(LogHotPoint, Warning, TEXT("T02q caméras : réglages illisibles (%s : %s, %s : %s) ; %s ; nouvel essai dans %.0f s"), *HotPointTableCamerasVoitures::CheminCsv(),
			bCamera ? TEXT("lu") : TEXT("ILLISIBLE"), *HotPointTableEffets::CheminCsv(), bEffets ? TEXT("lu") : TEXT("ILLISIBLE"),
			bReglagesLus ? TEXT("les réglages déjà lus restent") : TEXT("la caméra 20/20 reste"), RelectureS);
	}
}

UMaterialInstanceDynamic* UHotPointCameraPack::OeilPoissonPret()
{
	using namespace HotPointCameraPackJeuPrive;
	UMaterialInterface* Parent = OeilPoissonForce.Get();
	if (!Parent)
	{
		// un autre réglage d'essai (M_OeilPoisson comptée comme absente, ou de nouveau cherchée) : la matière cherchée de nouveau
		if (RechercheOeilPoisson != RechercheOeilPoissonForcee)
		{
			RechercheOeilPoisson = RechercheOeilPoissonForcee;
			bOeilPoissonCherche = false;
			MatiereOeilPoisson = nullptr;
		}
		// cherchée une fois : le paquet d'abord (aucun message du moteur pour un asset absent), puis l'objet sans message ; absente, un
		// seul avertissement à nous et aucun œil de poisson
		if (!bOeilPoissonCherche)
		{
			bOeilPoissonCherche = true;
			if (!bOeilPoissonAbsentForce && FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(CheminMatiereOeil))))
			{
				MatiereOeilPoisson = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, CheminMatiereOeil, {}, LOAD_NoWarn | LOAD_Quiet));
			}
			if (!MatiereOeilPoisson)
			{
				++AvertissementsOeilPoisson;
				UE_LOG(LogHotPoint, Warning, TEXT("T02q caméras : matière absente %s : la vue GoPro garde son champ de 140° sans œil de poisson (fiche T02q, tâche 5)%s"),
					CheminMatiereOeil, bOeilPoissonAbsentForce ? TEXT(" [absente forcée par un essai]") : TEXT(""));
			}
		}
		Parent = MatiereOeilPoisson;
	}
	if (!Parent)
	{
		return nullptr;
	}
	// une instance créée une fois et gardée (une autre seulement si la matière change)
	if (!OeilPoisson || OeilPoisson->Parent != Parent)
	{
		OeilPoisson = UMaterialInstanceDynamic::Create(Parent, this);
		DensitePosee = -1.f;
		RayonPose = -1.f;
	}
	return OeilPoisson;
}

bool UHotPointCameraPack::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	const bool bEtaitEnService = bEnService;
	bEnService = false;
	bMurTouche = false;
	bCoupureDemandee = false;
	bOeilPoissonDemande = false;
	TempsAvantRelecture -= FMath::Max(DeltaTime, 0.f);

	const bool bSaut = PoserVue(DeltaTime, InOutPOV);

	// la vue posée saute à cette image (C : une vue du pack posée ou quittée, une autre vue ; Tab, F7, R, téléportation) : une coupure de
	// caméra, à cette image seulement (le moteur la remet à zéro après le rendu) : ni l'historique de l'anticrénelage ni le flou de
	// mouvement ne mélangent l'ancienne vue à la nouvelle
	if (bEnService != bEtaitEnService || (bEnService && bSaut))
	{
		if (CameraOwner)
		{
			CameraOwner->SetGameCameraCutThisFrame();
		}
		bCoupureDemandee = true;
		++Coupures;
	}
	return false;
}

bool UHotPointCameraPack::PoserVue(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	using namespace HotPointCameraPackJeuPrive;

	// seulement le joueur de cette machine au volant d'une voiture du jeu, dans une vue du pack ; sinon rien (la 20/20 ou la caméra à
	// pied gardent la vue telle quelle) et rien ne traîne pour la prochaine vue du pack
	APlayerController* Joueur = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
	AHotPointVoiture* Voiture = Joueur ? Cast<AHotPointVoiture>(Joueur->GetPawn()) : nullptr;
	if (!Voiture || !Voiture->IsLocallyControlled() || Vue == EHotPointVueCamera::VingtSurVingt)
	{
		if (Lisse.bInitialise)
		{
			Lisse.Reinitialiser();
		}
		bRepereConnu = false;
		return false;
	}

	// la voiture conduite a changé (une autre voiture ; Tab : une autre voiture du pack ; F7 : l'autre conduite) : ses réglages, et la
	// vue tout de suite à sa place ; sinon les lignes relues au plus une fois par seconde (CSV changé pendant le jeu, lecture ratée)
	if (Voiture != VoitureSuivie.Get() || Voiture->GetNomVoiture() != NomVoitureSuivie || static_cast<uint8>(Voiture->GetModeConduite()) != ModeSuivi)
	{
		ChangerDeVoiture(*Voiture);
	}
	else if (TempsAvantRelecture <= 0.f)
	{
		LireReglages(*Voiture);
	}
	if (!bReglagesLus)
	{
		bRepereConnu = false;
		return false;
	}

	// l'état de la voiture, déjà connu sur cette machine : son repère (origine au sol sous son centre), sa vitesse, ses roues, son turbo
	FHotPointEtatVoitureCamera Etat;
	Etat.Repere = FTransform(Voiture->GetActorQuat(), Voiture->GetActorTransform().TransformPositionNoScale(Voiture->GetSolSousCentreLocal()));
	Etat.VitesseMonde = Voiture->GetVelocity();
	Etat.bEnLAir = Voiture->GetRouesAuSol() == 0;
	// le turbo pousse : décidé par le serveur (Tableau.bTurbo, répliqué ; T02q tâche 4), jamais d'après les touches de cette machine
	Etat.bTurbo = Voiture->GetTableau().bTurbo;

	// R ou une téléportation (un saut que le mouvement de la voiture ne permet pas ; une copie de joueur ne reçoit pas la touche R) : la vue
	// repart de zéro à la nouvelle place et au nouveau cap
	const UBoxComponent* Corps = Voiture->GetCorps();
	const float RotationDegS = Corps ? static_cast<float>(Corps->GetPhysicsAngularVelocityInDegrees().Size()) : 0.f;
	if (bRepereConnu && Lisse.bInitialise
		&& HotPointCameraPackCalcul::EstTeleportee(RepereAvant, Etat.Repere, static_cast<float>(Etat.VitesseMonde.Size()), RotationDegS, DeltaTime))
	{
		Lisse.Reinitialiser();
		++Recalages;
	}
	RepereAvant = Etat.Repere;
	bRepereConnu = true;

	if (!HotPointCameraPackCalcul::CalculerVue(Vue, Etat, ReglagesCamera, ReglagesEffets, DeltaTime, Lisse, DerniereVue))
	{
		return false;
	}

	// pas à travers les murs : la caméra s'arrête devant l'obstacle, comme la 20/20 (la voiture et ce qui y est attaché sont ignorés)
	FVector Lieu = DerniereVue.Lieu;
	if (UWorld* Monde = Voiture->GetWorld())
	{
		FCollisionQueryParams Parametres(SCENE_QUERY_STAT(HotPointCameraPack), false, Voiture);
		Voiture->GetAttachedActors(Attaches, true, true);
		Parametres.AddIgnoredActors(Attaches);
		FHitResult Obstacle;
		if (Monde->SweepSingleByChannel(Obstacle, DerniereVue.OrigineSonde, DerniereVue.Lieu, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(RayonSondeCm), Parametres)
			&& !Obstacle.bStartPenetrating)
		{
			Lieu = Obstacle.Location;
			bMurTouche = true;
		}
	}
	InOutPOV.Location = Lieu;
	InOutPOV.Rotation = DerniereVue.Rotation;
	InOutPOV.FOV = DerniereVue.ChampDeg;

	// le flou de mouvement du pack (Data/Effets.csv), dans les vues du pack seulement ; vue GoPro : l'œil de poisson en plus ; le
	// gestionnaire de caméra vide ces mélanges à chaque image (ApplyCameraModifiers) ; les réglages gardés d'une image à l'autre, remis
	// à ceux de cette image
	FPostProcessSettings& Reglages = ReglagesPostTraitement;
	Reglages.WeightedBlendables.Array.Reset();
	Reglages.bOverride_MotionBlurAmount = true;
	Reglages.MotionBlurAmount = ReglagesEffets.flou_quantite;
	Reglages.bOverride_MotionBlurMax = true;
	Reglages.MotionBlurMax = ReglagesEffets.flou_max_pct;
	if (Vue == EHotPointVueCamera::GoPro)
	{
		if (UMaterialInstanceDynamic* Oeil = OeilPoissonPret())
		{
			// les paramètres posés seulement quand ils changent (un CSV relu)
			if (DensitePosee != DerniereVue.OeilPoissonDensite)
			{
				Oeil->SetScalarParameterValue(ParamDensite, DerniereVue.OeilPoissonDensite);
				DensitePosee = DerniereVue.OeilPoissonDensite;
			}
			if (RayonPose != DerniereVue.OeilPoissonRayon)
			{
				Oeil->SetScalarParameterValue(ParamRayon, DerniereVue.OeilPoissonRayon);
				RayonPose = DerniereVue.OeilPoissonRayon;
			}
			Reglages.WeightedBlendables.Array.Add(FWeightedBlendable(PoidsOeilPoisson, Oeil));
			bOeilPoissonDemande = true;
		}
	}
	CameraOwner->AddCachedPPBlend(Reglages, PoidsFlou);

	bEnService = true;
	return DerniereVue.bCoupure;
}
