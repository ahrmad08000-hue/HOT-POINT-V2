#include "VilleNeuve/HotPointHerbe.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Materials/MaterialInterface.h"

namespace HotPointHerbe
{
	static TAutoConsoleVariable<int32> Active(TEXT("HotPoint.Ville.Herbe"), 1, TEXT("Herbe en volume autour de la caméra (0 : pelouses plates)"));
	static TAutoConsoleVariable<float> RayonM(TEXT("HotPoint.Ville.HerbeRayon"), 24.f, TEXT("Rayon semé autour de la caméra [m]"));
	static TAutoConsoleVariable<int32> ParCase(TEXT("HotPoint.Ville.HerbeParCase"), 104, TEXT("Touffes au plus par case de 6 m (relu au prochain semis)"));

	constexpr float CoteCm = 600.f;
	constexpr float PenteMin = 0.72f;	// plus raide : un talus nu
	const TCHAR* const CheminModele = TEXT("/Game/HotPoint/Style/Herbe/SM_HP_Herbe.SM_HP_Herbe");

	/** Une pelouse ? La matière physique ne suffit pas : le sable, la roche et la terre ont la même (« Grass ») */
	static bool EstPelouse(const FHitResult& H)
	{
		const UPrimitiveComponent* C = H.GetComponent();
		int32 Section = INDEX_NONE;
		const UMaterialInterface* M = (C && H.FaceIndex != INDEX_NONE) ? C->GetMaterialFromCollisionFaceIndex(H.FaceIndex, Section) : nullptr;
		return M && M->GetName().Contains(TEXT("Herbe"));
	}

	FTransform Touffe(const FIntPoint& Case, int32 Numero, float Cote)
	{
		FRandomStream Hasard(static_cast<int32>(HashCombineFast(GetTypeHash(Case), static_cast<uint32>(Numero) * 2654435761u)));
		const float X = Hasard.FRandRange(0.f, Cote);
		const float Y = Hasard.FRandRange(0.f, Cote);
		// 27/12 (TG7) : des touffes plus petites et presque deux fois plus nombreuses : une pelouse, plus un tapis troué à brins géants
		const float Taille = Hasard.FRandRange(0.44f, 0.86f);
		return FTransform(FRotator(0.f, Hasard.FRandRange(0.f, 360.f), 0.f), FVector(X, Y, 0.f), FVector(Taille, Taille, Taille * Hasard.FRandRange(0.8f, 1.2f)));
	}

	bool CaseSuivante(const FVector2D& Camera, float RayonCm, float Cote, const TSet<FIntPoint>& Faites, FIntPoint& Sortie)
	{
		const FIntPoint Ici(FMath::FloorToInt(Camera.X / Cote), FMath::FloorToInt(Camera.Y / Cote));
		const int32 N = FMath::CeilToInt(RayonCm / Cote);
		double Mieux = FMath::Square(static_cast<double>(RayonCm));
		bool bTrouvee = false;
		for (int32 Y = -N; Y <= N; ++Y)
		{
			for (int32 X = -N; X <= N; ++X)
			{
				const FIntPoint C = Ici + FIntPoint(X, Y);
				const double D = FVector2D::DistSquared(Camera, (FVector2D(C) + FVector2D(0.5, 0.5)) * Cote);
				if (D < Mieux && !Faites.Contains(C))
				{
					Mieux = D;
					Sortie = C;
					bTrouvee = true;
				}
			}
		}
		return bTrouvee;
	}
}

bool UHotPointHerbe::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UHotPointHerbe::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointHerbe, STATGROUP_Tickables);
}

void UHotPointHerbe::Deinitialize()
{
	Vider();
	Super::Deinitialize();
}

int32 UHotPointHerbe::Touffes() const
{
	int32 N = 0;
	for (const auto& S : Semees) { N += S.Value ? S.Value->GetInstanceCount() : 0; }
	return N;
}

void UHotPointHerbe::Vider()
{
	if (Porteur) { Porteur->Destroy(); }
	Porteur = nullptr;
	Libres.Reset();
	Semees.Reset();
	Rayons.Reset();
}

UInstancedStaticMeshComponent* UHotPointHerbe::Prendre()
{
	if (Libres.Num() > 0) { return Libres.Pop(EAllowShrinking::No); }
	if (!Porteur)
	{
		FActorSpawnParameters P;
		P.ObjectFlags |= RF_Transient;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Porteur = GetWorld()->SpawnActor<AActor>(P);
		if (!Porteur) { return nullptr; }
		USceneComponent* Racine = NewObject<USceneComponent>(Porteur, TEXT("Racine"));
		Porteur->SetRootComponent(Racine);
		Racine->RegisterComponent();
	}
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(Porteur);
	C->SetStaticMesh(Modele);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->SetCastShadow(false);
	C->bAffectDistanceFieldLighting = false;
	C->bAffectDynamicIndirectLighting = false;
	C->bVisibleInRayTracing = false;
	C->bReceivesDecals = false;
	const int32 Fin = FMath::RoundToInt(HotPointHerbe::RayonM.GetValueOnGameThread() * 100.f);
	C->SetCullDistances(Fin * 6 / 10, Fin);
	C->SetWorldPositionOffsetDisableDistance(2000);
	C->SetupAttachment(Porteur->GetRootComponent());
	C->RegisterComponent();
	return C;
}

void UHotPointHerbe::Demander(const FIntPoint& Case, const FVector& Camera)
{
	using namespace HotPointHerbe;
	EnCours = Case;
	FCollisionQueryParams P(SCENE_QUERY_STAT(HotPointHerbe), true);
	P.bReturnFaceIndex = true;
	const int32 N = FMath::Clamp(ParCase.GetValueOnGameThread(), 0, 400);
	Rayons.Reset(N);
	for (int32 I = 0; I < N; ++I)
	{
		const FVector Place = Touffe(Case, I, CoteCm).GetLocation() + FVector(Case.X * CoteCm, Case.Y * CoteCm, 0.f);
		Rayons.Add(GetWorld()->AsyncLineTraceByChannel(EAsyncTraceType::Single, FVector(Place.X, Place.Y, Camera.Z + 1200.f),
			FVector(Place.X, Place.Y, Camera.Z - 2500.f), ECC_Visibility, P));
	}
}

void UHotPointHerbe::Lire()
{
	using namespace HotPointHerbe;
	UWorld* W = GetWorld();
	TArray<FTransform> Poses;
	FTraceDatum D;
	for (int32 I = 0; I < Rayons.Num(); ++I)
	{
		if (!W->QueryTraceData(Rayons[I], D))
		{
			Rayons.Reset();		// réponse perdue (image sautée) : la case sera redemandée
			return;
		}
		if (D.OutHits.Num() == 0) { continue; }
		const FHitResult& H = D.OutHits[0];
		if (!H.bBlockingHit || H.ImpactNormal.Z < PenteMin || !EstPelouse(H)) { continue; }
		FTransform T = Touffe(EnCours, I, CoteCm);
		T.SetLocation(H.ImpactPoint);
		T.SetRotation(FQuat::FindBetweenNormals(FVector::UpVector, H.ImpactNormal) * T.GetRotation());
		Poses.Add(T);
	}
	Rayons.Reset();
	UInstancedStaticMeshComponent* C = Poses.Num() > 0 ? Prendre() : nullptr;
	if (C)
	{
		C->ClearInstances();
		C->SetWorldLocation(Poses[0].GetLocation());
		C->AddInstances(Poses, false, true, false);
		C->SetVisibility(true);
	}
	Semees.Add(EnCours, C);
	UE_LOG(LogHotPoint, Verbose, TEXT("TG5 herbe : case %d %d, %d touffes sur %d"), EnCours.X, EnCours.Y, Poses.Num(), Touffes());
}

void UHotPointHerbe::Tick(float DeltaTime)
{
	using namespace HotPointHerbe;
	Super::Tick(DeltaTime);
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_DedicatedServer) { return; }
	if (Active.GetValueOnGameThread() == 0)
	{
		if (Porteur || Semees.Num() > 0) { Vider(); }
		return;
	}
	const APlayerController* PC = W->GetFirstPlayerController();
	if (!PC || !PC->PlayerCameraManager) { return; }
	if (!bModeleCherche)
	{
		bModeleCherche = true;
		Modele = LoadObject<UStaticMesh>(nullptr, CheminModele);
		if (!Modele) { UE_LOG(LogHotPoint, Warning, TEXT("TG5 herbe : modèle absent (%s)"), CheminModele); }
	}
	if (!Modele) { return; }

	const FVector Camera = PC->PlayerCameraManager->GetCameraLocation();
	const float Rayon = FMath::Clamp(RayonM.GetValueOnGameThread(), 6.f, 80.f) * 100.f;
	if (Rayons.Num() > 0) { Lire(); }

	// les cases quittées rendent leur composant (marge d'une case et demie : pas de va-et-vient au bord)
	const double Loin = FMath::Square(static_cast<double>(Rayon + 1.5f * CoteCm));
	TSet<FIntPoint> Faites;
	for (auto It = Semees.CreateIterator(); It; ++It)
	{
		if (FVector2D::DistSquared(FVector2D(Camera), (FVector2D(It.Key()) + FVector2D(0.5, 0.5)) * CoteCm) > Loin)
		{
			if (UInstancedStaticMeshComponent* C = It.Value())
			{
				C->SetVisibility(false);
				Libres.Add(C);
			}
			It.RemoveCurrent();
			continue;
		}
		Faites.Add(It.Key());
	}
	FIntPoint Case;
	if (Rayons.Num() == 0 && CaseSuivante(FVector2D(Camera), Rayon, CoteCm, Faites, Case)) { Demander(Case, Camera); }
}
