// Le mobilier d'un lieu : voir HotPointDecor.h

#include "Ville/Commerces/HotPointDecor.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Data/HotPointTablesLieux.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Commerces/HotPointVilleTables.h"

FTransform HotPointDecor::Calage(const UStaticMesh* Maillage, const FVector& Place, float LacetDeg, float TailleM)
{
	if (!Maillage)
	{
		return FTransform(FRotator(0.f, LacetDeg, 0.f), Place);
	}
	const FBox Boite = Maillage->GetBoundingBox();
	const FVector Taille = Boite.GetSize();
	float Echelle = 1.f;
	if (TailleM > 0.f)
	{
		const float Plus = FMath::Max3(Taille.X, Taille.Y, Taille.Z);
		Echelle = Plus > KINDA_SMALL_NUMBER ? TailleM * 100.f / Plus : 1.f;
	}
	const FQuat Rotation = FRotator(0.f, LacetDeg, 0.f).Quaternion();
	// le bas de la boîte au sol de la place, son centre au-dessus de la place
	const FVector Decalage(-Boite.GetCenter().X, -Boite.GetCenter().Y, -Boite.Min.Z);
	return FTransform(Rotation, Place + Rotation.RotateVector(Decalage * Echelle), FVector(Echelle));
}

void HotPointDecor::Construire(AActor* Proprietaire, USceneComponent* Racine, const FVector& TailleLieuCm, const TArray<FHotPointLigneMobilier>& Lignes,
	FName Graine, FConstruit& Out, bool bAvecProduits)
{
	UWorld* Monde = Proprietaire ? Proprietaire->GetWorld() : nullptr;
	if (!Proprietaire || !Racine)
	{
		return;
	}
	int32 Index = 0;
	for (const FHotPointLigneMobilier& Ligne : Lignes)
	{
		++Index;
		if (Ligne.role != (bAvecProduits ? FName(TEXT("PRODUITS")) : FName(TEXT("DECOR"))))
		{
			continue;
		}
		const TArray<FString> Choix = HotPointVilleTables::Liste(Ligne.maillages);
		if (Choix.IsEmpty())
		{
			continue;
		}
		const int32 Nx = FMath::Max(1, Ligne.nx);
		const int32 Ny = FMath::Max(1, Ligne.ny);
		const int32 Nz = FMath::Max(1, Ligne.nz);
		const int32 Total = Nx * Ny * Nz;
		const bool bProduits = Ligne.role == TEXT("PRODUITS");

		// une rangée de produits : chaque article peut changer de maillage (variété du rayon), une instance par maillage
		TMap<UStaticMesh*, TObjectPtr<UInstancedStaticMeshComponent>> Instances;
		for (int32 I = 0; I < Total; ++I)
		{
			const int32 Tirage = bProduits ? HotPointVille::TirageStable(Graine, Index * 1000 + I, Choix.Num()) : HotPointVille::TirageStable(Graine, Index, Choix.Num());
			UStaticMesh* Maillage = HotPointVille::Maillage(Choix[Tirage]);
			if (!Maillage)
			{
				++Out.Manquants;
				continue;
			}
			FVector Place = HotPointVille::PositionLocale(Ligne, TailleLieuCm, I % Nx, (I / Nx) % Ny, I / (Nx * Ny));
			if (bProduits && Monde)
			{
				// posé sur ce qui est dessous (la vraie tablette de l'étagère), sinon pas posé
				const FTransform RepereMonde = Racine->GetComponentTransform();
				const FVector Haut = RepereMonde.TransformPosition(Place + FVector(0.f, 0.f, 4.f));
				const float Descente = (Ligne.pas_z_m > 0.f ? Ligne.pas_z_m : 0.5f) * 100.f;
				const FVector Bas = Haut - FVector(0.f, 0.f, Descente);
				FCollisionQueryParams Requete(SCENE_QUERY_STAT(HotPointDecorProduit), true);
				FHitResult Touche;
				if (!Monde->LineTraceSingleByChannel(Touche, Haut, Bas, ECC_Visibility, Requete) || Cast<APawn>(Touche.GetActor()))
				{
					++Out.Manquants;
					continue;
				}
				Place.Z = RepereMonde.InverseTransformPosition(Touche.ImpactPoint).Z + 0.3f;
			}
			const FTransform Pose = Calage(Maillage, Place, Ligne.lacet_deg + (bProduits ? (HotPointVille::TirageStable(Graine, Index * 7919 + I, 21) - 10) : 0.f), Ligne.taille_m);

			UPrimitiveComponent* Fait = nullptr;
			// meubles (DECOR) : un composant chacun, même répétés (murs, coffres) ; les matières des packs ne sont pas faites pour les
			// composants d'instances (damier gris, essai du 13/11). Seules les rangées d'articles (PRODUITS, des milliers) restent en instances.
			if (Total == 1 || !bProduits)
			{
				// nommé par sa ligne de table, le même sur chaque machine : un joueur debout dessus l'a pour base de déplacement, et sa machine
				// doit la reconnaître dans les corrections du serveur, sinon elle les jette (AHotPointLieu::AjouterBlocLieu)
				UStaticMeshComponent* Composant = NewObject<UStaticMeshComponent>(Proprietaire, FName(*FString::Printf(TEXT("Decor_%d_%d"), Index, I)));
				Composant->SetNetAddressable();
				Composant->SetStaticMesh(Maillage);
				Composant->SetupAttachment(Racine);
				Composant->SetRelativeTransform(Pose);
				Fait = Composant;
			}
			else
			{
				TObjectPtr<UInstancedStaticMeshComponent>& Rangee = Instances.FindOrAdd(Maillage);
				if (!Rangee)
				{
					Rangee = NewObject<UInstancedStaticMeshComponent>(Proprietaire);
					Rangee->SetStaticMesh(Maillage);
					Rangee->SetupAttachment(Racine);
					Fait = Rangee;
				}
				Rangee->AddInstance(Pose, false);
			}
			++Out.Objets;
			if (!Fait)
			{
				continue;
			}
			Fait->SetMobility(EComponentMobility::Movable);
			Fait->SetCanEverAffectNavigation(false);
			// les petits objets ne font pas d'ombre (règle des intérieurs : tenir les images par seconde)
			Fait->SetCastShadow(!bProduits);
			if (Ligne.collision != 0)
			{
				Fait->SetCollisionProfileName(TEXT("BlockAll"));
				Out.Bloquants.Add(Fait);
			}
			else
			{
				Fait->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
			Fait->RegisterComponent();
			Out.Tous.Add(Fait);
			if (Ligne.quand == TEXT("JOUR"))
			{
				Out.Jour.Add(Fait);
			}
			else if (Ligne.quand == TEXT("NUIT"))
			{
				Out.Nuit.Add(Fait);
			}
		}
	}
}

void HotPointDecor::Montrer(const FConstruit& Decor, bool bOuvert)
{
	for (UPrimitiveComponent* Composant : Decor.Jour)
	{
		if (Composant)
		{
			Composant->SetVisibility(bOuvert);
			Composant->SetCollisionEnabled(bOuvert && Decor.Bloquants.Contains(Composant) ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		}
	}
	for (UPrimitiveComponent* Composant : Decor.Nuit)
	{
		if (Composant)
		{
			Composant->SetVisibility(!bOuvert);
			Composant->SetCollisionEnabled(!bOuvert && Decor.Bloquants.Contains(Composant) ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		}
	}
}

bool HotPointDecor::HabillerObjectifs(AActor* Proprietaire, USceneComponent* Parent, const AHotPointLieu* Lieu, const TArray<FHotPointLigneMobilier>& Mobilier,
	TArray<TObjectPtr<UStaticMeshComponent>>& Out)
{
	if (!Proprietaire || !Parent || !Lieu || !Lieu->EstPoseConnue() || !Proprietaire->GetWorld())
	{
		return false;
	}
	const int32 Attendus = HotPointTablesLieux::Objectifs(Lieu->GetPose().Ligne).Num();
	TArray<AHotPointObjectif*> Trouves;
	for (TActorIterator<AHotPointObjectif> It(Proprietaire->GetWorld()); It; ++It)
	{
		if (It->GetLieu() == Lieu)
		{
			Trouves.Add(*It);
		}
	}
	if (Trouves.Num() < Attendus)
	{
		return false;
	}
	for (AHotPointObjectif* Objectif : Trouves)
	{
		const FName Role(*(TEXT("HABIT_") + Objectif->GetTypeObjectif().ToString()));
		const FHotPointLigneMobilier* Habit = Mobilier.FindByPredicate([&Role](const FHotPointLigneMobilier& L)
		{
			return L.role == Role && !L.maillages.IsEmpty();
		});
		// « - » : l'objectif est habillé par le kit du pack (le râtelier de l'armurerie) : seulement le cube gris caché
		if (Habit && Habit->maillages.TrimStartAndEnd() == TEXT("-"))
		{
			if (UStaticMeshComponent* Cube = Objectif->FindComponentByClass<UStaticMeshComponent>())
			{
				Cube->SetVisibility(false);
			}
			continue;
		}
		UStaticMesh* Maillage = Habit ? HotPointVille::Maillage(HotPointVilleTables::Liste(Habit->maillages)[0]) : nullptr;
		if (!Maillage)
		{
			continue;
		}
		if (UStaticMeshComponent* Cube = Objectif->FindComponentByClass<UStaticMeshComponent>())
		{
			Cube->SetVisibility(false);
		}
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Proprietaire);
		C->SetStaticMesh(Maillage);
		C->SetupAttachment(Parent);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->RegisterComponent();
		// la boîte de l'objectif est centrée à 50 cm au-dessus de sa place (Fouille.csv : 1 m de haut) : le maillage se pose sur cette place
		const FTransform Sol(Objectif->GetActorRotation(), Objectif->GetActorLocation() - FVector(0.f, 0.f, 50.f));
		C->SetWorldTransform(Calage(Maillage, FVector::ZeroVector, Habit->lacet_deg, Habit->taille_m) * Sol);
		Out.Add(C);
	}
	return true;
}

void HotPointDecor::ConstruireKit(AActor* Proprietaire, USceneComponent* Racine, const TArray<FHotPointLigneKit>& Lignes, bool bVisuels, FKit& Out)
{
	if (!Proprietaire || !Racine)
	{
		return;
	}
	// un composant par objet, nommé par sa ligne (la même sur chaque machine, serveur dédié compris : lui saute les objets sans collision). Pas de composant d'instances : les matières des packs
	// ne sont pas faites pour (essai du 13/11 : damier gris), et le moteur regroupe lui-même les dessins d'un même maillage
	int32 Rang = -1;
	for (const FHotPointLigneKit& Ligne : Lignes)
	{
		++Rang;
		const FTransform Pose(FRotator(Ligne.tangage_deg, Ligne.lacet_deg, Ligne.roulis_deg), FVector(Ligne.x_m, Ligne.y_m, Ligne.z_m) * 100.f,
			FVector(Ligne.ech_x, Ligne.ech_y, Ligne.ech_z));
		if (Ligne.role == TEXT("PORTE_OUVERTE"))
		{
			Out.PortesAOuvrir.AddUnique(Ligne.maillage);
			continue;
		}
		if (Ligne.role == TEXT("SANS_COLLISION_PION"))
		{
			Out.SansCollisionPion.AddUnique(Ligne.maillage);
			continue;
		}
		if (Ligne.role == TEXT("MUR_INVISIBLE"))
		{
			// une boîte (taille en m dans ech_x/y/z) qui ne bloque que les personnages : les vrais murs arrêtent balles et caméra
			UBoxComponent* Mur = NewObject<UBoxComponent>(Proprietaire, FName(*FString::Printf(TEXT("KitMur_%d"), Rang)));
			Mur->SetNetAddressable();
			Mur->SetupAttachment(Racine);
			Mur->SetRelativeLocationAndRotation(Pose.GetLocation(), FRotator(0.f, Ligne.lacet_deg, 0.f));
			Mur->SetBoxExtent(FVector(Ligne.ech_x, Ligne.ech_y, Ligne.ech_z) * 50.f);
			Mur->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Mur->SetCollisionObjectType(ECC_WorldStatic);
			Mur->SetCollisionResponseToAllChannels(ECR_Ignore);
			Mur->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			Mur->SetCanEverAffectNavigation(false);
			Mur->SetHiddenInGame(true);
			Mur->RegisterComponent();
			Out.MursInvisibles.Add(Mur);
			continue;
		}
		if (Ligne.role == TEXT("LUMIERE"))
		{
			if (!bVisuels)
			{
				continue;
			}
			USpotLightComponent* Lampe = NewObject<USpotLightComponent>(Proprietaire, FName(*FString::Printf(TEXT("KitLumiere_%d"), Out.Lumieres.Num())));
			Lampe->SetupAttachment(Racine);
			Lampe->SetRelativeLocation(Pose.GetLocation());
			Lampe->SetMobility(EComponentMobility::Movable);
			// Plafonniers : un seul faisceau avec ombre par salle. Une ombre de spot
			// demande une vue, contre six pour la lampe ponctuelle de l'ancien kit.
			const bool bBanque = Ligne.type == TEXT("BANQUE");
			const bool bCentral = FMath::IsNearlyZero(Ligne.y_m) && (!bBanque || FMath::IsNearlyZero(Ligne.x_m));
			Lampe->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
			Lampe->SetInnerConeAngle(bBanque ? 41.f : 35.f);
			Lampe->SetOuterConeAngle(bBanque ? 68.f : 63.f);
			Lampe->SetSourceRadius(bBanque ? 48.f : 22.f);
			Lampe->SetSoftSourceRadius(bBanque ? 56.f : 28.f);
			Lampe->SetCastShadows(bCentral);
			Lampe->SetIntensityUnits(ELightUnits::Candelas);
			// Intensites du kit en unites historiques (100 pour une candela).
			Lampe->SetIntensity(Ligne.intensite * 0.01f);
			Lampe->MaxDrawDistance = bBanque ? 8500.f : 4900.f;
			Lampe->MaxDistanceFadeRange = 1400.f;
			Lampe->SetVolumetricScatteringIntensity(0.1f);
			Lampe->SetAttenuationRadius(FMath::Max(100.f, Ligne.rayon_m * 100.f));
			TArray<FString> Couleur;
			Ligne.couleur.ParseIntoArray(Couleur, TEXT(":"));
			if (Couleur.Num() == 3)
			{
				Lampe->SetLightColor(FLinearColor(FCString::Atof(*Couleur[0]), FCString::Atof(*Couleur[1]), FCString::Atof(*Couleur[2])));
			}
			Lampe->RegisterComponent();
			Out.Lumieres.Add(Lampe);
			continue;
		}
		const bool bBloque = Ligne.collision != 0;
		if (!bVisuels && !bBloque)
		{
			continue;
		}
		UStaticMesh* Maillage = HotPointVille::Maillage(Ligne.maillage);
		if (!Maillage)
		{
			++Out.Manquants;
			continue;
		}
		UStaticMeshComponent* Objet = NewObject<UStaticMeshComponent>(Proprietaire, FName(*FString::Printf(TEXT("Kit_%d"), Rang)));
		Objet->SetNetAddressable();
		Objet->SetStaticMesh(Maillage);
		Objet->SetupAttachment(Racine);
		Objet->SetMobility(EComponentMobility::Movable);
		Objet->SetCanEverAffectNavigation(false);
		Objet->SetRelativeTransform(Pose);
		// les petits objets ne font pas d'ombre et disparaissent au loin (règle des intérieurs : tenir les images par seconde)
		// Les parements habillent la face interne de la coque existante. Les ouvertures
		// et les collisions restent sous la responsabilité du bâtiment.
		const bool bParement = Ligne.role == TEXT("PAREMENT");
		Objet->SetCastShadow(bBloque || bParement);
		Objet->bCastShadowAsTwoSided = bParement;
		if (Ligne.role == TEXT("DIFFUSEUR"))
		{
			if (UMaterialInterface* Verre = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/VilleNeuve/Materiaux/MI_VN_Lumiere.MI_VN_Lumiere")))
			{
				Objet->SetMaterial(0, Verre);
			}
		}
		if (Ligne.distance_m > 0.f)
		{
			Objet->SetCullDistance(Ligne.distance_m * 100.f);
		}
		if (bBloque)
		{
			Objet->SetCollisionProfileName(TEXT("BlockAll"));
			// les meubles bloquent les corps et les balles, pas le regard : la touche E vise la caisse posée sur le comptoir, la vitrine
			// qui contient le râtelier (le point de fouille est dans le meuble ; essai du 13/11 : l'invité ne pouvait plus le viser)
			Objet->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		}
		else
		{
			Objet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		Objet->RegisterComponent();
		Out.Tous.Add(Objet);
		const FString Role = Ligne.role.ToString();
		if (Role.StartsWith(TEXT("CONTENU_")))
		{
			Out.Contenus.FindOrAdd(FName(*Role.RightChop(8))).Add(Objet);
		}
		++Out.Instances;
	}
}

void HotPointDecor::MontrerContenus(const FKit& Kit, const AHotPointLieu* Lieu)
{
	if (Kit.Contenus.IsEmpty() || !Lieu || !Lieu->GetWorld())
	{
		return;
	}
	TMap<FName, TArray<const AHotPointObjectif*>> Objectifs;
	for (TActorIterator<AHotPointObjectif> It(Lieu->GetWorld()); It; ++It)
	{
		if (It->GetLieu() == Lieu && Kit.Contenus.Contains(It->GetTypeObjectif()))
		{
			Objectifs.FindOrAdd(It->GetTypeObjectif()).Add(*It);
		}
	}
	for (const TPair<FName, TArray<TObjectPtr<UPrimitiveComponent>>>& Paire : Kit.Contenus)
	{
		const TArray<const AHotPointObjectif*>* DuType = Objectifs.Find(Paire.Key);
		for (UPrimitiveComponent* Composant : Paire.Value)
		{
			if (!Composant)
			{
				continue;
			}
			// chaque objet suit l'objectif de son type le plus proche (les bijoux de chaque vitrine, 13/11 soir) ; entamé (le bandit en a
			// pris une partie) ou vidé : l'objet disparaît. Objectif pas encore reçu par cette machine : on montre.
			const AHotPointObjectif* Proche = nullptr;
			double Mieux = TNumericLimits<double>::Max();
			for (const AHotPointObjectif* Objectif : DuType ? *DuType : TArray<const AHotPointObjectif*>())
			{
				const double D = FVector::DistSquared(Composant->Bounds.Origin, Objectif->GetActorLocation());
				if (D < Mieux)
				{
					Mieux = D;
					Proche = Objectif;
				}
			}
			const bool bVu = !Proche || Proche->GetEtat() == EHotPointEtatObjectif::Plein;
			if (Composant && Composant->IsVisible() != bVu)
			{
				Composant->SetVisibility(bVu);
			}
		}
	}
}

bool HotPointDecor::OuvrirPortes(USceneComponent* Racine, FKit& Kit)
{
	if (Kit.bPortesOuvertes || (Kit.PortesAOuvrir.IsEmpty() && Kit.SansCollisionPion.IsEmpty()))
	{
		return true;
	}
	UWorld* Monde = Racine ? Racine->GetWorld() : nullptr;
	if (!Monde)
	{
		return false;
	}
	const FVector Centre = Racine->GetComponentLocation();
	int32 Ouvertes = 0;
	for (TActorIterator<AActor> It(Monde); It; ++It)
	{
		// le bâtiment du pack : un acteur posé par la carte, à moins de 20 m du centre du lot
		if (It->GetRootComponent() == nullptr || FVector::Dist2D(It->GetActorLocation(), Centre) > 2000.0 || *It == Racine->GetOwner())
		{
			continue;
		}
		TInlineComponentArray<UStaticMeshComponent*> Maillages(*It);
		for (UStaticMeshComponent* C : Maillages)
		{
			const UStaticMesh* M = C ? C->GetStaticMesh() : nullptr;
			const FString Chemin = M ? M->GetPathName().LeftChop(M->GetName().Len() + 1) : FString();
			if (M && Kit.PortesAOuvrir.Contains(Chemin) && C->IsVisible())
			{
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetVisibility(false);
				++Ouvertes;
			}
			else if (M && Kit.SansCollisionPion.Contains(Chemin) && C->GetCollisionResponseToChannel(ECC_Pawn) != ECR_Ignore)
			{
				C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
				++Ouvertes;
			}
		}
	}
	Kit.bPortesOuvertes = Ouvertes > 0;
	return Kit.bPortesOuvertes;
}
