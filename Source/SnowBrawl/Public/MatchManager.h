#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MatchManager.generated.h"

class ABrawlerCharacter;

UENUM(BlueprintType)
enum class EMatchState : uint8
{
	Waiting		UMETA(DisplayName = "Waiting"),
	Countdown	UMETA(DisplayName = "Countdown"),
	Playing		UMETA(DisplayName = "Playing"),
	Finished	UMETA(DisplayName = "Finished")
};

UCLASS()
class SNOWBRAWL_API AMatchManager : public AActor
{
	GENERATED_BODY()

public:
	AMatchManager();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Match")
	void StartMatch();

	UFUNCTION(BlueprintCallable, Category = "Match")
	void NotifyPlayerFell(AActor* Player);

	// ---------- Getters (တစ်ခုတည်းသာ) ----------
	UFUNCTION(BlueprintPure, Category = "Match")
	EMatchState GetMatchState() const { return MatchState; }

	UFUNCTION(BlueprintPure, Category = "Match")
	float GetRemainingTime() const { return RemainingTime; }

	UFUNCTION(BlueprintPure, Category = "Match")
	float GetCountdownTime() const { return CountdownTime - StartDisplayDuration; }

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetFallCount(AActor* Player) const;

protected:
	virtual void BeginPlay() override;

	// Title Screen က ရွေးလိုက်တဲ့ player အရေအတွက်အတိုင်း ပြင်ဆင်
	void SetupPlayers();

	// Character အသစ် spawn လုပ်ဖို့ class (မထည့်ရင် level ထဲက character ရဲ့ class ကို သုံး)
	UPROPERTY(EditAnywhere, Category = "Match")
	TSubclassOf<ABrawlerCharacter> BrawlerClass;

	UPROPERTY(EditAnywhere, Category = "Match")
	float MatchDuration = 90.f;

	UPROPERTY(EditAnywhere, Category = "Match")
	float CountdownDuration = 3.f;

	UPROPERTY(EditAnywhere, Category = "Match")
	float StartDisplayDuration = 1.f;

	UPROPERTY(VisibleAnywhere, Category = "Match")
	EMatchState MatchState = EMatchState::Waiting;

	UPROPERTY(VisibleAnywhere, Category = "Match")
	float RemainingTime = 0.f;

	UPROPERTY(VisibleAnywhere, Category = "Match")
	float CountdownTime = 0.f;

	UPROPERTY()
	TMap<AActor*, int32> FallCounts;

	void SetMatchState(EMatchState NewState);
	void FinishMatch();
};