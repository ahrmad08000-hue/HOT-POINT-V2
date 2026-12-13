// Le sac à main d'un civil : voir HotPointSacAMain.h

#include "Sac/HotPointSacAMain.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HotPoint.h"
#include "Net/UnrealNetwork.h"
#include "Player/HotPointPersonnage.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacModeles.h"
#include "Sac/HotPointSacs.h"
#include "Sac/HotPointSacTables.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "HotPointSac"

namespace
{
	const FName MainEtiquetteCivil(TEXT("HotPoint.Civil"));
	const FName MainLigneSacAMain(TEXT("SAC_A_MAIN"));
	/** Le sac jeté disparaît ce temps après son nuage */
	constexpr float MainDelaiDisparitionS = 2.f;
}

AHotPointSacAMain::AHotPointSacAMain()
{
	bReplicates = true;
	SetReplicatingMovement(true);
	PrimaryActorTick.bCanEverTick = false;
	SetNetUpdateFrequency(5.f);
	SetMinNetUpdateFrequency(1.f);

	Boite = CreateDefaultSubobject<UBoxComponent>(TEXT("Boite"));
	RootComponent = Boite;
	// relevé du 11/11 : SM_Handbag02 mesure 28 × 14 × 26 cm, origine en bas au centre
	Boite->SetBoxExtent(FVector(14.2f, 6.8f, 12.9f));
	Boite->SetCollisionObjectType(ECC_PhysicsBody);
	Boite->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Boite->SetCollisionResponseToAllChannels(ECR_Ignore);
	Boite->SetGenerateOverlapEvents(false);
	Boite->SetCanEverAffectNavigation(false);
	Boite->CanCharacterStepUpOn = ECB_No;

	Porte = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Porte"));
	Porte->SetupAttachment(Boite);
	Porte->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Porte->SetGenerateOverlapEvents(false);
	Porte->SetCanEverAffectNavigation(false);
	Porte->SetRelativeLocation(FVector(0.f, 0.f, -12.9f));

	AuSol = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AuSol"));
	AuSol->SetupAttachment(Boite);
	AuSol->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AuSol->SetGenerateOverlapEvents(false);
	AuSol->SetCanEverAffectNavigation(false);
	AuSol->SetRelativeLocation(FVector(0.f, 0.f, -12.9f));
	AuSol->SetVisibility(false);
}

AHotPointSacAMain* AHotPointSacAMain::Equiper(AActor* Civil, USkeletalMeshComponent* Corps)
{
	UWorld* Monde = Civil ? Civil->GetWorld() : nullptr;
	if (!Monde || Monde->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	FActorSpawnParameters Parametres;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parametres.ObjectFlags |= RF_Transient;
	Parametres.Owner = Civil;
	AHotPointSacAMain* Sac = Monde->SpawnActor<AHotPointSacAMain>(AHotPointSacAMain::StaticClass(), Civil->GetActorTransform(), Parametres);
	if (!Sac)
	{
		return nullptr;
	}
	Sac->Porteur = Civil;
	Civil->OnDestroyed.AddDynamic(Sac, &AHotPointSacAMain::SurPorteurDetruit);
	// le contenu, tiré une fois (A3 : 20 à 80 $ ; un téléphone 1 fois sur 4)
	FHotPointLigneSacObjet Ligne;
	if (HotPointSacTables::Objet(MainLigneSacAMain, Ligne))
	{
		Sac->Argent = FMath::RandRange(Ligne.valeur_min, FMath::Max(Ligne.valeur_min, Ligne.valeur_max));
		Sac->bTelephone = !Ligne.donne.IsNone() && FMath::FRand() * 100.f < Ligne.donne_pct;
	}
	if (Corps)
	{
		const FHotPointLigneSac& R = HotPointSacTables::Reglages();
		const FTransform DansCorps(FRotator(0.f, R.sac_main_lacet, 0.f), FVector(R.sac_main_x, R.sac_main_y, R.sac_main_z));
		HotPointSacModeles::Accrocher(Sac->GetRootComponent(), Corps, R.sac_main_os, DansCorps);
	}
	else
	{
		Sac->AttachToActor(Civil, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}
	Sac->AppliquerEtat();
	return Sac;
}

void AHotPointSacAMain::BeginPlay()
{
	Super::BeginPlay();
	AppliquerEtat();
}

bool AHotPointSacAMain::EstDeDos(const AActor* Voleur) const
{
	const AActor* Civil = Porteur;
	if (!Civil || !Voleur)
	{
		return false;
	}
	const FVector VersVoleur = (Voleur->GetActorLocation() - Civil->GetActorLocation()).GetSafeNormal2D();
	const FVector Avant = Civil->GetActorForwardVector().GetSafeNormal2D();
	return FVector::DotProduct(Avant, VersVoleur) < HotPointSacTables::Reglages().sac_main_dos_cos;
}

FHotPointInfoInteraction AHotPointSacAMain::DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const
{
	FHotPointInfoInteraction Info;
	if (!Acteur)
	{
		return Info;
	}
	const AHotPointEtatJoueur* EtatJoueur = AHotPointEtatJoueur::De(Acteur);
	if (EtatJoueur && EtatJoueur->GetEquipe() == EHotPointEquipe::Police)
	{
		return Info; // les civils sont des victimes : la police ne leur prend rien (GD §6, 11/11)
	}
	switch (Etat)
	{
	case EHotPointEtatSacAMain::Porte:
		Info.bDisponible = Porteur != nullptr;
		if (EstDeDos(Acteur))
		{
			Info.Message = LOCTEXT("VolerSacAMain", "E — Voler dans le sac à main (en douce)");
			Info.DureeMaintienS = HotPointSacTables::Reglages().sac_main_douce_s;
		}
		else
		{
			Info.Message = LOCTEXT("ArracherSacAMain", "E — Arracher le sac à main");
		}
		break;
	case EHotPointEtatSacAMain::Jete:
		// ce qui n'avait pas tenu dans le sac du voleur reste dedans : on peut le reprendre (le serveur sait s'il reste quelque chose)
		Info.bDisponible = true;
		Info.Message = LOCTEXT("FouillerSacAMain", "E — Fouiller le sac à main");
		Info.DureeMaintienS = HotPointSacTables::Reglages().sac_main_fouille_s;
		break;
	default:
		break;
	}
	return Info;
}

bool AHotPointSacAMain::UnTemoinVoit(const AActor* Voleur) const
{
	UWorld* Monde = GetWorld();
	if (!Monde || !Voleur)
	{
		return false;
	}
	const float PorteeCm = HotPointSacTables::Reglages().sac_main_temoin_m * 100.f;
	const FVector Cible = Voleur->GetActorLocation();
	for (TActorIterator<AActor> It(Monde); It; ++It)
	{
		const AActor* Civil = *It;
		if (!Civil || Civil == Porteur || Civil == Voleur || !Civil->ActorHasTag(MainEtiquetteCivil))
		{
			continue;
		}
		FVector Yeux;
		FRotator Regard;
		Civil->GetActorEyesViewPoint(Yeux, Regard);
		const FVector VersVoleur = Cible - Yeux;
		if (VersVoleur.SizeSquared() > FMath::Square(PorteeCm) || FVector::DotProduct(Regard.Vector(), VersVoleur.GetSafeNormal()) < HotPointSacTables::Reglages().sac_main_temoin_cos)
		{
			continue;
		}
		FCollisionQueryParams Vue(SCENE_QUERY_STAT(TemoinSacAMain), false, Civil);
		Vue.AddIgnoredActor(Voleur);
		Vue.AddIgnoredActor(this);
		if (Porteur)
		{
			Vue.AddIgnoredActor(Porteur);
		}
		FHitResult Obstacle;
		if (!Monde->LineTraceSingleByChannel(Obstacle, Yeux, Cible, ECC_Visibility, Vue))
		{
			return true;
		}
	}
	return false;
}

void AHotPointSacAMain::Interagir(AHotPointPersonnage* Acteur)
{
	if (!HasAuthority() || !Acteur)
	{
		return;
	}
	UHotPointSac* SacVoleur = UHotPointSac::De(Acteur);
	const AHotPointEtatJoueur* EtatJoueur = AHotPointEtatJoueur::De(Acteur);
	if (!SacVoleur || (EtatJoueur && EtatJoueur->GetEquipe() == EHotPointEquipe::Police))
	{
		return;
	}
	if (Etat == EHotPointEtatSacAMain::Jete)
	{
		// reprendre ce qui était resté dans le sac jeté
		if (bTelephone && SacVoleur->RecevoirObjet(TEXT("TELEPHONE")) == 0)
		{
			bTelephone = false;
		}
		if (Argent > 0 && SacVoleur->AjouterArgent(Argent, true))
		{
			Argent = 0;
		}
		return;
	}
	if (Etat != EHotPointEtatSacAMain::Porte || !Porteur)
	{
		return;
	}

	const bool bDouce = EstDeDos(Acteur);
	const bool bRemarque = !bDouce || UnTemoinVoit(Acteur);
	int32 Valeur = Argent;
	// argent « chaud » : volé avec une alerte (AS1) ; ici, quand le vol est remarqué (arraché, ou vu par un témoin)
	if (Argent > 0 && SacVoleur->AjouterArgent(Argent, bRemarque))
	{
		Argent = 0;
	}
	if (bTelephone)
	{
		FHotPointLigneSacObjet Telephone;
		if (HotPointSacTables::Objet(TEXT("TELEPHONE"), Telephone))
		{
			const int32 ValeurTelephone = FMath::RandRange(Telephone.valeur_min, FMath::Max(Telephone.valeur_min, Telephone.valeur_max));
			if (SacVoleur->RecevoirObjet(TEXT("TELEPHONE"), 1, ValeurTelephone) == 0)
			{
				bTelephone = false;
				Valeur += ValeurTelephone;
			}
		}
	}

	// le crime : la piste fait la chaleur et le statut (ChaleurActes.csv) ; la session des civils fait crier, fuir, appeler (Victime)
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		FHotPointCrime Crime;
		Crime.Type = EHotPointTypeCrime::ButinPorte;
		Crime.Auteur = Acteur;
		Crime.Victime = Porteur;
		Crime.Lieu = Porteur->GetActorLocation();
		Crime.ValeurButin = static_cast<float>(Valeur);
		Crime.Acte = !bDouce ? FName(TEXT("VOL_CIVIL_ARRACHE")) : (bRemarque ? FName(TEXT("VOL_CIVIL_REMARQUE")) : FName(TEXT("VOL_CIVIL_DISCRET")));
		Canal->DiffuserCrime(Crime);
	}
	if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
	{
		Sacs->Mesurer(bDouce ? (bRemarque ? TEXT("VOL_DOUCE_VU") : TEXT("VOL_DOUCE")) : TEXT("VOL_ARRACHE"), Acteur, Valeur, 0.f, GetActorLocation());
	}

	if (bDouce)
	{
		Etat = EHotPointEtatSacAMain::Vide;
		ForceNetUpdate();
		OnRep_Etat();
	}
	else
	{
		Jeter(Acteur);
	}
}

void AHotPointSacAMain::Jeter(const AActor* Voleur)
{
	// petit nuage là où il a été arraché (chez chaque machine : par l'état répliqué), puis le sac vidé tombe aux pieds du voleur
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	FVector Ou = Voleur->GetActorLocation() + Voleur->GetActorRightVector() * 35.f;
	if (UWorld* Monde = GetWorld())
	{
		FCollisionObjectQueryParams Objets;
		Objets.AddObjectTypesToQuery(ECC_WorldStatic);
		Objets.AddObjectTypesToQuery(ECC_WorldDynamic);
		FCollisionQueryParams Requete(SCENE_QUERY_STAT(SacAMainJete), false, this);
		FHitResult Sol;
		if (Monde->LineTraceSingleByObjectType(Sol, Ou + FVector(0.f, 0.f, 50.f), Ou - FVector(0.f, 0.f, 400.f), Objets, Requete))
		{
			Ou = Sol.ImpactPoint;
		}
	}
	SetActorLocationAndRotation(Ou + FVector(0.f, 0.f, Boite->GetScaledBoxExtent().Z), FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f));
	Porteur = nullptr;
	Etat = EHotPointEtatSacAMain::Jete;
	ForceNetUpdate();
	OnRep_Etat();
	GetWorldTimerManager().SetTimer(Minuteur, this, &AHotPointSacAMain::Disparaitre, FMath::Max(1.f, HotPointSacTables::Reglages().sac_main_jete_s), false);
}

void AHotPointSacAMain::SurPorteurDetruit(AActor* Detruit)
{
	if (HasAuthority() && Detruit == Porteur)
	{
		Destroy();
	}
}

void AHotPointSacAMain::Disparaitre()
{
	Etat = EHotPointEtatSacAMain::Disparu;
	ForceNetUpdate();
	OnRep_Etat();
	SetLifeSpan(MainDelaiDisparitionS);
}

void AHotPointSacAMain::OnRep_Etat()
{
	const int32 Avant = EtatApplique;
	AppliquerEtat();
	if (Avant == static_cast<int32>(Etat))
	{
		return;
	}
	const FVector Ou = GetActorLocation();
	switch (Etat)
	{
	case EHotPointEtatSacAMain::Vide:
		HotPointSacModeles::JouerSon(this, EHotPointSonSac::SacAMainOuvert, Ou, 0.5f); // en douce : à peine audible
		break;
	case EHotPointEtatSacAMain::Jete:
		HotPointSacModeles::FaireEffet(this, EHotPointEffetSac::PetitNuage, Ou, 0.6f);
		HotPointSacModeles::JouerSon(this, EHotPointSonSac::SacAMainOuvert, Ou);
		HotPointSacModeles::JouerSon(this, EHotPointSonSac::ChuteSacAMain, Ou);
		break;
	case EHotPointEtatSacAMain::Disparu:
		HotPointSacModeles::JouerSon(this, EHotPointSonSac::SacAMainFerme, Ou, 0.6f);
		HotPointSacModeles::FaireEffet(this, EHotPointEffetSac::PetitNuage, Ou);
		break;
	default:
		break;
	}
}

void AHotPointSacAMain::AppliquerEtat()
{
	if (EtatApplique == static_cast<int32>(Etat) && (Porte->GetSkinnedAsset() || GetNetMode() == NM_DedicatedServer))
	{
		return;
	}
	EtatApplique = static_cast<int32>(Etat);
	const bool bPorte = Etat == EHotPointEtatSacAMain::Porte || Etat == EHotPointEtatSacAMain::Vide;
	if (bPorte && !Porte->GetSkinnedAsset())
	{
		if (USkeletalMesh* Modele = HotPointSacModeles::Squelettique(EHotPointModeleSac::SacAMain02))
		{
			Porte->SetSkeletalMesh(Modele);
		}
	}
	if (Etat == EHotPointEtatSacAMain::Jete && !AuSol->GetStaticMesh())
	{
		if (UStaticMesh* Ouvert = HotPointSacModeles::Statique(EHotPointModeleSac::SacAMain02, true))
		{
			AuSol->SetStaticMesh(Ouvert);
		}
	}
	Porte->SetVisibility(bPorte);
	AuSol->SetVisibility(Etat == EHotPointEtatSacAMain::Jete);
	// jeté : on peut le viser avec E (ce qui y reste) ; disparu : plus rien
	Boite->SetCollisionEnabled(Etat == EHotPointEtatSacAMain::Disparu ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
}

void AHotPointSacAMain::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointSacAMain, Porteur);
	DOREPLIFETIME(AHotPointSacAMain, Etat);
}

#undef LOCTEXT_NAMESPACE
