// Le message de la touche E : voir HotPointMessageInteraction.h

#include "UI/HotPointMessageInteraction.h"
#include "Engine/Engine.h"
#include "Player/HotPointTouches.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/GameViewportClient.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void FHotPointMessageInteraction::Creer()
{
	if (Contenu.IsValid() || !GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized())
	{
		return;
	}

	const TWeakPtr<FHotPointMessageInteraction> Faible = AsShared();
	const FSlateFontInfo Police = FCoreStyle::GetDefaultFontStyle("Bold", 16);

	Contenu = SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0.f, 0.f, 0.f, 150.f))
		.Visibility_Lambda([Faible]()
		{
			const TSharedPtr<FHotPointMessageInteraction> Moi = Faible.Pin();
			return (Moi.IsValid() && Moi->bVisible) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.55f)).Padding(FMargin(18.f, 8.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Font(Police).ColorAndOpacity(FLinearColor::White)
						.Text_Lambda([Faible]() { const TSharedPtr<FHotPointMessageInteraction> Moi = Faible.Pin(); return Moi.IsValid() ? Moi->Message : FText::GetEmpty(); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
				[
					SNew(SBox).WidthOverride(260.f).HeightOverride(8.f)
						.Visibility_Lambda([Faible]()
						{
							const TSharedPtr<FHotPointMessageInteraction> Moi = Faible.Pin();
							return (Moi.IsValid() && Moi->Progression >= 0.f) ? EVisibility::Visible : EVisibility::Collapsed;
						})
					[
						SNew(SProgressBar)
							.Percent_Lambda([Faible]() { const TSharedPtr<FHotPointMessageInteraction> Moi = Faible.Pin(); return Moi.IsValid() ? FMath::Max(0.f, Moi->Progression) : 0.f; })
							.FillColorAndOpacity(FLinearColor(1.f, 0.8f, 0.3f))
					]
				]
			]
		];
	GEngine->GameViewport->AddViewportWidgetContent(Contenu.ToSharedRef(), 500);
}

void FHotPointMessageInteraction::Retirer()
{
	if (Contenu.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Contenu.ToSharedRef());
	}
	Contenu.Reset();
	bVisible = false;
}

void FHotPointMessageInteraction::Afficher(const FText& InMessage, float InProgression)
{
	Message = HotPointTouches::Touche(TEXT("Agir")) == EKeys::E ? InMessage : FText::FromString(HotPointTouches::InviteAction(InMessage.ToString()));
	Progression = InProgression;
	bVisible = true;
}

void FHotPointMessageInteraction::Masquer()
{
	bVisible = false;
	Progression = -1.f;
}
