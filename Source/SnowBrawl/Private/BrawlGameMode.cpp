#include "BrawlGameMode.h"
#include "BrawlerCharacter.h"
#include "IceFloor.h"
#include "SnowMaskManager.h"
#include "BrawlCamera.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"

ABrawlGameMode::ABrawlGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	BrawlerCharacterClass = ABrawlerCharacter::StaticClass();

	SpawnLocations = {
		FVector(-220.f, -220.f, 120.f), // P1
		FVector(-220.f,  220.f, 120.f), // P2
		FVector(220.f, -220.f, 120.f), // P3
		FVector(220.f,  220.f, 120.f)  // P4
	};

	PlayerSlots.SetNum(4);
	for (int32 i = 0; i < 4; ++i)
	{
		PlayerSlots[i].SlotIndex = i;
		PlayerSlots[i].bJoined = false;
	}
}

void ABrawlGameMode::BeginPlay()
{
	Super::BeginPlay();

	CacheWorldActors();
	RemainingTime = MatchDurationSeconds;
	SetMatchState(EBrawlMatchState::Title);
}

void ABrawlGameMode::CacheWorldActors()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AIceFloor> It(World); It; ++It)
	{
		CachedIceFloor = *It;
		break;
	}

	for (TActorIterator<ASnowMaskManager> It(World); It; ++It)
	{
		CachedSnowMask = *It;
		break;
	}

	for (TActorIterator<ABrawlCamera> It(World); It; ++It)
	{
		CachedCamera = *It;
		break;
	}
}

void ABrawlGameMode::SetMatchState(EBrawlMatchState NewState)
{
	CurrentState = NewState;
	StateTimer = 0.f;
	IdleTimer = 0.f;
	LastCountdownInt = -1;
	LastWholeSecondSent = -1;

	switch (CurrentState)
	{
	case EBrawlMatchState::Title:
		ClearSpawnedCharacters();
		SetCharactersInputEnabled(false);
		RemainingTime = MatchDurationSeconds;
		MatchElapsedTime = 0.f;
		if (CachedSnowMask)
		{
			CachedSnowMask->ResetMask();
		}
		if (CachedCamera)
		{
			CachedCamera->ApplyToPlayers();
		}
		break;

	case EBrawlMatchState::Demo:
		ClearSpawnedCharacters();
		if (CachedIceFloor)
		{
			CachedIceFloor->OnConstruction(CachedIceFloor->GetActorTransform());
			CachedIceFloor->ApplyPlayerCountScale(MaxPlayers);
		}
		if (CachedSnowMask)
		{
			CachedSnowMask->ResetMask();
		}
		RemainingTime = MatchDurationSeconds;
		MatchElapsedTime = 0.f;
		SpawnMatchCharacters(true);
		SetCharactersInputEnabled(false);
		break;

	case EBrawlMatchState::Countdown:
		ClearSpawnedCharacters();
		if (CachedIceFloor)
		{
			CachedIceFloor->OnConstruction(CachedIceFloor->GetActorTransform());
			CachedIceFloor->ApplyPlayerCountScale(GetJoinedPlayerCount());
		}
		if (CachedSnowMask)
		{
			CachedSnowMask->ResetMask();
		}
		RemainingTime = MatchDurationSeconds;
		MatchElapsedTime = 0.f;
		SpawnMatchCharacters(false);
		// カウントダウン中は操作できない (仕様書: カウント中は操作できない)
		SetCharactersInputEnabled(false);
		break;

	case EBrawlMatchState::Playing:
		// 参加したプレイヤーのみ操作有効 (未参加コントローラーは試合中無効)
		SetCharactersInputEnabled(true);
		break;

	case EBrawlMatchState::Result:
		SetCharactersInputEnabled(false);
		break;
	}

	OnMatchStateChanged.Broadcast(CurrentState);

	if (GEngine)
	{
		const TCHAR* StateLabel = TEXT("Title");
		switch (CurrentState)
		{
		case EBrawlMatchState::Demo:      StateLabel = TEXT("Demo"); break;
		case EBrawlMatchState::Countdown: StateLabel = TEXT("Countdown"); break;
		case EBrawlMatchState::Playing:   StateLabel = TEXT("Playing"); break;
		case EBrawlMatchState::Result:    StateLabel = TEXT("Result"); break;
		default: break;
		}
		GEngine->AddOnScreenDebugMessage(10, 2.f, FColor::White, FString::Printf(TEXT("Match State: %s"), StateLabel));
	}
}

bool ABrawlGameMode::TogglePlayerEntry(int32 SlotIndex)
{
	if (CurrentState != EBrawlMatchState::Title || !PlayerSlots.IsValidIndex(SlotIndex))
	{
		return false;
	}

	PlayerSlots[SlotIndex].bJoined = !PlayerSlots[SlotIndex].bJoined;
	IdleTimer = 0.f;
	return true;
}

bool ABrawlGameMode::CancelPlayerEntry(int32 SlotIndex)
{
	if (CurrentState != EBrawlMatchState::Title || !PlayerSlots.IsValidIndex(SlotIndex))
	{
		return false;
	}

	PlayerSlots[SlotIndex].bJoined = false;
	IdleTimer = 0.f;
	return true;
}

int32 ABrawlGameMode::GetJoinedPlayerCount() const
{
	int32 Count = 0;
	for (const FBrawlPlayerMatchData& Slot : PlayerSlots)
	{
		if (Slot.bJoined)
		{
			++Count;
		}
	}
	return Count;
}

bool ABrawlGameMode::CanStartMatch() const
{
	return GetJoinedPlayerCount() >= FMath::Max(2, MinPlayersToStart);
}

void ABrawlGameMode::RequestStartMatch()
{
	if (CurrentState == EBrawlMatchState::Title && CanStartMatch())
	{
		SetMatchState(EBrawlMatchState::Countdown);
	}
}

void ABrawlGameMode::ReturnToTitle()
{
	SetMatchState(EBrawlMatchState::Title);
}

void ABrawlGameMode::StartDemoMatch()
{
	SetMatchState(EBrawlMatchState::Demo);
}

void ABrawlGameMode::NotifyPlayerEliminated(ABrawlerCharacter* EliminatedChar)
{
	if (CurrentState != EBrawlMatchState::Playing || !EliminatedChar)
	{
		return;
	}

	for (FBrawlPlayerMatchData& Slot : PlayerSlots)
	{
		if (Slot.bJoined && Slot.Character == EliminatedChar && !Slot.bEliminated)
		{
			Slot.bEliminated = true;
			Slot.EliminatedTime = MatchElapsedTime;
			break;
		}
	}

	EvaluateMatchEndConditions();
}

void ABrawlGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!CachedIceFloor || !CachedSnowMask || !CachedCamera)
	{
		CacheWorldActors();
	}

	PollStaffEscapeInput(DeltaTime);

	switch (CurrentState)
	{
	case EBrawlMatchState::Title:
		PollTitleAndDemoInputs(DeltaTime);
		IdleTimer += DeltaTime;
		if (IdleTimer >= TitleIdleToDemoSeconds)
		{
			StartDemoMatch();
		}
		break;

	case EBrawlMatchState::Demo:
		PollTitleAndDemoInputs(DeltaTime);
		StateTimer += DeltaTime;
		RemainingTime = FMath::Max(0.f, MatchDurationSeconds - StateTimer);
		if (RemainingTime <= 0.f)
		{
			ReturnToTitle();
		}
		break;

	case EBrawlMatchState::Countdown:
		StateTimer += DeltaTime;
		{
			const float TimeLeft = FMath::Max(0.f, CountdownDurationSeconds - StateTimer);
			const int32 CurrentNum = FMath::Clamp(FMath::CeilToInt(TimeLeft), 1, 3);
			if (CurrentNum != LastCountdownInt)
			{
				LastCountdownInt = CurrentNum;
				OnCountdownTick.Broadcast(CurrentNum);
			}
		}
		if (StateTimer >= CountdownDurationSeconds)
		{
			SetMatchState(EBrawlMatchState::Playing);
		}
		break;

	case EBrawlMatchState::Playing:
		MatchElapsedTime += DeltaTime;
		RemainingTime = FMath::Max(0.f, RemainingTime - DeltaTime);

		{
			const int32 WholeSec = FMath::CeilToInt(RemainingTime);
			if (WholeSec != LastWholeSecondSent)
			{
				LastWholeSecondSent = WholeSec;
				OnMatchTimerUpdated.Broadcast(RemainingTime, RemainingTime <= 10.f);
			}
		}

		EvaluateMatchEndConditions();
		if (CurrentState == EBrawlMatchState::Playing && RemainingTime <= 0.f)
		{
			FinishMatch(true);
		}
		break;

	case EBrawlMatchState::Result:
		StateTimer += DeltaTime;
		{
			APlayerController* PC0 = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
			const bool bPressedA = PC0 && (PC0->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom) || PC0->WasInputKeyJustPressed(EKeys::SpaceBar));
			if (StateTimer >= ResultDurationSeconds || bPressedA)
			{
				ReturnToTitle();
			}
		}
		break;
	}
}

void ABrawlGameMode::PollTitleAndDemoInputs(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* PC0 = World->GetFirstPlayerController();

	if (CurrentState == EBrawlMatchState::Demo)
	{
		// デモ中にいずれかのボタンが押されたらタイトルへ戻る
		if (IsAnyControllerPressedAnyButton() || (PC0 && (PC0->WasInputKeyJustPressed(EKeys::SpaceBar) || PC0->WasInputKeyJustPressed(EKeys::Enter))))
		{
			ReturnToTitle();
		}
		return;
	}

	// タイトル画面: P1..P4 スロット操作 (テスト用に P1 はキーボード Space/Enter/1〜4 も補助対応)
	for (int32 SlotIdx = 0; SlotIdx < MaxPlayers; ++SlotIdx)
	{
		if (PC0)
		{
			// ゲームパッド4台想定: Slot 0..3 に応じたキー (テスト時は Slot 0 に Space/1 も許可)
			const bool bSlotA = (SlotIdx == 0 && (PC0->WasInputKeyJustPressed(EKeys::SpaceBar) || PC0->WasInputKeyJustPressed(EKeys::One))) ||
				(SlotIdx == 1 && PC0->WasInputKeyJustPressed(EKeys::Two)) ||
				(SlotIdx == 2 && PC0->WasInputKeyJustPressed(EKeys::Three)) ||
				(SlotIdx == 3 && PC0->WasInputKeyJustPressed(EKeys::Four));

			const bool bSlotCancel = (SlotIdx == 0 && PC0->WasInputKeyJustPressed(EKeys::BackSpace));

			if (bSlotA)
			{
				TogglePlayerEntry(SlotIdx);
			}
			else if (bSlotCancel)
			{
				CancelPlayerEntry(SlotIdx);
			}
		}
	}

	if (PC0 && (PC0->WasInputKeyJustPressed(EKeys::Enter) || PC0->WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)))
	{
		RequestStartMatch();
	}
}

bool ABrawlGameMode::IsAnyControllerPressedAnyButton() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC)
		{
			continue;
		}

		if (PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom) ||
			PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right) ||
			PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left) ||
			PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top) ||
			PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Right) ||
			PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Left))
		{
			return true;
		}
	}
	return false;
}

void ABrawlGameMode::PollStaffEscapeInput(float DeltaTime)
{
	UWorld* World = GetWorld();
	APlayerController* PC0 = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC0)
	{
		EscHoldTimer = 0.f;
		return;
	}

	// 仕様書: [Esc] 3秒長押し（キーボード） スタッフ用。試合を中断してタイトルに戻る
	if (PC0->IsInputKeyDown(EKeys::Escape))
	{
		EscHoldTimer += DeltaTime;
		if (EscHoldTimer >= StaffEscHoldSeconds)
		{
			EscHoldTimer = 0.f;
			ReturnToTitle();
		}
	}
	else
	{
		EscHoldTimer = 0.f;
	}
}

void ABrawlGameMode::SpawnMatchCharacters(bool bDemoMode)
{
	UWorld* World = GetWorld();
	if (!World || !BrawlerCharacterClass)
	{
		return;
	}

	for (int32 i = 0; i < PlayerSlots.Num(); ++i)
	{
		FBrawlPlayerMatchData& Slot = PlayerSlots[i];
		Slot.bEliminated = false;
		Slot.EliminatedTime = -1.f;
		Slot.Character = nullptr;

		const bool bShouldSpawn = bDemoMode ? (i < 2) : Slot.bJoined;
		if (!bShouldSpawn)
		{
			continue;
		}

		FVector SpawnPos = SpawnLocations.IsValidIndex(i) ? SpawnLocations[i] : FVector(i * 150.f, 0.f, 120.f);
		if (CachedIceFloor)
		{
			SpawnPos.Z = CachedIceFloor->GetTopZ() + 80.f;
		}

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		ABrawlerCharacter* Spawned = World->SpawnActor<ABrawlerCharacter>(
			BrawlerCharacterClass, SpawnPos, FRotator::ZeroRotator, Params);

		Slot.Character = Spawned;
	}

	if (CachedCamera)
	{
		CachedCamera->ApplyToPlayers();
	}
}

void ABrawlGameMode::ClearSpawnedCharacters()
{
	for (FBrawlPlayerMatchData& Slot : PlayerSlots)
	{
		if (Slot.Character && IsValid(Slot.Character))
		{
			Slot.Character->Destroy();
		}
		Slot.Character = nullptr;
		Slot.bEliminated = false;
		Slot.EliminatedTime = -1.f;
	}
}

void ABrawlGameMode::SetCharactersInputEnabled(bool bEnabled)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (const FBrawlPlayerMatchData& Slot : PlayerSlots)
	{
		if (!Slot.Character || !IsValid(Slot.Character))
		{
			continue;
		}

		if (UCharacterMovementComponent* MoveComp = Slot.Character->GetCharacterMovement())
		{
			if (!bEnabled)
			{
				MoveComp->StopMovementImmediately();
				MoveComp->DisableMovement();
			}
			else
			{
				MoveComp->SetMovementMode(MOVE_Walking);
			}
		}

		Slot.Character->SetActorTickEnabled(bEnabled);
	}
}

void ABrawlGameMode::EvaluateMatchEndConditions()
{
	if (CurrentState != EBrawlMatchState::Playing)
	{
		return;
	}

	int32 ActiveJoinedCount = 0;
	int32 AliveOnIceCount = 0;

	for (const FBrawlPlayerMatchData& Slot : PlayerSlots)
	{
		if (!Slot.bJoined)
		{
			continue;
		}
		++ActiveJoinedCount;
		if (!Slot.bEliminated)
		{
			++AliveOnIceCount;
		}
	}

	if (ActiveJoinedCount >= 2 && AliveOnIceCount <= 1)
	{
		FinishMatch(false);
	}
}

void ABrawlGameMode::FinishMatch(bool bTimeExpired)
{
	if (CurrentState != EBrawlMatchState::Playing)
	{
		return;
	}

	int32 WinnerSlot = 0;
	bool bIsDraw = false;
	ComputeRankings(WinnerSlot, bIsDraw);

	OnMatchFinished.Broadcast(WinnerSlot, bIsDraw);
	SetMatchState(EBrawlMatchState::Result);
}

void ABrawlGameMode::ComputeRankings(int32& OutWinnerSlot, bool& OutIsDraw)
{
	Rankings.Reset();
	OutWinnerSlot = 0;
	OutIsDraw = false;

	TArray<FBrawlPlayerMatchData> Survivors;
	TArray<FBrawlPlayerMatchData> Eliminated;

	for (const FBrawlPlayerMatchData& Slot : PlayerSlots)
	{
		if (!Slot.bJoined)
		{
			continue;
		}

		if (!Slot.bEliminated)
		{
			Survivors.Add(Slot);
		}
		else
		{
			Eliminated.Add(Slot);
		}
	}

	// 氷上生存者: 雪玉の大きい順
	Survivors.Sort([](const FBrawlPlayerMatchData& A, const FBrawlPlayerMatchData& B)
		{
			const float SizeA = A.Character ? A.Character->GetBallSize() : 0.f;
			const float SizeB = B.Character ? B.Character->GetBallSize() : 0.f;
			if (!FMath::IsNearlyEqual(SizeA, SizeB))
			{
				return SizeA > SizeB;
			}
			return A.SlotIndex < B.SlotIndex;
		});

	// 脱落者: 脱落が遅いほど上位 (EliminatedTime が大きい順)
	Eliminated.Sort([](const FBrawlPlayerMatchData& A, const FBrawlPlayerMatchData& B)
		{
			if (!FMath::IsNearlyEqual(A.EliminatedTime, B.EliminatedTime))
			{
				return A.EliminatedTime > B.EliminatedTime;
			}
			return A.SlotIndex < B.SlotIndex;
		});

	// 勝者・引き分け判定 (仕様書 ゲームクリア条件シート)
	if (Survivors.Num() == 1)
	{
		OutWinnerSlot = Survivors[0].SlotIndex + 1;
	}
	else if (Survivors.Num() == 0)
	{
		// 最後の2人以上が同時に海に落ちた場合は引き分け
		OutIsDraw = Eliminated.Num() >= 2;
	}
	else if (Survivors.Num() > 1)
	{
		// 時間切れ時: 雪玉が一番大きいPCの勝ち、同サイズなら引き分け
		const float TopSize = Survivors[0].Character ? Survivors[0].Character->GetBallSize() : 0.f;
		const float SecondSize = Survivors[1].Character ? Survivors[1].Character->GetBallSize() : 0.f;
		if (FMath::IsNearlyEqual(TopSize, SecondSize))
		{
			OutIsDraw = true;
		}
		else
		{
			OutWinnerSlot = Survivors[0].SlotIndex + 1;
		}
	}

	int32 CurrentRank = 1;
	for (int32 i = 0; i < Survivors.Num(); ++i)
	{
		FBrawlPlayerRankEntry Entry;
		Entry.PlayerSlot = Survivors[i].SlotIndex + 1;
		Entry.bIsEliminated = false;
		Entry.FinalSnowballSize = Survivors[i].Character ? Survivors[i].Character->GetBallSize() : 0.f;
		Entry.EliminatedElapsedTime = -1.f;

		if (i > 0)
		{
			const float PrevSize = Survivors[i - 1].Character ? Survivors[i - 1].Character->GetBallSize() : 0.f;
			if (!FMath::IsNearlyEqual(Entry.FinalSnowballSize, PrevSize))
			{
				CurrentRank = i + 1;
			}
		}
		Entry.Rank = CurrentRank;
		Rankings.Add(Entry);
	}

	const int32 BaseElimRank = Survivors.Num() + 1;
	int32 ElimRank = BaseElimRank;
	for (int32 i = 0; i < Eliminated.Num(); ++i)
	{
		FBrawlPlayerRankEntry Entry;
		Entry.PlayerSlot = Eliminated[i].SlotIndex + 1;
		Entry.bIsEliminated = true;
		Entry.FinalSnowballSize = Eliminated[i].Character ? Eliminated[i].Character->GetBallSize() : 0.f;
		Entry.EliminatedElapsedTime = Eliminated[i].EliminatedTime;

		if (i > 0 && !FMath::IsNearlyEqual(Eliminated[i].EliminatedTime, Eliminated[i - 1].EliminatedTime))
		{
			ElimRank = BaseElimRank + i;
		}
		Entry.Rank = ElimRank;
		Rankings.Add(Entry);
	}
}