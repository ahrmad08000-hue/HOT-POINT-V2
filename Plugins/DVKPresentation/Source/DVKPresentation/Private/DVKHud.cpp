#include "DVKHud.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "CanvasItem.h"

TArray<FString> ADVKHud::GetTextLines() const
{
	TArray<FString> L;
	const FDVKPresentationState& S = Info.State;
	L.Add(FString::Printf(TEXT("%d km/h"), FMath::RoundToInt(S.SpeedKph)));
	const FString Gear = S.Gear < 0 ? TEXT("R") : (S.Gear == 0 ? TEXT("N") : FString::FromInt(S.Gear));
	L.Add(FString::Printf(TEXT("GEAR %s"), *Gear));
	L.Add(FString::Printf(TEXT("%d rpm"), FMath::RoundToInt(S.EngineRpm)));
	L.Add(FString::Printf(TEXT("DRIFT %d  x%.1f  (bank %d)"), FMath::RoundToInt(Info.DriftScore), Info.DriftMultiplier, FMath::RoundToInt(Info.BankedScore)));
	L.Add(Info.CarName);
	L.Add(FString::Printf(TEXT("camera: %s"), *Info.CameraMode));
	return L;
}

void ADVKHud::Text(const FString& S, float X, float Y, const FLinearColor& C, float TextScale)
{
	if (!Canvas) return;
	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(S), Font, C);
	Item.Scale = FVector2D(TextScale, TextScale);
	Item.EnableShadow(FLinearColor(0, 0, 0, 0.8f));
	Canvas->DrawItem(Item);
}

void ADVKHud::Bar(float X, float Y, float W, float H, float Fraction, const FLinearColor& Fill, float RedlineFraction)
{
	if (!Canvas) return;
	FCanvasTileItem Back(FVector2D(X, Y), FVector2D(W, H), FLinearColor(0.f, 0.f, 0.f, 0.55f));
	Back.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Back);
	const float F = FMath::Clamp(Fraction, 0.f, 1.f);
	FLinearColor C = Fill;
	if (RedlineFraction > 0.f && F >= RedlineFraction) C = FLinearColor(1.f, 0.15f, 0.1f, 1.f);
	FCanvasTileItem Front(FVector2D(X + 2.f, Y + 2.f), FVector2D((W - 4.f) * F, H - 4.f), C);
	Front.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Front);
	if (RedlineFraction > 0.f)
	{
		FCanvasTileItem Mark(FVector2D(X + (W - 4.f) * RedlineFraction, Y), FVector2D(2.f, H), FLinearColor(1.f, 1.f, 1.f, 0.9f));
		Canvas->DrawItem(Mark);
	}
}

void ADVKHud::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !bHasInfo) return;
	const float K = Scale * FMath::Clamp(Canvas->SizeY / 1080.f, 0.6f, 2.f);
	const float W = Canvas->SizeX, H = Canvas->SizeY;
	const FDVKPresentationState& S = Info.State;

	// speed and gear, bottom right
	const float BX = W - 420.f * K, BY = H - 250.f * K;
	Text(FString::Printf(TEXT("%d"), FMath::RoundToInt(S.SpeedKph)), BX, BY, FLinearColor::White, 3.2f * K);
	Text(TEXT("km/h"), BX + 220.f * K, BY + 60.f * K, FLinearColor(0.8f, 0.8f, 0.8f, 1.f), 1.0f * K);
	const FString Gear = S.Gear < 0 ? TEXT("R") : (S.Gear == 0 ? TEXT("N") : FString::FromInt(S.Gear));
	Text(Gear, BX + 300.f * K, BY - 10.f * K, FLinearColor(1.f, 0.85f, 0.2f, 1.f), 3.2f * K);

	// rpm bar with the redline at the limiter
	const float Limit = FMath::Max(S.RevLimitRpm, 1000.f);
	Bar(BX - 40.f * K, BY + 115.f * K, 440.f * K, 22.f * K, S.EngineRpm / Limit, FLinearColor(0.25f, 0.75f, 1.f, 1.f), 0.92f);
	Text(FString::Printf(TEXT("%d rpm"), FMath::RoundToInt(S.EngineRpm)), BX - 40.f * K, BY + 140.f * K, FLinearColor::White, 0.9f * K);

	// boost and nitro
	Bar(BX - 40.f * K, BY + 175.f * K, 215.f * K, 14.f * K, Info.TurboBoost, FLinearColor(0.4f, 1.f, 0.5f, 1.f));
	Text(TEXT("boost"), BX - 40.f * K, BY + 190.f * K, FLinearColor(0.8f, 1.f, 0.8f, 1.f), 0.7f * K);
	Bar(BX + 185.f * K, BY + 175.f * K, 215.f * K, 14.f * K, Info.NitroRemaining, FLinearColor(0.35f, 0.6f, 1.f, 1.f));
	Text(TEXT("nitro"), BX + 185.f * K, BY + 190.f * K, FLinearColor(0.7f, 0.85f, 1.f, 1.f), 0.7f * K);

	// drift score, top centre
	if (Info.DriftScore > 0.5f || Info.BankedScore > 0.5f)
	{
		Text(FString::Printf(TEXT("DRIFT %d  x%.1f"), FMath::RoundToInt(Info.DriftScore), Info.DriftMultiplier), W * 0.5f - 160.f * K, 60.f * K, FLinearColor(1.f, 0.8f, 0.2f, 1.f), 1.6f * K);
		Text(FString::Printf(TEXT("bank %d"), FMath::RoundToInt(Info.BankedScore)), W * 0.5f - 160.f * K, 100.f * K, FLinearColor::White, 0.9f * K);
	}

	// car and camera, top left; key list, bottom left
	Text(Info.CarName, 30.f * K, 30.f * K, FLinearColor::White, 1.1f * K);
	Text(FString::Printf(TEXT("camera: %s"), *Info.CameraMode), 30.f * K, 60.f * K, FLinearColor(0.8f, 0.8f, 0.8f, 1.f), 0.8f * K);
	if (S.bABSActive) Text(TEXT("ABS"), 30.f * K, 90.f * K, FLinearColor(1.f, 0.6f, 0.1f, 1.f), 0.9f * K);
	if (Info.bTractionControl) Text(TEXT("TC"), 100.f * K, 90.f * K, FLinearColor(1.f, 0.6f, 0.1f, 1.f), 0.9f * K);
	if (bShowKeys)
	{
		Text(TEXT("W/S throttle-brake   A/D steer   Space handbrake   Shift nitro   E/Q gear   C camera   R reset"), 30.f * K, H - 50.f * K, FLinearColor(1.f, 1.f, 1.f, 0.75f), 0.7f * K);
	}
}
