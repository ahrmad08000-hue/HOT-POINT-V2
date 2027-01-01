// DA8 : voir HotPointTrain.h.

#include "Train/HotPointTrain.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"

namespace
{
	constexpr double HotPointTrainEssieu = 450.0;       // du milieu d'une voiture à chacun de ses bogies [cm]
	constexpr double HotPointTrainCoursePorte = 62.0;   // ouverture d'un vantail [cm]

	/** Pour les photos et les essais de vue : une heure choisie met chaque rame à une place connue (triche, hors version finale). */
	TAutoConsoleVariable<float> CVarHotPointTrainHeure(TEXT("HotPoint.Train.Heure"), -1.f,
		TEXT("Fige l'heure des trains [s] ; -1 : l'heure du serveur"), ECVF_Cheat);
}

AHotPointTrain::AHotPointTrain()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	bReplicates = true;          // l'étape suivante (monter à bord) répliquera les places
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(2.f);
#if WITH_EDITORONLY_DATA
	bIsSpatiallyLoaded = false;  // la rame parcourt toute la ville : jamais déchargée
#endif
	USceneComponent* Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Racine->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Racine);
}

void AHotPointTrain::BeginPlay()
{
	Super::BeginPlay();
	Construire();
}

double AHotPointTrain::LongueurRame() const
{
	const int32 N = Posees.Num();
	return N > 0 ? N * LongueurVoiture + (N - 1) * EcartVoitures : 0.0;
}

void AHotPointTrain::Construire()
{
	const FHotPointRame* R = Reseau.Lire() ? Reseau.Rame(Rame) : nullptr;
	Voie = R ? Reseau.Voies.Find(R->Ligne) : nullptr;
	if (!R || !Voie)
	{
		UE_LOG(LogHotPoint, Error, TEXT("Train %s : rame ou ligne introuvable dans les tables"), *Rame.ToString());
		SetActorTickEnabled(false);
		return;
	}
	Horaire = Reseau.Horaire(*R);
	Decalage = R->Decalage * Horaire.Cycle;

	auto Piece = [this](USceneComponent* Pivot, const TCHAR* Sorte, int32 I, UStaticMesh* Maillage, bool bSolide)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, FName(*FString::Printf(TEXT("%s_%d"), Sorte, I)));
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Maillage);
		C->SetCollisionProfileName(bSolide ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		C->SetCanEverAffectNavigation(false);
		C->SetNetAddressable();
		C->SetupAttachment(Pivot);
		C->RegisterComponent();
		return C;
	};
	Posees.Reset();
	for (int32 I = 0; I < R->Voitures.Num(); ++I)
	{
		FHotPointVoiturePosee& V = Posees.AddDefaulted_GetRef();
		V.Pivot = NewObject<USceneComponent>(this, FName(*FString::Printf(TEXT("Voiture_%d"), I)));
		V.Pivot->SetMobility(EComponentMobility::Movable);
		V.Pivot->SetNetAddressable();
		V.Pivot->SetupAttachment(GetRootComponent());
		V.Pivot->RegisterComponent();
		V.Caisse = Piece(V.Pivot, TEXT("Caisse"), I, Caisses.IsValidIndex(I) ? Caisses[I].Get() : nullptr, true);
		V.Vitres = Piece(V.Pivot, TEXT("Vitres"), I, Vitres.IsValidIndex(I) ? Vitres[I].Get() : nullptr, false);
		V.PortesAvant = Piece(V.Pivot, TEXT("PortesAvant"), I, PortesAvant.IsValidIndex(I) ? PortesAvant[I].Get() : nullptr, true);
		V.PortesArriere = Piece(V.Pivot, TEXT("PortesArriere"), I, PortesArriere.IsValidIndex(I) ? PortesArriere[I].Get() : nullptr, true);
	}
	LireHeure(0.f);
	Placer();
}

double AHotPointTrain::LireHeure(float DeltaSeconds)
{
	const UWorld* W = GetWorld();
	if (!W)
	{
		return HeureCourante;
	}
	const float Figee = CVarHotPointTrainHeure.GetValueOnGameThread();
	if (Figee >= 0.f)
	{
		HeureCourante = Figee;
		return HeureCourante;
	}
	const AGameStateBase* Etat = W->GetGameState();
	double Cible = Etat ? Etat->GetServerWorldTimeSeconds() : W->GetTimeSeconds();
	if (GetNetMode() != NM_Client)
	{
		HeureCourante = Cible;
		return HeureCourante;
	}
	// l'invité reçoit l'heure avec un demi aller-retour de retard ; l'estimation est lissée pour que le train ne sursaute pas
	const APlayerController* PC = W->GetFirstPlayerController();
	if (PC && PC->PlayerState)
	{
		Cible += PC->PlayerState->GetPingInMilliseconds() * 0.0005;
	}
	if (HeureCourante < 0.0 || FMath::Abs(Cible - HeureCourante) > 1.5)
	{
		HeureCourante = Cible;
	}
	else
	{
		HeureCourante += DeltaSeconds;
		HeureCourante += (Cible - HeureCourante) * FMath::Min(1.0, DeltaSeconds * 0.8);
	}
	return HeureCourante;
}

FHotPointEtatTrain AHotPointTrain::EtatA(double T) const
{
	return Horaire.A(T + Decalage);
}

bool AHotPointTrain::PlaceVoiture(int32 I, double S, FTransform& Place) const
{
	if (!Voie || !Posees.IsValidIndex(I))
	{
		return false;
	}
	const double Centre = S + LongueurRame() / 2.0 - LongueurVoiture / 2.0 - I * (LongueurVoiture + EcartVoitures);
	FVector Avant, Arriere, Direction;
	Voie->A(Centre + HotPointTrainEssieu, Avant, Direction);
	Voie->A(Centre - HotPointTrainEssieu, Arriere, Direction);
	Place = FTransform((Avant - Arriere).Rotation(), (Avant + Arriere) / 2.0);
	return true;
}

void AHotPointTrain::Placer()
{
	EtatCourant = EtatA(HeureCourante);
	double Ouverture = 0.0;
	if (EtatCourant.Arret != INDEX_NONE)
	{
		Ouverture = FMath::Clamp(EtatCourant.Depuis - 1.5, 0.0, 1.0) * FMath::Clamp(EtatCourant.Reste - 3.0, 0.0, 1.0);
	}
	for (int32 I = 0; I < Posees.Num(); ++I)
	{
		FHotPointVoiturePosee& V = Posees[I];
		FTransform Place;
		if (!PlaceVoiture(I, EtatCourant.S, Place))
		{
			continue;
		}
		V.Pivot->SetWorldTransform(Place, false, nullptr, ETeleportType::TeleportPhysics);
		V.PortesAvant->SetRelativeLocation(FVector(Ouverture * HotPointTrainCoursePorte, 0.0, 0.0));
		V.PortesArriere->SetRelativeLocation(FVector(-Ouverture * HotPointTrainCoursePorte, 0.0, 0.0));

		// sous la montagne : la voiture n'est ni dessinée ni touchable
		const double Centre = EtatCourant.S + LongueurRame() / 2.0 - LongueurVoiture / 2.0 - I * (LongueurVoiture + EcartVoitures);
		const bool bCacher = Voie->DansTunnel(Centre) && Voie->DansTunnel(Centre + LongueurVoiture) && Voie->DansTunnel(Centre - LongueurVoiture);
		if (bCacher != V.bCachee)
		{
			V.bCachee = bCacher;
			V.Pivot->SetVisibility(!bCacher, true);
			for (UStaticMeshComponent* C : { V.Caisse.Get(), V.PortesAvant.Get(), V.PortesArriere.Get() })
			{
				C->SetCollisionEnabled(bCacher ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
			}
		}
	}
}

void AHotPointTrain::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Voie)
	{
		LireHeure(DeltaSeconds);
		Placer();
	}
}
