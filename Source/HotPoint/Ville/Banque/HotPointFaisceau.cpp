// Un faisceau mobile : voir HotPointFaisceau.h.

#include "Ville/Banque/HotPointFaisceau.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Player/HotPointActeur.h"
#include "UObject/ConstructorHelpers.h"
#include "Ville/Banque/HotPointBanque.h"
#include "Ville/Commerces/HotPointVilleOutils.h"

namespace
{
	constexpr float FaisceauBasCm = 30.f;
	constexpr float FaisceauHautCm = 170.f;
}

AHotPointFaisceau::AHotPointFaisceau()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	bNetLoadOnClient = false;
	Dispositif = TEXT("FAISCEAUX");

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylindre(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	auto Piece = [this](const TCHAR* Nom, UStaticMesh* Maillage)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nom);
		C->SetupAttachment(RootComponent);
		C->SetStaticMesh(Maillage);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		return C;
	};
	Rayon = Piece(TEXT("Rayon"), Cylindre.Object);
	BoitierG = Piece(TEXT("BoitierG"), Cube.Object);
	BoitierD = Piece(TEXT("BoitierD"), Cube.Object);
	// le cylindre du moteur est debout (1 m) : couché le long de y
	Rayon->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
}

void AHotPointFaisceau::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AHotPointFaisceau, Banque, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AHotPointFaisceau, LongueurCm, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AHotPointFaisceau, TourS, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AHotPointFaisceau, AvanceS, COND_InitialOnly);
}

void AHotPointFaisceau::Initialiser(AHotPointBanque* InBanque, float InLongueurCm, float InTourS, float InAvanceS)
{
	if (!HasAuthority() || !InBanque)
	{
		return;
	}
	Banque = InBanque;
	LongueurCm = FMath::Max(50.f, InLongueurCm);
	TourS = FMath::Max(1.f, InTourS);
	AvanceS = InAvanceS;
	if (const AHotPointLieu* L = InBanque->GetLieu())
	{
		Lieu = L->GetNomLieu();
		NomLieu = L->GetPose().Ligne.nom_affiche;
	}
	ForceNetUpdate();
}

float AHotPointFaisceau::HauteurCm(double TempsS, float TourS, float AvanceS)
{
	const double Part = FMath::Frac((TempsS + AvanceS) / FMath::Max(1.f, TourS));
	return FaisceauBasCm + (FaisceauHautCm - FaisceauBasCm) * 0.5f * (1.f - static_cast<float>(FMath::Cos(2.0 * UE_DOUBLE_PI * Part)));
}

bool AHotPointFaisceau::Touche(const FVector& Local, float RayonCorps, float DemiHauteurCorps, float LongueurCm, float HauteurRayonCm)
{
	return FMath::Abs(Local.X) <= RayonCorps && FMath::Abs(Local.Y) <= LongueurCm * 0.5f + RayonCorps
		&& FMath::Abs(HauteurRayonCm - Local.Z) <= DemiHauteurCorps;
}

void AHotPointFaisceau::ServeurSurveiller(float Hauteur)
{
	const FTransform Repere = GetActorTransform();
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		APawn* Perso = *It;
		if (!HotPointActeur::Joueur(Perso) || !HotPointVille::EstBandit(Perso) || !HotPointVille::EstLibreAPied(Perso))
		{
			continue;
		}
		float RayonCorps = 0.f, DemiHauteur = 0.f;
		Perso->GetSimpleCollisionCylinder(RayonCorps, DemiHauteur);
		if (!Touche(Repere.InverseTransformPosition(Perso->GetActorLocation()), RayonCorps, DemiHauteur, LongueurCm, Hauteur))
		{
			continue;
		}
		// l'alerte au lieu exact (piège muet), et l'alarme silencieuse du lieu : une par visite
		ServeurDeclencher(Perso->GetPlayerState(), true, TEXT("faisceau coupé"));
		if (Banque)
		{
			Banque->ServeurAlarme(Perso, TEXT("CAMBRIOLAGE"), false);
		}
		return;
	}
}

void AHotPointFaisceau::Tick(float DeltaS)
{
	Super::Tick(DeltaS);
	const float Hauteur = HauteurCm(HotPointVille::TempsServeur(GetWorld()), TourS, AvanceS);
	const bool bCoupe = GetEtat() == EHotPointEtatPiege::Coupe;
	if (HasAuthority() && GetEtat() == EHotPointEtatPiege::Actif)
	{
		ServeurSurveiller(Hauteur);
	}
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (!Rayon->GetMaterial(0) || Rayon->GetMaterial(0)->GetFName() != TEXT("M_CAT_Faisceau"))
	{
		if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/VilleNeuve/Cathedrale/M_CAT_Faisceau.M_CAT_Faisceau"))) { Rayon->SetMaterial(0, M); }
		if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/VilleNeuve/Cathedrale/M_CAT_Boitier.M_CAT_Boitier")))
		{
			BoitierG->SetMaterial(0, M);
			BoitierD->SetMaterial(0, M);
		}
		Rayon->SetRelativeScale3D(FVector(0.018f, 0.018f, LongueurCm / 100.f));
		BoitierG->SetRelativeScale3D(FVector(0.10f, 0.08f, 0.14f));
		BoitierD->SetRelativeScale3D(FVector(0.10f, 0.08f, 0.14f));
	}
	Rayon->SetVisibility(!bCoupe);
	Rayon->SetRelativeLocation(FVector(0.f, 0.f, Hauteur));
	BoitierG->SetRelativeLocation(FVector(0.f, -LongueurCm * 0.5f, Hauteur));
	BoitierD->SetRelativeLocation(FVector(0.f, LongueurCm * 0.5f, Hauteur));
}
