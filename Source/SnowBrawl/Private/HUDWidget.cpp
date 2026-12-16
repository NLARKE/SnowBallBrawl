#include "HUDWidget.h"
#include "Components/TextBlock.h"

void UHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// စစချင်း ဖျောက်ထား
	if (CountdownText)
	{
		CountdownText->SetVisibility(ESlateVisibility::Collapsed);
		CountdownText->SetText(FText::GetEmpty());
	}
	if (ResultTextBlock)
	{
		ResultTextBlock->SetVisibility(ESlateVisibility::Collapsed);
		ResultTextBlock->SetText(FText::GetEmpty());
	}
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
	if (!CountdownText) return;

	if (Seconds > 0)
	{
		CountdownText->SetVisibility(ESlateVisibility::Visible);
		CountdownText->SetText(FText::FromString(FString::Printf(TEXT("%d"), Seconds)));
	}
	else
	{
		CountdownText->SetVisibility(ESlateVisibility::Visible);
		CountdownText->SetText(FText::FromString(TEXT("FIGHT!")));
	}
}

void UHUDWidget::HideCountdown()
{
	if (CountdownText)
	{
		CountdownText->SetVisibility(ESlateVisibility::Collapsed);
		CountdownText->SetText(FText::GetEmpty());
	}
}

void UHUDWidget::UpdateFallCount(int32 PlayerIndex, int32 Falls)
{
	if (PlayerIndex == 0 && FallCountP1Text)
		FallCountP1Text->SetText(FText::FromString(FString::Printf(TEXT("P1 Falls: %d"), Falls)));
	else if (PlayerIndex == 1 && FallCountP2Text)
		FallCountP2Text->SetText(FText::FromString(FString::Printf(TEXT("P2 Falls: %d"), Falls)));
	else if (PlayerIndex == 2 && FallCountP3Text)
		FallCountP3Text->SetText(FText::FromString(FString::Printf(TEXT("P3 Falls: %d"), Falls)));
	else if (PlayerIndex == 3 && FallCountP4Text)
		FallCountP4Text->SetText(FText::FromString(FString::Printf(TEXT("P4 Falls: %d"), Falls)));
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