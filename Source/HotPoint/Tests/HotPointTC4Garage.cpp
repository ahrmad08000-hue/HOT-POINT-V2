// Présentation de chaque carrosserie avec sa peinture du jeu. Jamais en réseau ni en distribution.
#include "CoreMinimal.h"
#if WITH_EDITOR
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointTC4Garage
{
	static void Presenter(const TArray<FString>& Args, UWorld* W)
	{
		if (!W || W->WorldType != EWorldType::Game || W->GetNetMode() != NM_Standalone ||
			!FParse::Param(FCommandLine::Get(), TEXT("RenderOffScreen")) || Args.Num() != 4) return;
		APlayerController* PC = W->GetFirstPlayerController();
		if (!PC) return;
		static TWeakObjectPtr<AHotPointVoiture> Precedente;
		static TWeakObjectPtr<ACameraActor> Camera;
		if (Precedente.IsValid() && Precedente->GetWorld() == W) Precedente->Destroy();
		if (!Camera.IsValid() || Camera->GetWorld() != W) Camera = W->SpawnActor<ACameraActor>();
		if (!Camera.IsValid()) return;

		const FVector Centre(-45252., -31371., 80.);
		FHitResult Hit;
		FCollisionQueryParams Trace(SCENE_QUERY_STAT(AtelierTC4), false, PC->GetPawn());
		if (!W->LineTraceSingleByChannel(Hit, Centre + FVector(0.,0.,175.), Centre - FVector(0.,0.,700.), ECC_Visibility, Trace)) return;
		const FVector Sol = Hit.ImpactPoint;
		const bool bPolice = Args[1] == TEXT("police");
		const FTransform Pose(FRotator(0., 142., 0.), Sol + FVector(0.,0.,69.));
		auto* V = W->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Pose, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!V) return;
		Precedente = V;
		V->bGaree = true;
		V->bModeleDeRue = Args[1] == TEXT("rue");
		V->TypeVoiture = bPolice ? TEXT("POLICE") : TEXT("CIVIL");
		V->PreparerModele(FName(*Args[0]));
		V->FinishSpawning(Pose);
		if (!IsValid(V)) return;
		const bool bPeinture = V->bModeleDeRue || V->DefinirHabillage(FCString::Atoi(*Args[2]), false);
		// Caler les pneus à hauteur de route en conservant la taille et la suspension propres à ce modèle.
		const auto& R = V->GetConduitePoursuite().GetReglages();
		const double Enfonce = FMath::Clamp(R.masse_kg * 9.81 / (4.0 * FMath::Max(1.f,R.raideur_n_m)) * 100.0, 0.0, double(R.longueur_ressort_cm));
		const double H = R.centre_masse_bas_cm + R.longueur_ressort_cm - Enfonce + R.rayon_sonde_cm;
		V->SetActorLocation(Sol + FVector(0.,0.,H),false,nullptr,ETeleportType::TeleportPhysics);
		const double K = FMath::Clamp((R.demi_empattement_cm+89.) / 225., .89, 1.24);
		const FVector Oeil = Sol + FVector(-773.*K, -62.*K, 164.);
		Camera->SetActorLocationAndRotation(Oeil, (Sol + FVector(0.,-16.,82.) - Oeil).Rotation());
		Camera->GetCameraComponent()->SetFieldOfView(46.f);
		PC->SetViewTarget(Camera.Get());
		UE_LOG(LogTemp, Display, TEXT("TC4GARAGE %s %s %s teinte %s"), *Args[3], *V->GetNomCarrosserie(),
			bPeinture && V->GetNomCarrosserie() == Args[3] ? TEXT("OK") : TEXT("ECART"), *Args[2]);
	}
	static FAutoConsoleCommandWithWorldAndArgs Commande(TEXT("HotPoint.TC4.Garage"),TEXT("Présentation locale pour les captures."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Presenter));
}
#endif
