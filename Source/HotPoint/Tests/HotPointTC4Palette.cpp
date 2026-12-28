// Études de couleur DA1 en mémoire. Uniquement dans une partie de test locale.
#include "CoreMinimal.h"
#if WITH_EDITOR
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UObjectIterator.h"

namespace HotPointTC4Palette
{
	static void Appliquer(const TArray<FString>& Args, UWorld* W)
	{
		if (!W || W->WorldType != EWorldType::Game || W->GetNetMode() != NM_Standalone ||
			!FParse::Param(FCommandLine::Get(), TEXT("RenderOffScreen")) || Args.Num() != 1) return;
		const FString Variante = Args[0];
		if (Variante != TEXT("0") && Variante != TEXT("A") && Variante != TEXT("B") && Variante != TEXT("C")) return;
		const auto* PC = W->GetFirstPlayerController();
		if (!PC || !PC->PlayerCameraManager) return;
		const FVector Centre = PC->PlayerCameraManager->GetCameraLocation();
		static TMap<TWeakObjectPtr<UInstancedStaticMeshComponent>, TArray<float>> Sources;
		for (auto It = Sources.CreateIterator(); It; ++It)
			if (!It.Key().IsValid()) It.RemoveCurrent();
		const FColor Beton[] = { FColor(154,156,155), FColor(185,183,177), FColor(135,139,140), FColor(161,167,170), FColor(197,198,193) };
		int32 N = 0;
		for (TObjectIterator<UInstancedStaticMeshComponent> It; It; ++It)
		{
			auto* C = *It;
			if (C->GetWorld() != W || C->NumCustomDataFloats != 8 || !C->GetStaticMesh() ||
				!C->GetStaticMesh()->GetPathName().Contains(TEXT("/Facades/"))) continue;
			const TArray<int32> Indices = C->GetInstancesOverlappingSphere(Centre, 18500.f, true);
			if (Indices.IsEmpty()) continue;
			auto& Original = Sources.FindOrAdd(C);
			if (Original.Num() != C->PerInstanceSMCustomData.Num()) Original = C->PerInstanceSMCustomData;
			for (int32 I : Indices)
			{
				if (!Original.IsValidIndex(I * 8 + 7)) continue;
				const float* D = &Original[I * 8];
				const int32 H = FMath::Abs(FMath::RoundToInt(D[0]*1807 + D[1]*5243 + D[2]*8731));
				const FLinearColor Base(D[0],D[1],D[2]);
				FLinearColor Mur = FLinearColor::FromSRGBColor(Beton[H % 5]);
				FLinearColor Accent = FLinearColor::FromSRGBColor(H % 2 ? FColor(47,74,92) : FColor(111,147,168));
				if (Variante == TEXT("B") && H % 3 == 1) Mur = FLinearColor::FromSRGBColor(FColor(130,87,71));
				if (Variante == TEXT("C") && H % 5 == 1) Mur = Base.Desaturate(0.38f);
				if (Variante == TEXT("0")) { Mur = Base; Accent = FLinearColor(D[3],D[4],D[5]); }
				const float Donnees[] = { Mur.R,Mur.G,Mur.B,Accent.R,Accent.G,Accent.B,D[6],D[7] };
				if (C->SetCustomData(I, MakeArrayView(Donnees), false)) ++N;
			}
			C->MarkRenderStateDirty();
		}
		UE_LOG(LogTemp, Display, TEXT("TC4 palette %s : %d instances à moins de 185 m"), *Variante, N);
	}
	static FAutoConsoleCommandWithWorldAndArgs Commande(TEXT("HotPoint.TC4.Palette"), TEXT("Étude hors écran DA1, 0 / A / B / C."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Appliquer));
}
#endif
