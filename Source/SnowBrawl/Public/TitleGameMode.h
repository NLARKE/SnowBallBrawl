#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TitleGameMode.generated.h"

class UTitleScreenWidget;

UCLASS()
class SNOWBRAWL_API ATitleGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATitleGameMode();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TObjectPtr<UTitleScreenWidget> TitleWidget;
};