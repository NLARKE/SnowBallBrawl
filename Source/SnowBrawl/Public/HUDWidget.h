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
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void UpdateBallSize(float Size);

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void UpdateTimer(float RemainingSeconds);

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void UpdateCountdown(int32 Seconds);

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void HideCountdown();

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void UpdateFallCount(int32 PlayerIndex, int32 Falls);

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void ShowResult(const FString& ResultText);

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void HideResult();

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* BallSizeText;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TimerText;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* CountdownText;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* FallCountP1Text;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* FallCountP2Text;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* ResultTextBlock;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* FallCountP3Text;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* FallCountP4Text;
};