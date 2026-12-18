// Un lieu gris posé par le serveur (T06a). Voir HotPointLieu.h et la fiche TASKS/T06a-lieux-fouille-butin.md (E1 à E15).

#include "Crime/Lieux/HotPointLieu.h"
#include "Pieges/HotPointSuperette.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Crime/Lieux/HotPointTirageButin.h"
#include "Data/HotPointLignesJeu.h"
#include "Data/HotPointTablesJeu.h"
#include "Data/HotPointTablesLieux.h"
#include "Data/HotPointHorloge.h"  // S13 (11/11) : l'horloge commune

namespace
{
	// noms des lignes d'autres tables (ChaleurActes.csv) et des états de disponible_si (E14)
	const FName ActeCambriolageLieu(TEXT("CAMBRIOLAGE"));
	const FName ActeDiscretLieu(TEXT("CAMBRIOLAGE_DISCRET"));
	const FName EtatOuvertLieu(TEXT("OUVERT"));
	const FName EtatFermeLieu(TEXT("FERME"));
	const FName TypePlanqueLieu(TEXT("PLANQUE"));
	const FName TypeExtractionLieu(TEXT("EXTRACTION"));
	const FName CarteVilleNeuveLieu(TEXT("L_VilleNeuve"));
	const FName CategoriePiecesLieu(TEXT("PIECES"));

	const AHotPointEtatJoueur* EtatDeLieu(const APlayerState* Etat)
	{
		return Cast<AHotPointEtatJoueur>(Etat);
	}

	/** Les objets (hors pièces) d'une liste, en quantité */
	int32 CompterObjetsLieu(const TArray<FHotPointObjetTire>& Objets)
	{
		int32 Total = 0;
		for (const FHotPointObjetTire& Objet : Objets)
		{
			if (Objet.Categorie != CategoriePiecesLieu)
			{
				Total += Objet.Quantite;
			}
		}
		return Total;
	}
}

AHotPointLieu::AHotPointLieu()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	NetDormancy = DORM_DormantAll;
	SetReplicatingMovement(false);
	// posé par la partie, jamais chargé avec la carte : sans cela, un acteur créé pendant le chargement devient « acteur de démarrage »
	// (ULevel::InitializeNetworkActors, Level.cpp l.3663-3714, appelé après les composants, World.cpp l.6016) et n'est jamais envoyé
	// aux invités, qui ne l'ont pas dans leur carte
	bNetLoadOnClient = false;

	Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	SetRootComponent(Racine);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMoteur(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Cube = CubeMoteur.Object;
}

void AHotPointLieu::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointLieu, NomLieu);
	DOREPLIFETIME(AHotPointLieu, AlarmeDepuisS);
	DOREPLIFETIME(AHotPointLieu, bAlarmeMuette);
	DOREPLIFETIME(AHotPointLieu, RechargeFinS);
	DOREPLIFETIME(AHotPointLieu, bVisiteOuverte);
}

// ---- Pose et murs ----

void AHotPointLieu::Initialiser(const HotPointLieuxGeometrie::FHotPointLieuPose& InPose)
{
	if (!HasAuthority())
	{
		return;
	}
	ChangerLieu();
	Pose = InPose;
	bPoseConnue = true;
	NomLieu = Pose.Nom;
	Hasard.GenerateNewSeed();
	PreparerLieu();
	PoserObjectifsLieu();
}

void AHotPointLieu::OnRep_NomLieu()
{
	PreparerLieu();
}

void AHotPointLieu::LireReglagesLieu()
{
	if (!bReglagesPourTest)
	{
		HotPointTablesLieux::TrouverReglages(Reglages);
	}
}

void AHotPointLieu::SetReglagesPourTest(const FHotPointLigneFouille& InReglages)
{
	Reglages = InReglages;
	bReglagesPourTest = true;
}

void AHotPointLieu::PreparerLieu()
{
	LireReglagesLieu();
	if (!bPoseConnue)
	{
		// client : la pose se relit dans les tables (aucune géométrie envoyée)
		const UWorld* Monde = GetWorld();
		for (const HotPointLieuxGeometrie::FHotPointLieuPose& Candidate : HotPointLieuxGeometrie::LieuxDeLaCarte(Monde ? Monde->GetMapName() : FString()))
		{
			if (Candidate.Nom == NomLieu)
			{
				Pose = Candidate;
				bPoseConnue = true;
				break;
			}
		}
		if (!bPoseConnue)
		{
			UE_LOG(LogHotPointLieux, Warning, TEXT("Lieu %s reçu mais absent des tables de cette carte : ni murs ni règles"), *NomLieu.ToString());
			return;
		}
	}

	// disponible_si : « CAISSE:OUVERT;COFFRE:TOUJOURS » (un objectif non cité est toujours disponible, E14)
	DisponibleSi.Reset();
	for (const FName& Morceau : HotPointTablesLieux::Liste(Pose.Ligne.disponible_si))
	{
		FString Type;
		FString Regle;
		if (Morceau.ToString().Split(TEXT(":"), &Type, &Regle))
		{
			DisponibleSi.Add(FName(*Type.TrimStartAndEnd()), FName(*Regle.TrimStartAndEnd()));
		}
	}
	ConstruireMursLieu();
}

void AHotPointLieu::ConstruireMursLieu()
{
	// une seule fois ; seulement les lieux gris à objectifs (les planques n'ont qu'un sol marqué au lot 3 ; la ville neuve a
	// ses intérieurs ; un lieu porteur n'a pas de boîte)
	if (Murs.Num() > 0 || !Cube || !bPoseConnue || HotPointTablesLieux::Objectifs(Pose.Ligne).IsEmpty()
		|| Pose.Ligne.carte == CarteVilleNeuveLieu || !Pose.Ligne.porteur.IsNone())
	{
		return;
	}

	const float Longueur = Pose.TailleCm.X;
	const float Largeur = Pose.TailleCm.Y;
	const float Hauteur = Pose.TailleCm.Z;
	const float Epaisseur = FMath::Max(1.f, Reglages.mur_epaisseur_m * 100.f);
	const float Ouverture = FMath::Clamp(Reglages.ouverture_m * 100.f, 0.f, Largeur - 2.f * Epaisseur);
	const float Sol = Reglages.sol_epaisseur_m * 100.f;

	// sol : dessus juste au-dessus de la dalle, pour ne pas scintiller avec elle
	AjouterBlocLieu(FVector(0.f, 0.f, 2.f - Sol * 0.5f), FVector(Longueur, Largeur, Sol));
	// fond (x = −longueur/2) et côtés (y = ±largeur/2), dans la boîte
	AjouterBlocLieu(FVector(-Longueur * 0.5f + Epaisseur * 0.5f, 0.f, Hauteur * 0.5f), FVector(Epaisseur, Largeur, Hauteur));
	AjouterBlocLieu(FVector(0.f, -Largeur * 0.5f + Epaisseur * 0.5f, Hauteur * 0.5f), FVector(Longueur, Epaisseur, Hauteur));
	AjouterBlocLieu(FVector(0.f, Largeur * 0.5f - Epaisseur * 0.5f, Hauteur * 0.5f), FVector(Longueur, Epaisseur, Hauteur));
	// façade (x = +longueur/2) : deux morceaux autour de l'ouverture, au milieu
	const float Morceau = (Largeur - Ouverture) * 0.5f;
	if (Morceau > 1.f)
	{
		const float X = Longueur * 0.5f - Epaisseur * 0.5f;
		AjouterBlocLieu(FVector(X, -(Ouverture + Morceau) * 0.5f, Hauteur * 0.5f), FVector(Epaisseur, Morceau, Hauteur));
		AjouterBlocLieu(FVector(X, (Ouverture + Morceau) * 0.5f, Hauteur * 0.5f), FVector(Epaisseur, Morceau, Hauteur));
	}
}

void AHotPointLieu::AjouterBlocLieu(const FVector& CentreLocalCm, const FVector& TailleCm)
{
	// même nom chez le serveur et chez chaque invité (les blocs sont refaits dans le même ordre), désigné par ce nom sur le réseau :
	// un joueur debout sur le sol a ce bloc pour base de déplacement, et l'invité doit le reconnaître dans les corrections du serveur
	// (sinon « could not resolve the new relative movement base », la correction est ignorée ; ActorComponent.h l.630)
	UStaticMeshComponent* Bloc = NewObject<UStaticMeshComponent>(this, FName(*FString::Printf(TEXT("BlocLieu_%d"), Murs.Num())), RF_Transient);
	Bloc->SetNetAddressable();
	Bloc->SetStaticMesh(Cube);
	Bloc->SetMobility(EComponentMobility::Movable);
	Bloc->SetCollisionProfileName(TEXT("BlockAll"));
	Bloc->SetCanEverAffectNavigation(true);
	Bloc->SetupAttachment(Racine);
	// le cube du moteur fait 1 m, centré
	Bloc->SetRelativeLocation(CentreLocalCm);
	Bloc->SetRelativeScale3D(TailleCm / 100.f);
	Bloc->RegisterComponent();
	Murs.Add(Bloc);
}

void AHotPointLieu::PoserObjectifsLieu()
{
	UWorld* Monde = GetWorld();
	TArray<FName> Restants = HotPointTablesLieux::Objectifs(Pose.Ligne);
	if (!Monde || Restants.IsEmpty() || Objectifs.Num() > 0)
	{
		return;
	}

	// un repère par objectif, dans l'ordre du fichier : RESERVE_1 et RESERVE_2 pour « RESERVE;RESERVE »
	for (const HotPointLieuxGeometrie::FHotPointRepere& Repere : HotPointLieuxGeometrie::Reperes(Pose.Nom))
	{
		const FName Type = HotPointLieuxGeometrie::TypeDuRepere(Repere.Nom);
		const int32 Index = Restants.Find(Type);
		if (Index == INDEX_NONE)
		{
			continue;
		}
		Restants.RemoveAt(Index);

		// le repère est au sol : la boîte est posée dessus
		const FVector Local = Repere.PositionCm + FVector(0.f, 0.f, Reglages.objectif_hauteur_m * 50.f);
		const FVector Position = Pose.Repere.TransformPosition(Local);
		const FRotator Rotation = (Pose.Repere.GetRotation() * FRotator(0.f, Repere.LacetDeg, 0.f).Quaternion()).Rotator();
		FActorSpawnParameters Parametres;
		Parametres.Owner = this;
		Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Parametres.ObjectFlags |= RF_Transient;
		if (AHotPointObjectif* Objectif = Monde->SpawnActor<AHotPointObjectif>(AHotPointObjectif::StaticClass(), Position, Rotation, Parametres))
		{
			Objectif->Initialiser(this, Type);
			Objectifs.Add(Objectif);
		}
	}
	for (const FName& Manque : Restants)
	{
		UE_LOG(LogHotPointLieux, Warning, TEXT("Lieu %s : aucun repère pour l'objectif %s (Reperes_Gris.csv ou Reperes_Interieurs.csv)"), *Pose.Nom.ToString(), *Manque.ToString());
	}
}

// ---- Vie du lieu ----

void AHotPointLieu::BeginPlay()
{
	Super::BeginPlay();

	LireReglagesLieu();
	if (!HasAuthority())
	{
		return;
	}
	if (UHotPointEvenements* Evenements = UHotPointEvenements::Get(this))
	{
		AbonnementCrime = Evenements->OnCrime.AddUObject(this, &AHotPointLieu::SurCrimeDuMonde);
	}
	if (UWorld* Monde = GetWorld())
	{
		AbonnementDestruction = Monde->AddOnActorDestroyedHandler(FOnActorDestroyed::FDelegate::CreateUObject(this, &AHotPointLieu::SurActeurDetruitLieu));
		DernierControleS = TempsServeurLieu();
		GetWorldTimerManager().SetTimer(MinuterieControle, this, &AHotPointLieu::ControlerLieu, FMath::Max(0.05f, Reglages.test_positions_s), true);
	}
}

void AHotPointLieu::EndPlay(const EEndPlayReason::Type Raison)
{
	if (UHotPointEvenements* Evenements = UHotPointEvenements::Get(this))
	{
		Evenements->OnCrime.Remove(AbonnementCrime);
	}
	if (UWorld* Monde = GetWorld())
	{
		Monde->RemoveOnActorDestroyedHandler(AbonnementDestruction);
		Monde->GetTimerManager().ClearAllTimersForObject(this);
	}
	// un lieu détruit en cours de partie (essais) emporte ses points
	if (HasAuthority() && Raison == EEndPlayReason::Destroyed)
	{
		for (AHotPointObjectif* Objectif : Objectifs)
		{
			if (IsValid(Objectif))
			{
				Objectif->Destroy();
			}
		}
	}
	Super::EndPlay(Raison);
}

double AHotPointLieu::TempsServeurLieu() const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return 0.0;
	}
	const AGameStateBase* EtatPartie = Monde->GetGameState();
	return EtatPartie ? EtatPartie->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
}

void AHotPointLieu::ChangerLieu()
{
	// réveil avant le changement (le moteur compare puis envoie ; le lieu se rendort de lui-même)
	FlushNetDormancy();
}

// ---- Durées et disponibilité ----

float AHotPointLieu::DureeFouille(bool bForce) const
{
	if (!bPoseConnue)
	{
		return 0.f;
	}
	return FMath::Max(0.1f, bForce ? HotPointTablesLieux::DureeForcer(Pose.Ligne) : HotPointTablesLieux::DureeCrocheter(Pose.Ligne));
}

bool AHotPointLieu::EstOuvertFouille() const
{
	// sans horloge du jeu (quartier gris, J1), une plage d'heures compte comme ouverte ; deux heures égales : toujours fermé ;
	// l'horloge commune des commerces (UHotPointHorloge, E14) remplacera ce test quand elle existera
	bool bDansLesHeures = true;
	float De = 0.f;
	float A = 0.f;
	if (HotPointTablesLieux::Horaires(Pose.Ligne, De, A))
	{
		bDansLesHeures = !FMath::IsNearlyEqual(De, A);
		// S13 (11/11) : l'horloge commune des lieux (Data/HotPointHorloge.h), si la carte en a une (ville neuve) ; sinon comme avant
		float Heure = 0.f;
		const UHotPointHorloge* Horloge = UHotPointHorloge::Get(this);
		if (bDansLesHeures && Horloge && Horloge->Heure(Heure)) { bDansLesHeures = UHotPointHorloge::DansLaPlage(Heure, De, A); }
	}
	return bDansLesHeures && !(EstEnVisite() && !bVisiteOuverte);
}

bool AHotPointLieu::ObjectifDisponible(const AHotPointObjectif* Objectif) const
{
	if (!Objectif)
	{
		return false;
	}
	const FName* Regle = DisponibleSi.Find(Objectif->GetTypeObjectif());
	if (!Regle)
	{
		return true;
	}
	if (*Regle == EtatOuvertLieu)
	{
		return EstOuvertFouille();
	}
	if (*Regle == EtatFermeLieu)
	{
		return !EstOuvertFouille();
	}
	return true;
}

// ---- Fouilles (serveur) ----

void AHotPointLieu::SurDebutFouille(AHotPointObjectif* Objectif, APawn* Bandit, bool bForce)
{
	if (!HasAuthority() || !Objectif || !Bandit)
	{
		return;
	}
	VusPendantFouille.Remove(Bandit);
	// forcer fait sonner tout de suite (E4) ; un lieu sans alarme ne prévient personne au début
	if (bForce && ASonAlarme())
	{
		DemarrerAlarmeLieu(false);
		DonnerCambriolageLieu(Bandit);
	}
}

void AHotPointLieu::SurFinFouille(AHotPointObjectif* Objectif, APawn* Bandit, bool bForce)
{
	if (!HasAuthority() || !Objectif || !Bandit)
	{
		return;
	}
	// la première fouille finie ouvre la visite (E9) avant le tirage : l'état ouvert ou fermé de la visite choisit les lignes (E14)
	if (!EstEnVisite())
	{
		OuvrirVisiteLieu();
	}

	TArray<FHotPointObjetTire> Objets;
	if (Objectif->GetEtat() == EHotPointEtatObjectif::Entame)
	{
		Objets = Objectif->GetReste();
	}
	else if (Objectif->GetEtat() == EHotPointEtatObjectif::Plein)
	{
		Objets = TirerButin(Pose.Ligne.type, Objectif->GetTypeObjectif(), bVisiteOuverte, Hasard);
	}

	TArray<FHotPointObjetTire> Reste;
	if (const UHotPointLieux* Lieux = UHotPointLieux::Get(this))
	{
		Lieux->Remettre(Bandit, Objets, Reste);
	}
	Objectif->Vider(Reste);

	const int32 PiecesRemises = ValeurPiecesFouille(Objets) - ValeurPiecesFouille(Reste);
	const int32 ObjetsRemis = CompterObjetsLieu(Objets) - CompterObjetsLieu(Reste);
	if (PiecesRemises > 0 || ObjetsRemis > 0)
	{
		// la chaleur de la fouille, une fois par bandit et par visite (E3, E4) ; ensuite seulement celle du butin
		FName Acte = NAME_None;
		const bool bCambriolage = RecuCambriolage.Contains(Bandit);
		if ((bForce || VusPendantFouille.Contains(Bandit)) && !ASonAlarme() && !bCambriolage)
		{
			RecuCambriolage.Add(Bandit);
			Acte = ActeCambriolageLieu;
		}
		else if (!bCambriolage && !RecuDiscret.Contains(Bandit))
		{
			RecuDiscret.Add(Bandit);
			Acte = ActeDiscretLieu;
		}
		DiffuserCrimeLieu(EHotPointTypeCrime::ButinPorte, Bandit, Acte, static_cast<float>(PiecesRemises));
	}
	MesurerFouilleLieu(Objectif, Bandit, bForce, true, PiecesRemises, ObjetsRemis);
	VusPendantFouille.Remove(Bandit);
}

void AHotPointLieu::SurFouilleCoupee(AHotPointObjectif* Objectif, APawn* Bandit, bool bForce)
{
	if (!HasAuthority() || !Objectif || !Bandit)
	{
		return;
	}
	MesurerFouilleLieu(Objectif, Bandit, bForce, false, 0, 0);
	VusPendantFouille.Remove(Bandit);
}

void AHotPointLieu::DonnerCambriolageLieu(APawn* Bandit)
{
	if (Bandit && !RecuCambriolage.Contains(Bandit))
	{
		RecuCambriolage.Add(Bandit);
		// 04.5 — compter la chaleur ici. La piste et les bandeaux passent ensemble par L21.
		if (AHotPointSuperette::De(this))
		{
			FHotPointAlerteLieu A;
			A.Lieu = NomLieu;
			A.NomLieu = Pose.Ligne.nom_affiche;
			A.Position = GetActorLocation();
			A.Voleur = Bandit->GetPlayerState();
			A.Dispositif = TEXT("FORCAGE");
			if (auto* S = UHotPointPieges::Get(this)) { S->ServeurAlerterLieu(A); }
			DiffuserCrimeLieu(EHotPointTypeCrime::ButinPorte, Bandit, ActeCambriolageLieu, 0.f);
		}
		else
		{
			DiffuserCrimeLieu(EHotPointTypeCrime::Alarme, Bandit, ActeCambriolageLieu, 0.f);
		}
	}
}

void AHotPointLieu::DiffuserCrimeLieu(EHotPointTypeCrime Type, APawn* Auteur, FName Acte, float ValeurButin)
{
	UHotPointEvenements* Evenements = UHotPointEvenements::Get(this);
	if (!Evenements)
	{
		return;
	}
	FHotPointCrime Crime;
	Crime.Type = Type;
	Crime.Auteur = Auteur;
	Crime.Lieu = Pose.Repere.GetLocation();
	Crime.ValeurButin = ValeurButin;
	Crime.Acte = Acte;
	Crime.NomLieu = NomLieu;
	// le lieu reçoit aussi ses propres crimes (OnCrime) : il les a déjà comptés
	TGuardValue<bool> Garde(bDiffusionEnCours, true);
	Evenements->DiffuserCrime(Crime);
}

void AHotPointLieu::SurCrimeDuMonde(const FHotPointCrime& Crime)
{
	// une alarme venue d'un autre module dans ce lieu (bouton du gérant, garde, banque…) : E5
	if (bDiffusionEnCours || !HasAuthority() || !bPoseConnue || Crime.Type != EHotPointTypeCrime::Alarme
		|| HotPointTablesLieux::Objectifs(Pose.Ligne).IsEmpty() || !HotPointLieuxGeometrie::EstDansPose(Pose, Crime.Lieu))
	{
		return;
	}
	// un lieu sans alarme n'a rien qui sonne : l'alarme venue d'ailleurs y est muette
	const bool bMuette = !ASonAlarme() || Pose.Ligne.alarme_bouton_muette != 0 || Crime.Acte == ActeDiscretLieu;
	DemarrerAlarmeLieu(bMuette);
	if (APawn* Auteur = Cast<APawn>(Crime.Auteur))
	{
		if (Crime.Acte == ActeCambriolageLieu)
		{
			RecuCambriolage.Add(Auteur);
		}
		else if (Crime.Acte == ActeDiscretLieu)
		{
			RecuDiscret.Add(Auteur);
		}
	}
}

// ---- Alarme et visite (serveur) ----

void AHotPointLieu::DemarrerAlarmeLieu(bool bMuette)
{
	if (!HasAuthority())
	{
		return;
	}
	// toute alarme ouvre la visite et lance la recharge (E9), même muette
	if (!EstEnVisite())
	{
		OuvrirVisiteLieu();
	}
	if (bMuette)
	{
		// une muette ne remplace rien : une alarme par visite (R6)
		if (AlarmeSonne() || bAlarmeDeLaVisite || bMuetteDeLaVisite)
		{
			return;
		}
		ChangerLieu();
		bMuetteDeLaVisite = true;
		bAlarmeMuette = true;
	}
	else
	{
		// la sonnerie : une par visite ; une muette en cours se met à sonner, pour la durée entière (E5)
		if (bAlarmeDeLaVisite)
		{
			return;
		}
		ChangerLieu();
		bAlarmeDeLaVisite = true;
		bAlarmeMuette = false;
	}
	AlarmeDepuisS = TempsServeurLieu();
	GetWorldTimerManager().SetTimer(MinuterieAlarme, this, &AHotPointLieu::FinirAlarmeLieu, FMath::Max(0.1f, Reglages.alarme_duree_s), false);
}

void AHotPointLieu::FinirAlarmeLieu()
{
	ChangerLieu();
	AlarmeDepuisS = -1.0;
	bAlarmeMuette = false;
	GetWorldTimerManager().ClearTimer(MinuterieAlarme);
}

void AHotPointLieu::OuvrirVisiteLieu()
{
	// l'état de la visite : ouvert ou fermé à son début (lu avant d'entrer en visite)
	const bool bOuvert = EstOuvertFouille();
	ChangerLieu();
	const float DureeS = FMath::Max(0.1f, HotPointTablesLieux::Recharge(Pose.Ligne));
	RechargeFinS = TempsServeurLieu() + DureeS;
	bVisiteOuverte = bOuvert;
	// rien n'arrête la recharge (E9, leçon de Rust)
	GetWorldTimerManager().SetTimer(MinuterieRecharge, this, &AHotPointLieu::FinirVisiteLieu, DureeS, false);
}

void AHotPointLieu::FinirVisiteLieu()
{
	ChangerLieu();
	RechargeFinS = -1.0;
	bVisiteOuverte = true;
	RecuCambriolage.Reset();
	RecuDiscret.Reset();
	bAlarmeDeLaVisite = false;
	bMuetteDeLaVisite = false;
	// une alarme en cours va jusqu'au bout de sa durée (E5 : rien ne l'arrête), même au-delà de la visite
	// tout redevient plein, même un point qu'on fouille : sa fouille finira sur le point plein (E9)
	for (AHotPointObjectif* Objectif : Objectifs)
	{
		if (IsValid(Objectif))
		{
			Objectif->Remplir();
		}
	}
}

// ---- Contrôles (serveur) ----

void AHotPointLieu::ControlerLieu()
{
	if (!HasAuthority() || !bPoseConnue)
	{
		return;
	}
	const double Maintenant = TempsServeurLieu();
	const float DeltaS = DernierControleS >= 0.0 ? static_cast<float>(Maintenant - DernierControleS) : 0.f;
	DernierControleS = Maintenant;
	if (EstPlanque())
	{
		ControlerPlanque();
	}
	else if (Objectifs.Num() > 0)
	{
		ControlerVuePolice(DeltaS);
	}
}

bool AHotPointLieu::EstPlanque() const
{
	return Pose.Ligne.type == TypePlanqueLieu || Pose.Ligne.type == TypeExtractionLieu;
}

void AHotPointLieu::ControlerVuePolice(float DeltaS)
{
	// seuls les crocheteurs comptent : un bandit qui force a déjà fait sonner
	TArray<APawn*, TInlineAllocator<4>> Crocheteurs;
	for (const AHotPointObjectif* Objectif : Objectifs)
	{
		if (IsValid(Objectif) && Objectif->GetOccupant() && !Objectif->EstForceEnCours())
		{
			Crocheteurs.Add(Objectif->GetOccupant());
		}
	}
	if (Crocheteurs.IsEmpty())
	{
		JaugesVue.Reset();
		return;
	}

	FHotPointLignePolice LignePolice;
	const AGameStateBase* EtatPartie = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!EtatPartie || !HotPointTablesJeu::TrouverPolice(LignePolice))
	{
		return;
	}
	// tous les pions de l'équipe Police : joueurs et IA (les IA ont leur état de joueur, HotPointPolicierIA.cpp l.59)
	TArray<APawn*, TInlineAllocator<16>> Policiers;
	for (const APlayerState* Etat : EtatPartie->PlayerArray)
	{
		const AHotPointEtatJoueur* EtatJoueur = EtatDeLieu(Etat);
		if (EtatJoueur && EtatJoueur->GetEquipe() == EHotPointEquipe::Police && Etat->GetPawn())
		{
			Policiers.Add(Etat->GetPawn());
		}
	}

	TMap<TPair<TWeakObjectPtr<APawn>, TWeakObjectPtr<APawn>>, float> Nouvelles;
	for (APawn* Bandit : Crocheteurs)
	{
		for (APawn* Policier : Policiers)
		{
			const TPair<TWeakObjectPtr<APawn>, TWeakObjectPtr<APawn>> Cle(Policier, Bandit);
			float Jauge = JaugesVue.FindRef(Cle);
			float DistanceCm = 0.f;
			if (PoliceVoitLieu(Policier, Bandit, LignePolice, DistanceCm))
			{
				Jauge += DeltaS / FMath::Max(0.05f, LignePolice.TempsReperageS(DistanceCm / 100.f));
			}
			else
			{
				Jauge -= LignePolice.reperage_baisse_par_s * DeltaS;
			}
			Jauge = FMath::Clamp(Jauge, 0.f, 1.f);
			// repéré (Q6 = A) : l'alarme du lieu et le cambriolage, comme un forçage ; un lieu sans alarme ne sonne pas (E6) :
			// seul le signalement de la piste reste, et le crime de fin portera CAMBRIOLAGE
			if (Jauge >= 1.f)
			{
				VusPendantFouille.Add(Bandit);
				if (ASonAlarme())
				{
					DemarrerAlarmeLieu(false);
					DonnerCambriolageLieu(Bandit);
				}
			}
			if (Jauge > 0.f)
			{
				Nouvelles.Add(Cle, Jauge);
			}
		}
	}
	JaugesVue = MoveTemp(Nouvelles);
}

bool AHotPointLieu::PoliceVoitLieu(const APawn* Policier, const APawn* Bandit, const FHotPointLignePolice& LignePolice, float& DistanceCmOut) const
{
	// même règle que AHotPointPolicierIA::PeutVoir (Police/HotPointPolicierIA.cpp l.250-291), recopiée : Crime ne dépend pas de Police
	UWorld* Monde = GetWorld();
	if (!Policier || !Bandit || !Monde)
	{
		return false;
	}
	FVector Oeil;
	FRotator Regard;
	Policier->GetActorEyesViewPoint(Oeil, Regard);
	const FVector Centre = Bandit->GetActorLocation();
	const FVector Vers = Centre - Oeil;
	DistanceCmOut = static_cast<float>(Vers.Size());
	if (DistanceCmOut > LignePolice.vue_distance_m * 100.f || DistanceCmOut < 1.f)
	{
		return DistanceCmOut < 1.f;
	}
	const FVector RegardPlat = FVector(Regard.Vector().X, Regard.Vector().Y, 0.0).GetSafeNormal();
	const FVector VersPlat = FVector(Vers.X, Vers.Y, 0.0).GetSafeNormal();
	if (FVector::DotProduct(RegardPlat, VersPlat) < FMath::Cos(FMath::DegreesToRadians(static_cast<double>(LignePolice.vue_angle_deg) * 0.5)))
	{
		return false;
	}
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(VueLieuFouille), true, Policier);
	Requete.AddIgnoredActor(Bandit);
	FVector YeuxBandit;
	FRotator RegardBandit;
	Bandit->GetActorEyesViewPoint(YeuxBandit, RegardBandit);
	FHitResult Touche;
	if (!Monde->LineTraceSingleByChannel(Touche, Oeil, YeuxBandit, ECC_Visibility, Requete))
	{
		return true;
	}
	return !Monde->LineTraceSingleByChannel(Touche, Oeil, Centre, ECC_Visibility, Requete);
}

void AHotPointLieu::ControlerPlanque()
{
	const AGameStateBase* EtatPartie = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	UHotPointEvenements* Evenements = UHotPointEvenements::Get(this);
	if (!EtatPartie || !Evenements)
	{
		return;
	}
	// par joueur (son état), pas par pion : monter en voiture ne fait ni sortir ni rentrer (E12)
	for (APlayerState* Etat : EtatPartie->PlayerArray)
	{
		const AHotPointEtatJoueur* EtatJoueur = EtatDeLieu(Etat);
		if (!EtatJoueur || Etat->IsABot())
		{
			continue;
		}
		APawn* Pion = Etat->GetPawn();
		const bool bDedans = Pion && EtatJoueur->GetEquipe() != EHotPointEquipe::Police
			&& HotPointLieuxGeometrie::EstDansPose(Pose, Pion->GetActorLocation());
		const bool bDejaDedans = DansPlanque.Contains(Etat);
		if (bDedans && !bDejaDedans)
		{
			DansPlanque.Add(Etat);
			Evenements->DiffuserPlanque(Pion, true);
		}
		else if (!bDedans && bDejaDedans)
		{
			DansPlanque.Remove(Etat);
			Evenements->DiffuserPlanque(Pion ? static_cast<AActor*>(Pion) : static_cast<AActor*>(Etat), false);
		}
	}
}

void AHotPointLieu::SurActeurDetruitLieu(AActor* Acteur)
{
	// un joueur qui se déconnecte dans la planque en sort (E12)
	APlayerState* Etat = Cast<APlayerState>(Acteur);
	if (Etat && DansPlanque.Remove(Etat) > 0)
	{
		if (UHotPointEvenements* Evenements = UHotPointEvenements::Get(this))
		{
			Evenements->DiffuserPlanque(Etat, false);
		}
	}
}

// ---- Mesures (E15) ----

void AHotPointLieu::MesurerFouilleLieu(const AHotPointObjectif* Objectif, APawn* Bandit, bool bForce, bool bTerminee, int32 Pieces, int32 NombreObjets)
{
	const UHotPointLieux* Lieux = UHotPointLieux::Get(this);
	if (!Lieux || !Objectif || !Bandit)
	{
		return;
	}
	FHotPointMesureFouille Mesure;
	Mesure.TempsS = TempsServeurLieu();
	const AHotPointEtatJoueur* EtatJoueur = AHotPointEtatJoueur::De(Bandit);
	Mesure.Joueur = EtatJoueur ? FString::FromInt(EtatJoueur->GetPlayerId()) : Bandit->GetName();
	Mesure.Lieu = NomLieu;
	Mesure.TypeLieu = Pose.Ligne.type;
	Mesure.Objectif = Objectif->GetTypeObjectif();
	Mesure.Mode = bForce ? FName(TEXT("FORCE")) : FName(TEXT("CROCHETE"));
	Mesure.DureeS = static_cast<float>(FMath::Max(0.0, Mesure.TempsS - Objectif->GetDebutMaintienS()));
	Mesure.bTerminee = bTerminee;
	Mesure.Pieces = Pieces;
	Mesure.Objets = NombreObjets;
	Mesure.bAlarme = AlarmeSonne() && !bAlarmeMuette;
	Mesure.bVu = VusPendantFouille.Contains(Bandit);
	Mesure.Chaleur = EtatJoueur ? EtatJoueur->GetChaleur() : 0.f;
	Mesure.Palier = EtatJoueur ? EtatJoueur->GetPalier() : 0;

	// les policiers à moins de la distance de l'étiquette rouge (GAME_DESIGN §8)
	const float PorteeCm = Reglages.mesure_police_m * 100.f;
	if (const AGameStateBase* EtatPartie = GetWorld() ? GetWorld()->GetGameState() : nullptr)
	{
		for (const APlayerState* Etat : EtatPartie->PlayerArray)
		{
			const AHotPointEtatJoueur* Autre = EtatDeLieu(Etat);
			if (Autre && Autre->GetEquipe() == EHotPointEquipe::Police && Etat->GetPawn()
				&& FVector::DistSquared(Etat->GetPawn()->GetActorLocation(), Bandit->GetActorLocation()) <= FMath::Square(PorteeCm))
			{
				++Mesure.Policiers;
			}
		}
	}
	Lieux->EcrireMesure(Mesure);
}
