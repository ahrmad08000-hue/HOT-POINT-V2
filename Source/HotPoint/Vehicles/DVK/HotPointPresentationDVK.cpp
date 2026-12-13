// Le plugin DVKPresentation branché sur notre voiture : voir HotPointPresentationDVK.h

#include "Vehicles/DVK/HotPointPresentationDVK.h"
#include "Vehicles/DVK/HotPointCameraRigDVK.h"
#include "Vehicles/Effets/HotPointCameraPack.h"
#include "Vehicles/Voiture/HotPointVoitureDVK.h"
#include "HotPoint.h"
#include "DVKCameraRig.h"
#include "DVKForceFeedback.h"
#include "DVKHud.h"
#include "DVKVehicleComponent.h"
#include "Engine/DataTable.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"

namespace HotPointPresentationDVKPrive
{
	/** Sous cette vitesse, l'angle de dérive vaut 0 (le rig du paquet suit la vitesse au-dessus de 5 km/h : DVKCameraRig.cpp:143) */
	constexpr float VitesseMinAngleKmh = 5.f;
	/** Le limiteur est atteint à 99 % de son régime (le régime répliqué est arrondi au tour près) */
	constexpr float PartLimiteur = 0.99f;
	/** Le choc le plus fort que comprend le plugin (ImpactEnergy, 0 à 100) */
	constexpr float ChocMax = 100.f;
	/** km/h par cm/s */
	constexpr float KmhParCmS = 0.036f;

	/** Le fichier des réglages (Data/PresentationDVK.csv) ; les essais peuvent en donner un autre */
	FString CheminForce;

	FString CheminReglages()
	{
		return CheminForce.IsEmpty() ? FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("PresentationDVK.csv")) : CheminForce;
	}
}

// ============================================================================================================
// Calcul pur
// ============================================================================================================

float HotPointPresentationDVKCalcul::AngleDeriveDeg(const FVector& VitesseMonde, const FVector& Avant, const FVector& Droite)
{
	using namespace HotPointPresentationDVKPrive;
	if (VitesseMonde.Size2D() * KmhParCmS < VitesseMinAngleKmh)
	{
		return 0.f;
	}
	const double Long = FVector::DotProduct(VitesseMonde, Avant);
	const double Lat = FVector::DotProduct(VitesseMonde, Droite);
	return static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Lat, FMath::Abs(Long))));
}

FDVKPresentationState HotPointPresentationDVKCalcul::Etat(const FHotPointEntreeEtatDVK& E)
{
	using namespace HotPointPresentationDVKPrive;
	FDVKPresentationState S;
	S.SpeedKph = FMath::Abs(E.VitesseKmh);
	S.EngineRpm = E.Tableau.Regime;
	if (E.LimiteurTrMin > 0.f)
	{
		S.RevLimitRpm = E.LimiteurTrMin;
	}
	// la pédale qui fait avancer (répliquée, 0 à 255) ; le frein et le volant : les touches de cette machine
	S.Load = E.Tableau.Charge / 255.f;
	S.Throttle = S.Load;
	S.Brake = FMath::Clamp(E.Entrees.Frein, 0.f, 1.f);
	S.Steering = FMath::Clamp(E.Entrees.Volant, -1.f, 1.f);
	// le turbo (conduite neuve) ou la nitro (pack) pousse : décidé par le serveur
	S.BoostLoad = E.Tableau.bTurbo ? 1.f : 0.f;
	// les pneus qui crissent (répliqué) ; le patinage en long n'est pas répliqué
	S.LatSkid = E.Tableau.Crissement / 255.f;
	S.LongSkid = 0.f;
	S.DriftAngleDeg = AngleDeriveDeg(E.VitesseMonde, E.Avant, E.Droite);
	S.Gear = E.Tableau.Rapport;
	S.bRevLimiter = E.Tableau.bMoteur && E.LimiteurTrMin > 0.f && E.Tableau.Regime >= PartLimiteur * E.LimiteurTrMin;
	S.bGrounded = E.RouesAuSol > 0;
	// ni l'ABS ni le type de sol ne sont répliqués : pas de vibration d'ABS ni de sol
	S.bABSActive = false;
	S.Surface = EDVKSurfaceKind::Asphalt;
	S.ImpactEnergy = FMath::Clamp(E.Choc, 0.f, ChocMax);
	return S;
}

FHotPointReglagesPresentationDVK HotPointPresentationDVKCalcul::LireReglages(const FString& Chemin)
{
	FHotPointReglagesPresentationDVK R;
	FString Texte;
	if (!FFileHelper::LoadFileToString(Texte, *Chemin))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("T02s présentation : %s ne se lit pas : réglages par défaut (vibrations %d, force %.2f, rig dynamique %d, secousses %d, table %s)"),
			*Chemin, R.bRetourManette ? 1 : 0, R.ForceManette, R.bRigMouvementDynamique ? 1 : 0, R.bRigSecousses ? 1 : 0, *R.TableCameras);
		return R;
	}
	TMap<FString, FString> Valeurs;
	const FCsvParser Lecteur(Texte);
	for (const TArray<const TCHAR*>& Rang : Lecteur.GetRows())
	{
		if (Rang.Num() >= 2)
		{
			Valeurs.Add(FString(Rang[0]).TrimStartAndEnd(), FString(Rang[1]).TrimStartAndEnd());
		}
	}
	auto Booleen = [&Valeurs, &Chemin](const TCHAR* Cle, bool& Sortie)
	{
		const FString* Valeur = Valeurs.Find(Cle);
		if (Valeur && (*Valeur == TEXT("1") || *Valeur == TEXT("0")))
		{
			Sortie = *Valeur == TEXT("1");
			return;
		}
		UE_LOG(LogHotPoint, Warning, TEXT("T02s présentation : %s : %s absente ou illisible ('%s') : %d"), *Chemin, Cle, Valeur ? **Valeur : TEXT(""), Sortie ? 1 : 0);
	};
	auto Nombre = [&Valeurs, &Chemin](const TCHAR* Cle, float& Sortie, float Min, float Max)
	{
		const FString* Valeur = Valeurs.Find(Cle);
		if (Valeur && Valeur->IsNumeric())
		{
			Sortie = FMath::Clamp(FCString::Atof(**Valeur), Min, Max);
			return;
		}
		UE_LOG(LogHotPoint, Warning, TEXT("T02s présentation : %s : %s absente ou illisible ('%s') : %.2f"), *Chemin, Cle, Valeur ? **Valeur : TEXT(""), Sortie);
	};
	Booleen(TEXT("retour_manette"), R.bRetourManette);
	Nombre(TEXT("force_manette"), R.ForceManette, 0.f, 1.f);
	Booleen(TEXT("rig_mouvement_dynamique"), R.bRigMouvementDynamique);
	Booleen(TEXT("rig_secousses"), R.bRigSecousses);
	if (const FString* Table = Valeurs.Find(TEXT("table_cameras")); Table && !Table->IsEmpty())
	{
		R.TableCameras = *Table;
	}
	else
	{
		UE_LOG(LogHotPoint, Warning, TEXT("T02s présentation : %s : table_cameras absente : %s"), *Chemin, *R.TableCameras);
	}
	return R;
}

// ============================================================================================================
// Le composant
// ============================================================================================================

UHotPointPresentationDVK::UHotPointPresentationDVK()
{
	// pas de tick : la voiture l'appelle à chaque image, après ses effets
	PrimaryComponentTick.bCanEverTick = false;
}

void UHotPointPresentationDVK::ForcerReglagesPourEssai(const FString& CheminCsv)
{
	HotPointPresentationDVKPrive::CheminForce = CheminCsv;
}

bool UHotPointPresentationDVK::EstConduiteIci(const AHotPointVoiture* Voiture)
{
	return Voiture && Voiture->GetNetMode() != NM_DedicatedServer && Voiture->IsLocallyControlled() && Voiture->IsPlayerControlled();
}

bool UHotPointPresentationDVK::EcranDVKActif(const AController* Controleur)
{
	const APlayerController* Joueur = Cast<APlayerController>(Controleur);
	return Joueur && Cast<ADVKHud>(Joueur->GetHUD()) != nullptr;
}

void UHotPointPresentationDVK::LireReglagesUneFois()
{
	if (!bReglagesLus)
	{
		bReglagesLus = true;
		Reglages = HotPointPresentationDVKCalcul::LireReglages(HotPointPresentationDVKPrive::CheminReglages());
	}
}

UDataTable* UHotPointPresentationDVK::TableCameras()
{
	if (bTableLue)
	{
		return Table;
	}
	bTableLue = true;
	LireReglagesUneFois();
	const FString Chemin = FPaths::IsRelative(Reglages.TableCameras)
		? FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / Reglages.TableCameras) : Reglages.TableCameras;
	FString Texte;
	if (!FFileHelper::LoadFileToString(Texte, *Chemin))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("T02s caméra DVK : %s ne se lit pas : supports de caméra par défaut du plugin pour toutes les voitures"), *Chemin);
		return nullptr;
	}
	UDataTable* Lue = NewObject<UDataTable>(this);
	Lue->RowStruct = FDVKCameraMounts::StaticStruct();
	const TArray<FString> Problemes = Lue->CreateTableFromCSVString(Texte);
	if (Problemes.Num() > 0)
	{
		// la table du paquet a des textes « {'X': …} » dans quelques cases de chiffres : ces cases gardent leur défaut
		UE_LOG(LogHotPoint, Warning, TEXT("T02s caméra DVK : %s : %d cases illisibles, laissées à leur défaut (première : %s)"), *Chemin, Problemes.Num(), *Problemes[0]);
	}
	Table = Lue;
	return Table;
}

FDVKPresentationState UHotPointPresentationDVK::CalculerEtat(const AHotPointVoiture& Voiture, float ChocKmh) const
{
	FHotPointEntreeEtatDVK E;
	E.VitesseMonde = Voiture.GetVelocity();
	E.Avant = Voiture.GetActorForwardVector();
	E.Droite = Voiture.GetActorRightVector();
	E.VitesseKmh = FMath::Abs(Voiture.GetVitesseKmh());
	E.Tableau = Voiture.GetTableau();
	E.Entrees = Voiture.GetEntrees();
	E.LimiteurTrMin = Voiture.GetRegimeLimite();
	E.RouesAuSol = Voiture.GetRouesAuSol();
	E.Choc = ChocKmh;
	return HotPointPresentationDVKCalcul::Etat(E);
}

void UHotPointPresentationDVK::CreerRetour(AHotPointVoiture& Voiture)
{
	// sur la voiture (le plugin cherche le contrôleur de son propriétaire) ; son tick coupé avant l'enregistrement : le pas est appelé ici
	UDVKForceFeedbackComponent* Nouveau = NewObject<UDVKForceFeedbackComponent>(&Voiture, MakeUniqueObjectName(&Voiture, UDVKForceFeedbackComponent::StaticClass(), TEXT("RetourManetteDVK")));
	Nouveau->PrimaryComponentTick.bStartWithTickEnabled = false;
	Nouveau->bWheelForce = false;
	Nouveau->bPadRumble = true;
	Nouveau->PadStrength = Reglages.ForceManette;
	Nouveau->RegisterComponent();
	Nouveau->SetComponentTickEnabled(false);
	Retour = Nouveau;
	UE_LOG(LogHotPoint, Display, TEXT("T02s présentation : voiture %s : vibrations de la manette prêtes (force %.2f)"), *Voiture.GetName(), Reglages.ForceManette);
}

void UHotPointPresentationDVK::CreerRig(AHotPointVoiture& Voiture)
{
	// jamais actif : bAutoActivate faux et tick coupé AVANT l'enregistrement (une caméra se met active toute seule : CameraComponent.cpp:95 ;
	// AActor::CalcCamera prend la première caméra active : Actor.cpp:3688-3707) ; la vue de base sous la 20/20 ne change donc jamais
	UDVKCameraRig* Nouveau = NewObject<UDVKCameraRig>(&Voiture, MakeUniqueObjectName(&Voiture, UDVKCameraRig::StaticClass(), TEXT("RigCameraDVK")));
	Nouveau->SetAutoActivate(false);
	Nouveau->PrimaryComponentTick.bStartWithTickEnabled = false;
	Nouveau->Settings = NewObject<UDVKCameraSettings>(Nouveau);
	Nouveau->bDynamicMovement = Reglages.bRigMouvementDynamique;
	Nouveau->bShakeEnabled = Reglages.bRigSecousses;
	Nouveau->SetupAttachment(Voiture.GetRootComponent());
	Nouveau->RegisterComponent();
	Nouveau->SetComponentTickEnabled(false);
	Rig = Nouveau;
	bRigCalcule = false;
	bLigneRigPosee = false;
	UE_LOG(LogHotPoint, Display, TEXT("T02s caméra DVK : voiture %s : rig de caméra du pack prêt (%s)"), *Voiture.GetName(), Nouveau->IsActive() ? TEXT("ACTIF : à corriger") : TEXT("non actif"));
}

void UHotPointPresentationDVK::Choc(uint8 VitesseChocKmh)
{
	ChocEnAttente = FMath::Max(ChocEnAttente, FMath::Min(static_cast<float>(VitesseChocKmh), HotPointPresentationDVKPrive::ChocMax));
}

void UHotPointPresentationDVK::MettreAJour(float Delta)
{
	AHotPointVoiture* Voiture = Cast<AHotPointVoiture>(GetOwner());
	if (!EstConduiteIci(Voiture) || !Voiture->EstVoitureValide())
	{
		// une voiture quittée (ou conduite ailleurs) : rien ; la vibration en cours s'arrête seule 0,1 s après le dernier pas
		ChocEnAttente = 0.f;
		return;
	}
	LireReglagesUneFois();
	Etat = CalculerEtat(*Voiture, ChocEnAttente);
	ChocEnAttente = 0.f;

	// les vibrations de la manette (rien ne vibre sans manette)
	if (Reglages.bRetourManette)
	{
		if (!Retour)
		{
			CreerRetour(*Voiture);
		}
		Retour->SetState(Etat);
		Retour->Step(Delta);
	}

	// l'écran du pack, s'il est posé (touche J) : rempli avec le tableau de bord calculé par le serveur
	APlayerController* Joueur = Cast<APlayerController>(Voiture->GetController());
	ADVKHud* Ecran = Joueur ? Cast<ADVKHud>(Joueur->GetHUD()) : nullptr;
	if (!Ecran)
	{
		return;
	}
	const FHotPointTableauVoiture& T = Voiture->GetTableau();
	FDVKHudInfo Info;
	Info.State = Etat;
	Info.CarName = Voiture->GetInfoVoiture().Nom;
	// la vue en service : celle du rig (K), sinon celle du pack (C ; la 20/20 au départ)
	const UHotPointCameraRigDVK* VuesRig = UHotPointCameraRigDVK::Trouver(Joueur);
	const UHotPointCameraPack* VuesPack = UHotPointCameraPack::Trouver(Joueur);
	Info.CameraMode = VuesRig && VuesRig->EstEnService() ? FString::Printf(TEXT("DVK %s"), VuesRig->GetNomMode())
		: FString(VuesPack ? VuesPack->GetNomVue() : HotPointCameraPackCalcul::NomVue(EHotPointVueCamera::VingtSurVingt));
	Info.DriftScore = static_cast<float>(T.Derive);
	Info.DriftMultiplier = T.Multiplicateur / 10.f;
	Info.BankedScore = static_cast<float>(T.DeriveTotale);
	Info.NitroRemaining = T.Nitro / 100.f;
	Info.TurboBoost = T.bTurbo ? 1.f : 0.f;
	const UDVKVehicleComponent* Conduite = Voiture->GetConduite();
	Info.bTractionControl = Voiture->GetModeConduite() == EHotPointModeConduite::Pack && Conduite && Conduite->PlayerOptions.bTCS;
	// la liste de touches du paquet est en QWERTY (DVKHud.cpp:89) : cachée
	Ecran->bShowKeys = false;
	Ecran->SetInfo(Info);
}

bool UHotPointPresentationDVK::PoseRig(EDVKCameraMode Mode, float Dt, FMinimalViewInfo& Vue)
{
	AHotPointVoiture* Voiture = Cast<AHotPointVoiture>(GetOwner());
	if (!EstConduiteIci(Voiture) || !Voiture->EstVoitureValide())
	{
		return false;
	}
	LireReglagesUneFois();
	if (!Rig)
	{
		CreerRig(*Voiture);
	}
	// les supports de caméra de la voiture du pack (celle du départ si vide), chargés quand elle change ; ligne absente : ceux du plugin
	const FName Ligne = Voiture->GetNomVoiture().IsEmpty() ? HotPointVoitureDVK::VoitureDepart() : FName(*Voiture->GetNomVoiture());
	if (!bLigneRigPosee || Ligne != LigneRig)
	{
		Rig->Mounts = FDVKCameraMounts();
		bLigneRigTrouvee = Rig->LoadMountsFromTable(TableCameras(), Ligne);
		LigneRig = Ligne;
		bLigneRigPosee = true;
		UE_LOG(LogHotPoint, Display, TEXT("T02s caméra DVK : voiture %s : supports de caméra %s"), *Ligne.ToString(),
			bLigneRigTrouvee ? TEXT("de sa ligne de la table") : TEXT("par défaut du plugin (pas de ligne dans la table)"));
	}
	Rig->SetMode(Mode);
	Rig->SetState(CalculerEtat(*Voiture, 0.f));
	if (Dt > KINDA_SMALL_NUMBER)
	{
		Rig->Step(Dt);
		bRigCalcule = true;
	}
	if (!bRigCalcule)
	{
		return false;
	}
	const FTransform Pose = Rig->GetRigTransform();
	Vue.Location = Pose.GetLocation();
	Vue.Rotation = Pose.Rotator();
	Vue.FOV = Rig->FieldOfView;
	return true;
}
