#include "TitleScreenWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/SlateTypes.h"
#include "UObject/ConstructorHelpers.h"

UTitleScreenWidget::UTitleScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> Bg(TEXT("/Game/Textures/T_BgTitle.T_BgTitle"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> LogoTex(TEXT("/Game/Textures/T_TitleLogo.T_TitleLogo"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Snow(TEXT("/Game/Textures/T_SnowFlake.T_SnowFlake"));

	BackgroundTexture = Bg.Object;
	LogoTexture = LogoTex.Object;
	SnowTexture = Snow.Object;
	SetIsFocusable(true);
}

TSharedRef<SWidget> UTitleScreenWidget::RebuildWidget()
{
	// The widget tree must exist before Slate is built
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildLayout();
	}
	return Super::RebuildWidget();
}

void UTitleScreenWidget::BuildLayout()
{
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;

	// 1) Background: fills the screen and keeps aspect ratio
	UScaleBox* BgBox = WidgetTree->ConstructWidget<UScaleBox>();
	BgBox->SetStretch(EStretch::ScaleToFill);
	UImage* Bg = WidgetTree->ConstructWidget<UImage>();
	Bg->SetBrushFromTexture(BackgroundTexture, true);
	BgBox->AddChild(Bg);

	UCanvasPanelSlot* BgSlot = Root->AddChildToCanvas(BgBox);
	BgSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	BgSlot->SetOffsets(FMargin(0.f));

	// 2) Snowflakes
	for (int32 i = 0; i < 40; ++i)
	{
		UImage* Flake = WidgetTree->ConstructWidget<UImage>();
		Flake->SetBrushFromTexture(SnowTexture);
		Flake->SetRenderOpacity(FMath::FRandRange(0.4f, 0.9f));
		Flake->SetVisibility(ESlateVisibility::HitTestInvisible);

		const float Size = FMath::FRandRange(18.f, 56.f);
		const FVector2D Pos(FMath::FRandRange(0.f, 1920.f), FMath::FRandRange(-60.f, 1080.f));

		UCanvasPanelSlot* FlakeSlot = Root->AddChildToCanvas(Flake);
		FlakeSlot->SetSize(FVector2D(Size, Size));
		FlakeSlot->SetPosition(Pos);

		Flakes.Add(Flake);
		FlakePositions.Add(Pos);
		FlakeSpeeds.Add(Size * 2.f); // bigger = faster
	}

	// 3) Logo: top center
	Logo = WidgetTree->ConstructWidget<UImage>();
	Logo->SetBrushFromTexture(LogoTexture);

	UCanvasPanelSlot* LogoSlot = Root->AddChildToCanvas(Logo);
	LogoSlot->SetAnchors(FAnchors(0.5f, 0.25f));
	LogoSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	LogoSlot->SetSize(FVector2D(668.f, 360.f));

	BuildPlayerSelect(Root);
	SetPlayerCount(PlayerCount);

	// 4) Buttons
	StartButton = MakeButton(Root, TEXT("スタート"), 0.f);
	StartButton->OnClicked.AddDynamic(this, &UTitleScreenWidget::HandleStartClicked);

	QuitButton = MakeButton(Root, TEXT("終わる"), 115.f);
	QuitButton->OnClicked.AddDynamic(this, &UTitleScreenWidget::HandleQuitClicked);
}

UButton* UTitleScreenWidget::MakeButton(UCanvasPanel* Root, const FString& Label, float OffsetY)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>();

	auto Rounded = [](const FLinearColor& Fill)
		{
			return FSlateRoundedBoxBrush(Fill, 30.f, FLinearColor::White, 4.f);
		};

	FButtonStyle Style = Button->GetStyle();
	Style.SetNormal(Rounded(FLinearColor(0.01f, 0.08f, 0.45f)));
	Style.SetHovered(Rounded(FLinearColor(0.02f, 0.25f, 0.8f)));
	Style.SetPressed(Rounded(FLinearColor(0.005f, 0.04f, 0.25f)));
	Button->SetStyle(Style);

	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
	Text->SetText(FText::FromString(Label));
	Text->SetJustification(ETextJustify::Center);
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = 36;
	Text->SetFont(Font);
	Button->AddChild(Text);

	UCanvasPanelSlot* ButtonSlot = Root->AddChildToCanvas(Button);
	ButtonSlot->SetAnchors(FAnchors(0.5f, 0.795f));
	ButtonSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	ButtonSlot->SetSize(FVector2D(420.f, 100.f));
	ButtonSlot->SetPosition(FVector2D(0.f, OffsetY));
	return Button;
}

void UTitleScreenWidget::BuildPlayerSelect(UCanvasPanel* Root)
{
	auto MakeText = [this](const FString& String, int32 Size)
		{
			UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
			Text->SetText(FText::FromString(String));
			Text->SetJustification(ETextJustify::Center);
			FSlateFontInfo Font = Text->GetFont();
			Font.Size = Size;
			Text->SetFont(Font);
			return Text;
		};

	auto AddRow = [this, Root](float AnchorY)
		{
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
			UCanvasPanelSlot* RowSlot = Root->AddChildToCanvas(Row);
			RowSlot->SetAnchors(FAnchors(0.5f, AnchorY));
			RowSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			RowSlot->SetAutoSize(true);
			return Row;
		};

	// 2P / 3P / 4P buttons
	UHorizontalBox* CountRow = AddRow(0.49f);
	for (int32 Count = 2; Count <= 4; ++Count)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>();
		Button->AddChild(MakeText(FString::Printf(TEXT("  %dP  "), Count), 32));
		CountRow->AddChildToHorizontalBox(Button)->SetPadding(FMargin(14.f, 0.f));
		CountButtons.Add(Button);
	}
	CountButtons[0]->OnClicked.AddDynamic(this, &UTitleScreenWidget::HandleTwoPlayers);
	CountButtons[1]->OnClicked.AddDynamic(this, &UTitleScreenWidget::HandleThreePlayers);
	CountButtons[2]->OnClicked.AddDynamic(this, &UTitleScreenWidget::HandleFourPlayers);

	// P1 - P4 cards. Change these labels to match your real input bindings.
	const TCHAR* Controls[] = { TEXT("WASD\n+ Mouse"), TEXT("Arrow Keys\n+ Right Mouse"),
		TEXT("Gamepad 1"), TEXT("Gamepad 2") };
	const FLinearColor Colors[] = { FLinearColor(0.7f, 0.05f, 0.05f), FLinearColor(0.02f, 0.15f, 0.7f),
		FLinearColor(0.02f, 0.4f, 0.08f), FLinearColor(0.75f, 0.35f, 0.01f) };

	UHorizontalBox* CardRow = AddRow(0.64f);
	for (int32 i = 0; i < 4; ++i)
	{
		UBorder* Card = WidgetTree->ConstructWidget<UBorder>();
		Card->SetBrush(FSlateRoundedBoxBrush(Colors[i], 20.f, FLinearColor::White, 4.f));
		Card->SetPadding(FMargin(24.f, 12.f));
		Card->SetContent(MakeText(FString::Printf(TEXT("P%d\n%s"), i + 1, Controls[i]), 22));
		CardRow->AddChildToHorizontalBox(Card)->SetPadding(FMargin(12.f, 0.f));
		PlayerCards.Add(Card);
	}
}

void UTitleScreenWidget::SetPlayerCount(int32 NewCount)
{
	PlayerCount = FMath::Clamp(NewCount, 2, 4);

	for (int32 i = 0; i < PlayerCards.Num(); ++i)
	{
		// Hidden (not Collapsed) keeps the other cards from moving
		PlayerCards[i]->SetVisibility(i < PlayerCount ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}

	for (int32 i = 0; i < CountButtons.Num(); ++i)
	{
		const bool bActive = (i + 2) == PlayerCount;
		CountButtons[i]->SetBackgroundColor(bActive ? FLinearColor(1.f, 0.6f, 0.05f) : FLinearColor(0.05f, 0.1f, 0.35f));
		CountButtons[i]->SetRenderScale(FVector2D(bActive ? 1.15f : 1.f));
	}
}

void UTitleScreenWidget::HandleTwoPlayers() { SetPlayerCount(2); }
void UTitleScreenWidget::HandleThreePlayers() { SetPlayerCount(3); }
void UTitleScreenWidget::HandleFourPlayers() { SetPlayerCount(4); }

FReply UTitleScreenWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	if (Key == EKeys::Left || Key == EKeys::A || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left)
	{
		SetPlayerCount(PlayerCount - 1);
	}
	else if (Key == EKeys::Right || Key == EKeys::D || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right)
	{
		SetPlayerCount(PlayerCount + 1);
	}
	else if (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up)
	{
		bQuitSelected = false;
	}
	else if (Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
	{
		bQuitSelected = true;
	}
	else if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		if (!InKeyEvent.IsRepeat())
		{
			if (bQuitSelected) { HandleQuitClicked(); }
			else { HandleStartClicked(); }
		}
	}
	else
	{
		return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
	}
	return FReply::Handled();
}

FReply UTitleScreenWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Clicking the background must not lose keyboard focus
	SetKeyboardFocus();
	return FReply::Handled();
}

void UTitleScreenWidget::FocusStartButton()
{
	// The widget itself takes focus and handles all keys
	bQuitSelected = false;
	SetKeyboardFocus();
}

void UTitleScreenWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Time += InDeltaTime;

	const FVector2D ScreenSize = MyGeometry.GetLocalSize();

	for (int32 i = 0; i < Flakes.Num(); ++i)
	{
		FVector2D& Pos = FlakePositions[i];
		Pos.Y += FlakeSpeeds[i] * InDeltaTime;

		if (Pos.Y > ScreenSize.Y)
		{
			Pos = FVector2D(FMath::FRandRange(0.f, ScreenSize.X), -60.f);
		}

		const float Sway = FMath::Sin(Time + i) * 25.f;
		Cast<UCanvasPanelSlot>(Flakes[i]->Slot)->SetPosition(Pos + FVector2D(Sway, 0.f));
		Flakes[i]->SetRenderTransformAngle(Time * 30.f + i * 20.f);
	}

	if (Logo)
	{
		Logo->SetRenderTranslation(FVector2D(0.f, FMath::Sin(Time * 2.f) * 12.f));
	}

	for (UButton* Button : { StartButton.Get(), QuitButton.Get() })
	{
		if (Button)
		{
			const bool bKeySelected = (Button == QuitButton) == bQuitSelected;
			const bool bSelected = Button->IsHovered() || bKeySelected;
			Button->SetRenderScale(FVector2D(bSelected ? 1.1f : 1.f));
		}
	}
}

void UTitleScreenWidget::HandleStartClicked()
{
	// UI-only input mode would stay active in the next level
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
	UGameplayStatics::OpenLevel(this, GameLevelName, true, FString::Printf(TEXT("Players=%d"), PlayerCount));
}

void UTitleScreenWidget::HandleQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}