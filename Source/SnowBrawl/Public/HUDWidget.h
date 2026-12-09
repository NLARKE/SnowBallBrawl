#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HUDWidget.generated.h"

class UTextBlock;

UCLASS()
class SNOWBRAWL_API UHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// နှင်းလုံး Size ပြတဲ့ Function
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void UpdateSnowballSize(float Size);

protected:
	// Widget Blueprint ထဲက TextBlock နဲ့ နာမည်တူရမယ်
	UPROPERTY(meta = (BindWidget))
	UTextBlock* Txt_SnowballSize;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_Hint;
};