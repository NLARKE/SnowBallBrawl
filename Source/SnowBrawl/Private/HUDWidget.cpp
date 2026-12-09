#include "HUDWidget.h"
#include "Components/TextBlock.h"

void UHUDWidget::UpdateSnowballSize(float Size)
{
	if (Txt_SnowballSize)
	{
		Txt_SnowballSize->SetText(
			FText::FromString(FString::Printf(TEXT("Snowball: %.2f"), Size))
		);
	}
}