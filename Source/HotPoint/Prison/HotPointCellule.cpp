// T133 (02/01/2027) : la cellule du commissariat (voir HotPointCellule.h ; fiche TASKS/T133-arrestation-cellule.md).

#include "Prison/HotPointCellule.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointPrison.h"
#include "Prison/HotPointTableArrestation.h"
#include "Player/HotPointATerrePack.h"
#include "Core/HotPointEtatJoueur.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "UI/HotPointTextes.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Piste/HotPointDossiers.h"
#include "Piste/HotPointPiste.h"
#include "Piste/HotPointPisteTypes.h"
#include "HotPoint.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace
{
	const TCHAR* CelluleMaillageParoi = TEXT("/Game/Police/Cellule/SM_Cellule_Paroi.SM_Cellule_Paroi");
	const TCHAR* CelluleMaillageFacade = TEXT("/Game/Police/Cellule/SM_Cellule_Facade.SM_Cellule_Facade");
	const TCHAR* CelluleMaillagePorte = TEXT("/Game/Police/Cellule/SM_Cellule_Porte.SM_Cellule_Porte");
	/** Les gonds, dans le repère de la cage : la façade est en +y, la porte va des gonds vers +x */
	const FVector CelluleGonds(-50.f, AHotPointCellule::DemiCoteCm, 0.f);
	/** Porte ouverte vers la salle */
	constexpr float CelluleAngleOuvert = 90.f; // plus ouverte, elle touchait le classeur voisin du commissariat
	constexpr float CelluleVitessePorte = 220.f;
	/** Au-delà de cette distance de la porte, E ne fait rien (la grille se force à la porte) */
	constexpr float CellulePorteeCm = 190.f;
	/** La porte forcée reste ouverte ce temps-là [s] */
	constexpr float CelluleResteOuverteS = 20.f;
}

AHotPointCellule::AHotPointCellule()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	SetReplicateMovement(false);
	// une seule sur la carte : toujours connue des clients, sinon un détenu traverserait la grille le temps qu'elle arrive
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(5.f);

	Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	RootComponent = Racine;

	// les quatre faces (les maillages n'ont pas de collision)
	const FTransform Faces[] = {
		FTransform(FVector(0.f, -DemiCoteCm, 0.f)),
		FTransform(FRotator(0.f, 90.f, 0.f), FVector(-DemiCoteCm, 0.f, 0.f)),
		FTransform(FRotator(0.f, 90.f, 0.f), FVector(DemiCoteCm, 0.f, 0.f)),
		FTransform(FVector(0.f, DemiCoteCm, 0.f)) };
	for (int32 I = 0; I < UE_ARRAY_COUNT(Faces); ++I)
	{
		UStaticMeshComponent* M = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Paroi%d"), I));
		M->SetupAttachment(Racine);
		M->SetRelativeTransform(Faces[I]);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Parois.Add(M);
	}
	Gonds = CreateDefaultSubobject<USceneComponent>(TEXT("Gonds"));
	Gonds->SetupAttachment(Racine);
	Gonds->SetRelativeLocation(CelluleGonds);
	Porte = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Porte"));
	Porte->SetupAttachment(Gonds);
	Porte->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// les boîtes : le fond, les côtés, la façade de part et d'autre de l'ouverture et au-dessus ; puis la porte, qui suit les gonds
	const FBox Murs[] = {
		FBox(FVector(-140, -140, 0), FVector(140, -130, 288)),
		FBox(FVector(-140, -140, 0), FVector(-130, 140, 288)),
		FBox(FVector(130, -140, 0), FVector(140, 140, 288)),
		FBox(FVector(-140, 130, 0), FVector(-52, 140, 288)),
		FBox(FVector(52, 130, 0), FVector(140, 140, 288)),
		FBox(FVector(-52, 130, 222), FVector(52, 140, 288)) };
	for (int32 I = 0; I < UE_ARRAY_COUNT(Murs); ++I)
	{
		UBoxComponent* B = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("Mur%d"), I));
		B->SetupAttachment(Racine);
		B->SetRelativeLocation(Murs[I].GetCenter());
		B->SetBoxExtent(Murs[I].GetExtent());
		B->SetCollisionProfileName(TEXT("BlockAll"));
	}
	BoitePorte = CreateDefaultSubobject<UBoxComponent>(TEXT("BoitePorte"));
	BoitePorte->SetupAttachment(Gonds);
	BoitePorte->SetRelativeLocation(FVector(50.f, 0.f, 111.f));
	BoitePorte->SetBoxExtent(FVector(52.f, 5.f, 111.f));
	BoitePorte->SetCollisionProfileName(TEXT("BlockAll"));
}

void AHotPointCellule::BeginPlay()
{
	Super::BeginPlay();
	UStaticMesh* Paroi = LoadObject<UStaticMesh>(nullptr, CelluleMaillageParoi);
	UStaticMesh* Facade = LoadObject<UStaticMesh>(nullptr, CelluleMaillageFacade);
	for (int32 I = 0; I < Parois.Num(); ++I)
	{
		Parois[I]->SetStaticMesh(I == Parois.Num() - 1 ? Facade : Paroi);
	}
	Porte->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, CelluleMaillagePorte));
	if (HasAuthority())
	{
		if (UHotPointPrison* Prison = UHotPointPrison::Get(this))
		{
			Prison->DefinirCellule(this);
		}
		if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
		{
			HMoment = Partie->OnMoment.AddUObject(this, &AHotPointCellule::SurMoment);
		}
	}
}

void AHotPointCellule::EndPlay(const EEndPlayReason::Type Raison)
{
	if (UHotPointPrison* Prison = UHotPointPrison::Get(this); Prison && Prison->GetCellule() == this)
	{
		Prison->DefinirCellule(nullptr);
	}
	if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
	{
		Partie->OnMoment.Remove(HMoment);
	}
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(Minuteur);
	}
	Super::EndPlay(Raison);
}

void AHotPointCellule::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointCellule, bPorteOuverte);
	DOREPLIFETIME(AHotPointCellule, NbDetenus);
}

// ============================================================================================================
// La porte (serveur et clients)
// ============================================================================================================

void AHotPointCellule::DefinirPorte(bool bOuverte)
{
	if (bOuverte == bPorteOuverte)
	{
		return;
	}
	bPorteOuverte = bOuverte;
	OnRep_Porte();
	ForceNetUpdate();
	JouerSonInteraction(TEXT("PORTE_CELLULE"), bOuverte ? TEXT("OUVERTE") : TEXT("FERMEE"));
}

void AHotPointCellule::OnRep_Porte()
{
	// la collision change tout de suite (le client prédit comme le serveur), le battant tourne ensuite
	BoitePorte->SetCollisionEnabled(bPorteOuverte ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	SetActorTickEnabled(true);
}

void AHotPointCellule::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const float Voulu = bPorteOuverte ? CelluleAngleOuvert : 0.f;
	const float Lacet = FMath::FixedTurn(Gonds->GetRelativeRotation().Yaw, Voulu, CelluleVitessePorte * DeltaTime);
	Gonds->SetRelativeRotation(FRotator(0.f, Lacet, 0.f));
	if (FMath::IsNearlyEqual(FRotator::NormalizeAxis(Lacet), Voulu, 0.1f))
	{
		SetActorTickEnabled(false);
	}
}

// ============================================================================================================
// E sur la grille
// ============================================================================================================

FVector AHotPointCellule::LieuPorte() const
{
	return GetActorTransform().TransformPosition(FVector(0.f, DemiCoteCm, 100.f));
}

float AHotPointCellule::DureePorte() const
{
	FHotPointLigneArrestation Ligne;
	const UHotPointPrison* Prison = UHotPointPrison::Get(this);
	return HotPointTableArrestation::Trouver(Prison ? Prison->GetVersion() : FName(TEXT("MOYEN")), Ligne) ? Ligne.forcer_cellule_s : 8.f;
}

FHotPointInfoInteraction AHotPointCellule::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	if (!Acteur || bPorteOuverte || NbDetenus == 0 || FVector::Dist2D(Acteur->GetActorLocation(), LieuPorte()) > CellulePorteeCm)
	{
		return Info;
	}
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
	if (!Etat || Etat->GetEquipe() != EHotPointEquipe::Bandit || UHotPointATerrePack::EstNeutralise(Acteur))
	{
		return Info;
	}
	Info.bDisponible = true;
	Info.Message = FText::FromString(FString::Printf(TEXT("E (maintenir) — Forcer la grille (%d dedans)"), NbDetenus));
	Info.DureeMaintienS = DureePorte();
	return Info;
}

void AHotPointCellule::DebutMaintien(APawn* Acteur)
{
	JouerSonInteraction(TEXT("PORTE_CELLULE"), TEXT("VERROUILLEE"), Acteur);
}

void AHotPointCellule::Interagir(APawn* Acteur)
{
	if (HasAuthority() && DonnerInfoInteraction(Acteur).bDisponible)
	{
		ServeurEvasion(Acteur);
	}
}

// ============================================================================================================
// La détention (serveur)
// ============================================================================================================

double AHotPointCellule::HeureServeur() const
{
	const UWorld* Monde = GetWorld();
	const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
	return Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
}

bool AHotPointCellule::Placer(ACharacter* Perso) const
{
	if (!Perso)
	{
		return false;
	}
	// le fond d'abord, le détenu tourné vers la porte
	static const FVector2D Places[] = { { 0, -75 }, { -75, -75 }, { 75, -75 }, { 0, 0 }, { -75, 0 }, { 75, 0 }, { 0, 70 }, { -75, 70 }, { 75, 70 } };
	const float Demi = Perso->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FRotator Vers(0.f, GetActorRotation().Yaw + 90.f, 0.f);
	// un second passage impose la place s'ils sont tous serrés : jamais dehors
	for (int32 Passage = 0; Passage < 2; ++Passage)
	{
		for (const FVector2D& P : Places)
		{
			const FVector Ou = GetActorTransform().TransformPosition(FVector(P.X, P.Y, Demi + 3.f));
			if (Perso->TeleportTo(Ou, Vers, false, Passage > 0))
			{
				// le moteur décale parfois pour éviter un autre corps : jamais hors de la cage
				const FVector Local = GetActorTransform().InverseTransformPosition(Perso->GetActorLocation());
				if (FMath::Abs(Local.X) > DemiCoteCm - 40.f || FMath::Abs(Local.Y) > DemiCoteCm - 40.f)
				{
					continue;
				}
				Perso->GetCharacterMovement()->StopMovementImmediately();
				if (APlayerController* PC = Cast<APlayerController>(Perso->GetController()))
				{
					PC->ClientSetRotation(Vers);
				}
				return true;
			}
		}
	}
	return false;
}

bool AHotPointCellule::ServeurEnfermer(APawn* Bandit)
{
	ACharacter* Perso = Cast<ACharacter>(Bandit);
	UHotPointArrestation* Arr = Perso ? Perso->FindComponentByClass<UHotPointArrestation>() : nullptr;
	if (!HasAuthority() || !Arr)
	{
		return false;
	}
	FHotPointLigneArrestation Ligne;
	const float Peine = HotPointTableArrestation::Trouver(Arr->GetVersion(), Ligne) ? Ligne.cellule_s : 180.f;
	DefinirPorte(false);
	if (!Placer(Perso))
	{
		return false;
	}
	APlayerState* Joueur = Bandit->GetPlayerState();
	FDetenu& D = Detenus.AddDefaulted_GetRef();
	D.Joueur = Joueur;
	D.Identite = Joueur ? UHotPointDeconnexionPartie::Identite(Joueur) : FString();
	D.Pion = Bandit;
	D.FinS = Arr->ServeurEnfermer(Peine);
	NbDetenus = static_cast<uint8>(FMath::Min(Detenus.Num(), 255));
	ForceNetUpdate();
	if (!Minuteur.IsValid())
	{
		GetWorldTimerManager().SetTimer(Minuteur, this, &AHotPointCellule::SurAvance, 0.5f, true);
	}
	if (UHotPointPartie* Partie = UHotPointPartie::Get(this); Partie && Joueur)
	{
		Partie->ServeurAnnoncer(TEXT("EN_CELLULE"), Joueur);
	}
	UE_LOG(LogHotPoint, Display, TEXT("Cellule : %s enfermé pour %.0f s (%d dedans)"), *Bandit->GetName(), Peine, Detenus.Num());
	return true;
}

void AHotPointCellule::Sortir(APawn* Pion, APlayerState* Joueur, bool bEvasion)
{
	UHotPointArrestation* Arr = Pion ? Pion->FindComponentByClass<UHotPointArrestation>() : nullptr;
	if (!Arr || !Arr->EstEnCellule())
	{
		return;
	}
	UHotPointPrison* Prison = UHotPointPrison::Get(this);
	if (!bEvasion)
	{
		// peine finie : il revient à une planque (sinon au départ de son contrôleur)
		FHotPointPlanque Planque;
		AGameModeBase* Mode = GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr;
		AController* Controleur = Pion->GetController();
		if (Prison && Prison->ChoisirPlanque(Planque))
		{
			if (!Pion->TeleportTo(Planque.Ou.GetLocation(), Planque.Ou.Rotator()))
			{
				Pion->TeleportTo(Planque.Ou.GetLocation() + FVector(0.f, 0.f, 100.f), Planque.Ou.Rotator(), false, true);
			}
		}
		else if (const AActor* Depart = (Mode && Controleur) ? Mode->FindPlayerStart(Controleur) : nullptr)
		{
			Pion->TeleportTo(Depart->GetActorLocation(), Depart->GetActorRotation(), false, true);
		}
	}
	Arr->ServeurLiberer();
	if (Prison)
	{
		Prison->OnSortieDeCellule.Broadcast(Pion, bEvasion);
	}
	if (!bEvasion && Joueur)
	{
		// fiché : la police le reconnaît de plus loin jusqu'à sa prochaine arrestation ou sa mort
		if (UHotPointDossiers* Dossiers = UHotPointDossiers::Get(this))
		{
			Dossiers->ServeurFicher(Joueur);
		}
		if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
		{
			Partie->ServeurAnnoncer(TEXT("FICHE"), Joueur);
		}
	}
	// quelques secondes sans plaquage, comme après une libération ; en dernier : la remise sur pied du joueur repasse par la libération
	FHotPointLigneArrestation Ligne;
	if (HotPointTableArrestation::Trouver(Arr->GetVersion(), Ligne))
	{
		Arr->ServeurProteger(Ligne.liberation_protection_s);
	}
	UE_LOG(LogHotPoint, Display, TEXT("Cellule : %s sort (%s)"), *Pion->GetName(), bEvasion ? TEXT("évasion") : TEXT("peine finie"));
}

void AHotPointCellule::ServeurEvasion(APawn* Liberateur)
{
	if (!HasAuthority())
	{
		return;
	}
	DefinirPorte(true);
	FermetureS = HeureServeur() + CelluleResteOuverteS;
	const TArray<FDetenu> Sortants = MoveTemp(Detenus);
	Detenus.Reset();
	NbDetenus = 0;
	ForceNetUpdate();
	for (const FDetenu& D : Sortants)
	{
		APlayerState* Joueur = D.Joueur.Get();
		Sortir(Joueur && Joueur->GetPawn() ? Joueur->GetPawn() : D.Pion.Get(), Joueur, true);
	}
	// l'alarme du commissariat : la police connaît le lieu et le complice
	APlayerState* Auteur = Liberateur ? Liberateur->GetPlayerState() : nullptr;
	if (UHotPointPiste* Piste = UHotPointPiste::Get(this); Piste && Auteur)
	{
		FHotPointSignalement Alarme;
		Alarme.Source = TEXT("ALARME_LIEU");
		Alarme.Suspect = Auteur;
		Alarme.Position = GetActorLocation();
		Alarme.Lieu = TEXT("COMMISSARIAT");
		Piste->ServeurSignaler(Alarme);
	}
	if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
	{
		Partie->ServeurAnnoncer(TEXT("EVASION"));
	}
	UE_LOG(LogHotPoint, Display, TEXT("Cellule : grille forcée par %s, %d détenu(s) dehors"), *GetNameSafe(Liberateur), Sortants.Num());
}

void AHotPointCellule::ServeurVider()
{
	if (!HasAuthority())
	{
		return;
	}
	for (const FDetenu& D : Detenus)
	{
		if (APawn* Pion = D.Pion.Get())
		{
			if (UHotPointArrestation* Arr = Pion->FindComponentByClass<UHotPointArrestation>(); Arr && Arr->EstEnCellule())
			{
				Arr->ServeurLiberer();
			}
		}
	}
	Detenus.Reset();
	NbDetenus = 0;
	DecouverteS = 0.0;
	DefinirPorte(false);
	GetWorldTimerManager().ClearTimer(Minuteur);
	ForceNetUpdate();
}

void AHotPointCellule::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace || Nouveau == EHotPointMomentPartie::Bilan)
	{
		ServeurVider();
	}
}

// ============================================================================================================
// L'évasion au crochet (lot 2)
// ============================================================================================================

float AHotPointCellule::ReglageCrochet(const TCHAR* Nom, float Defaut)
{
	static TMap<FString, float> Valeurs;
	static bool bLu = false;
	if (!bLu)
	{
		bLu = true;
		TArray<TMap<FString, FString>> Lignes;
		if (!HotPointUI::LireCsv(TEXT("Data/Mecaniques/Crochet.csv"), Lignes))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Data/Mecaniques/Crochet.csv introuvable : réglages par défaut"));
		}
		for (const TMap<FString, FString>& L : Lignes)
		{
			Valeurs.Add(HotPointUI::Chaine(L, TEXT("Name")).TrimStartAndEnd(), HotPointUI::Nombre(L, TEXT("valeur")));
		}
	}
	const float* V = Valeurs.Find(Nom);
	return V ? *V : Defaut;
}

int32 AHotPointCellule::Ronde(double HeureS)
{
	const double Periode = FMath::Max(1.f, ReglageCrochet(TEXT("ronde_periode_s"), 24.f));
	// elle occupe la fin de chaque période
	const double Reste = Periode - FMath::Fmod(FMath::Max(0.0, HeureS), Periode);
	const double Duree = ReglageCrochet(TEXT("ronde_duree_s"), 8.f);
	return Reste <= Duree ? 2 : (Reste <= Duree + ReglageCrochet(TEXT("ronde_annonce_s"), 3.f) ? 1 : 0);
}

void AHotPointCellule::ServeurCrocheter(APawn* Pion, double HeureS)
{
	UHotPointArrestation* Arr = Pion ? Pion->FindComponentByClass<UHotPointArrestation>() : nullptr;
	const int32 Rang = Detenus.IndexOfByPredicate([Pion](const FDetenu& D) { return D.Pion.Get() == Pion; });
	const double Maintenant = HeureServeur();
	const double Retour = FHotPointRegistreMunitions::ReglageGeste(TEXT("retour_s"), 0.15f);
	// l'heure annoncée : ni dans le futur, ni vieille de plus que le retour permis (et 0,1 s de marge d'horloge)
	if (!HasAuthority() || !Arr || !Arr->EstEnCellule() || Rang == INDEX_NONE || Maintenant < Arr->GetCrochetReprise()
		|| !FMath::IsFinite(HeureS) || HeureS > Maintenant + 0.1 || HeureS < Maintenant - Retour - 0.1)
	{
		return;
	}
	const double Heure = FMath::Max(HeureS, Maintenant - Retour);
	if (Ronde(Heure) == 2)
	{
		Arr->ServeurDefinirCrochet(0, 0.0, Maintenant + ReglageCrochet(TEXT("confisque_s"), 15.f));
		UE_LOG(LogHotPoint, Display, TEXT("Cellule : %s surpris par la ronde"), *Pion->GetName());
		return;
	}
	const double Clic = Arr->GetCrochetClic();
	if (Clic <= 0.0 || Heure > Clic + ReglageCrochet(TEXT("perime_s"), 1.5f))
	{
		const double Dans = FMath::FRandRange(ReglageCrochet(TEXT("clic_min_s"), 1.2f), ReglageCrochet(TEXT("clic_max_s"), 2.5f));
		Arr->ServeurDefinirCrochet(Arr->GetCrochetCrans(), Maintenant + Dans, 0.0);
		return;
	}
	// un seul essai par clic : trop tôt compte comme raté (marteler la touche ne sert à rien)
	const int32 Note = FHotPointRegistreMunitions::JugerGeste(Heure, Clic);
	const int32 Voulus = FMath::Max(1, FMath::RoundToInt32(ReglageCrochet(TEXT("crans"), 5.f)));
	const int32 Crans = FMath::Clamp(Arr->GetCrochetCrans() + (Note == 0 ? -1 : Note), 0, Voulus);
	Arr->ServeurDefinirCrochet(Crans, 0.0, 0.0);
	if (Crans < Voulus)
	{
		return;
	}
	// ouvert : il se glisse dehors et referme ; les autres restent dedans, personne n'entend rien
	APlayerState* Joueur = Detenus[Rang].Joueur.Get();
	Detenus.RemoveAt(Rang);
	NbDetenus = static_cast<uint8>(FMath::Min(Detenus.Num(), 255));
	ForceNetUpdate();
	const float Demi = CastChecked<ACharacter>(Pion)->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Dehors = GetActorTransform().TransformPosition(FVector(0.f, DemiCoteCm + 70.f, Demi + 3.f));
	Pion->TeleportTo(Dehors, FRotator(0.f, GetActorRotation().Yaw + 90.f, 0.f), false, true);
	Sortir(Pion, Joueur, true);
	const double Periode = FMath::Max(1.f, ReglageCrochet(TEXT("ronde_periode_s"), 24.f));
	DecouverteS = Maintenant + Periode - FMath::Fmod(Maintenant, Periode);
}

#if WITH_DEV_AUTOMATION_TESTS
void AHotPointCellule::EssaiAvancer(double Secondes)
{
	for (FDetenu& D : Detenus)
	{
		D.FinS -= Secondes;
	}
	FermetureS -= Secondes;
	DecouverteS -= DecouverteS > 0.0 ? Secondes : 0.0;
	SurAvance();
}
#endif

void AHotPointCellule::SurAvance()
{
	const double Maintenant = HeureServeur();
	for (int32 I = Detenus.Num() - 1; I >= 0; --I)
	{
		FDetenu& D = Detenus[I];
		APlayerState* Joueur = D.Joueur.Get();
		if (!Joueur && !D.Identite.IsEmpty())
		{
			// revenu après une déconnexion : son nouvel état, même identité
			if (const AGameStateBase* Etat = GetWorld()->GetGameState())
			{
				for (APlayerState* PS : Etat->PlayerArray)
				{
					if (PS && UHotPointDeconnexionPartie::Identite(PS) == D.Identite)
					{
						Joueur = PS;
						D.Joueur = PS;
						break;
					}
				}
			}
		}
		APawn* Pion = Joueur && Joueur->GetPawn() ? Joueur->GetPawn() : D.Pion.Get();
		UHotPointArrestation* Arr = Pion ? Pion->FindComponentByClass<UHotPointArrestation>() : nullptr;
		if (Maintenant >= D.FinS)
		{
			Sortir(Pion, Joueur, false);
			Detenus.RemoveAt(I);
			continue;
		}
		if (!Arr || Arr->EstEnCellule())
		{
			continue;
		}
		if (D.Pion.Get() == Pion)
		{
			// libéré par autre chose (essai, retour imposé) : il n'est plus détenu
			Detenus.RemoveAt(I);
			continue;
		}
		// un nouveau personnage (reconnexion) : il reprend sa peine
		if (Placer(Cast<ACharacter>(Pion)))
		{
			Arr->ServeurEnfermer(static_cast<float>(D.FinS - Maintenant));
			D.Pion = Pion;
		}
	}
	if (NbDetenus != Detenus.Num())
	{
		NbDetenus = static_cast<uint8>(FMath::Min(Detenus.Num(), 255));
		ForceNetUpdate();
	}
	if (bPorteOuverte && Maintenant >= FermetureS)
	{
		DefinirPorte(false);
	}
	if (DecouverteS > 0.0 && Maintenant >= DecouverteS)
	{
		DecouverteS = 0.0;
		if (UHotPointPartie* Partie = UHotPointPartie::Get(this))
		{
			Partie->ServeurAnnoncer(TEXT("EVASION_SILENCIEUSE"));
		}
	}
	if (!bPorteOuverte && Detenus.Num() == 0 && DecouverteS <= 0.0)
	{
		GetWorldTimerManager().ClearTimer(Minuteur);
	}
}
