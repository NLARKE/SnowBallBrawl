#include "HUDWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"

UHUDWidget::UHUDWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> Start(
		TEXT("/Game/Textures/T_Start.T_Start"));
	StartTexture = Start.Object;
}

void UHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// スタート ပုံကို C++ နဲ့ screen အလယ်မှာ ထည့်
	UCanvasPanel* Root = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	if (Root && StartTexture && !StartImage)
	{
		StartImage = WidgetTree->ConstructWidget<UImage>();
		StartImage->SetBrushFromTexture(StartTexture);

		UCanvasPanelSlot* ImageSlot = Root->AddChildToCanvas(StartImage);
		ImageSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		ImageSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		ImageSlot->SetPosition(FVector2D::ZeroVector);
		ImageSlot->SetSize(FVector2D(573.f, 321.f)); // 191x107 x 3
	}

	// 3, 2, 1 ကို အကြီးနဲ့ အလယ်မှာ
	if (CountdownText)
	{
		FSlateFontInfo Font = CountdownText->GetFont();
		Font.Size = 160;
		Font.OutlineSettings.OutlineSize = 8;
		Font.OutlineSettings.OutlineColor = FLinearColor(0.01f, 0.05f, 0.3f);
		CountdownText->SetFont(Font);
		CountdownText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		CountdownText->SetJustification(ETextJustify::Center);

		if (UCanvasPanelSlot* TextSlot = Cast<UCanvasPanelSlot>(CountdownText->Slot))
		{
			TextSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			TextSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			TextSlot->SetPosition(FVector2D::ZeroVector);
			TextSlot->SetAutoSize(true);
		}
	}

	HideCountdown();
	HideResult();
}

void UHUDWidget::UpdateBallSize(float Size)
{
	if (BallSizeText)
	{
		BallSizeText->SetText(FText::FromString(
			FString::Printf(TEXT("Snowball: %.2f"), Size)));
	}
}

void UHUDWidget::UpdateTimer(float RemainingSeconds)
{
	if (TimerText)
	{
		const int32 Sec = FMath::Max(0, FMath::CeilToInt(RemainingSeconds));
		TimerText->SetText(FText::FromString(
			FString::Printf(TEXT("TIME: %d"), Sec)));
	}
}

void UHUDWidget::UpdateCountdown(int32 Seconds)
{
	// Seconds > 0 : ဂဏန်း,  0 : スタート ပုံ
	if (CountdownText)
	{
		CountdownText->SetVisibility(Seconds > 0
			? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		CountdownText->SetText(FText::AsNumber(Seconds));
	}
	if (StartImage)
	{
		StartImage->SetVisibility(Seconds > 0
			? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void UHUDWidget::HideCountdown()
{
	if (CountdownText)
	{
		CountdownText->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (StartImage)
	{
		StartImage->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UHUDWidget::UpdateFallCount(int32 PlayerIndex, int32 Falls)
{
	// Fall count ပိတ်ထား — ဗလာထားလို့ရ
}

void UHUDWidget::ShowResult(const FString& ResultText)
{
	if (ResultTextBlock)
	{
		ResultTextBlock->SetVisibility(ESlateVisibility::Visible);
		ResultTextBlock->SetText(FText::FromString(ResultText));
	}
}

void UHUDWidget::HideResult()
{
	if (ResultTextBlock)
	{
		ResultTextBlock->SetVisibility(ESlateVisibility::Collapsed);
		ResultTextBlock->SetText(FText::GetEmpty());
	}
}

void UHUDWidget::UpdateCastleSnow(float Stored, float MaxStored)
{
	if (CastleSnowText)
	{
		CastleSnowText->SetText(FText::FromString(
			FString::Printf(TEXT("Castle: %.1f / %.1f"), Stored, MaxStored)));
	}
}