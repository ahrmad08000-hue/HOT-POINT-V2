#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DVKPresentationTypes.h"
#include "DVKHud.generated.h"

/** Everything the driving display shows. Filled each frame by the pawn. */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKHudInfo
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FDVKPresentationState State;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString CarName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString CameraMode;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriftScore = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriftMultiplier = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BankedScore = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NitroRemaining = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TurboBoost = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bTractionControl = false;
};

/**
 * A plain driving display drawn with the canvas, no widget asset needed: speed (km/h), gear, an rpm bar with the redline, boost and nitro bars,
 * the drift score with its multiplier, the camera mode and the key list. Set it as the HUD class of the reference mode and call SetInfo every frame.
 */
UCLASS()
class DVKPRESENTATION_API ADVKHud : public AHUD
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "HUD") void SetInfo(const FDVKHudInfo& InInfo) { Info = InInfo; bHasInfo = true; }
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD") bool bShowKeys = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD") float Scale = 1.f;

	virtual void DrawHUD() override;

	/** The text lines the display would show (test hook: no canvas needed). */
	UFUNCTION(BlueprintPure, Category = "HUD") TArray<FString> GetTextLines() const;

private:
	FDVKHudInfo Info;
	bool bHasInfo = false;
	void Bar(float X, float Y, float W, float H, float Fraction, const FLinearColor& Fill, float RedlineFraction = -1.f);
	void Text(const FString& S, float X, float Y, const FLinearColor& C, float TextScale);
};
