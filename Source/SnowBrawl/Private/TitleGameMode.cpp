#include "TitleGameMode.h"
#include "TitleScreenWidget.h"
#include "GameFramework/PlayerController.h"

ATitleGameMode::ATitleGameMode()
{
	DefaultPawnClass = nullptr; // no character on the title screen
}

void ATitleGameMode::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;

	TitleWidget = CreateWidget<UTitleScreenWidget>(PC, UTitleScreenWidget::StaticClass());
	if (!TitleWidget) return;

	TitleWidget->AddToViewport();
	PC->SetShowMouseCursor(true);

	FInputModeUIOnly InputMode;
	PC->SetInputMode(InputMode);
	TitleWidget->FocusStartButton();
}