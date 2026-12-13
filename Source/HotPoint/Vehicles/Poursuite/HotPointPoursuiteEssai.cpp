// Les poursuites d'essai : voir HotPointPoursuiteEssai.h
//
// Les seuls chiffres écrits ici sont ceux de la FORME de l'outil, donnés par la fiche T02p (tâche 7) : 3 polices au plus, posées à 60-120 m
// derrière le joueur, le bandit à 40 m devant, la vue du joueur à 60 m, la saisie (5 km/h, 6 m de bord à bord, 5 s) ; et la place des
// voitures posées (cases de chaussée dégagées de 3 m, comme les cases au hasard de la grille, la boîte un peu plus grande que la voiture,
// les directions et distances essayées), des bornes et des conversions d'unités. Les réglages des pilotes sont dans Data/PiloteIA.csv.

#include "Vehicles/Poursuite/HotPointPoursuiteEssai.h"

#include "HotPoint.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "Vehicles/Poursuite/HotPointRuesVille.h"
#include "Vehicles/Voiture/HotPointTourEssai.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace HotPointPoursuiteEssaiForme
{
	constexpr double CmParM = 100.0;
	constexpr float KmhParCmS = 0.036f;

	/** La carte de l'outil */
	const TCHAR* const Carte = TEXT("L_Ville");
	/** Les lignes de Data/PiloteIA.csv et les types de voiture (Data/Vehicules.csv) des IA */
	const TCHAR* const LignePolice = TEXT("POLICE");
	const TCHAR* const LigneBandit = TEXT("BANDIT");
	const TCHAR* const TypePolice = TEXT("POLICE");
	const TCHAR* const TypeBandit = TEXT("BANDIT_MUSCLE");

	// ---- la fiche T02p (tâche 7) ----

	/** F8 : 3 polices IA au plus, posées à 60-120 m derrière le joueur [m] */
	constexpr int32 PolicesMax = 3;
	constexpr double PoliceMinM = 60.0;
	constexpr double PoliceMaxM = 120.0;
	/** B : le bandit posé à 40 m devant le joueur [m] */
	constexpr double BanditDevantM = 40.0;
	/** Jamais de remise d'une IA bloquée sous les yeux d'un joueur à moins de 60 m [m] */
	constexpr double VueJoueurM = 60.0;
	/** La saisie (GAME_DESIGN.md §10, affichage d'essai) : sous 5 km/h, une police à moins de 6 m de bord à bord, pendant 5 s */
	constexpr float SaisieKmh = 5.f;
	constexpr double SaisieDistanceM = 6.0;
	constexpr float SaisieDureeS = 5.f;

	// ---- la place des voitures posées ----

	/** Les distances essayées derrière le joueur (F8) [m] et les directions, en degrés depuis l'arrière (puis tout autour) */
	const double DistancesPolice[] = { 60.0, 75.0, 90.0, 105.0, 120.0 };
	const double AnglesPolice[] = { 0.0, 20.0, -20.0, 40.0, -40.0, 60.0, -60.0, 90.0, -90.0, 120.0, -120.0, 150.0, -150.0, 180.0 };
	/** Les distances essayées devant le joueur (B) [m] et les directions, en degrés depuis l'avant */
	const double DistancesBandit[] = { 40.0, 35.0, 45.0, 30.0, 50.0, 25.0, 55.0 };
	const double AnglesBandit[] = { 0.0, 15.0, -15.0, 30.0, -30.0, 45.0, -45.0 };
	/** Une case où poser une voiture : de chaussée, dégagée de 3 m (comme les cases au hasard de la grille) [m] */
	constexpr float DegagementPoseM = 3.f;
	/** Le sol est cherché de 10 m au-dessus à 20 m au-dessous de l'altitude de repère ; la voiture posée 20 cm au-dessus de sa hauteur
	 *  au repos (55 cm : elle retombe sur ses roues) [cm] */
	constexpr double SolDessusCm = 1000.0;
	constexpr double SolDessousCm = 2000.0;
	constexpr double PoseEnPlusCm = 20.0;
	/** La boîte libre : celle de la voiture et 20 cm de plus tout autour, son bas 40 cm au-dessus du sol (bordures et trottoirs ne
	 *  comptent pas) [cm] */
	constexpr double BoiteMargeCm = 20.0;
	constexpr double BoiteBasCm = 40.0;
	/** Reposer une IA bloquée : les cases essayées autour d'elle, par anneaux de 2 m, jusqu'à 30 m [m] */
	constexpr double ReposePasM = 2.0;
	constexpr int32 ReposeAnneaux = 15;
	/** Une remise refusée ou impossible est réessayée 1 s plus tard [s] */
	constexpr float ReposeReessaiS = 1.f;
	/** Le cap d'une voiture posée : vers le point de son chemin à 10 m au moins (le premier peut être sur elle) [m] */
	constexpr double CapRegardM = 10.0;
	/** La vue : à 1 m au-dessus du centre des voitures ; l'œil d'un joueur sans caméra, à 1,6 m au-dessus de son pion [cm] */
	constexpr double VueHauteurCm = 100.0;
	constexpr double OeilCm = 160.0;

	// ---- l'écran (Slate, comme celui du tour : gras 15 ; en haut à droite, ordre 403) ----

	constexpr int32 OrdreEcran = 403;
	constexpr int32 TaillePolice = 15;
	/** Haut de l'écran, sous celui du tour (centré, jusqu'à 3 lignes) : les deux se chevauchaient dès 1600 de large [px] */
	constexpr float HautEcranPx = 130.f;
}

namespace HotPointPoursuiteEssaiPrive
{
	using namespace HotPointPoursuiteEssaiForme;

	FVector2D EnMetres(const FVector& PointCm)
	{
		return FVector2D(PointCm.X / CmParM, PointCm.Y / CmParM);
	}

	/** La demi-largeur de la forme d'un acteur dans la direction Dir (plan horizontal) [cm] : la boîte d'une voiture, le rayon d'un pion */
	double DemiForme(const AActor* Acteur, const FVector2D& Dir)
	{
		if (const AHotPointVoiture* Voiture = Cast<AHotPointVoiture>(Acteur))
		{
			const FVector Avant = Voiture->GetActorForwardVector();
			const FVector Droite = Voiture->GetActorRightVector();
			return FMath::Abs(Dir.X * Avant.X + Dir.Y * Avant.Y) * Voiture->DemiBoiteCm.X + FMath::Abs(Dir.X * Droite.X + Dir.Y * Droite.Y) * Voiture->DemiBoiteCm.Y;
		}
		float Rayon = 0.f;
		float DemiHauteur = 0.f;
		Acteur->GetSimpleCollisionCylinder(Rayon, DemiHauteur);
		return Rayon;
	}

	/** La distance de bord à bord de deux acteurs [cm] : l'écart des centres moins leur demi-forme le long de la ligne qui les joint (dans
	 *  le plan horizontal ; un peu moins que la vraie distance quand ils sont de biais) */
	double DistanceBords(const AActor* A, const AActor* B)
	{
		const FVector2D Ecart(B->GetActorLocation().X - A->GetActorLocation().X, B->GetActorLocation().Y - A->GetActorLocation().Y);
		const double Centres = Ecart.Size();
		const FVector2D Dir = Centres > UE_KINDA_SMALL_NUMBER ? Ecart / Centres : FVector2D(1.0, 0.0);
		return FMath::Max(0.0, Centres - DemiForme(A, Dir) - DemiForme(B, Dir));
	}
}

// ============================================================================================================
// Le sous-système
// ============================================================================================================

bool UHotPointPoursuiteEssai::ShouldCreateSubsystem(UObject* Outer) const
{
	return Super::ShouldCreateSubsystem(Outer) && UHotPointTourEssai::EstDemande();
}

bool UHotPointPoursuiteEssai::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UHotPointPoursuiteEssai::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointPoursuiteEssai, STATGROUP_Tickables);
}

void UHotPointPoursuiteEssai::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// le serveur décide : jamais sur une copie de joueur ; L_Ville seulement (la grille des rues est la sienne)
	if (InWorld.GetNetMode() == NM_Client)
	{
		return;
	}
	if (!InWorld.GetMapName().Contains(HotPointPoursuiteEssaiForme::Carte))
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02p poursuite : l'outil des poursuites est pour L_Ville seulement (carte : %s)"), *InWorld.GetMapName());
		return;
	}
	bActif = true;
	UE_LOG(LogHotPoint, Display, TEXT("T02p poursuite : outil en service (F8 police IA, B bandit IA, Suppr retirer)"));
}

void UHotPointPoursuiteEssai::Deinitialize()
{
	RetirerEcran();
	IAs.Reset();
	Super::Deinitialize();
}

APawn* UHotPointPoursuiteEssai::Joueur() const
{
	const UWorld* Monde = GetWorld();
	const APlayerController* Controleur = Monde ? Monde->GetFirstPlayerController() : nullptr;
	return Controleur ? Controleur->GetPawn() : nullptr;
}

bool UHotPointPoursuiteEssai::Voit(const AActor* A, const AActor* B) const
{
	using namespace HotPointPoursuiteEssaiForme;
	const UWorld* Monde = GetWorld();
	if (!Monde || !A || !B)
	{
		return false;
	}
	// ni les voitures IA ni le joueur ne cachent rien (seul le décor)
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(HotPointPoursuiteVue), false, A);
	Requete.AddIgnoredActor(B);
	Requete.AddIgnoredActor(Joueur());
	for (const FHotPointIAEssai& IA : IAs)
	{
		Requete.AddIgnoredActor(IA.Voiture.Get());
	}
	const FVector Haut(0.0, 0.0, VueHauteurCm);
	return !Monde->LineTraceTestByChannel(A->GetActorLocation() + Haut, B->GetActorLocation() + Haut, ECC_Visibility, Requete);
}

bool UHotPointPoursuiteEssai::JoueurVoit(const AActor* Voiture) const
{
	using namespace HotPointPoursuiteEssaiForme;
	const UWorld* Monde = GetWorld();
	if (!Monde || !Voiture)
	{
		return false;
	}
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controleur = It->Get();
		const APawn* Pion = Controleur ? Controleur->GetPawn() : nullptr;
		if (!Pion || FVector::Dist(Pion->GetActorLocation(), Voiture->GetActorLocation()) >= VueJoueurM * CmParM)
		{
			continue;
		}
		// rien entre sa caméra (ou son œil) et la voiture : il la voit
		const FVector Oeil = Controleur->PlayerCameraManager ? Controleur->PlayerCameraManager->GetCameraLocation() : Pion->GetActorLocation() + FVector(0.0, 0.0, OeilCm);
		FCollisionQueryParams Requete(SCENE_QUERY_STAT(HotPointPoursuiteVueJoueur), false, Pion);
		Requete.AddIgnoredActor(Voiture);
		if (!Monde->LineTraceTestByChannel(Oeil, Voiture->GetActorLocation() + FVector(0.0, 0.0, VueHauteurCm * 0.5), ECC_Visibility, Requete))
		{
			return true;
		}
	}
	return false;
}

bool UHotPointPoursuiteEssai::PlaceLibre(const FVector2D& PointM, double ZRepereCm, double CapDeg, FTransform& OutPlace) const
{
	using namespace HotPointPoursuiteEssaiForme;
	const UWorld* Monde = GetWorld();
	const FHotPointRuesVille& Ville = FHotPointRuesVille::Ville();
	if (!Monde || !Ville.EstChaussee(PointM) || Ville.DegagementM(PointM) < DegagementPoseM)
	{
		return false;
	}
	// le sol sous la case (ni les voitures ni les personnages)
	FCollisionObjectQueryParams TypesSol;
	TypesSol.AddObjectTypesToQuery(ECC_WorldStatic);
	TypesSol.AddObjectTypesToQuery(ECC_WorldDynamic);
	const FVector Haut(PointM.X * CmParM, PointM.Y * CmParM, ZRepereCm + SolDessusCm);
	FHitResult Sol;
	if (!Monde->LineTraceSingleByObjectType(Sol, Haut, FVector(Haut.X, Haut.Y, ZRepereCm - SolDessousCm), TypesSol))
	{
		return false;
	}
	// la boîte de la voiture (la plus grande de celle de départ et de celle de la voiture du joueur, un peu agrandie), libre de toute
	// voiture, de tout personnage et de tout obstacle
	FVector DemiVoiture = GetDefault<AHotPointVoiture>()->DemiBoiteCm;
	if (const AHotPointVoiture* VoitureJoueur = Cast<AHotPointVoiture>(Joueur()))
	{
		DemiVoiture = DemiVoiture.ComponentMax(VoitureJoueur->DemiBoiteCm);
	}
	const FQuat Rotation = FRotator(0.0, CapDeg, 0.0).Quaternion();
	const FVector DemiLibre = DemiVoiture + FVector(BoiteMargeCm);
	FCollisionObjectQueryParams Obstacles;
	Obstacles.AddObjectTypesToQuery(ECC_WorldStatic);
	Obstacles.AddObjectTypesToQuery(ECC_WorldDynamic);
	Obstacles.AddObjectTypesToQuery(ECC_PhysicsBody);
	Obstacles.AddObjectTypesToQuery(ECC_Vehicle);
	Obstacles.AddObjectTypesToQuery(ECC_Pawn);
	const FVector CentreLibre = Sol.ImpactPoint + FVector(0.0, 0.0, BoiteBasCm + DemiLibre.Z);
	if (Monde->OverlapAnyTestByObjectType(CentreLibre, Rotation, Obstacles, FCollisionShape::MakeBox(DemiLibre)))
	{
		return false;
	}
	// posée sur ses roues : sous chaque coin de la boîte, le sol est à la hauteur de celui du centre, à une bordure près (BoiteBasCm) ; plus
	// bas, le « sol » trouvé au centre est le dessus d'un obstacle (un muret, le mur du tour) et la voiture y resterait perchée (essai
	// Poursuite.Coincee : une police enfermée, reposée sur un muret de 70 cm, ne bougeait plus)
	for (const double SX : { -1.0, 1.0 })
	{
		for (const double SY : { -1.0, 1.0 })
		{
			const FVector Coin = Rotation.RotateVector(FVector(SX * DemiVoiture.X, SY * DemiVoiture.Y, 0.0));
			const FVector HautCoin(Haut.X + Coin.X, Haut.Y + Coin.Y, Haut.Z);
			FHitResult SolCoin;
			if (!Monde->LineTraceSingleByObjectType(SolCoin, HautCoin, FVector(HautCoin.X, HautCoin.Y, ZRepereCm - SolDessousCm), TypesSol)
				|| SolCoin.ImpactPoint.Z < Sol.ImpactPoint.Z - BoiteBasCm)
			{
				return false;
			}
		}
	}
	const double Hauteur = -GetDefault<AHotPointVoiture>()->GetSolSousCentreLocal().Z;
	OutPlace = FTransform(Rotation, Sol.ImpactPoint + FVector(0.0, 0.0, Hauteur + PoseEnPlusCm));
	return true;
}

bool UHotPointPoursuiteEssai::CapVers(const FVector2D& PointM, const FVector2D& VersM, double& OutCapDeg) const
{
	using namespace HotPointPoursuiteEssaiForme;
	TArray<FVector2D> Chemin;
	if (!FHotPointRuesVille::Ville().Chemin(PointM, VersM, Chemin) || Chemin.Num() < 2)
	{
		return false;
	}
	// le premier point du chemin à 10 m au moins de la place (le dernier, si le chemin est plus court)
	FVector2D Vise = Chemin.Last();
	for (const FVector2D& Point : Chemin)
	{
		if (FVector2D::Distance(Point, PointM) >= CapRegardM)
		{
			Vise = Point;
			break;
		}
	}
	const FVector2D Dir = Vise - PointM;
	if (Dir.IsNearlyZero())
	{
		return false;
	}
	OutCapDeg = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
	return true;
}

TArray<FHotPointZoneInterdite> UHotPointPoursuiteEssai::ZonesDuTour() const
{
	TArray<FHotPointZoneInterdite> Zones;
	const UHotPointTourEssai* Tour = GetWorld() ? GetWorld()->GetSubsystem<UHotPointTourEssai>() : nullptr;
	const FHotPointDefParcours* Def = Tour ? Tour->GetParcours() : nullptr;
	if (!Def)
	{
		return Zones;
	}
	// la forme au sol de chaque obstacle, comme le tour la pose (UHotPointTourEssai::PoserObstacles) : le tremplin part de son bord avant
	// dans le sens de la route ; le mur part du milieu de sa face côté route vers sa droite (épaisseur négative : vers sa gauche)
	for (const FHotPointObstacleParcours& Obstacle : Def->Obstacles)
	{
		FHotPointZoneInterdite Zone;
		Zone.Axe = Obstacle.Sens.GetSafeNormal();
		const FVector2D Droite(-Zone.Axe.Y, Zone.Axe.X);
		if (Obstacle.Type == FHotPointObstacleParcours::EType::Tremplin)
		{
			Zone.CentreM = Obstacle.PositionM + Zone.Axe * (0.5 * Obstacle.LongueurM);
			Zone.DemiTailleM = FVector2D(0.5 * Obstacle.LongueurM, 0.5 * Obstacle.LargeurM);
		}
		else
		{
			Zone.CentreM = Obstacle.PositionM + Droite * (0.5 * Obstacle.LargeurM);
			Zone.DemiTailleM = FVector2D(0.5 * Obstacle.LongueurM, 0.5 * FMath::Abs(Obstacle.LargeurM));
		}
		Zones.Add(Zone);
	}
	return Zones;
}

AHotPointVoiture* UHotPointPoursuiteEssai::PoserIA(FHotPointPiloteIA::EComportement Comportement, const FTransform& Place)
{
	using namespace HotPointPoursuiteEssaiForme;
	UWorld* Monde = GetWorld();
	if (!bActif || !Monde)
	{
		return nullptr;
	}
	const bool bPolice = Comportement == FHotPointPiloteIA::EComportement::Poursuivre;
	// posée comme la voiture du tour : libre (personne n'y monte), sans contrôleur ; son type (la teinte de sa boîte) avant sa partie
	AHotPointVoiture* Voiture = Monde->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Place, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Voiture)
	{
		return nullptr;
	}
	Voiture->bGaree = false;
	Voiture->TypeVoiture = bPolice ? TypePolice : TypeBandit;
	Voiture->FinishSpawning(Place);
	// les IA sont réglées pour la conduite neuve (la même qu'un joueur), quelle que soit la conduite de départ
	Voiture->DefinirModeConduite(EHotPointModeConduite::Poursuite);
	const int32 Rang = bPolice ? NombrePolice() : 0;
	FHotPointIAEssai& IA = IAs.AddDefaulted_GetRef();
	IA.Voiture = Voiture;
	IA.Pilote.Demarrer(Comportement, bPolice ? LignePolice : LigneBandit, Rang);
	IA.Pilote.DefinirZonesInterdites(ZonesDuTour());
	// le pilote tient le volant : le clavier n'est jamais lu, le moteur est allumé
	Voiture->DefinirEntrees(FHotPointEntreesVoiture());
	UE_LOG(LogHotPoint, Display, TEXT("T02p poursuite : %s IA posée (%s, rang %d) en %s m, cap %.0f °"), bPolice ? TEXT("police") : TEXT("bandit"), *Voiture->GetName(), Rang,
		*(Place.GetLocation() / CmParM).ToCompactString(), Place.Rotator().Yaw);
	return Voiture;
}

AHotPointVoiture* UHotPointPoursuiteEssai::AjouterPolice()
{
	using namespace HotPointPoursuiteEssaiForme;
	using namespace HotPointPoursuiteEssaiPrive;
	if (!bActif)
	{
		return nullptr;
	}
	if (NombrePolice() >= PolicesMax)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02p poursuite : déjà %d polices IA (le plus)"), PolicesMax);
		return nullptr;
	}
	const APawn* Pion = Joueur();
	if (!Pion)
	{
		return nullptr;
	}
	const FHotPointRuesVille& Ville = FHotPointRuesVille::Ville();
	const FVector2D Ici = EnMetres(Pion->GetActorLocation());
	const FVector2D Avant = FVector2D(Pion->GetActorForwardVector().X, Pion->GetActorForwardVector().Y).GetSafeNormal();
	const FVector2D Arriere = Avant.IsNearlyZero() ? FVector2D(-1.0, 0.0) : -Avant;
	// les places essayées, dans l'ordre : derrière d'abord, de 60 à 120 m ; une place cachée au joueur (rien entre sa caméra et elle) est
	// prise avant une place vue ; il faut un chemin des rues d'elle au joueur (sinon, elle ne le rejoindrait pas)
	FTransform Vue;
	bool bVue = false;
	for (const double Distance : DistancesPolice)
	{
		for (const double Angle : AnglesPolice)
		{
			FVector2D Point = Ici + Arriere.GetRotated(Angle) * Distance;
			FVector2D Accroche;
			if (!Ville.EstChaussee(Point) && Ville.Accrocher(Point, Accroche))
			{
				Point = Accroche;
			}
			const double DuJoueur = FVector2D::Distance(Point, Ici);
			FTransform Place;
			double Cap = 0.0;
			if (DuJoueur < PoliceMinM || DuJoueur > PoliceMaxM || !Ville.EstChaussee(Point) || Ville.DegagementM(Point) < DegagementPoseM
				|| !CapVers(Point, Ici, Cap) || !PlaceLibre(Point, Pion->GetActorLocation().Z, Cap, Place))
			{
				continue;
			}
			// cachée au joueur ? (la caméra du joueur vers une voiture posée là)
			const APlayerController* Controleur = Cast<APlayerController>(Pion->GetController());
			const FVector Oeil = Controleur && Controleur->PlayerCameraManager ? Controleur->PlayerCameraManager->GetCameraLocation() : Pion->GetActorLocation() + FVector(0.0, 0.0, OeilCm);
			FCollisionQueryParams Requete(SCENE_QUERY_STAT(HotPointPoursuitePose), false, Pion);
			const bool bCachee = GetWorld()->LineTraceTestByChannel(Oeil, Place.GetLocation() + FVector(0.0, 0.0, VueHauteurCm * 0.5), ECC_Visibility, Requete);
			if (bCachee)
			{
				return PoserIA(FHotPointPiloteIA::EComportement::Poursuivre, Place);
			}
			if (!bVue)
			{
				bVue = true;
				Vue = Place;
			}
		}
	}
	if (bVue)
	{
		return PoserIA(FHotPointPiloteIA::EComportement::Poursuivre, Vue);
	}
	UE_LOG(LogHotPoint, Warning, TEXT("T02p poursuite : aucune place libre pour une police IA à %.0f-%.0f m du joueur"), PoliceMinM, PoliceMaxM);
	return nullptr;
}

AHotPointVoiture* UHotPointPoursuiteEssai::AjouterBandit()
{
	using namespace HotPointPoursuiteEssaiForme;
	using namespace HotPointPoursuiteEssaiPrive;
	if (!bActif)
	{
		return nullptr;
	}
	if (AHotPointVoiture* Deja = GetBandit())
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02p poursuite : le bandit IA est déjà là (%s)"), *Deja->GetName());
		return Deja;
	}
	const APawn* Pion = Joueur();
	if (!Pion)
	{
		return nullptr;
	}
	const FHotPointRuesVille& Ville = FHotPointRuesVille::Ville();
	const FVector2D Ici = EnMetres(Pion->GetActorLocation());
	FVector2D Avant = FVector2D(Pion->GetActorForwardVector().X, Pion->GetActorForwardVector().Y).GetSafeNormal();
	if (Avant.IsNearlyZero())
	{
		Avant = FVector2D(1.0, 0.0);
	}
	// 40 m devant le joueur (sinon autour), le nez comme le sien
	const double Cap = FMath::RadiansToDegrees(FMath::Atan2(Avant.Y, Avant.X));
	for (const double Distance : DistancesBandit)
	{
		for (const double Angle : AnglesBandit)
		{
			FVector2D Point = Ici + Avant.GetRotated(Angle) * Distance;
			FVector2D Accroche;
			if (!Ville.EstChaussee(Point) && Ville.Accrocher(Point, Accroche))
			{
				Point = Accroche;
			}
			FTransform Place;
			if (PlaceLibre(Point, Pion->GetActorLocation().Z, Cap, Place))
			{
				return PoserIA(FHotPointPiloteIA::EComportement::Fuir, Place);
			}
		}
	}
	UE_LOG(LogHotPoint, Warning, TEXT("T02p poursuite : aucune place libre pour le bandit IA devant le joueur"));
	return nullptr;
}

void UHotPointPoursuiteEssai::RetirerTout()
{
	int32 Retirees = 0;
	for (FHotPointIAEssai& IA : IAs)
	{
		if (AHotPointVoiture* Voiture = IA.Voiture.Get())
		{
			Voiture->Destroy();
			++Retirees;
		}
	}
	IAs.Reset();
	TempsSaisie = 0.f;
	bSaisie = false;
	UE_LOG(LogHotPoint, Display, TEXT("T02p poursuite : %d IA retirée(s)"), Retirees);
}

bool UHotPointPoursuiteEssai::Reposer(FHotPointIAEssai& IA)
{
	using namespace HotPointPoursuiteEssaiForme;
	using namespace HotPointPoursuiteEssaiPrive;
	AHotPointVoiture* Voiture = IA.Voiture.Get();
	if (!Voiture)
	{
		return false;
	}
	// la case de chaussée libre la plus proche (la voiture occupe sa place : une case sous elle n'est jamais libre), anneau après anneau
	const FVector2D Ici = EnMetres(Voiture->GetActorLocation());
	const FVector2D But = IA.Pilote.ButM();
	for (int32 Anneau = 1; Anneau <= ReposeAnneaux; ++Anneau)
	{
		TArray<FVector2D> Cases;
		for (int32 I = -Anneau; I <= Anneau; ++I)
		{
			for (int32 J = -Anneau; J <= Anneau; ++J)
			{
				if (FMath::Max(FMath::Abs(I), FMath::Abs(J)) == Anneau)
				{
					Cases.Add(Ici + FVector2D(I, J) * ReposePasM);
				}
			}
		}
		Cases.Sort([&Ici](const FVector2D& A, const FVector2D& B) { return FVector2D::DistSquared(A, Ici) < FVector2D::DistSquared(B, Ici); });
		for (const FVector2D& Point : Cases)
		{
			double Cap = Voiture->GetActorRotation().Yaw;
			CapVers(Point, But, Cap);
			FTransform Place;
			if (PlaceLibre(Point, Voiture->GetActorLocation().Z, Cap, Place))
			{
				UE_LOG(LogHotPoint, Display, TEXT("T02p poursuite : %s bloquée depuis %.0f s : reposée en %s m (à %.1f m), cap %.0f °"), *Voiture->GetName(), IA.Pilote.GetLigne().bloque_teleport_s,
					*(Place.GetLocation() / CmParM).ToCompactString(), FVector2D::Distance(Point, Ici), Cap);
				Voiture->Teleporter(Place, 0.f);
				IA.Pilote.Reposee(Maintenant);
				++Reposees;
				return true;
			}
		}
	}
	return false;
}

void UHotPointPoursuiteEssai::Tick(float DeltaTime)
{
	using namespace HotPointPoursuiteEssaiForme;
	Super::Tick(DeltaTime);
	UWorld* Monde = GetWorld();
	if (!bActif || !Monde)
	{
		return;
	}
	const float Avant = Maintenant;
	Maintenant = Monde->GetTimeSeconds();
	APlayerController* Controleur = Monde->GetFirstPlayerController();
	APawn* Pion = Controleur ? Controleur->GetPawn() : nullptr;
	if (Pion && !Ecran.IsValid())
	{
		CreerEcran();
	}

	// les touches du joueur de cette machine (le serveur), à l'appui (F8, B et Suppr sont à la même place en AZERTY et en QWERTY)
	auto Appui = [Controleur](const FKey& Touche, bool& bAvant)
	{
		const bool bBas = Controleur && Controleur->IsInputKeyDown(Touche);
		const bool bAppui = bBas && !bAvant;
		bAvant = bBas;
		return bAppui;
	};
	if (Appui(EKeys::F8, bToucheF8))
	{
		AjouterPolice();
	}
	if (Appui(EKeys::B, bToucheB))
	{
		AjouterBandit();
	}
	if (Appui(EKeys::Delete, bToucheSuppr))
	{
		RetirerTout();
	}

	// les voitures disparues sont oubliées ; la cible des polices : le bandit s'il y en a un, sinon le joueur (sa voiture, ou lui à pied)
	IAs.RemoveAll([](const FHotPointIAEssai& IA) { return !IA.Voiture.IsValid(); });
	AHotPointVoiture* Bandit = GetBandit();
	const AActor* CiblePolice = Bandit ? static_cast<const AActor*>(Bandit) : Pion;
	TArray<FVector> Poursuivants;
	for (const FHotPointIAEssai& IA : IAs)
	{
		if (IA.Pilote.GetComportement() == FHotPointPiloteIA::EComportement::Poursuivre)
		{
			Poursuivants.Add(IA.Voiture->GetActorLocation());
		}
	}
	if (Pion && Bandit)
	{
		// le joueur chasse le bandit lui aussi
		Poursuivants.Add(Pion->GetActorLocation());
	}

	// chaque IA : ce qu'elle voit, sa décision (ses touches, comme un clavier) ; bloquée : reposée, jamais sous les yeux d'un joueur
	for (FHotPointIAEssai& IA : IAs)
	{
		AHotPointVoiture* Voiture = IA.Voiture.Get();
		FHotPointVueIA Vue;
		FHotPointEntreesVoiture Touches;
		if (IA.Pilote.GetComportement() == FHotPointPiloteIA::EComportement::Poursuivre)
		{
			if (CiblePolice)
			{
				Vue.CiblePos = CiblePolice->GetActorLocation();
				Vue.CibleVitesse = CiblePolice->GetVelocity();
				Vue.bCibleVisible = Voit(Voiture, CiblePolice);
				Touches = IA.Pilote.Decider(*Voiture, Vue, Maintenant);
			}
		}
		else
		{
			Vue.PolicesPos = Poursuivants;
			double Proche = TNumericLimits<double>::Max();
			for (const FVector& Police : Poursuivants)
			{
				if (FVector::DistSquared(Police, Voiture->GetActorLocation()) < Proche)
				{
					Proche = FVector::DistSquared(Police, Voiture->GetActorLocation());
					Vue.CiblePos = Police;
				}
			}
			Touches = IA.Pilote.Decider(*Voiture, Vue, Maintenant);
		}
		Voiture->DefinirEntrees(Touches);
		if (IA.Pilote.GetEtat() != IA.EtatAvant)
		{
			UE_LOG(LogHotPoint, Verbose, TEXT("T02p poursuite : %s : %s → %s"), *Voiture->GetName(), FHotPointPiloteIA::NomEtat(IA.EtatAvant), FHotPointPiloteIA::NomEtat(IA.Pilote.GetEtat()));
			IA.EtatAvant = IA.Pilote.GetEtat();
		}
		if (IA.Pilote.VeutEtreReposee() && Maintenant >= IA.ProchaineRepose)
		{
			IA.ProchaineRepose = Maintenant + ReposeReessaiS;
			if (JoueurVoit(Voiture))
			{
				++ReposesRefusees;
				UE_LOG(LogHotPoint, Display, TEXT("T02p poursuite : %s bloquée, mais un joueur la voit à moins de %.0f m : pas de remise"), *Voiture->GetName(), VueJoueurM);
			}
			else if (!Reposer(IA))
			{
				UE_LOG(LogHotPoint, Display, TEXT("T02p poursuite : %s bloquée : aucune case libre où la reposer"), *Voiture->GetName());
			}
		}
	}
	SuivreSaisie(FMath::Max(Maintenant - Avant, 0.f));
}

void UHotPointPoursuiteEssai::SuivreSaisie(float Dt)
{
	using namespace HotPointPoursuiteEssaiForme;
	using namespace HotPointPoursuiteEssaiPrive;
	// la voiture poursuivie : le bandit s'il y en a un, sinon le joueur ; sous 5 km/h, une police à moins de 6 m de bord à bord
	const AHotPointVoiture* Bandit = GetBandit();
	const AActor* Poursuivie = Bandit ? static_cast<const AActor*>(Bandit) : Joueur();
	bool bCondition = false;
	if (Poursuivie && Poursuivie->GetVelocity().Size2D() * KmhParCmS < SaisieKmh)
	{
		for (const AHotPointVoiture* Police : GetPolices())
		{
			bCondition |= DistanceBords(Police, Poursuivie) < SaisieDistanceM * CmParM;
		}
	}
	TempsSaisie = bCondition ? TempsSaisie + Dt : 0.f;
	const bool bAvant = bSaisie;
	bSaisie = TempsSaisie >= SaisieDureeS;
	if (bSaisie && !bAvant)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02p poursuite : %s"), Bandit ? TEXT("BANDIT ARRÊTÉ") : TEXT("TU ES SAISI"));
	}
}

// ============================================================================================================
// Lecture
// ============================================================================================================

int32 UHotPointPoursuiteEssai::NombrePolice() const
{
	return GetPolices().Num();
}

TArray<AHotPointVoiture*> UHotPointPoursuiteEssai::GetPolices() const
{
	TArray<AHotPointVoiture*> Polices;
	for (const FHotPointIAEssai& IA : IAs)
	{
		if (IA.Voiture.IsValid() && IA.Pilote.GetComportement() == FHotPointPiloteIA::EComportement::Poursuivre)
		{
			Polices.Add(IA.Voiture.Get());
		}
	}
	return Polices;
}

AHotPointVoiture* UHotPointPoursuiteEssai::GetBandit() const
{
	for (const FHotPointIAEssai& IA : IAs)
	{
		if (IA.Voiture.IsValid() && IA.Pilote.GetComportement() == FHotPointPiloteIA::EComportement::Fuir)
		{
			return IA.Voiture.Get();
		}
	}
	return nullptr;
}

const FHotPointPiloteIA* UHotPointPoursuiteEssai::GetPilote(const AHotPointVoiture* Voiture) const
{
	for (const FHotPointIAEssai& IA : IAs)
	{
		if (Voiture && IA.Voiture.Get() == Voiture)
		{
			return &IA.Pilote;
		}
	}
	return nullptr;
}

float UHotPointPoursuiteEssai::DistancePoliceProcheM() const
{
	using namespace HotPointPoursuiteEssaiForme;
	const APawn* Pion = Joueur();
	float Proche = -1.f;
	for (const AHotPointVoiture* Police : GetPolices())
	{
		const float Distance = Pion ? static_cast<float>(FVector::Dist(Pion->GetActorLocation(), Police->GetActorLocation()) / CmParM) : -1.f;
		if (Distance >= 0.f && (Proche < 0.f || Distance < Proche))
		{
			Proche = Distance;
		}
	}
	return Proche;
}

float UHotPointPoursuiteEssai::DistanceBanditM() const
{
	using namespace HotPointPoursuiteEssaiForme;
	const APawn* Pion = Joueur();
	const AHotPointVoiture* Bandit = GetBandit();
	return Pion && Bandit ? static_cast<float>(FVector::Dist(Pion->GetActorLocation(), Bandit->GetActorLocation()) / CmParM) : -1.f;
}

// ============================================================================================================
// L'écran (en haut à droite)
// ============================================================================================================

FText UHotPointPoursuiteEssai::TexteEcran() const
{
	const int32 Polices = NombrePolice();
	FString Texte = FString::Printf(TEXT("POURSUITE · police IA : %d"), Polices);
	const float Proche = DistancePoliceProcheM();
	if (Polices > 0 && Proche >= 0.f)
	{
		Texte += FString::Printf(TEXT(" (la plus proche à %.0f m)"), Proche);
	}
	const AHotPointVoiture* Bandit = GetBandit();
	Texte += Bandit ? FString::Printf(TEXT(" · bandit IA à %.0f m"), DistanceBanditM()) : FString(TEXT(" · bandit IA : aucun"));
	Texte += TEXT(" · F8 police · B bandit · Suppr retirer");
	if (bSaisie)
	{
		Texte += Bandit ? TEXT("\nBANDIT ARRÊTÉ") : TEXT("\nTU ES SAISI");
	}
	return FText::FromString(Texte);
}

void UHotPointPoursuiteEssai::CreerEcran()
{
	using namespace HotPointPoursuiteEssaiForme;
	if (Ecran.IsValid() || !GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized())
	{
		return;
	}
	const TWeakObjectPtr<UHotPointPoursuiteEssai> Faible(this);
	Ecran = SNew(SBox).HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0.f, HautEcranPx, 24.f, 0.f)).Visibility(EVisibility::HitTestInvisible)
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.55f)).Padding(FMargin(16.f, 8.f))
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", TaillePolice)).Justification(ETextJustify::Right)
					.Text_Lambda([Faible]() { return Faible.IsValid() ? Faible->TexteEcran() : FText::GetEmpty(); })
			]
		];
	GEngine->GameViewport->AddViewportWidgetContent(Ecran.ToSharedRef(), OrdreEcran);
}

void UHotPointPoursuiteEssai::RetirerEcran()
{
	if (Ecran.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Ecran.ToSharedRef());
	}
	Ecran.Reset();
}
