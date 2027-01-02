// Le commissariat qui fonctionne : voir HotPointCommissariat.h

#include "Police/HotPointCommissariat.h"
#include "Police/HotPointPoste.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerState.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Data/HotPointLignesJeu.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointProcedure.h"
#include "Salon/HotPointSalon.h"
#include "Police/HotPointForces.h"
#include "Prison/HotPointCellule.h"
#include "Prison/HotPointArrestation.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointSante.h"
#include "HotPoint.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"
#include "Stats/Stats.h"

namespace
{
	/** 0 : jamais posé au départ ; 1 : oui, sauf pendant les essais automatiques des autres tâches (leurs mondes ne l'attendent pas : 10
	 *  voitures de plus sur la ville neuve) ; 2 : toujours. Les essais de S10 le posent eux-mêmes (ServeurPoser). */
	TAutoConsoleVariable<int32> CVarComPoseAuDepart(
		TEXT("HotPoint.Commissariat"),
		1,
		TEXT("Commissariat posé au départ de la ville neuve : 0 jamais, 1 oui sauf pendant les essais automatiques, 2 toujours"));

	const FName ComCalibreLeger(TEXT("LEGER"));
	const FName ComCalibreLourd(TEXT("LOURD"));

	UStaticMesh* ComChargerMaillage(const FString& Chemin)
	{
		return Chemin.IsEmpty() ? nullptr : LoadObject<UStaticMesh>(nullptr, *Chemin);
	}

	/** Découpe une ligne CSV (guillemets permis autour d'une cellule qui contient des virgules) */
	TArray<FString> ComCellules(const FString& Ligne)
	{
		TArray<FString> Cellules;
		FString Courante;
		bool bGuillemets = false;
		for (int32 I = 0; I < Ligne.Len(); ++I)
		{
			const TCHAR C = Ligne[I];
			if (C == TEXT('"'))
			{
				bGuillemets = !bGuillemets;
			}
			else if (C == TEXT(',') && !bGuillemets)
			{
				Cellules.Add(Courante.TrimStartAndEnd());
				Courante.Reset();
			}
			else
			{
				Courante.AppendChar(C);
			}
		}
		Cellules.Add(Courante.TrimStartAndEnd());
		return Cellules;
	}
}

TMap<FName, FTransform> UHotPointCommissariat::ReperesVilleNeuve()
{
	// Name, type, x_m, y_m, z_m, lacet_deg, notes
	TMap<FName, FTransform> Reperes;
	TArray<FString> Lignes;
	if (!FFileHelper::LoadFileToStringArray(Lignes, *FPaths::Combine(FPaths::ProjectDir(), TEXT("Data/VilleNeuve/Reperes_VilleNeuve.csv"))) || Lignes.Num() < 2)
	{
		return Reperes;
	}
	const TArray<FString> Entete = ComCellules(Lignes[0]);
	const int32 INom = Entete.IndexOfByKey(TEXT("Name"));
	const int32 IX = Entete.IndexOfByKey(TEXT("x_m"));
	const int32 IY = Entete.IndexOfByKey(TEXT("y_m"));
	const int32 IZ = Entete.IndexOfByKey(TEXT("z_m"));
	const int32 ILacet = Entete.IndexOfByKey(TEXT("lacet_deg"));
	if (INom == INDEX_NONE || IX == INDEX_NONE || IY == INDEX_NONE || IZ == INDEX_NONE || ILacet == INDEX_NONE)
	{
		return Reperes;
	}
	const int32 Max = FMath::Max(FMath::Max(INom, IX), FMath::Max(FMath::Max(IY, IZ), ILacet));
	for (int32 I = 1; I < Lignes.Num(); ++I)
	{
		const TArray<FString> C = ComCellules(Lignes[I]);
		if (C.Num() <= Max || C[INom].IsEmpty())
		{
			continue;
		}
		// le repère de la ville neuve : en mètres, x et y comme Unreal (HotPointLieuxGeometrie, RepereLieuGeometrie)
		Reperes.Add(FName(*C[INom]), FTransform(FRotator(0.f, FCString::Atof(*C[ILacet]), 0.f),
			FVector(FCString::Atod(*C[IX]), FCString::Atod(*C[IY]), FCString::Atod(*C[IZ])) * 100.0));
	}
	return Reperes;
}

// ============================================================================================================
// L'armoire de service (E4)
// ============================================================================================================

AHotPointArmoirePolice::AHotPointArmoirePolice()
{
	bReplicates = true;
	SetReplicateMovement(false);
	Corps = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Corps"));
	RootComponent = Corps;
	Corps->SetCollisionProfileName(TEXT("BlockAll"));
}

void AHotPointArmoirePolice::DefinirMaillage(const FString& Chemin)
{
	CheminMaillage = Chemin;
	OnRep_Maillage();
}

void AHotPointArmoirePolice::OnRep_Maillage()
{
	if (UStaticMesh* Maillage = ComChargerMaillage(CheminMaillage))
	{
		Corps->SetStaticMesh(Maillage);
	}
}

void AHotPointArmoirePolice::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointArmoirePolice, CheminMaillage);
}

FHotPointInfoInteraction AHotPointArmoirePolice::DonnerInfoInteraction(const APawn* Pion) const
{
	const AHotPointPersonnage* Acteur = Cast<AHotPointPersonnage>(Pion);
	FHotPointInfoInteraction Reponse;
	if (Pion && !Acteur && UHotPointMunitionsJoueur::De(Pion))
	{
		// le joueur actuel : le serveur sait seul ce qui lui manque, il le dit après E
		if (HotPointActeur::EnVoiture(Pion) || HotPointActeur::Neutralise(Pion)) { return Reponse; }
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Pion);
		const bool bPolice = Etat && Etat->GetEquipe() == EHotPointEquipe::Police;
		const UHotPointCarriere* Carriere = UHotPointCarriere::De(Pion->GetPlayerState());
		Reponse.bDisponible = true;
		Reponse.DureeMaintienS = bPolice ? 0.f : 2.f;
		Reponse.Message = FText::FromString(!bPolice ? FString(TEXT("E (maintenir) — Forcer l'armoire"))
			: FString::Printf(TEXT("E — Se réarmer (%s)"), *HotPointCarriereTables::NomGrade(Carriere ? Carriere->GetGrade() : 1)));
		return Reponse;
	}
	const UHotPointArmes* Armes = Acteur ? Acteur->GetArmes() : nullptr;
	if (!Armes || Acteur->EstEnVoiture())
	{
		return Reponse;
	}
	Reponse.bDisponible = true;
	FHotPointLigneMunitions Munitions;
	const int32 Plafond = HotPointTablesJeu::TrouverMunitions(ComCalibreLeger, Munitions) ? Munitions.plafond : 90;
	if (Armes->GetReserve() >= Plafond)
	{
		Reponse.Message = FText::FromString(TEXT("Munitions au plein"));
		return Reponse;
	}
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
	const bool bPolice = Etat && Etat->GetEquipe() == EHotPointEquipe::Police;
	// un voleur s'y sert aussi (choix 5.9 A du créateur, 06/11), mais il force l'armoire : 2 s, et c'est un cambriolage
	Reponse.Message = FText::FromString(bPolice ? TEXT("E — Se réarmer") : TEXT("E (maintenir) — Forcer l'armoire"));
	Reponse.DureeMaintienS = bPolice ? 0.f : 2.f;
	return Reponse;
}

void AHotPointArmoirePolice::Interagir(APawn* Pion)
{
	AHotPointPersonnage* Acteur = Cast<AHotPointPersonnage>(Pion);
	if (HasAuthority() && Pion && !Acteur) { ServeurServir(Pion); return; }
	UHotPointArmes* Armes = Acteur ? Acteur->GetArmes() : nullptr;
	if (!HasAuthority() || !Armes || Acteur->EstEnVoiture())
	{
		return;
	}
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
	const bool bPolice = Etat && Etat->GetEquipe() == EHotPointEquipe::Police;
	// remettre au plafond (le composant des armes borne lui-même au plafond de Munitions.csv)
	const int32 Pris = Armes->ServeurAjouterMunitions(ComCalibreLeger, 10000) + Armes->ServeurAjouterMunitions(ComCalibreLourd, 10000);
	if (Pris <= 0)
	{
		return; // déjà au plein : rien ne se passe
	}
	++NbReArmements;
	HotPointSons::JouerPourTous(this, TEXT("RATELIER"), TEXT("OUVERTURE"), Acteur);
	if (!bPolice)
	{
		Alarme(Acteur);
	}
	UE_LOG(LogHotPoint, Display, TEXT("Commissariat : %s se réarme à l'armoire (+%d munitions)%s"), *Acteur->GetName(), Pris, bPolice ? TEXT("") : TEXT(" : cambriolage"));
}

void AHotPointArmoirePolice::Alarme(APawn* Voleur)
{
	// entrer sans droit dans l'armoire de la police : l'alarme du commissariat (GAME_DESIGN §8 : une alarme rend recherché)
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		FHotPointCrime Crime;
		Crime.Type = EHotPointTypeCrime::Alarme;
		Crime.Auteur = Voleur;
		Crime.Lieu = GetActorLocation();
		Crime.Acte = TEXT("CAMBRIOLAGE");
		Canal->DiffuserCrime(Crime);
	}
}

int32 AHotPointArmoirePolice::ServeurServir(APawn* Pion)
{
	UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Pion);
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Pion);
	if (!HasAuthority() || !Mu || !Etat || HotPointActeur::EnVoiture(Pion) || HotPointActeur::Neutralise(Pion)) { return 0; }
	const bool bPolice = Etat->GetEquipe() == EHotPointEquipe::Police;
	// les munitions de ses armes, jusqu'au plafond (Munitions.csv)
	TSet<FName> Calibres;
	for (const TPair<FName, int32>& C : Mu->GetRegistre().Chargeurs)
	{
		int32 Capacite = 0;
		float DureeS = 0.f;
		FName Calibre;
		if (FHotPointRegistreMunitions::LireArme(C.Key, Capacite, DureeS, Calibre)) { Calibres.Add(Calibre); }
	}
	int32 Balles = 0;
	for (const FName Calibre : Calibres) { Balles += Mu->ServeurDonner(Calibre, 10000); }
	int32 Objets = 0;
	double Attente = 0.0;
	const UHotPointCarriere* Carriere = UHotPointCarriere::De(Pion->GetPlayerState());
	UHotPointSalon* Salon = UHotPointSalon::De(Pion->GetPlayerState());
	if (bPolice && Carriere && Salon && Carriere->GradeOuvre(TEXT("ARMOIRE_SOINS")))
	{
		// un délai : sinon un policier viderait l'armoire pour toute son équipe, un sac à la fois
		const double T = GetWorld()->GetTimeSeconds();
		const double* Avant = DerniereReprise.Find(Pion->GetPlayerState());
		Attente = Avant ? *Avant + HotPointCarriereTables::Reglage(TEXT("armoire_reprise_s"), 120.f) - T : 0.0;
		if (Attente <= 0.0)
		{
			Objets = Salon->ServeurReprendreArmoire(Pion, true, Carriere->GradeOuvre(TEXT("ARMOIRE_GILET")), Carriere->GradeOuvre(TEXT("ARMOIRE_OUTILS")));
			if (Objets > 0) { DerniereReprise.Add(Pion->GetPlayerState(), T); }
		}
	}
	if (UHotPointProcedure* Pr = UHotPointProcedure::De(Pion); Pr && bPolice)
	{
		FString Texte = Balles + Objets == 0 ? FString(TEXT("Armoire : rien à reprendre")) : TEXT("Armoire :") + (Balles > 0 ? FString::Printf(TEXT(" +%d balles"), Balles) : FString()) + (Objets > 0 ? FString::Printf(TEXT(" +%d équipement%s"), Objets, Objets > 1 ? TEXT("s") : TEXT("")) : FString());
		if (Attente > 0.0) { Texte += FString::Printf(TEXT(" (équipement dans %d s)"), FMath::CeilToInt32(Attente)); }
		Pr->ServeurDire(Texte, 3.f);
	}
	if (Balles + Objets == 0) { return 0; }
	++NbReArmements;
	HotPointSons::JouerPourTous(this, TEXT("RATELIER"), TEXT("OUVERTURE"), Pion);
	if (!bPolice) { Alarme(Pion); }
	UE_LOG(LogHotPoint, Display, TEXT("Commissariat : %s à l'armoire : +%d balles, +%d équipement(s)%s"), *Pion->GetName(), Balles, Objets, bPolice ? TEXT("") : TEXT(" : cambriolage"));
	return Balles + Objets;
}

// ============================================================================================================
// Le décor
// ============================================================================================================

AHotPointDecorCommissariat::AHotPointDecorCommissariat()
{
	bReplicates = true;
	SetReplicateMovement(false);
	Corps = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Corps"));
	RootComponent = Corps;
	Corps->SetCollisionProfileName(TEXT("BlockAll"));
}

void AHotPointDecorCommissariat::DefinirMaillage(const FString& Chemin)
{
	CheminMaillage = Chemin;
	OnRep_Maillage();
}

void AHotPointDecorCommissariat::OnRep_Maillage()
{
	if (UStaticMesh* Maillage = ComChargerMaillage(CheminMaillage))
	{
		Corps->SetStaticMesh(Maillage);
	}
}

void AHotPointDecorCommissariat::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointDecorCommissariat, CheminMaillage);
}

// ============================================================================================================
// La protection à la réapparition (E3)
// ============================================================================================================

UHotPointProtectionPolice::UHotPointProtectionPolice()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickInterval = 0.1f;
}

UHotPointProtectionPolice* UHotPointProtectionPolice::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointProtectionPolice>() : nullptr;
}

const TCHAR* UHotPointProtectionPolice::CheminReflet()
{
	return TEXT("/Game/Police/Materiaux/M_ProtectionPolice.M_ProtectionPolice");
}

void UHotPointProtectionPolice::ServeurProteger(float DureeS)
{
	AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(GetOwner());
	if (!Perso || !Perso->HasAuthority() || DureeS <= 0.f)
	{
		return;
	}
	if (UHotPointSante* Sante = Perso->GetComposantSante())
	{
		Sante->ServeurDefinirIntouchable(true);
	}
	const UHotPointArmes* Armes = Perso->GetArmes();
	TirsAuDepart = Armes ? Armes->GetNbTirs() : 0;
	CoupsAuDepart = Armes ? Armes->GetNbCoups() : 0;
	FinS = GetWorld()->GetTimeSeconds() + DureeS;
	bProtege = true;
	SetComponentTickEnabled(true);
	AppliquerReflet();
	Perso->ForceNetUpdate();
}

void UHotPointProtectionPolice::ServeurArreter(const TCHAR* Raison)
{
	AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(GetOwner());
	if (!Perso || !Perso->HasAuthority() || !bProtege)
	{
		return;
	}
	bProtege = false;
	// l'intouchable est partagé (santé de S5) : on ne le rend pas à un joueur que l'arrestation ou les militaires tiennent entre-temps
	const UHotPointArrestation* Arrestation = Perso->FindComponentByClass<UHotPointArrestation>();
	const UHotPointForces* Forces = UHotPointForces::Get(Perso);
	const bool bTenuAilleurs = (Arrestation && Arrestation->EstImmobilise()) || (Forces && Forces->EstArreteParMilitaires(Perso));
	if (UHotPointSante* Sante = Perso->GetComposantSante(); Sante && !bTenuAilleurs)
	{
		Sante->ServeurDefinirIntouchable(false);
	}
	SetComponentTickEnabled(false);
	AppliquerReflet();
	Perso->ForceNetUpdate();
	UE_LOG(LogHotPoint, Display, TEXT("Commissariat : protection de %s terminée (%s)"), *Perso->GetName(), Raison);
}

void UHotPointProtectionPolice::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(GetOwner());
	if (!Perso || !bProtege)
	{
		SetComponentTickEnabled(false);
		return;
	}
	// chaque machine qui dessine : le reflet sur les pièces arrivées après (habillage du joueur, pièces refaites)
	if (!RefletAJour())
	{
		AppliquerReflet();
	}
	if (!Perso->HasAuthority())
	{
		return;
	}
	// perdue dès qu'il attaque (SF-CnR, Society : la protection ne sert pas à attaquer sans risque)
	const UHotPointArmes* Armes = Perso->GetArmes();
	if (Armes && (Armes->GetNbTirs() > TirsAuDepart || Armes->GetNbCoups() > CoupsAuDepart))
	{
		ServeurArreter(TEXT("il a tiré ou frappé"));
	}
	else if (GetWorld()->GetTimeSeconds() >= FinS)
	{
		ServeurArreter(TEXT("délai écoulé"));
	}
}

void UHotPointProtectionPolice::OnRep_Protege()
{
	AppliquerReflet();
	// chez un client : la surveillance du reflet tant qu'il est protégé
	SetComponentTickEnabled(bProtege);
}

bool UHotPointProtectionPolice::RefletAJour() const
{
	const AActor* Proprietaire = GetOwner();
	if (!Proprietaire || Proprietaire->GetNetMode() == NM_DedicatedServer)
	{
		return true;
	}
	TArray<USkeletalMeshComponent*> Maillages;
	Proprietaire->GetComponents<USkeletalMeshComponent>(Maillages);
	for (const USkeletalMeshComponent* Maillage : Maillages)
	{
		if ((Maillage->GetOverlayMaterial() != nullptr) != bProtege)
		{
			return false;
		}
	}
	return true;
}

void UHotPointProtectionPolice::AppliquerReflet()
{
	AActor* Proprietaire = GetOwner();
	if (!Proprietaire || Proprietaire->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	UMaterialInterface* Reflet = bProtege ? LoadObject<UMaterialInterface>(nullptr, CheminReflet(), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
	TArray<USkeletalMeshComponent*> Maillages;
	Proprietaire->GetComponents<USkeletalMeshComponent>(Maillages);
	for (USkeletalMeshComponent* Maillage : Maillages)
	{
		Maillage->SetOverlayMaterial(Reflet);
	}
}

void UHotPointProtectionPolice::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointProtectionPolice, bProtege);
}

// ============================================================================================================
// Le sous-système
// ============================================================================================================

UHotPointCommissariat* UHotPointCommissariat::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointCommissariat>() : nullptr;
}

bool UHotPointCommissariat::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

TStatId UHotPointCommissariat::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointCommissariat, STATGROUP_Tickables);
}

bool UHotPointCommissariat::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

void UHotPointCommissariat::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	const int32 Pose = CVarComPoseAuDepart.GetValueOnGameThread();
	if (Pose != 0 && !GIsAutomationTesting && Monde.GetNetMode() != NM_DedicatedServer &&
		Monde.GetMapName().EndsWith(TEXT("L_VilleNeuve")))
	{
		const TMap<FName, FTransform> Reperes = ReperesVilleNeuve();
		if (const FTransform* MurCour = Reperes.Find(TEXT("COMMISSARIAT_1_COUR_MUR_BATIMENT")))
		{
			HotPointPoste::Habiller(Monde, *MurCour);
		}
	}
	if (Monde.GetNetMode() != NM_Client && (Pose >= 2 || (Pose == 1 && !GIsAutomationTesting)))
	{
		ServeurPoserDepuisCarte();
	}
}

bool UHotPointCommissariat::ServeurPoserDepuisCarte()
{
	UWorld* Monde = GetWorld();
	if (!Monde || !EstServeur() || bPose || !Monde->GetMapName().EndsWith(TEXT("L_VilleNeuve")))
	{
		return false;
	}
	FHotPointLigneCommissariat L;
	if (!HotPointForcesDonnees::TrouverCommissariat(L))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Commissariat : ligne COMMISSARIAT introuvable (Data/PoliceCommissariat.csv) : rien n'est posé"));
		return false;
	}
	const TMap<FName, FTransform> Reperes = ReperesVilleNeuve();
	const FTransform* MurCour = Reperes.Find(L.repere_mur);
	if (!MurCour)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Commissariat : repère %s introuvable (Data/VilleNeuve/Reperes_VilleNeuve.csv) : la police réapparaît au point de départ"), *L.repere_mur.ToString());
		return false;
	}
	TArray<FTransform> PlacesCour;
	for (int32 I = 1; I <= 32; ++I)
	{
		if (const FTransform* Place = Reperes.Find(FName(*FString::Printf(TEXT("%s%d"), *L.prefixe_places, I))))
		{
			PlacesCour.Add(*Place);
		}
	}
	if (!ServeurPoser(*MurCour, PlacesCour)) { return false; }
	if (const auto* Point = Reperes.Find(TEXT("CONCESSION_GUICHET")))
	{
		Concession = Monde->SpawnActor<AHotPointBorneConcession>(AHotPointBorneConcession::StaticClass(), *Point);
	}
	return true;
}

bool UHotPointCommissariat::ServeurPoser(const FTransform& MurCour, const TArray<FTransform>& PlacesCour, bool bAvecVoitures)
{
	UWorld* Monde = GetWorld();
	if (!Monde || !EstServeur() || bPose)
	{
		return false;
	}
	if (!HotPointForcesDonnees::TrouverCommissariat(Ligne))
	{
		Ligne = FHotPointLigneCommissariat();
	}
	Mur = MurCour;
	PointsReapparition.Reset();

	// les points et le décor, dans le repère du mur de la cour (x vers la cour, y à droite vu de la cour)
	for (const FHotPointLignePointCommissariat& Point : HotPointForcesDonnees::TousLesPoints())
	{
		const FTransform Local(FRotator(0.f, Point.lacet_deg, 0.f), FVector(Point.dx_m, Point.dy_m, Point.dz_m) * 100.0);
		const FTransform Monde_ = Local * Mur;
		if (Point.role == TEXT("REAPPARITION"))
		{
			PointsReapparition.Add(Monde_);
		}
		else if (Point.role == TEXT("CELLULE"))
		{
			// T133 : la cage où vont les voleurs arrêtés
			if (AHotPointCellule* Cellule = Monde->SpawnActor<AHotPointCellule>(AHotPointCellule::StaticClass(), Monde_))
			{
				Decor.Add(Cellule);
			}
		}
		else if (Point.role == TEXT("ARMOIRE"))
		{
			AHotPointArmoirePolice* Nouvelle = Monde->SpawnActorDeferred<AHotPointArmoirePolice>(AHotPointArmoirePolice::StaticClass(), Monde_, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (Nouvelle)
			{
				Nouvelle->DefinirMaillage(Point.maillage.IsEmpty() ? Ligne.armoire_maillage : Point.maillage);
				Nouvelle->FinishSpawning(Monde_);
				Armoire = Nouvelle;
			}
		}
		else if (!Point.maillage.IsEmpty())
		{
			AHotPointDecorCommissariat* Nouveau = Monde->SpawnActorDeferred<AHotPointDecorCommissariat>(AHotPointDecorCommissariat::StaticClass(), Monde_, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (Nouveau)
			{
				Nouveau->DefinirMaillage(Point.maillage);
				Nouveau->FinishSpawning(Monde_);
				Decor.Add(Nouveau);
			}
		}
	}

	// Seuls les bancs de retour automatique demandent explicitement le parc plein.
	bParcPermanent = bAvecVoitures;
	const FTransform Emplacement(FRotator::ZeroRotator, FVector(35.,355.,94.));
	Borne = Monde->SpawnActor<AHotPointBorneParc>(AHotPointBorneParc::StaticClass(), Emplacement * Mur);
	// les voitures de la cour (E6)
	Places = PlacesCour;
	EtatPlaces.Reset();
	const int32 NbVoitures = FMath::Min(Places.Num(), HotPointForcesDonnees::Liste(Ligne.voitures).Num());
	for (int32 I = 0; I < NbVoitures; ++I)
	{
		FPlace& Etat = EtatPlaces.AddDefaulted_GetRef();
		Etat.Index = I;
		if (bAvecVoitures)
		{
			Etat.Voiture = PoserVoiture(I);
		}
	}
	bPose = true;
	UE_LOG(LogHotPoint, Display, TEXT("Commissariat posé : %d points de réapparition, armoire %s, %d décors, %d voitures dans la cour"),
		PointsReapparition.Num(), Armoire.IsValid() ? TEXT("oui") : TEXT("non"), Decor.Num(), GetVoitures().Num());
	return true;
}

AHotPointVoiture* UHotPointCommissariat::PoserVoiture(int32 Index, FName Choix)
{
	UWorld* Monde = GetWorld();
	const TArray<FName> Modeles = HotPointForcesDonnees::Liste(Ligne.voitures);
	if (!Monde || !Places.IsValidIndex(Index) || Modeles.Num() == 0)
	{
		return nullptr;
	}
	// posée garée : un voleur la vole (E maintenu, alarme) ; un policier la prend (GAME_DESIGN §3, T08c E6)
	const FTransform Place = Places[Index];
	const FTransform Ou(Place.GetRotation(), Place.GetLocation() + FVector(0.f, 0.f, 60.f));
	AHotPointVoiture* Voiture = Monde->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Ou, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Voiture)
	{
		return nullptr;
	}
	Voiture->bGaree = true;
	Voiture->TypeVoiture = Ligne.type_voiture.IsNone() ? FName(TEXT("POLICE")) : Ligne.type_voiture;
	const FName Modele = Choix.IsNone() ? Modeles[Index % Modeles.Num()] : Choix;
	Voiture->PreparerModele(Modele);
	Voiture->FinishSpawning(Ou);
	if (!Voiture->EstVoitureValide() || FName(*Voiture->GetNomVoiture()) != Modele || !Voiture->EstPolice())
	{
		Voiture->Destroy();
		return nullptr;
	}
	return Voiture;
}

void UHotPointCommissariat::ServeurRetirer()
{
	if (Borne.IsValid()) { Borne->Destroy(); }
	Borne.Reset();
	if (Concession.IsValid()) { Concession->Destroy(); }
	Concession.Reset();
	for (FPlace& Place : EtatPlaces)
	{
		if (AHotPointVoiture* Voiture = Place.Voiture.Get())
		{
			Voiture->Destroy();
		}
	}
	EtatPlaces.Reset();
	if (AHotPointArmoirePolice* A = Armoire.Get())
	{
		A->Destroy();
	}
	for (const TWeakObjectPtr<AActor>& D : Decor)
	{
		if (AActor* Acteur = D.Get())
		{
			Acteur->Destroy();
		}
	}
	Decor.Reset();
	PointsReapparition.Reset();
	Places.Reset();
	bPose = false;
}

int32 UHotPointCommissariat::NumeroPlace(const AHotPointVoiture* V) const
{
	for (const FPlace& E : EtatPlaces)
	{
		if (V && E.Voiture.Get() == V && Places.IsValidIndex(E.Index)
			&& FVector::DistSquared2D(V->GetActorLocation(), Places[E.Index].GetLocation()) < 130.*130.)
			return E.Index + 1;
	}
	return 0;
}

AHotPointVoiture* UHotPointCommissariat::Delivrer(FName Modele)
{
	FHotPointCarrosserie C;
	if (!EstServeur() || !bPose || bParcPermanent || !HotPointCarrosserie::Trouver(Modele,C)
		|| C.Camp != TEXT("police")) return nullptr;

	// Un numéro par attribution. Vérifier le volume, y compris les piétons entre deux places.
	for (FPlace& E : EtatPlaces)
	{
		if (E.Voiture.IsValid() || !Places.IsValidIndex(E.Index)) continue;
		const FTransform& P = Places[E.Index];
		FCollisionObjectQueryParams Objets(ECC_Pawn);
		Objets.AddObjectTypesToQuery(ECC_Vehicle);
		Objets.AddObjectTypesToQuery(ECC_PhysicsBody);
		if (GetWorld()->OverlapAnyTestByObjectType(P.TransformPosition(FVector(0,0,95)), P.GetRotation(),
			Objets, FCollisionShape::MakeBox(FVector(258,122,87)))) continue;
		bool bLibre = true;
		for (TActorIterator<APawn> It(GetWorld()); It; ++It)
		{
			const FVector Delta = P.InverseTransformPosition(It->GetActorLocation());
			if (FMath::Abs(Delta.Z)<210. && FMath::Abs(Delta.X)<285. && FMath::Abs(Delta.Y)<153.)
			{
				bLibre = false;
				break;
			}
		}
		if (!bLibre) continue;
		E.AbandonS = 0.f;
		E.Voiture = PoserVoiture(E.Index, Modele);
		return E.Voiture.Get();
	}
	return nullptr;
}

AHotPointBorneParc::AHotPointBorneParc()
{
	bReplicates = true;
	SetReplicateMovement(false);
	auto* Bloc = CreateDefaultSubobject<UBoxComponent>(TEXT("Borne"));
	RootComponent = Bloc;
	Bloc->InitBoxExtent(FVector(23,43,94));
	Bloc->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Bloc->SetCanEverAffectNavigation(false);
}

void AHotPointBorneParc::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer) HotPointPoste::HabillerBorne(this);
}

FHotPointInfoInteraction AHotPointBorneParc::DonnerInfoInteraction(const APawn* Pion) const
{
	FHotPointInfoInteraction R;
	if (!Pion || HotPointActeur::EnVoiture(Pion) || HotPointActeur::Neutralise(Pion)) return R;
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Pion);
	if (IsA<AHotPointBorneConcession>() || (Etat && Etat->EstCivil()))
	{
		R.Message = FText::FromString(IsA<AHotPointBorneConcession>() ? TEXT("Concession du Port · approche pour consulter les voitures") : TEXT("Reprise de service · approche de la borne"));
		return R;
	}
	R.bDisponible = Etat && Etat->GetEquipe() == EHotPointEquipe::Police;
	R.DureeMaintienS = .45f;
	R.Message = FText::FromString(R.bDisponible ? TEXT("E (maintenir) — Demander ma voiture de service") : TEXT("Parc réservé à la police"));
	return R;
}

void AHotPointBorneParc::Interagir(APawn* Pion)
{
	if (!HasAuthority() || !DonnerInfoInteraction(Pion).bDisponible) return;
	if (UHotPointSalons* Salons = UHotPointSalons::Get(this)) Salons->DemanderService(Pion);
}

TArray<AHotPointVoiture*> UHotPointCommissariat::GetVoitures() const
{
	TArray<AHotPointVoiture*> Liste;
	for (const FPlace& Place : EtatPlaces)
	{
		if (AHotPointVoiture* Voiture = Place.Voiture.Get())
		{
			Liste.Add(Voiture);
		}
	}
	return Liste;
}

bool UHotPointCommissariat::ChoisirReapparition(FTransform& PointOut) const
{
	const UWorld* Monde = GetWorld();
	if (!bPose || !Monde || PointsReapparition.Num() == 0)
	{
		return false;
	}
	TArray<int32> Libres;
	for (int32 I = 0; I < PointsReapparition.Num(); ++I)
	{
		bool bLibre = true;
		for (TActorIterator<APawn> It(Monde); It && bLibre; ++It)
		{
			bLibre = FVector::Dist2D(It->GetActorLocation(), PointsReapparition[I].GetLocation()) > 70.f;
		}
		if (bLibre)
		{
			Libres.Add(I);
		}
	}
	// tous pris : un point au hasard, le personnage est décalé à côté à l'apparition (étude §4.2)
	const int32 Choisi = Libres.Num() > 0 ? Libres[FMath::RandRange(0, Libres.Num() - 1)] : FMath::RandRange(0, PointsReapparition.Num() - 1);
	FHotPointLigneJoueur Joueur;
	const float DemiHauteur = HotPointTableJoueur::Trouver(Joueur) ? Joueur.demi_hauteur_capsule_cm : 90.f;
	PointOut = PointsReapparition[Choisi];
	PointOut.AddToTranslation(FVector(0.f, 0.f, DemiHauteur + 5.f));
	return true;
}

void UHotPointCommissariat::ServeurProteger(APawn* Policier)
{
	if (!Policier || !EstServeur())
	{
		return;
	}
	UHotPointProtectionPolice* Protection = UHotPointProtectionPolice::De(Policier);
	if (!Protection)
	{
		Protection = NewObject<UHotPointProtectionPolice>(Policier, TEXT("ProtectionPolice"));
		Protection->SetIsReplicated(true);
		Policier->AddInstanceComponent(Protection);
		Protection->RegisterComponent();
	}
	Protection->ServeurProteger(Ligne.protection_s > 0.f ? Ligne.protection_s : 15.f);
}

// ============================================================================================================
// Le retour des voitures (E7)
// ============================================================================================================

void UHotPointCommissariat::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bPose && EstServeur())
	{
		Avancer(DeltaTime);
	}
}

void UHotPointCommissariat::Avancer(float DeltaS)
{
	UWorld* Monde = GetWorld();
	if (!bPose || !Monde || !EstServeur())
	{
		return;
	}
	// une vérification par seconde suffit (règle de 3 min)
	DepuisVerificationS += DeltaS;
	if (DepuisVerificationS < 1.f)
	{
		return;
	}
	const float Pas = DepuisVerificationS;
	DepuisVerificationS = 0.f;
	const float Abandon = AbandonPourTestS >= 0.f ? AbandonPourTestS : Ligne.voiture_abandon_s;
	const float LoinCm = Ligne.voiture_abandon_distance_m * 100.f;

	TArray<FVector> Joueurs;
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		if (const APawn* Pion = It->Get() ? It->Get()->GetPawn() : nullptr)
		{
			Joueurs.Add(Pion->GetActorLocation());
		}
	}

	for (FPlace& Etat : EtatPlaces)
	{
		if (!Places.IsValidIndex(Etat.Index))
		{
			continue;
		}
		const FVector Place = Places[Etat.Index].GetLocation();
		AHotPointVoiture* Voiture = Etat.Voiture.Get();
		if (!Voiture && !bParcPermanent) continue;
		bool bGarder = false;
		if (Voiture)
		{
			const bool bOccupee = Voiture->GetConducteur() != nullptr || Voiture->GetController() != nullptr;
			const bool bASaPlace = FVector::Dist2D(Voiture->GetActorLocation(), Place) < 300.f && !Voiture->EstMoteurCasse();
			bool bJoueurPres = false;
			for (const FVector& Joueur : Joueurs)
			{
				bJoueurPres = bJoueurPres || FVector::Dist(Joueur, Voiture->GetActorLocation()) < LoinCm;
			}
			bGarder = bOccupee || bJoueurPres || bASaPlace;
		}
		Etat.AbandonS = bGarder ? 0.f : Etat.AbandonS + Pas;
		if (Etat.AbandonS < Abandon)
		{
			continue;
		}
		if (!bParcPermanent)
		{
			if (Voiture) Voiture->Destroy();
			Etat.Voiture.Reset();
			Etat.AbandonS = 0.f;
			continue;
		}
		// sa place doit être libre : personne ni aucune voiture DANS son rectangle (5,2 × 2,6 m, repère de la place) ; les voitures
		// des places voisines, à 2,6 m, ne la bloquent pas
		bool bPlaceLibre = true;
		const FTransform& RepereVoulu = Places[Etat.Index];
		for (TActorIterator<APawn> It(Monde); It && bPlaceLibre; ++It)
		{
			if (*It == Voiture)
			{
				continue;
			}
			const FVector Local = RepereVoulu.InverseTransformPosition(It->GetActorLocation());
			bPlaceLibre = FMath::Abs(Local.X) > 260.f || FMath::Abs(Local.Y) > 130.f;
		}
		if (!bPlaceLibre)
		{
			continue;
		}
		if (Voiture)
		{
			Voiture->Destroy();
		}
		Etat.Voiture = PoserVoiture(Etat.Index);
		Etat.AbandonS = 0.f;
		++NbRetours;
		UE_LOG(LogHotPoint, Display, TEXT("Commissariat : la voiture de la place %d revient intacte"), Etat.Index + 1);
	}
}
