// TM4 — circulation civile : les feux tricolores de la carte montrent la phase (voir l'en-tête).

#include "Circulation/HotPointFeuxCirculation.h"

#include "Circulation/HotPointCirculationReseau.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace HotPointFeuxCalc
{
	// le feu de mobilier.py : lampes face à +X, rouge de 3,00 à 3,16 m, verte de 2,45 à 2,61 m, face avant à x = 0,37 m
	const FVector LampeRouge(38.5f, 0.f, 308.f);
	const FVector LampeVerte(38.5f, 0.f, 253.f);
	const FVector LampeOrange(38.5f, 0.f, 280.5f);
	const FVector TailleCache(0.03f, 0.19f, 0.19f);   // cube de base de 1 m
	const FVector TailleOrange(0.03f, 0.16f, 0.16f);
	const FTransform Cachee(FQuat::Identity, FVector(0.f, 0.f, -100000.f), FVector(0.001f));
}

AHotPointFeuxCirculation::AHotPointFeuxCirculation()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	USceneComponent* Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	RootComponent = Racine;
	auto Creer = [this, Racine](const TCHAR* Nom)
	{
		UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Nom);
		C->SetupAttachment(Racine);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		C->SetMobility(EComponentMobility::Movable);
		return C;
	};
	CachesRouges = Creer(TEXT("CachesRouges"));
	CachesVerts = Creer(TEXT("CachesVerts"));
	Oranges = Creer(TEXT("Oranges"));
}

int32 AHotPointFeuxCirculation::Preparer(const FHotPointCirculationReseau& Reseau, const TArray<FVector>& Lieux, const TArray<float>& Lacets)
{
	using namespace HotPointFeuxCalc;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	auto Teinter = [this, Cube, Base](UInstancedStaticMeshComponent* C, const FLinearColor& Couleur)
	{
		C->SetStaticMesh(Cube);
		if (Base)
		{
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
			M->SetVectorParameterValue(TEXT("Color"), Couleur);
			C->SetMaterial(0, M);
		}
	};
	Teinter(CachesRouges, FLinearColor(0.01f, 0.01f, 0.012f));
	Teinter(CachesVerts, FLinearColor(0.01f, 0.01f, 0.012f));
	Teinter(Oranges, FLinearColor(1.f, 0.42f, 0.02f));

	Voies.Reset();
	Places.Reset();
	Montre.Reset();
	for (int32 F = 0; F < Lieux.Num(); ++F)
	{
		const FRotator Rot(0.f, Lacets.IsValidIndex(F) ? Lacets[F] : 0.f, 0.f);
		const FVector Face = Rot.Vector();
		// la voie qui arrive en face du feu (sens de marche opposé à sa face), qui finit à un carrefour à feux, la plus proche
		int32 Meilleure = INDEX_NONE;
		float Distance = 9000.f; // la ligne d'arrêt d'un carrefour en biais peut être loin du feu (jusqu'à 80 m)
		for (int32 V = 0; V < Reseau.NbVoies(); ++V)
		{
			const FHotPointCircVoie& Voie = Reseau.Voie(V);
			if (Voie.bRaccord || Voie.Phase == INDEX_NONE || Voie.Points.Num() < 2)
			{
				continue;
			}
			const FVector Fin = Voie.Points.Last();
			const float D = FVector::Dist2D(Fin, Lieux[F]);
			const FVector Sens = (Voie.Points.Last() - Voie.Points[Voie.Points.Num() - 2]).GetSafeNormal2D();
			if (D < Distance && FVector::DotProduct(Sens, Face) < -0.7f)
			{
				Distance = D;
				Meilleure = V;
			}
		}
		Voies.Add(Meilleure);
		Places.Add(FTransform(Rot, Lieux[F]));
		Montre.Add(-1);
		// trois instances par feu, rangées dans l'ordre des feux (cachées au départ)
		CachesRouges->AddInstance(Cachee, true);
		CachesVerts->AddInstance(Cachee, true);
		Oranges->AddInstance(Cachee, true);
	}
	return NbRattaches();
}

int32 AHotPointFeuxCirculation::NbRattaches() const
{
	int32 N = 0;
	for (int32 V : Voies)
	{
		N += V != INDEX_NONE ? 1 : 0;
	}
	return N;
}

void AHotPointFeuxCirculation::MettreAJour(const FHotPointCirculationReseau& Reseau, double Temps, float VertS, float JauneS, float DegagementS)
{
	using namespace HotPointFeuxCalc;
	bool bChange = false;
	for (int32 F = 0; F < Voies.Num(); ++F)
	{
		if (Voies[F] == INDEX_NONE)
		{
			continue;
		}
		const EHotPointCircFeu Feu = Reseau.Feu(Voies[F], Temps, VertS, JauneS, DegagementS);
		const int32 Couleur = Feu == EHotPointCircFeu::Vert ? 0 : (Feu == EHotPointCircFeu::Jaune ? 1 : 2);
		if (Couleur == Montre[F])
		{
			continue;
		}
		Montre[F] = Couleur;
		bChange = true;
		const FTransform& P = Places[F];
		auto Place = [&P](const FVector& Local, const FVector& Taille) { return FTransform(P.GetRotation(), P.TransformPosition(Local), Taille); };
		// vert : le rouge caché ; jaune : rouge et vert cachés, l'orange entre les deux ; rouge : le vert caché
		CachesRouges->UpdateInstanceTransform(F, Couleur != 2 ? Place(LampeRouge, TailleCache) : Cachee, true, false, true);
		CachesVerts->UpdateInstanceTransform(F, Couleur != 0 ? Place(LampeVerte, TailleCache) : Cachee, true, false, true);
		Oranges->UpdateInstanceTransform(F, Couleur == 1 ? Place(LampeOrange, TailleOrange) : Cachee, true, false, true);
	}
	if (bChange)
	{
		CachesRouges->MarkRenderStateDirty();
		CachesVerts->MarkRenderStateDirty();
		Oranges->MarkRenderStateDirty();
	}
}
