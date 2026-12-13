// Le tour d'essai de la ville : voir HotPointTourEssai.h

#include "Vehicles/Voiture/HotPointTourEssai.h"
#include "Vehicles/DVK/HotPointCameraRigDVK.h"
#include "Vehicles/DVK/HotPointPresentationDVK.h"
#include "Vehicles/Effets/HotPointCameraPack.h"
#include "Vehicles/Effets/HotPointTracesPneus.h"
#include "Vehicles/Poursuite/HotPointPoursuiteEssai.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Habillage/HotPointHabillage.h"
#include "HotPoint.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextRenderActor.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "DVKHud.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

// 06/12 : le tour de l'ancienne ville (L_Ville, retirée) n'existe plus : piste d'essai locale ou lieu libre

namespace HotPointTourPrive
{
	/** S17 (13/11 au soir) : un lieu libre, pour essayer et photographier la conduite sur n'importe quelle carte (la ville neuve) :
	 *  -HotPointParcours -HotPointParcoursLieu=x,y,z,lacet [cm, cm, cm, degrés] : la voiture du tour y est posée, le nez vers ce lacet ;
	 *  ni portes, ni chrono, ni obstacles (une seule porte, sans poteaux, 25 m devant). Outil de contrôle seulement */
	static FHotPointPorteParcours PorteLibre[1];
	static FHotPointDefParcours DefLibre;

	/** 06/12 : le lieu libre demandé par un essai automatique (UHotPointTourEssai::ForcerLieuPourEssai), avant la ligne de commande */
	static FString LieuForce;

	static bool LireLieuLibre()
	{
		FString Texte = LieuForce;
		if (Texte.IsEmpty() && !FParse::Value(FCommandLine::Get(), TEXT("HotPointParcoursLieu="), Texte, false))
		{
			return false;
		}
		TArray<FString> Nombres;
		Texte.ParseIntoArray(Nombres, TEXT(","));
		if (Nombres.Num() < 4)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("T02z tour : -HotPointParcoursLieu attend x,y,z,lacet (reçu : %s)"), *Texte);
			return false;
		}
		const FVector2D IciM(FCString::Atod(*Nombres[0]) / 100.0, FCString::Atod(*Nombres[1]) / 100.0);
		const double CapRad = FMath::DegreesToRadians(FCString::Atod(*Nombres[3]));
		const FVector2D Sens(FMath::Cos(CapRad), FMath::Sin(CapRad));
		PorteLibre[0] = { IciM + Sens * HotPointParcours::AvantDepartM, Sens, TEXT("LIEU LIBRE"), static_cast<float>(FCString::Atod(*Nombres[2]) / 100.0), 7.f };
		DefLibre = FHotPointDefParcours();
		DefLibre.Portes = PorteLibre;
		return true;
	}

	/** Places essayées si quelque chose gêne au départ [m, le long de la route] */
	const float DecalagesM[] = { 0.f, 8.f, -8.f, 16.f, -16.f };
	/** Poteaux : hauteur, diamètre [cm] ; panneau : hauteur, taille du texte [cm] */
	constexpr float HauteurPoteauCm = 400.f;
	constexpr float DiametrePoteauCm = 50.f;
	constexpr float HauteurPanneauCm = 520.f;
	constexpr float TaillePanneauCm = 150.f;
	/** Le personnage du joueur est posé à gauche de la voiture [cm] */
	constexpr float CotePersonnageCm = 400.f;
	/** La voiture est posée à cette hauteur au-dessus du sol (elle retombe sur ses roues) [cm] */
	constexpr float HauteurPoseCm = 90.f;
	/** Tremplin : épaisseur du bloc sous sa face [cm] */
	constexpr float EpaisseurTremplinCm = 200.f;
	/** Le guide : la porte suivante est cherchée dans ce nombre de points du fil devant la voiture (10 m chacun) */
	constexpr int32 FenetreFil = 40;
	/** Télémétrie : lignes par seconde, écriture du fichier toutes les EcritureS secondes */
	constexpr float LignesParSeconde = 10.f;
	constexpr float EcritureS = 2.f;

	bool bForce = false;

	FString Duree(float S)
	{
		const int32 Minutes = FMath::FloorToInt(S / 60.f);
		return FString::Printf(TEXT("%d:%04.1f"), Minutes, S - 60.f * Minutes);
	}

	FVector Monde(const FVector2D& M, float ZCm)
	{
		return FVector(M.X * 100.f, M.Y * 100.f, ZCm);
	}
}

const FHotPointDefParcours& HotPointParcours::Piste()
{
	static const FHotPointDefParcours Def = []
	{
		// la ligne de départ du circuit de 749 m de la piste (PACK_MAP, MapData/06_DEPARTS_ET_GAMEPLAY/departs_revue/a2_departs.md :
		// BP_RaceStartMetaIndicator « IsStart », x 1019,0 et y −19 209,8 cm, route à −15 174,3 cm, cap 29,4°, route de 11 m) : la voiture
		// est posée 25 m avant, sur la route droite ; le chrono part en passant la ligne et s'arrête en y revenant, tour après tour
		static const float CapRad = FMath::DegreesToRadians(29.4f);
		static const FHotPointPorteParcours Portes[] = {
			{ FVector2D(10.190, -192.098), FVector2D(FMath::Cos(CapRad), FMath::Sin(CapRad)), TEXT("DÉPART / ARRIVÉE"), -151.743f, 7.f },
		};
		FHotPointDefParcours D;
		D.Carte = TEXT("RaceTrackComplex_Master");
		D.Portes = Portes;
		D.bAjouterCiel = true;
		D.bRetournerFaces = true;
		return D;
	}();
	return Def;
}

int32 HotPointParcours::PointProche(const FHotPointDefParcours& Def, const FVector2D& IciM, int32 Depuis)
{
	const int32 Nombre = Def.Fil.Num();
	if (Nombre == 0)
	{
		return -1;
	}
	// autour du dernier point connu d'abord (le fil peut repasser près d'un même carrefour), sinon partout
	auto Chercher = [&](int32 De, int32 A)
	{
		int32 Meilleur = -1;
		double Ecart = TNumericLimits<double>::Max();
		for (int32 K = De; K <= A; ++K)
		{
			const int32 Index = (K % Nombre + Nombre) % Nombre;
			const double Ici = FVector2D::DistSquared(IciM, FVector2D(Def.Fil[Index].X, Def.Fil[Index].Y));
			if (Ici < Ecart)
			{
				Ecart = Ici;
				Meilleur = Index;
			}
		}
		return TPair<int32, double>(Meilleur, Ecart);
	};
	if (Depuis >= 0)
	{
		const TPair<int32, double> Proche = Chercher(Depuis - 5, Depuis + 20);
		if (Proche.Value < 30.0 * 30.0)
		{
			return Proche.Key;
		}
	}
	return Chercher(0, Nombre - 1).Key;
}

// ============================================================================================================
// Le suivi des tours
// ============================================================================================================

bool FHotPointSuiviParcours::Avancer(const FVector2D& IciM, float TempsS, float Kmh)
{
	const TConstArrayView<FHotPointPorteParcours> Liste = Def->Portes;
	const FVector2D Avant = bPrecedente ? Precedente : IciM;
	Precedente = IciM;
	bPrecedente = true;
	// une porte est passée quand la voiture franchit sa ligne dans le sens du tour, entre deux images, près de son milieu
	auto Passe = [&](int32 Index)
	{
		const FHotPointPorteParcours& Porte = Liste[Index];
		const FVector2D Cote(-Porte.Sens.Y, Porte.Sens.X);
		return FVector2D::DotProduct(Avant - Porte.PositionM, Porte.Sens) < 0.0 && FVector2D::DotProduct(IciM - Porte.PositionM, Porte.Sens) >= 0.0
			&& FMath::Abs(FVector2D::DotProduct(IciM - Porte.PositionM, Cote)) < HotPointParcours::RayonPorteM;
	};

	// une seule porte (la piste d'essai) : la même ligne fait le départ et l'arrivée, un tour recommence aussitôt
	const bool bUneSeulePorte = Liste.Num() == 1;

	// le départ lance (ou relance) le tour
	if (Passe(0) && (!bEnCours || (ProchainePorte > 1 && !bUneSeulePorte)))
	{
		bEnCours = true;
		DebutTour = TempsS;
		Passages.Reset();
		Passages.Add(0.f);
		ProchainePorte = 1;
		CourbeMinKmh = 1000.f;
		VitesseMaxKmh = Kmh;
		UE_LOG(LogHotPoint, Display, TEXT("T02z tour : départ du tour %d à %.0f km/h"), Tours.Num() + 1, Kmh);
		return false;
	}
	if (!bEnCours)
	{
		return false;
	}
	VitesseMaxKmh = FMath::Max(VitesseMaxKmh, Kmh);
	if (ProchainePorte == Def->PorteVitesseMin)
	{
		CourbeMinKmh = FMath::Min(CourbeMinKmh, Kmh);
	}
	const int32 Visee = bUneSeulePorte ? 0 : ProchainePorte;
	if (!Passe(Visee))
	{
		return false;
	}
	Passages.Add(TempsS - DebutTour);
	UE_LOG(LogHotPoint, Display, TEXT("T02z tour : porte %d (%s) à %.1f s, %.0f km/h"), Visee, Liste[Visee].Nom, Passages.Last(), Kmh);
	if (!bUneSeulePorte && ++ProchainePorte < Liste.Num())
	{
		return false;
	}
	FHotPointTourParcours Tour;
	Tour.Numero = Tours.Num() + 1;
	Tour.TotalS = Passages.Last();
	for (const FHotPointPartieParcours& Partie : Def->Parties)
	{
		Tour.PartiesS.Add(Passages[Partie.A] - Passages[Partie.De]);
	}
	Tour.CourbeMinKmh = CourbeMinKmh;
	Tour.VitesseMaxKmh = VitesseMaxKmh;
	Tours.Add(Tour);
	bEnCours = false;
	ProchainePorte = 0;
	FString Parties;
	for (int32 Index = 0; Index < Def->Parties.Num() && Index < Tour.PartiesS.Num(); ++Index)
	{
		Parties += FString::Printf(TEXT("%s%s %.1f s"), Index > 0 ? TEXT(", ") : TEXT(""), Def->Parties[Index].Nom, Tour.PartiesS[Index]);
	}
	UE_LOG(LogHotPoint, Display, TEXT("T02z tour : tour %d : %.1f s (%s) ; %s au plus bas %.0f km/h ; au plus vite %.0f km/h"),
		Tour.Numero, Tour.TotalS, *Parties, Def->NomVitesseMin, Tour.CourbeMinKmh, Tour.VitesseMaxKmh);
	if (bUneSeulePorte)
	{
		bEnCours = true;
		DebutTour = TempsS;
		Passages.Reset();
		Passages.Add(0.f);
		ProchainePorte = 1;
		CourbeMinKmh = 1000.f;
		VitesseMaxKmh = Kmh;
	}
	return true;
}

float FHotPointSuiviParcours::Chrono(float TempsS) const
{
	if (bEnCours)
	{
		return TempsS - DebutTour;
	}
	return Tours.Num() > 0 ? Tours.Last().TotalS : 0.f;
}

void FHotPointSuiviParcours::Reprendre()
{
	bEnCours = false;
	ProchainePorte = 0;
	bPrecedente = false;
}

// ============================================================================================================
// Le sous-système
// ============================================================================================================

bool UHotPointTourEssai::EstDemande()
{
	return HotPointTourPrive::bForce || FParse::Param(FCommandLine::Get(), TEXT("HotPointParcours"));
}

void UHotPointTourEssai::ForcerPourEssai(bool bForcer)
{
	HotPointTourPrive::bForce = bForcer;
}

void UHotPointTourEssai::ForcerLieuPourEssai(const FString& XYZLacet)
{
	HotPointTourPrive::LieuForce = XYZLacet;
}

bool UHotPointTourEssai::ShouldCreateSubsystem(UObject* Outer) const
{
	return Super::ShouldCreateSubsystem(Outer) && EstDemande();
}

bool UHotPointTourEssai::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UHotPointTourEssai::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointTourEssai, STATGROUP_Tickables);
}

void UHotPointTourEssai::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() == NM_Client)
	{
		return;
	}
	// S17 (13/11 au soir) : un lieu libre demandé passe avant tout ; et L_VilleNeuve n'est pas L_Ville (son nom la contient)
	const bool bLibre = HotPointTourPrive::LireLieuLibre();
	if (bLibre)
	{
		Def = &HotPointTourPrive::DefLibre;
		UE_LOG(LogHotPoint, Display, TEXT("T02z tour : lieu libre sur %s (porte fictive en %s m, sens %s)"), *InWorld.GetMapName(), *Def->Portes[0].PositionM.ToString(), *Def->Portes[0].Sens.ToString());
	}
	for (const FHotPointDefParcours* Candidat : { &HotPointParcours::Piste() })
	{
		if (!Def && InWorld.GetMapName().Contains(Candidat->Carte) && !InWorld.GetMapName().Contains(TEXT("L_VilleNeuve")))
		{
			Def = Candidat;
			break;
		}
	}
	if (!Def)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("T02z tour : il se pose sur la piste d'essai (RaceTrackComplex_Master) ou en un lieu libre (-HotPointParcoursLieu=x,y,z,lacet) (carte : %s)"), *InWorld.GetMapName());
		return;
	}
	Suivi.Def = Def;
	if (Def->bRetournerFaces)
	{
		RetournerFaces();
	}
	if (!bLibre)
	{
		PoserPortes();
		PoserObstacles();
	}
	if (Def->bAjouterCiel)
	{
		PoserCiel();
	}
	PleinJour();
	bDemarre = true;

	// télémétrie : demandée par le lanceur (HOTPOINT_TELEMETRIE=1) ou la ligne de commande
	if (FPlatformMisc::GetEnvironmentVariable(TEXT("HOTPOINT_TELEMETRIE")) == TEXT("1") || FParse::Param(FCommandLine::Get(), TEXT("HotPointTelemetrie")))
	{
		FichierTelemetrie = FPaths::ProjectSavedDir() / TEXT("Claude/T02z/telemetrie") / FString::Printf(TEXT("tour_%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
		// modele : 1 la conduite neuve (T02p), 0 celle du pack (F7) ; police_ia, dist_police_m : les polices IA de l'outil des poursuites
		// (T02p, tâche 7 ; -1 m : aucune)
		// entree_ancienne (T02u) : 1 l'entrée en glisse d'avant (F6), 0 la progressive
		TamponTelemetrie = TEXT("temps_s,x_m,y_m,kmh,gaz,frein,volant,frein_main,glisse_deg,roues_au_sol,roulis_deg,tangage_deg,porte,tour,regime_rpm,rapport,anti_derapage,freinage_anti_derapage,modele,turbo_pct,lacet_deg_s,police_ia,dist_police_m,entree_ancienne\n");
		UE_LOG(LogHotPoint, Display, TEXT("T02z tour : télémétrie dans %s"), *FichierTelemetrie);
	}
}

void UHotPointTourEssai::Deinitialize()
{
	Telemetrie(true);
	RetirerEcran();
	Super::Deinitialize();
}

void UHotPointTourEssai::PoserPortes()
{
	using namespace HotPointTourPrive;
	UWorld* Carte = GetWorld();
	UStaticMesh* Cylindre = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Matiere = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	const TConstArrayView<FHotPointPorteParcours> Liste = Def->Portes;
	for (int32 Index = 0; Index < Liste.Num(); ++Index)
	{
		const FHotPointPorteParcours& Porte = Liste[Index];
		const float SolCm = Porte.ZM * 100.f;
		const bool bBout = Index == 0 || Index == Liste.Num() - 1;
		const FLinearColor Couleur = bBout ? FLinearColor(0.1f, 0.9f, 0.2f) : FLinearColor(1.f, 0.55f, 0.05f);
		const FVector2D Cote(-Porte.Sens.Y, Porte.Sens.X);
		for (const float Signe : { -1.f, 1.f })
		{
			const FVector Pied = Monde(Porte.PositionM, SolCm + HauteurPoteauCm * 0.5f) + FVector(Cote.X, Cote.Y, 0.0) * (Signe * Porte.DemiLargeurM * 100.f);
			AStaticMeshActor* Poteau = Carte->SpawnActor<AStaticMeshActor>(Pied, FRotator::ZeroRotator);
			if (!Poteau || !Cylindre)
			{
				continue;
			}
			UStaticMeshComponent* Forme = Poteau->GetStaticMeshComponent();
			Forme->SetMobility(EComponentMobility::Movable);
			Forme->SetStaticMesh(Cylindre);
			Forme->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Poteau->SetActorScale3D(FVector(DiametrePoteauCm / 100.f, DiametrePoteauCm / 100.f, HauteurPoteauCm / 100.f));
			if (UMaterialInstanceDynamic* Peinture = Matiere ? UMaterialInstanceDynamic::Create(Matiere, Poteau) : nullptr)
			{
				Peinture->SetVectorParameterValue(TEXT("Color"), Couleur);
				Forme->SetMaterial(0, Peinture);
			}
			Poteau->Tags.Add(TEXT("HotPointParcours"));
		}
		// le panneau, tourné vers la voiture qui arrive
		const FRotator VersLaVoiture(0.f, FMath::RadiansToDegrees(FMath::Atan2(-Porte.Sens.Y, -Porte.Sens.X)), 0.f);
		if (ATextRenderActor* Panneau = Carte->SpawnActor<ATextRenderActor>(Monde(Porte.PositionM, SolCm + HauteurPanneauCm), VersLaVoiture))
		{
			UTextRenderComponent* Texte = Panneau->GetTextRender();
			Texte->SetText(FText::FromString(FString::Printf(TEXT("%d · %s"), Index, Porte.Nom)));
			Texte->SetWorldSize(TaillePanneauCm);
			Texte->SetHorizontalAlignment(EHTA_Center);
			Texte->SetTextRenderColor(Couleur.ToFColor(true));
			Panneau->Tags.Add(TEXT("HotPointParcours"));
		}
	}
	UE_LOG(LogHotPoint, Display, TEXT("T02z tour : %d portes posées sur %s"), Liste.Num(), *Carte->GetMapName());
}

void UHotPointTourEssai::PoserObstacles()
{
	using namespace HotPointTourPrive;
	UWorld* Carte = GetWorld();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Matiere = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cube)
	{
		return;
	}
	for (const FHotPointObstacleParcours& O : Def->Obstacles)
	{
		const bool bTremplin = O.Type == FHotPointObstacleParcours::EType::Tremplin;
		const FVector Avant(O.Sens.X, O.Sens.Y, 0.0);
		const float LongueurCm = O.LongueurM * 100.f;
		FRotator Rotation(0.f, FMath::RadiansToDegrees(FMath::Atan2(O.Sens.Y, O.Sens.X)), 0.f);
		FVector Centre;
		FVector Taille;
		FLinearColor Couleur;
		if (bTremplin)
		{
			// un bloc penché : sa face du dessus monte de la route (bord avant 2 cm sous la route) jusqu'à HauteurM au bout
			const float PenteRad = FMath::Asin(FMath::Clamp(O.HauteurM / O.LongueurM, 0.f, 0.5f));
			Rotation.Pitch = FMath::RadiansToDegrees(PenteRad);
			const float DemiL = LongueurCm * 0.5f;
			const float DemiE = EpaisseurTremplinCm * 0.5f;
			// bord avant du dessus, dans le repère du bloc (-DemiL, +DemiE), une fois le bloc penché
			const float AvantX = -DemiL * FMath::Cos(PenteRad) - DemiE * FMath::Sin(PenteRad);
			const float AvantZ = -DemiL * FMath::Sin(PenteRad) + DemiE * FMath::Cos(PenteRad);
			Centre = Monde(O.PositionM, O.ZM * 100.f - 2.f) - Avant * AvantX - FVector(0.0, 0.0, AvantZ);
			Taille = FVector(LongueurCm, O.LargeurM * 100.f, EpaisseurTremplinCm) / 100.f;
			Couleur = FLinearColor(0.95f, 0.85f, 0.1f);
		}
		else
		{
			// un mur droit le long de la route : PositionM est le milieu de sa face côté route ; LargeurM, son épaisseur vers la
			// droite du sens de la route (négative : un mur à gauche)
			const FVector Droite(-O.Sens.Y, O.Sens.X, 0.0);
			const float EpaisseurCm = O.LargeurM * 100.f;
			Centre = Monde(O.PositionM, O.ZM * 100.f + O.HauteurM * 50.f) + Droite * (EpaisseurCm * 0.5f);
			Taille = FVector(LongueurCm, FMath::Abs(EpaisseurCm), O.HauteurM * 100.f) / 100.f;
			Couleur = FLinearColor(0.55f, 0.55f, 0.58f);
		}
		AStaticMeshActor* Bloc = Carte->SpawnActor<AStaticMeshActor>(Centre, Rotation);
		if (!Bloc)
		{
			continue;
		}
		UStaticMeshComponent* Forme = Bloc->GetStaticMeshComponent();
		Forme->SetMobility(EComponentMobility::Movable);
		Forme->SetStaticMesh(Cube);
		Forme->SetCollisionProfileName(TEXT("BlockAll"));
		Bloc->SetActorScale3D(Taille);
		if (UMaterialInstanceDynamic* Peinture = Matiere ? UMaterialInstanceDynamic::Create(Matiere, Bloc) : nullptr)
		{
			Peinture->SetVectorParameterValue(TEXT("Color"), Couleur);
			Forme->SetMaterial(0, Peinture);
		}
		Bloc->Tags.Add(TEXT("HotPointParcours"));
		Bloc->Tags.Add(bTremplin ? TEXT("HotPointTremplin") : TEXT("HotPointMur"));
		UE_LOG(LogHotPoint, Display, TEXT("T02z tour : %s posé en %s (%.0f m de long, %.1f m de haut)"), bTremplin ? TEXT("tremplin") : TEXT("mur"),
			*Centre.ToCompactString(), O.LongueurM, O.HauteurM);
	}
}

void UHotPointTourEssai::RetournerFaces()
{
	static const FName Fait(TEXT("HotPointFacesRetournees"));
	int32 Nombre = 0;
	for (TActorIterator<AActor> Acteur(GetWorld()); Acteur; ++Acteur)
	{
		if (Acteur->Tags.Contains(TEXT("HotPointParcours")) || Acteur->IsA<APawn>())
		{
			continue;
		}
		TInlineComponentArray<UStaticMeshComponent*> Maillages(*Acteur);
		for (UStaticMeshComponent* Maillage : Maillages)
		{
			if (Maillage->ComponentHasTag(Fait))
			{
				continue;
			}
			Maillage->SetReverseCulling(!Maillage->IsReverseCulling());
			Maillage->ComponentTags.Add(Fait);
			++Nombre;
		}
	}
	if (Nombre > 0)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02z tour : %d maillages de la carte retournés (triangles importés à l'envers)"), Nombre);
	}
}

void UHotPointTourEssai::PleinJour()
{
	UWorld* Carte = GetWorld();
	if (bPleinJourFait || !Carte || !FParse::Param(FCommandLine::Get(), TEXT("HotPointPleinJour")))
	{
		return;
	}
	// le soleil à 55° au-dessus de l'horizon, venant de l'avant-droite du départ (ombres courtes, façades éclairées). Tous les composants
	// de lumière directionnelle de la carte (un ciel de pack les porte dans son propre acteur) ; la carte se charge par morceaux : on
	// réessaie à chaque image jusqu'à en trouver un, 20 s au plus.
	// S17 (13/11, session chef : « l'image est sombre ») : un vrai plein jour. Le soleil blanc chaud et franc, la lumière du ciel reprise
	// en direct et renforcée (elle remplit les ombres des rues), la brume allégée ; les valeurs d'avant sont écrites au journal
	const FRotator Midi(-55.f, 35.f, 0.f);
	constexpr float SoleilLux = 9.f, CielIntensite = 2.2f, BrumeDensiteMax = 0.004f;
	int32 Soleils = 0;
	FString Noms;
	for (TActorIterator<AActor> Iterateur(Carte); Iterateur; ++Iterateur)
	{
		TInlineComponentArray<UDirectionalLightComponent*> Lumieres(*Iterateur);
		for (UDirectionalLightComponent* Lumiere : Lumieres)
		{
			Noms += FString::Printf(TEXT("%s (avant : %.2f, %s) "), *Iterateur->GetName(), Lumiere->Intensity, *Lumiere->GetLightColor().ToString());
			Lumiere->SetMobility(EComponentMobility::Movable);
			Lumiere->SetWorldRotation(Midi);
			Lumiere->SetUseTemperature(false);
			Lumiere->SetLightColor(FLinearColor(1.f, 0.96f, 0.9f));
			Lumiere->SetIntensity(FMath::Max(Lumiere->Intensity, SoleilLux));
			++Soleils;
		}
	}
	if (Soleils == 0 && Carte->GetTimeSeconds() < 20.f)
	{
		return;
	}
	bPleinJourFait = true;
	FString Ciels, Brumes;
	for (TActorIterator<AActor> Iterateur(Carte); Iterateur; ++Iterateur)
	{
		TInlineComponentArray<USkyLightComponent*> LumieresCiel(*Iterateur);
		for (USkyLightComponent* Capture : LumieresCiel)
		{
			Ciels += FString::Printf(TEXT("%s (avant : %.2f, direct %d, source %d) "), *Iterateur->GetName(), Capture->Intensity, Capture->bRealTimeCapture ? 1 : 0, static_cast<int32>(Capture->SourceType.GetValue()));
			Capture->SetMobility(EComponentMobility::Movable);
			Capture->bRealTimeCapture = true;
			Capture->SetIntensity(FMath::Max(Capture->Intensity, CielIntensite));
			Capture->MarkRenderStateDirty();
			Capture->RecaptureSky();
		}
		TInlineComponentArray<UExponentialHeightFogComponent*> Brouillards(*Iterateur);
		for (UExponentialHeightFogComponent* Brume : Brouillards)
		{
			Brumes += FString::Printf(TEXT("%s (avant : %.4f) "), *Iterateur->GetName(), Brume->FogDensity);
			Brume->SetMobility(EComponentMobility::Movable);
			Brume->SetFogDensity(FMath::Min(Brume->FogDensity, BrumeDensiteMax));
		}
	}
	UE_LOG(LogHotPoint, Display, TEXT("T02z tour : plein jour : %d soleil(s) à 55° : %s; ciel : %s; brume : %s"), Soleils, *Noms, *Ciels, *Brumes);
}

void UHotPointTourEssai::PoserCiel()
{
	UWorld* Carte = GetWorld();
	if (TActorIterator<ADirectionalLight>(Carte))
	{
		return;
	}
	// marqués comme le reste de ce que l'outil pose (RetournerFaces ne les touche pas)
	auto Marquer = [](AActor* Pose) { Pose->Tags.Add(TEXT("HotPointParcours")); };
	// à la hauteur de la route du départ : le sol du ciel et la brume
	const FVector Sol(0.f, 0.f, Def->Portes[0].ZM * 100.f);
	const FTransform PlaceSoleil(FRotator(-40.f, 30.f, 0.f), Sol);
	if (ADirectionalLight* Soleil = Carte->SpawnActorDeferred<ADirectionalLight>(ADirectionalLight::StaticClass(), PlaceSoleil))
	{
		Soleil->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		if (UDirectionalLightComponent* Lumiere = Cast<UDirectionalLightComponent>(Soleil->GetLightComponent()))
		{
			Lumiere->SetAtmosphereSunLight(true);
		}
		Marquer(Soleil);
		Soleil->FinishSpawning(PlaceSoleil);
	}
	if (ASkyAtmosphere* Ciel = Carte->SpawnActorDeferred<ASkyAtmosphere>(ASkyAtmosphere::StaticClass(), FTransform(Sol)))
	{
		// le sol de la planète du ciel à la hauteur de la route (la piste est 150 m sous l'origine) ; le composant est déjà inscrit
		// au rendu : il est refait avec ce réglage
		Ciel->GetComponent()->TransformMode = ESkyAtmosphereTransformMode::PlanetTopAtComponentTransform;
		Ciel->GetComponent()->MarkRenderStateDirty();
		Marquer(Ciel);
		Ciel->FinishSpawning(FTransform(Sol));
	}
	if (ASkyLight* LumiereCiel = Carte->SpawnActorDeferred<ASkyLight>(ASkyLight::StaticClass(), FTransform(Sol)))
	{
		USkyLightComponent* Capture = LumiereCiel->GetLightComponent();
		Capture->SetMobility(EComponentMobility::Movable);
		Capture->bRealTimeCapture = true;
		Capture->MarkRenderStateDirty();
		Marquer(LumiereCiel);
		LumiereCiel->FinishSpawning(FTransform(Sol));
		Capture->RecaptureSky();
	}
	if (AExponentialHeightFog* Brume = Carte->SpawnActorDeferred<AExponentialHeightFog>(AExponentialHeightFog::StaticClass(), FTransform(Sol)))
	{
		Brume->GetComponent()->SetMobility(EComponentMobility::Movable);
		Marquer(Brume);
		Brume->FinishSpawning(FTransform(Sol));
	}
	UE_LOG(LogHotPoint, Display, TEXT("T02z tour : soleil, ciel, lumière du ciel et brume posés (la carte n'en avait pas)"));
}

void UHotPointTourEssai::PoserVoiture(APawn* Personnage)
{
	using namespace HotPointTourPrive;
	bVoiturePosee = true;
	UWorld* Carte = GetWorld();
	// les maillages des niveaux arrivés après le début de la partie
	if (Def->bRetournerFaces)
	{
		RetournerFaces();
	}

	// la première place libre avant la porte de départ, sur la route
	const FHotPointPorteParcours& Porte = Def->Portes[0];
	const FRotator Cap(0.f, FMath::RadiansToDegrees(FMath::Atan2(Porte.Sens.Y, Porte.Sens.X)), 0.f);
	FCollisionObjectQueryParams Obstacles;
	Obstacles.AddObjectTypesToQuery(ECC_WorldDynamic);
	Obstacles.AddObjectTypesToQuery(ECC_PhysicsBody);
	Obstacles.AddObjectTypesToQuery(ECC_Vehicle);
	FCollisionQueryParams Parametres(SCENE_QUERY_STAT(HotPointTourEssai), false, Personnage);
	bool bLibre = false;
	FVector Position = FVector::ZeroVector;
	for (const float Decalage : DecalagesM)
	{
		const FVector Candidate = Monde(Porte.PositionM - Porte.Sens * (HotPointParcours::AvantDepartM + Decalage), Porte.ZM * 100.f);
		FHitResult Sol;
		// lieu libre : l'altitude donnée peut être approchée, le sol est cherché de plus haut
		const float AuDessusCm = Def == &DefLibre ? 3000.f : 500.f;
		if (!Carte->LineTraceSingleByChannel(Sol, Candidate + FVector(0.f, 0.f, AuDessusCm), Candidate - FVector(0.f, 0.f, 2000.f), ECC_Visibility, Parametres))
		{
			continue;
		}
		if (Carte->OverlapAnyTestByObjectType(Sol.ImpactPoint + FVector(0.f, 0.f, 100.f), Cap.Quaternion(), Obstacles, FCollisionShape::MakeBox(FVector(260.f, 120.f, 70.f)), Parametres))
		{
			continue;
		}
		bLibre = true;
		Position = Sol.ImpactPoint + FVector(0.f, 0.f, HauteurPoseCm);
		break;
	}
	if (!bLibre)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("T02z tour : pas de place libre au départ"));
		return;
	}
	PlaceDepart = FTransform(Cap, Position);
	AHotPointVoiture* Posee = Carte->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), PlaceDepart, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Posee)
	{
		return;
	}
	// libre (E — Monter), jamais prise en main automatiquement (CLAUDE.md) : le joueur monte lui-même
	Posee->bGaree = false;
	Posee->FinishSpawning(PlaceDepart);
	// S17 (12/11, session chef et S2) : la voiture de l'essai du créateur part rouge (la première peinture de famille « rouge » de
	// Data/Peintures.csv, tenu par S2 ; aucune : la peinture tirée par le serveur)
	const TArray<FHotPointPeinture> Peintures = HotPointHabillage::Peintures(Posee->GetNomCarrosserie());
	for (int32 Index = 0; Index < Peintures.Num() && Index < 256; ++Index)
	{
		if (Peintures[Index].Famille == TEXT("rouge"))
		{
			const bool bPosee = Posee->DefinirHabillage(static_cast<uint8>(Index), false);
			UE_LOG(LogHotPoint, Display, TEXT("T02z tour : peinture de départ %s (%s) : %s"), *Peintures[Index].Nom, *Posee->GetNomCarrosserie(), bPosee ? TEXT("posée") : TEXT("REFUSÉE"));
			break;
		}
	}
	Voiture = Posee;
	PoserPersonnage(Personnage);
	TempsPose = Carte->GetTimeSeconds();
	UE_LOG(LogHotPoint, Display, TEXT("T02z tour : voiture posée au départ en %s"), *Position.ToCompactString());
}

void UHotPointTourEssai::PoserPersonnage(APawn* Personnage)
{
	using namespace HotPointTourPrive;
	if (!Personnage || Personnage->IsA<AHotPointVoiture>())
	{
		return;
	}
	const FRotator Cap(0.f, PlaceDepart.Rotator().Yaw, 0.f);
	const FVector Gauche = -FRotationMatrix(Cap).GetUnitAxis(EAxis::Y);
	const bool bPose = Personnage->TeleportTo(PlaceDepart.GetLocation() + Gauche * CotePersonnageCm + FVector(0.f, 0.f, 30.f), Cap);
	if (AController* Controleur = Personnage->GetController())
	{
		Controleur->SetControlRotation(Cap);
	}
	UE_LOG(LogHotPoint, Display, TEXT("T02z tour : personnage %s à côté de la voiture (%s)"), bPose ? TEXT("posé") : TEXT("NON posé"),
		*Personnage->GetActorLocation().ToCompactString());
}

void UHotPointTourEssai::Retour()
{
	UWorld* Carte = GetWorld();
	APlayerController* Joueur = Carte ? Carte->GetFirstPlayerController() : nullptr;
	APawn* Pion = Joueur ? Joueur->GetPawn() : nullptr;
	AHotPointVoiture* Car = Voiture.Get();
	if (!bVoiturePosee || !Car)
	{
		return;
	}
	// au volant : la voiture (et son conducteur, assis dedans) est reposée au départ ; à pied : la voiture, puis le personnage à côté
	const bool bAuVolantIci = Pion == Car;
	Car->Teleporter(PlaceDepart, 0.f);
	// T02q : la vue du pack repart de zéro à la place du départ (le bras ne balance pas depuis l'ancien cap, même pour un petit saut)
	if (UHotPointCameraPack* Pack = CameraPack.Get())
	{
		Pack->Recaler();
	}
	if (!bAuVolantIci)
	{
		PoserPersonnage(Pion);
	}
	Suivi.Reprendre();
	PointFil = -1;
	++Retours;
	UE_LOG(LogHotPoint, Display, TEXT("T02z tour : touche R (%s) : retour au départ n° %d"), bAuVolantIci ? TEXT("au volant") : TEXT("à pied"), Retours);
}

void UHotPointTourEssai::PhotoBoost(APlayerController* Joueur, APawn* Pion)
{
	// S17 (règle de la session chef du 12/11 : un lanceur n'est prêt qu'après une photo du vrai lanceur, vue par la session) :
	// -HotPointParcoursPhotoBoost=<préfixe> : 6 s après la pose, le joueur monte (photo du départ à 7,6 s) ; 8 s : gaz tout droit ;
	// 9,5 à 11,3 s : turbo (3 photos) ; frein jusqu'à 13,1 s ; puis volant à droite 0,5 s avec Espace (le drift est lancé) et gaz seul,
	// volant au milieu (drift tenu, 3 photos). Avec -HotPointParcoursPhotoVirage en plus : le même virage SANS Espace, volant tenu 1,2 s
	// (un virage à 90° pris vite). À la fin, le clavier rendu et le jeu fermé. Outil de contrôle seulement : rien sans l'option
	FString Prefixe;
	AHotPointVoiture* Car = Voiture.Get();
	static const float Instants[7] = { 7.6f, 9.9f, 10.6f, 11.2f, 13.75f, 14.1f, 14.5f };
	static const TCHAR* NomsDrift[7] = { TEXT("0_depart"), TEXT("1_turbo_depart"), TEXT("2_turbo"), TEXT("3_turbo_vite"), TEXT("4_drift"), TEXT("5_drift"), TEXT("6_drift_tenu") };
	static const TCHAR* NomsVirage[7] = { TEXT("0_depart"), TEXT("1_turbo_depart"), TEXT("2_turbo"), TEXT("3_turbo_vite"), TEXT("4_virage"), TEXT("5_virage"), TEXT("6_virage_sortie") };
	constexpr int32 NombrePhotos = 7;
	constexpr float Fin = 14.9f;
	if (PhotosBoost > NombrePhotos || !Car || !FParse::Value(FCommandLine::Get(), TEXT("HotPointParcoursPhotoBoost="), Prefixe))
	{
		return;
	}
	const bool bVirage = FParse::Param(FCommandLine::Get(), TEXT("HotPointParcoursPhotoVirage"));
	const float T = Maintenant - TempsPose;
	if (T > 6.f && Pion && Pion != Car)
	{
		if (AHotPointPersonnage* Personnage = Cast<AHotPointPersonnage>(Pion))
		{
			Personnage->MonterDans(Car);
		}
	}
	if (T > 8.f && T < Fin)
	{
		FHotPointEntreesVoiture Touches;
		const bool bFreine = T > 11.3f && T < 13.1f;
		const bool bLance = T >= 13.1f && T < (bVirage ? 14.3f : 13.6f);
		Touches.Gaz = bFreine ? 0.f : 1.f;
		// freine jusqu'à 75 km/h, pas plus bas
		Touches.Frein = bFreine && Car->GetVitesseSolKmh() > 75.f ? 1.f : 0.f;
		Touches.Volant = bLance ? 1.f : 0.f;
		Touches.bFreinMain = bLance && !bVirage;
		Touches.bNitro = T > 9.5f && T < 11.3f;
		Car->DefinirEntrees(Touches);
	}
	if (PhotosBoost < NombrePhotos && T > Instants[PhotosBoost])
	{
		const FString Fichier = FString::Printf(TEXT("%s_%s.png"), *Prefixe, (bVirage ? NomsVirage : NomsDrift)[PhotosBoost]);
		FScreenshotRequest::RequestScreenshot(Fichier, true, false);
		const FHotPointMesuresPoursuite& Mesures = Car->GetConduitePoursuite().Mesures();
		UE_LOG(LogHotPoint, Display, TEXT("S17 photo du lanceur : %s (%.1f km/h, glisse %.1f °, lacet %.0f °/s, drift %s, turbo %s, au volant %s)"), *Fichier, Car->GetVitesseSolKmh(), Car->GetGlisseDeg(),
			Car->GetLacetDegS(), Mesures.bDrift ? TEXT("oui") : TEXT("non"), Car->GetTableau().bTurbo ? TEXT("oui") : TEXT("non"), Joueur && Joueur->GetPawn() == Car ? TEXT("oui") : TEXT("NON"));
		++PhotosBoost;
	}
	else if (PhotosBoost == NombrePhotos && T > Fin)
	{
		++PhotosBoost;
		Car->RendreLeClavier();
		UE_LOG(LogHotPoint, Display, TEXT("S17 photo du lanceur : fini, le jeu se ferme"));
		FPlatformMisc::RequestExit(false, TEXT("S17 photo du lanceur"));
	}
}

void UHotPointTourEssai::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bDemarre)
	{
		return;
	}
	UWorld* Carte = GetWorld();
	APlayerController* Joueur = Carte ? Carte->GetFirstPlayerController() : nullptr;
	APawn* Pion = Joueur ? Joueur->GetPawn() : nullptr;
	if (!bVoiturePosee)
	{
		// le joueur est en jeu (la caméra le suit) : la voiture au départ, lui à côté
		if (Pion && Joueur->GetViewTarget() == Pion)
		{
			PoserVoiture(Pion);
			CreerEcran();
		}
		return;
	}
	Maintenant = Carte->GetTimeSeconds();
	// vérification de l'outil (-HotPointParcoursPhoto=<fichier.png>) : une photo du jeu 8 s après la pose, le regard du joueur à pied
	// tourné vers la voiture (le temps que la ville finisse de charger)
	FString Photo;
	if (!bPhotoPrise && FParse::Value(FCommandLine::Get(), TEXT("HotPointParcoursPhoto="), Photo))
	{
		if (Joueur && Pion && Voiture.IsValid() && Pion != Voiture.Get() && Maintenant - TempsPose > 6.f)
		{
			Joueur->SetControlRotation((Voiture->GetActorLocation() - Pion->GetPawnViewLocation()).Rotation());
		}
		if (Maintenant - TempsPose > 8.f)
		{
			bPhotoPrise = true;
			FScreenshotRequest::RequestScreenshot(Photo, true, false);
			UE_LOG(LogHotPoint, Display, TEXT("T02z tour : photo demandée (%s)"), *Photo);
		}
	}
	PleinJour();
	PhotoBoost(Joueur, Pion);
	// touche R : retour au départ, à l'appui
	const bool bR = Joueur && Joueur->IsInputKeyDown(EKeys::R);
	if (bR && !bToucheR)
	{
		Retour();
	}
	bToucheR = bR;
	Menu(Joueur);
	Cameras(Joueur);
	ToucheEffets(Joueur);
	CameraDVK(Joueur);
	EcranDVK(Joueur);

	// le chrono suit la voiture du tour quand le joueur la conduit
	AHotPointVoiture* Car = Voiture.Get();
	bAuVolant = Car && Pion == Car;
	if (!bAuVolant)
	{
		// à pied : le franchissement des portes reprend quand le joueur reconduit la voiture
		Suivi.bPrecedente = false;
		Telemetrie(false);
		return;
	}
	const FVector Position = Car->GetActorLocation();
	PointFil = HotPointParcours::PointProche(*Def, FVector2D(Position.X / 100.0, Position.Y / 100.0), PointFil);
	Suivi.Avancer(FVector2D(Position.X / 100.0, Position.Y / 100.0), Maintenant, Car->GetVitesseSolKmh());
	Telemetrie(false);
}

void UHotPointTourEssai::Telemetrie(bool bForcerEcriture)
{
	using namespace HotPointTourPrive;
	if (FichierTelemetrie.IsEmpty())
	{
		return;
	}
	const AHotPointVoiture* Car = Voiture.Get();
	if (Car && bAuVolant && Maintenant >= ProchaineLigne)
	{
		ProchaineLigne = Maintenant + 1.f / LignesParSeconde;
		const FVector Ici = Car->GetActorLocation() / 100.0;
		const FHotPointEntreesVoiture& E = Car->GetEntrees();
		const UHotPointPoursuiteEssai* Poursuite = GetWorld()->GetSubsystem<UHotPointPoursuiteEssai>();
		TamponTelemetrie += FString::Printf(TEXT("%.2f,%.2f,%.2f,%.1f,%.2f,%.2f,%.2f,%d,%.1f,%d,%.1f,%.1f,%d,%d,%.0f,%d,%d,%.2f,%d,%.0f,%.1f,%d,%.1f,%d\n"), Maintenant, Ici.X, Ici.Y,
			Car->GetVitesseKmh(), E.Gaz, E.Frein, E.Volant, E.bFreinMain ? 1 : 0, Car->GetGlisseDeg(), Car->GetRouesAuSol(),
			Car->GetPencheDeg().X, Car->GetPencheDeg().Y, Suivi.bEnCours ? Suivi.ProchainePorte : -1, Suivi.Tours.Num() + 1, Car->GetRegime(), Car->GetRapport(),
			Car->GetAntiDerapage() ? 1 : 0, Car->GetEsc(), Car->GetModeConduite() == EHotPointModeConduite::Poursuite ? 1 : 0, Car->GetTurbo01() * 100.f,
			Car->GetLacetDegS(), Poursuite ? Poursuite->NombrePolice() : 0, Poursuite ? Poursuite->DistancePoliceProcheM() : -1.f, Car->GetEntreeGlisseAncienne() ? 1 : 0);
	}
	if ((bForcerEcriture || Maintenant >= ProchaineEcriture) && !TamponTelemetrie.IsEmpty())
	{
		ProchaineEcriture = Maintenant + EcritureS;
		FFileHelper::SaveStringToFile(TamponTelemetrie, *FichierTelemetrie, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
		TamponTelemetrie.Reset();
	}
}

// ============================================================================================================
// L'écran
// ============================================================================================================

FString UHotPointTourEssai::Guide() const
{
	const AHotPointVoiture* Car = Voiture.Get();
	if (!Def || Def->Fil.Num() == 0 || !Car || !bAuVolant || PointFil < 0)
	{
		return FString();
	}
	// la porte attendue, et son point sur le fil (le premier point du fil, devant, à moins de 15 m d'elle)
	const FHotPointPorteParcours& Porte = Def->Portes[Suivi.ProchainePorte];
	int32 Cible = -1;
	for (int32 K = 0; K <= HotPointTourPrive::FenetreFil; ++K)
	{
		const int32 Index = (PointFil + K) % Def->Fil.Num();
		if (FVector2D::Distance(FVector2D(Def->Fil[Index].X, Def->Fil[Index].Y), Porte.PositionM) < 15.0)
		{
			Cible = Index;
			break;
		}
	}
	// le cap à suivre : vers le point du fil 30 m devant ; la distance : par le fil jusqu'à la porte, sinon à vol d'oiseau
	const FVector Ici = Car->GetActorLocation() / 100.0;
	const FVector& Devant = Def->Fil[(PointFil + 3) % Def->Fil.Num()];
	const FVector2D VersDevant = FVector2D(Devant.X - Ici.X, Devant.Y - Ici.Y).GetSafeNormal();
	const FVector Nez = Car->GetActorForwardVector();
	const float AngleDeg = FMath::RadiansToDegrees(FMath::Atan2(Nez.X * VersDevant.Y - Nez.Y * VersDevant.X, Nez.X * VersDevant.X + Nez.Y * VersDevant.Y));
	const TCHAR* Fleche = FMath::Abs(AngleDeg) < 20.f ? TEXT("tout droit") : FMath::Abs(AngleDeg) > 120.f ? TEXT("DEMI-TOUR")
		: AngleDeg > 0.f ? (AngleDeg > 60.f ? TEXT("À DROITE") : TEXT("un peu à droite")) : (AngleDeg < -60.f ? TEXT("À GAUCHE") : TEXT("un peu à gauche"));
	const float DistanceM = Cible >= 0 ? 10.f * ((Cible - PointFil + Def->Fil.Num()) % Def->Fil.Num())
		: static_cast<float>(FVector2D::Distance(FVector2D(Ici.X, Ici.Y), Porte.PositionM));
	return FString::Printf(TEXT("\n» %s   ·   porte %d à %.0f m"), Fleche, Suivi.ProchainePorte, DistanceM);
}

FText UHotPointTourEssai::TexteEcran() const
{
	using namespace HotPointTourPrive;
	if (!Def)
	{
		return FText::GetEmpty();
	}
	const TConstArrayView<FHotPointPorteParcours> Liste = Def->Portes;
	const AHotPointVoiture* Car = Voiture.Get();
	// F7 : la conduite neuve (T02p) ou celle du pack ; le menu des voitures (Tab) et l'anti-dérapage (F6) sont ceux du pack
	const bool bPack = Car && Car->GetModeConduite() == EHotPointModeConduite::Pack;
	FString Texte = FString::Printf(TEXT("TOUR %d · R : retour au départ · F7 : conduite %s"), Suivi.Tours.Num() + 1, bPack ? TEXT("PACK") : TEXT("NEUVE"));
	if (bPack)
	{
		Texte += TEXT(" · Tab : choisir la voiture");
	}
	// C : les caméras du pack (T02q), la vue en service
	const UHotPointCameraPack* Pack = CameraPack.Get();
	Texte += FString::Printf(TEXT(" · C : caméra (%s)"), Pack ? Pack->GetNomVue() : HotPointCameraPackCalcul::NomVue(EHotPointVueCamera::VingtSurVingt));
	// H : les effets du pack (T02q), en marche ou à l'arrêt
	const UHotPointTracesPneus* Effets = UHotPointTracesPneus::Get(this);
	Texte += FString::Printf(TEXT(" · H : effets %s"), !Effets || Effets->EffetsEnService() ? TEXT("OUI") : TEXT("NON"));
	// K : le rig de caméra du PluginPackage (T02s), la vue en service ; J : l'écran du pack (T02s)
	const UHotPointCameraRigDVK* Rig = CameraRigDVK.Get();
	Texte += FString::Printf(TEXT(" · K : caméra DVK (%s) · J : écran DVK (%s)"), Rig ? Rig->GetNomMode() : TEXT("arrêt"), bEcranDVK ? TEXT("oui") : TEXT("non"));
	if (Car && Car->EstVoitureValide())
	{
		Texte += FString::Printf(TEXT("   ·   %s"), *Car->GetInfoVoiture().Nom);
		if (bPack)
		{
			Texte += FString::Printf(TEXT("   ·   F6 : anti-dérapage %s"), Car->GetAntiDerapage() ? TEXT("OUI") : TEXT("NON"));
		}
		else
		{
			// T02u : l'entrée en glisse de la conduite neuve
			Texte += FString::Printf(TEXT("   ·   F6 : entrée en glisse %s"), Car->GetEntreeGlisseAncienne() ? TEXT("D'AVANT") : TEXT("PROGRESSIVE"));
		}
	}
	// la vitesse : sur le tableau de bord de la voiture, en bas à droite (AHotPointVoiture::TexteTableauBord)
	if (Suivi.bEnCours)
	{
		// une seule porte (la piste d'essai) : le tour s'arrête en repassant la ligne du départ
		const int32 Visee = Liste.Num() == 1 ? 0 : Suivi.ProchainePorte;
		Texte += FString::Printf(TEXT("\nporte %d / %d : %s   ·   %s"), Visee, Liste.Num() - 1, Liste[Visee].Nom, *Duree(Suivi.Chrono(Maintenant)));
	}
	else if (Suivi.Tours.Num() > 0)
	{
		const FHotPointTourParcours& Dernier = Suivi.Tours.Last();
		Texte += FString::Printf(TEXT("\nARRIVÉE en %s   ·  "), *Duree(Dernier.TotalS));
		for (int32 Index = 0; Index < Def->Parties.Num() && Index < Dernier.PartiesS.Num(); ++Index)
		{
			Texte += FString::Printf(TEXT(" %s %s ·"), Def->Parties[Index].Nom, *Duree(Dernier.PartiesS[Index]));
		}
		Texte += FString::Printf(TEXT(" au plus vite %.0f km/h"), Dernier.VitesseMaxKmh);
		Texte += TEXT("\ncontinue : la route ramène au DÉPART (le chrono repart à la porte 0)");
	}
	else
	{
		Texte += bAuVolant ? TEXT("\npasse la porte DÉPART : le chrono part") : TEXT("\nmonte dans la voiture (E), puis passe la porte DÉPART : le chrono part");
	}
	Texte += Guide();
	for (const FHotPointTourParcours& Tour : Suivi.Tours)
	{
		Texte += FString::Printf(TEXT("\ntour %d : %s"), Tour.Numero, *Duree(Tour.TotalS));
	}
	return FText::FromString(Texte);
}

void UHotPointTourEssai::CreerEcran()
{
	if (Ecran.IsValid() || !GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized())
	{
		return;
	}
	const TWeakObjectPtr<UHotPointTourEssai> Faible(this);
	Ecran = SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0.f, 24.f, 0.f, 0.f)).Visibility(EVisibility::HitTestInvisible)
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.55f)).Padding(FMargin(16.f, 8.f))
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).Justification(ETextJustify::Center)
					.Text_Lambda([Faible]() { return Faible.IsValid() ? Faible->TexteEcran() : FText::GetEmpty(); })
			]
		];
	GEngine->GameViewport->AddViewportWidgetContent(Ecran.ToSharedRef(), 401);
}

void UHotPointTourEssai::RetirerEcran()
{
	if (GEngine && GEngine->GameViewport)
	{
		if (Ecran.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(Ecran.ToSharedRef());
		}
		if (EcranMenu.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(EcranMenu.ToSharedRef());
		}
	}
	Ecran.Reset();
	EcranMenu.Reset();
}

void UHotPointTourEssai::Menu(APlayerController* Joueur)
{
	// les touches, à l'appui (Tab, flèches et Entrée sont à la même place en AZERTY et en QWERTY)
	auto Appui = [Joueur](const FKey& Touche, bool& bAvant)
	{
		const bool bBas = Joueur && Joueur->IsInputKeyDown(Touche);
		const bool bAppui = bBas && !bAvant;
		bAvant = bBas;
		return bAppui;
	};
	bool bTab = Appui(EKeys::Tab, bToucheTab);
	const bool bF6 = Appui(EKeys::F6, bToucheF6);
	const bool bF7 = Appui(EKeys::F7, bToucheF7);
	const bool bHaut = Appui(EKeys::Up, bToucheHaut);
	const bool bBas = Appui(EKeys::Down, bToucheBas);
	const bool bEntree = Appui(EKeys::Enter, bToucheEntree);
	AHotPointVoiture* Car = Voiture.Get();
	if (!Car)
	{
		return;
	}
	// F6 : l'anti-dérapage du pack, seulement avec sa conduite (comme l'écran l'annonce) ; serveur
	if (bF6 && Car->HasAuthority() && Car->GetModeConduite() == EHotPointModeConduite::Pack)
	{
		Car->DefinirAntiDerapage(!Car->GetAntiDerapage());
	}
	// F6 en conduite neuve (T02u) : l'entrée en glisse progressive ou celle d'avant, pour comparer ; serveur
	else if (bF6 && Car->HasAuthority() && Car->GetModeConduite() == EHotPointModeConduite::Poursuite)
	{
		Car->DefinirEntreeGlisseAncienne(!Car->GetEntreeGlisseAncienne());
	}
	// F7 : la conduite neuve (T02p) ou celle du pack, pour comparer (serveur ; la vitesse est gardée)
	if (bF7 && Car->HasAuthority())
	{
		const bool bVersPack = Car->GetModeConduite() != EHotPointModeConduite::Pack;
		Car->DefinirModeConduite(bVersPack ? EHotPointModeConduite::Pack : EHotPointModeConduite::Poursuite);
		UE_LOG(LogHotPoint, Display, TEXT("T02z tour : F7 : conduite %s"), Car->GetModeConduite() == EHotPointModeConduite::Pack ? TEXT("du pack") : TEXT("neuve"));
	}
	// le menu des voitures est celui du pack : seulement avec sa conduite (fermé si F7 la quitte)
	if (Car->GetModeConduite() != EHotPointModeConduite::Pack)
	{
		bTab = false;
		if (bMenu)
		{
			bMenu = false;
			Car->RendreLeClavier();
		}
	}
	if (bTab)
	{
		bMenu = !bMenu;
		if (bMenu && LignesMenu.Num() == 0)
		{
			for (const FHotPointVoitureDVKInfo& V : HotPointVoitureDVK::ListerVoitures())
			{
				LignesMenu.Add(V.Ligne.ToString());
				TextesMenu.Add(V.Chevaux > 0.f
					? FString::Printf(TEXT("%s   (%.0f ch, %.0f km/h, %.0f kg)"), *V.Nom, V.Chevaux, V.VitesseKmh, V.MasseKg)
					: FString::Printf(TEXT("%s   (%.0f kg)"), *V.Nom, V.MasseKg));
			}
			UE_LOG(LogHotPoint, Display, TEXT("T02z tour : menu des voitures : %d voitures du plugin"), LignesMenu.Num());
		}
		if (bMenu)
		{
			const FString Actuelle = Car->GetInfoVoiture().Ligne.ToString();
			ChoixMenu = FMath::Max(LignesMenu.IndexOfByKey(Actuelle), 0);
		}
		else
		{
			Car->RendreLeClavier();
		}
	}
	if (!bMenu || LignesMenu.Num() == 0)
	{
		return;
	}
	// menu ouvert : la voiture ne lit plus le clavier, elle reste freinée
	FHotPointEntreesVoiture Arret;
	Arret.bFreinMain = true;
	Car->DefinirEntrees(Arret);
	if (bHaut)
	{
		ChoixMenu = (ChoixMenu - 1 + LignesMenu.Num()) % LignesMenu.Num();
	}
	if (bBas)
	{
		ChoixMenu = (ChoixMenu + 1) % LignesMenu.Num();
	}
	if (bEntree)
	{
		Car->ChoisirVoiture(LignesMenu[ChoixMenu]);
		bMenu = false;
		Car->RendreLeClavier();
	}
	if (!EcranMenu.IsValid() && GEngine && GEngine->GameViewport && FSlateApplication::IsInitialized())
	{
		const TWeakObjectPtr<UHotPointTourEssai> Faible(this);
		EcranMenu = SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(24.f, 0.f, 0.f, 0.f))
			.Visibility_Lambda([Faible]() { return Faible.IsValid() && Faible->bMenu ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.7f)).Padding(FMargin(14.f, 10.f))
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
						.Text_Lambda([Faible]() { return Faible.IsValid() ? Faible->TexteMenu() : FText::GetEmpty(); })
				]
			];
		GEngine->GameViewport->AddViewportWidgetContent(EcranMenu.ToSharedRef(), 402);
	}
}

void UHotPointTourEssai::Cameras(APlayerController* Joueur)
{
	// le joueur de cette machine seulement (rien sur un serveur dédié : personne n'y regarde d'écran)
	UWorld* Carte = GetWorld();
	if (!Joueur || !Joueur->IsLocalController() || !Carte || Carte->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// le modificateur des caméras du pack, après la 20/20 (posé une fois ; retrouvé si le gestionnaire de caméra a changé)
	UHotPointCameraPack* Pack = UHotPointCameraPack::Assurer(Joueur);
	CameraPack = Pack;
	// C, à l'appui (même place en AZERTY, QWERTY et QWERTZ) : la vue suivante
	const bool bC = Joueur->IsInputKeyDown(EKeys::C);
	if (bC && !bToucheC && Pack)
	{
		// T02s : le rig de caméra du PluginPackage (K) en service est d'abord arrêté
		if (UHotPointCameraRigDVK* Rig = UHotPointCameraRigDVK::Trouver(Joueur); Rig && Rig->EstEnService())
		{
			Rig->Arreter();
			UE_LOG(LogHotPoint, Display, TEXT("T02s caméra DVK : touche C : rig arrêté"));
		}
		Pack->VueSuivante();
		UE_LOG(LogHotPoint, Display, TEXT("T02q caméras : touche C : vue %s"), Pack->GetNomVue());
	}
	bToucheC = bC;
}

void UHotPointTourEssai::ToucheEffets(APlayerController* Joueur)
{
	// le joueur de cette machine seulement (rien sur un serveur dédié : personne n'y voit les effets)
	UWorld* Carte = GetWorld();
	if (!Joueur || !Joueur->IsLocalController() || !Carte || Carte->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// H, à l'appui (pas dans le bloc de lettres ramené par FHotPointClavier : même touche sur tous les claviers) : en marche / à l'arrêt
	const bool bH = Joueur->IsInputKeyDown(EKeys::H);
	UHotPointTracesPneus* Effets = UHotPointTracesPneus::Get(this);
	if (bH && !bToucheH && Effets)
	{
		Effets->DefinirEffetsEnService(!Effets->EffetsEnService());
		UE_LOG(LogHotPoint, Display, TEXT("T02q effets : touche H : effets %s"), Effets->EffetsEnService() ? TEXT("en marche") : TEXT("à l'arrêt"));
	}
	bToucheH = bH;
}

void UHotPointTourEssai::CameraDVK(APlayerController* Joueur)
{
	// le joueur de cette machine seulement (rien sur un serveur dédié : personne n'y regarde d'écran)
	UWorld* Carte = GetWorld();
	if (!Joueur || !Joueur->IsLocalController() || !Carte || Carte->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// K, à l'appui (hors du bloc de lettres ramené par FHotPointClavier : même touche sur tous les claviers) : la vue suivante du rig ;
	// le modificateur est posé au premier appui
	const bool bK = Joueur->IsInputKeyDown(EKeys::K);
	if (bK && !bToucheK)
	{
		if (UHotPointCameraRigDVK* Rig = UHotPointCameraRigDVK::Assurer(Joueur))
		{
			CameraRigDVK = Rig;
			Rig->ModeSuivant();
			// le rig en service : la vue de C revient à la 20/20 (ni flou ni œil de poisson du pack sous le rig)
			UHotPointCameraPack* Pack = UHotPointCameraPack::Trouver(Joueur);
			if (Rig->EstEnService() && Pack && Pack->GetVue() != EHotPointVueCamera::VingtSurVingt)
			{
				Pack->DefinirVue(EHotPointVueCamera::VingtSurVingt);
			}
			UE_LOG(LogHotPoint, Display, TEXT("T02s caméra DVK : touche K : vue %s"), Rig->GetNomMode());
		}
	}
	bToucheK = bK;
}

void UHotPointTourEssai::EcranDVK(APlayerController* Joueur)
{
	// le joueur de cette machine seulement (rien sur un serveur dédié)
	UWorld* Carte = GetWorld();
	if (!Joueur || !Joueur->IsLocalController() || !Carte || Carte->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// J, à l'appui (même touche sur tous les claviers) : l'écran du pack demandé ou retiré
	const bool bJ = Joueur->IsInputKeyDown(EKeys::J);
	if (bJ && !bToucheJ)
	{
		bEcranDVK = !bEcranDVK;
		UE_LOG(LogHotPoint, Display, TEXT("T02s écran DVK : touche J : écran du pack %s"), bEcranDVK ? TEXT("demandé") : TEXT("retiré"));
	}
	bToucheJ = bJ;
	// posé au volant d'une voiture du jeu ; l'écran d'avant rendu sinon (J, ou le joueur a quitté la voiture)
	const bool bVoulu = bEcranDVK && Cast<AHotPointVoiture>(Joueur->GetPawn()) != nullptr;
	const bool bPose = UHotPointPresentationDVK::EcranDVKActif(Joueur);
	if (bVoulu && !bPose)
	{
		const AHUD* Actuel = Joueur->GetHUD();
		ClasseEcranAvantDVK = Actuel ? Actuel->GetClass() : nullptr;
		Joueur->ClientSetHUD(ADVKHud::StaticClass());
		UE_LOG(LogHotPoint, Display, TEXT("T02s écran DVK : écran du pack posé (avant : %s)"), Actuel ? *Actuel->GetClass()->GetName() : TEXT("aucun"));
	}
	else if (!bVoulu && bPose)
	{
		const TSubclassOf<AHUD> Avant = ClasseEcranAvantDVK ? ClasseEcranAvantDVK : TSubclassOf<AHUD>(AHUD::StaticClass());
		Joueur->ClientSetHUD(Avant);
		ClasseEcranAvantDVK = nullptr;
		UE_LOG(LogHotPoint, Display, TEXT("T02s écran DVK : écran d'avant rendu (%s)"), *Avant->GetName());
	}
}

FText UHotPointTourEssai::TexteMenu() const
{
	// 21 lignes autour de la voiture choisie
	constexpr int32 Lignes = 21;
	FString Texte = FString::Printf(TEXT("VOITURES DU PLUGIN (%d)   ↑ ↓ choisir · Entrée poser · Tab fermer\n"), LignesMenu.Num());
	const int32 Debut = FMath::Clamp(ChoixMenu - Lignes / 2, 0, FMath::Max(LignesMenu.Num() - Lignes, 0));
	for (int32 Index = Debut; Index < FMath::Min(Debut + Lignes, LignesMenu.Num()); ++Index)
	{
		Texte += FString::Printf(TEXT("\n%s %s"), Index == ChoixMenu ? TEXT("▶") : TEXT("   "), *TextesMenu[Index]);
	}
	return FText::FromString(Texte);
}
