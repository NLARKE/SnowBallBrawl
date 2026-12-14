#include "MatchManager.h"
#include "BrawlerCharacter.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"

AMatchManager::AMatchManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMatchManager::BeginPlay()
{
	Super::BeginPlay();
	StartMatch();
}

void AMatchManager::StartMatch()
{
	FallCounts.Empty();

	for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
	{
		FallCounts.Add(*It, 0);
	}

	CountdownTime = CountdownDuration;
	RemainingTime = MatchDuration;
	SetMatchState(EMatchState::Countdown);

	// ကစားသမားတွေ ရပ်ထား
	for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
	{
		if (ABrawlerCharacter* C = *It)
		{
			if (UCharacterMovementComponent* CMC = C->GetCharacterMovement())
			{
				CMC->DisableMovement();
			}
		}
	}
}

void AMatchManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (MatchState == EMatchState::Countdown)
	{
		CountdownTime -= DeltaTime;

		/*if (GEngine)
		{
			const int32 Sec = FMath::CeilToInt(CountdownTime);
			GEngine->AddOnScreenDebugMessage(10, 0.1f, FColor::Yellow,
				FString::Printf(TEXT("START IN: %d"), FMath::Max(0, Sec)));
		}*/

		if (CountdownTime <= 0.f)
		{
			SetMatchState(EMatchState::Playing);

			for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
			{
				if (ABrawlerCharacter* C = *It)
				{
					if (UCharacterMovementComponent* CMC = C->GetCharacterMovement())
					{
						CMC->SetMovementMode(MOVE_Walking);
					}
				}
			}

			/*if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(10, 2.f, FColor::Green, TEXT("FIGHT!"));
			}*/
		}
		return;
	}

	if (MatchState == EMatchState::Playing)
	{
		RemainingTime -= DeltaTime;

		/*if (GEngine)
		{
			const int32 Sec = FMath::Max(0, FMath::CeilToInt(RemainingTime));
			GEngine->AddOnScreenDebugMessage(11, 0.1f, FColor::Cyan,
				FString::Printf(TEXT("TIME: %d"), Sec));
		}*/

		if (RemainingTime <= 0.f)
		{
			FinishMatch();
		}
	}
}

void AMatchManager::NotifyPlayerFell(AActor* Player)
{
	if (MatchState != EMatchState::Playing || !Player) return;

	int32& Count = FallCounts.FindOrAdd(Player);
	Count++;

	/*if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Orange,
			FString::Printf(TEXT("%s fell! (Total: %d)"), *Player->GetName(), Count));
	}*/
}

void AMatchManager::FinishMatch()
{
	if (MatchState == EMatchState::Finished) return;

	SetMatchState(EMatchState::Finished);

	// လှုပ်ရှားမှု ရပ်
	for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
	{
		if (ABrawlerCharacter* C = *It)
		{
			if (UCharacterMovementComponent* CMC = C->GetCharacterMovement())
			{
				CMC->DisableMovement();
			}
		}
	}

	// Fall Count ပြန်စု
	TMap<AActor*, int32> FinalCounts;
	for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
	{
		ABrawlerCharacter* C = *It;
		if (!C) continue;

		int32 Count = 0;
		if (const int32* Found = FallCounts.Find(C))
		{
			Count = *Found;
		}
		FinalCounts.Add(C, Count);
	}

	// ကျနည်းသူ ရှာ
	AActor* Winner = nullptr;
	int32 BestFalls = 999999;

	for (const auto& Pair : FinalCounts)
	{
		if (Pair.Value < BestFalls)
		{
			BestFalls = Pair.Value;
			Winner = Pair.Key;
		}
	}

	/*if (GEngine)
	{
		GEngine->ClearOnScreenDebugMessages();

		for (const auto& Pair : FinalCounts)
		{
			GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::White,
				FString::Printf(TEXT("%s : %d falls"), *Pair.Key->GetName(), Pair.Value));
		}

		if (Winner)
		{
			GEngine->AddOnScreenDebugMessage(20, 15.f, FColor::Green,
				FString::Printf(TEXT("WINNER: %s  (Falls: %d)"),
					*Winner->GetName(), BestFalls));
		}
		else
		{
			GEngine->AddOnScreenDebugMessage(20, 15.f, FColor::Yellow, TEXT("DRAW!"));
		}
	}*/

	UE_LOG(LogTemp, Warning, TEXT("===== MATCH RESULT ====="));
	for (const auto& Pair : FinalCounts)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s : %d falls"), *Pair.Key->GetName(), Pair.Value);
	}
	if (Winner)
	{
		UE_LOG(LogTemp, Warning, TEXT("WINNER: %s (Falls: %d)"), *Winner->GetName(), BestFalls);
	}
}

void AMatchManager::SetMatchState(EMatchState NewState)
{
	MatchState = NewState;
}

int32 AMatchManager::GetFallCount(AActor* Player) const
{
	if (const int32* Found = FallCounts.Find(Player))
	{
		return *Found;
	}
	return 0;
}