#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HUDWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;

UCLASS()
class SNOWBRAWL_API UHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UHUDWidget(const FObjectInitializer& ObjectInitializer);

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

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void UpdateCastleSnow(float Stored, float MaxStored);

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
	UTextBlock* FallCountP3Text;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* FallCountP4Text;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* ResultTextBlock;

	// Blueprint မှာ နာမည်တူ TextBlock ထည့်ပါ (မထည့်ရင် BallSizeText သုံးမယ်)
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* CastleSnowText;

	UPROPERTY()
	UTexture2D* StartTexture;

	UPROPERTY()
	UImage* StartImage;
};