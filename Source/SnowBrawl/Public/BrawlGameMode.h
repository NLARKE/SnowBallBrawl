#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BrawlGameMode.generated.h"

class ABrawlerCharacter;
class AIceFloor;
class ASnowMaskManager;
class ABrawlCamera;

// 仕様書 画面遷移シートに基づくゲーム全体の状態
UENUM(BlueprintType)
enum class EBrawlMatchState : uint8
{
	Title     UMETA(DisplayName = "Title"),
	Demo      UMETA(DisplayName = "Demo"),
	Countdown UMETA(DisplayName = "Countdown"),
	Playing   UMETA(DisplayName = "Playing"),
	Result    UMETA(DisplayName = "Result")
};

// 1〜4位 順位表示用の構造体
USTRUCT(BlueprintType)
struct FBrawlPlayerRankEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 PlayerSlot = 0; // 1..4 (P1..P4)

	UPROPERTY(BlueprintReadOnly)
	int32 Rank = 1; // 1..4

	UPROPERTY(BlueprintReadOnly)
	bool bIsEliminated = false;

	UPROPERTY(BlueprintReadOnly)
	float FinalSnowballSize = 0.f;

	UPROPERTY(BlueprintReadOnly)
	float EliminatedElapsedTime = -1.f;
};

// プレイヤーごとの参加・生存・脱落時刻管理
USTRUCT()
struct FBrawlPlayerMatchData
{
	GENERATED_BODY()

	int32 SlotIndex = 0; // 0..3
	bool bJoined = false;
	bool bEliminated = false;
	float EliminatedTime = -1.f;

	UPROPERTY()
	ABrawlerCharacter* Character = nullptr;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMatchStateChanged, EBrawlMatchState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMatchTimerUpdated, float, RemainingSeconds, bool, bLastTenSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCountdownTick, int32, CountdownNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMatchFinished, int32, WinnerSlot, bool, bIsDraw);

// 4人対戦 (P1〜P4) と 画面遷移 (Title -> Countdown -> Playing -> Result / Demo) を統括する GameMode
UCLASS()
class SNOWBRAWL_API ABrawlGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABrawlGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// エントリー操作 (タイトル画面: A参加 / Bまたは再押下で取消 / 2人以上でSTART)
	UFUNCTION(BlueprintCallable, Category = "Brawl|Entry")
	bool TogglePlayerEntry(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Brawl|Entry")
	bool CancelPlayerEntry(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Brawl|Entry")
	int32 GetJoinedPlayerCount() const;

	UFUNCTION(BlueprintCallable, Category = "Brawl|Entry")
	bool CanStartMatch() const;

	// 画面遷移トリガー
	UFUNCTION(BlueprintCallable, Category = "Brawl|Flow")
	void RequestStartMatch();

	UFUNCTION(BlueprintCallable, Category = "Brawl|Flow")
	void ReturnToTitle();

	UFUNCTION(BlueprintCallable, Category = "Brawl|Flow")
	void StartDemoMatch();

	// プレイヤー落下/脱落通知 (BrawlerCharacter から呼ぶ)
	UFUNCTION(BlueprintCallable, Category = "Brawl|Match")
	void NotifyPlayerEliminated(ABrawlerCharacter* EliminatedChar);

	// 現在の状態・残り時間・順位取得
	UFUNCTION(BlueprintPure, Category = "Brawl|Match")
	EBrawlMatchState GetMatchState() const { return CurrentState; }

	UFUNCTION(BlueprintPure, Category = "Brawl|Match")
	float GetRemainingMatchTime() const { return RemainingTime; }

	UFUNCTION(BlueprintPure, Category = "Brawl|Match")
	const TArray<FBrawlPlayerRankEntry>& GetRankings() const { return Rankings; }

	UPROPERTY(BlueprintAssignable, Category = "Brawl|Events")
	FOnMatchStateChanged OnMatchStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Brawl|Events")
	FOnMatchTimerUpdated OnMatchTimerUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Brawl|Events")
	FOnCountdownTick OnCountdownTick;

	UPROPERTY(BlueprintAssignable, Category = "Brawl|Events")
	FOnMatchFinished OnMatchFinished;

protected:
	// 仕様書: 制限時間 90秒 (※60〜120秒で調整可能)
	UPROPERTY(EditAnywhere, Category = "Brawl|Rules")
	float MatchDurationSeconds = 90.f;

	// 仕様書: カウントダウン 3秒
	UPROPERTY(EditAnywhere, Category = "Brawl|Rules")
	float CountdownDurationSeconds = 3.f;

	// 仕様書: リザルト表示時間 10秒 (※Aボタンで短縮可)
	UPROPERTY(EditAnywhere, Category = "Brawl|Rules")
	float ResultDurationSeconds = 10.f;

	// 仕様書: タイトル無操作 30秒 でデモへ遷移
	UPROPERTY(EditAnywhere, Category = "Brawl|Rules")
	float TitleIdleToDemoSeconds = 30.f;

	// 仕様書: 最小参加人数 2人 (最大4人)
	UPROPERTY(EditAnywhere, Category = "Brawl|Rules")
	int32 MinPlayersToStart = 2;

	UPROPERTY(EditAnywhere, Category = "Brawl|Rules")
	int32 MaxPlayers = 4;

	// スタッフ用: [Esc] 3秒長押しでタイトルへ強制復帰
	UPROPERTY(EditAnywhere, Category = "Brawl|Staff")
	float StaffEscHoldSeconds = 3.f;

	// 出現させるキャラクタークラス (未指定なら ABrawlerCharacter)
	UPROPERTY(EditAnywhere, Category = "Brawl|Spawning")
	TSubclassOf<ABrawlerCharacter> BrawlerCharacterClass;

	// 4人分の初期スポーン座標
	UPROPERTY(EditAnywhere, Category = "Brawl|Spawning")
	TArray<FVector> SpawnLocations;

private:
	EBrawlMatchState CurrentState = EBrawlMatchState::Title;
	float StateTimer = 0.f;
	float RemainingTime = 90.f;
	float MatchElapsedTime = 0.f;
	float IdleTimer = 0.f;
	float EscHoldTimer = 0.f;
	int32 LastCountdownInt = -1;
	int32 LastWholeSecondSent = -1;

	TArray<FBrawlPlayerMatchData> PlayerSlots;
	TArray<FBrawlPlayerRankEntry> Rankings;

	UPROPERTY()
	AIceFloor* CachedIceFloor = nullptr;

	UPROPERTY()
	ASnowMaskManager* CachedSnowMask = nullptr;

	UPROPERTY()
	ABrawlCamera* CachedCamera = nullptr;

	void CacheWorldActors();
	void SetMatchState(EBrawlMatchState NewState);
	void PollTitleAndDemoInputs(float DeltaTime);
	void PollStaffEscapeInput(float DeltaTime);
	void SpawnMatchCharacters(bool bDemoMode);
	void ClearSpawnedCharacters();
	void SetCharactersInputEnabled(bool bEnabled);
	void EvaluateMatchEndConditions();
	void FinishMatch(bool bTimeExpired);
	void ComputeRankings(int32& OutWinnerSlot, bool& OutIsDraw);
	bool IsAnyControllerPressedAnyButton() const;
};