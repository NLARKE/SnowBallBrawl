#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TitleScreenWidget.generated.h"

class UBorder;
class UButton;
class UHorizontalBox;
class UCanvasPanel;
class UImage;
class UTexture2D;

UCLASS()
class SNOWBRAWL_API UTitleScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UTitleScreenWidget(const FObjectInitializer& ObjectInitializer);

	void FocusStartButton();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	void BuildLayout();
	void BuildPlayerSelect(UCanvasPanel* Root);
	void SetPlayerCount(int32 NewCount);

	UFUNCTION() void HandleTwoPlayers();
	UFUNCTION() void HandleThreePlayers();
	UFUNCTION() void HandleFourPlayers();

	UPROPERTY() TArray<TObjectPtr<UButton>> CountButtons;
	UPROPERTY() TArray<TObjectPtr<UBorder>> PlayerCards;
	int32 PlayerCount = 2;
	bool bQuitSelected = false;
	UButton* MakeButton(UCanvasPanel* Root, const FString& Label, float OffsetY);

	UFUNCTION()
	void HandleStartClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UPROPERTY() TObjectPtr<UTexture2D> BackgroundTexture;
	UPROPERTY() TObjectPtr<UTexture2D> LogoTexture;
	UPROPERTY() TObjectPtr<UTexture2D> SnowTexture;

	UPROPERTY() TObjectPtr<UImage> Logo;
	UPROPERTY() TObjectPtr<UButton> StartButton;
	UPROPERTY() TObjectPtr<UButton> QuitButton;
	UPROPERTY() TArray<TObjectPtr<UImage>> Flakes;

	TArray<FVector2D> FlakePositions;
	TArray<float> FlakeSpeeds;
	float Time = 0.f;

	// Gameplay level to open. Change to your own level name.
	FName GameLevelName = TEXT("SnowBrawl");
};