#include "MatchManager.h"
#include "BrawlerCharacter.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/PlayerStartPIE.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"

AMatchManager::AMatchManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMatchManager::BeginPlay()
{
	Super::BeginPlay();
	SetupPlayers();		// StartMatch မတိုင်ခင် player တွေ အရင်ပြင်
	StartMatch();
}

void AMatchManager::SetupPlayers()
{
	AGameModeBase* GM = GetWorld()->GetAuthGameMode();
	if (!GM) return;

	const int32 Count = FMath::Clamp(
		UGameplayStatics::GetIntOption(GM->OptionsString, TEXT("Players"), 2), 2, 4);

	// ၁) အရင် match က ပိုနေတဲ့ local player တွေ ဖယ်
	for (int32 i = UGameplayStatics::GetNumPlayerControllers(this) - 1; i >= Count; --i)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, i))
		{
			UGameplayStatics::RemovePlayer(PC, true);
		}
	}

	// ၂) လိုနေတဲ့ local player တွေ ဖန်တီး
	for (int32 i = UGameplayStatics::GetNumPlayerControllers(this); i < Count; ++i)
	{
		UGameplayStatics::CreatePlayer(this, -1, true);
	}

	// ၃) PlayerStart တွေကို Tag (P1, P2, P3, P4) အလိုက် စီ
	TArray<APlayerStart*> Starts;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (!It->IsA<APlayerStartPIE>())
		{
			Starts.Add(*It);
		}
	}
	Starts.Sort([](const APlayerStart& A, const APlayerStart& B)
		{
			return A.PlayerStartTag.LexicalLess(B.PlayerStartTag);
		});
	if (Starts.Num() < Count)
	{
		UE_LOG(LogTemp, Warning, TEXT("Need %d PlayerStarts, found %d"), Count, Starts.Num());
	}

	// ၄) ရှိပြီးသား character တွေ စု
	TArray<ABrawlerCharacter*> Free;
	TSubclassOf<ABrawlerCharacter> SpawnClass = BrawlerClass;
	for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
	{
		if (!SpawnClass) SpawnClass = It->GetClass();
		if (!Cast<APlayerController>(It->GetController()))
		{
			Free.Add(*It);
		}
	}
	if (!SpawnClass) SpawnClass = ABrawlerCharacter::StaticClass();

	// ၅) Player တစ်ယောက်ချင်းကို character တစ်ကောင်စီ ပေး
	for (int32 i = 0; i < Count; ++i)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, i);
		if (!PC) continue;

		FTransform SpawnTransform(GetActorLocation() + FVector(0.f, i * 200.f, 200.f));
		if (Starts.IsValidIndex(i))
		{
			SpawnTransform = Starts[i]->GetActorTransform();
		}

		ABrawlerCharacter* Character = Cast<ABrawlerCharacter>(PC->GetPawn());
		if (!Character)
		{
			if (Free.Num() > 0)
			{
				Character = Free[0];
				Free.RemoveAt(0);
			}
			else
			{
				FActorSpawnParameters Params;
				Params.SpawnCollisionHandlingOverride =
					ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
				Character = GetWorld()->SpawnActor<ABrawlerCharacter>(SpawnClass, SpawnTransform, Params);
			}

			if (!Character) continue;

			APawn* OldPawn = PC->GetPawn();
			PC->Possess(Character);
			if (OldPawn && OldPawn != Character)
			{
				OldPawn->Destroy();
			}
		}

		Character->SetActorLocationAndRotation(SpawnTransform.GetLocation(), SpawnTransform.GetRotation(),
			false, nullptr, ETeleportType::TeleportPhysics);
	}

	// ၆) မသုံးတဲ့ character တွေ ဖျက်
	for (ABrawlerCharacter* Extra : Free)
	{
		Extra->Destroy();
	}
}

void AMatchManager::StartMatch()
{
	FallCounts.Empty();
	CountdownTime = CountdownDuration + StartDisplayDuration;
	RemainingTime = MatchDuration;
	SetMatchState(EMatchState::Countdown);

	// ကစားသမားတွေ ရပ်ထား
	for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
	{
		// ဖျက်ဖို့ စောင့်နေတဲ့ actor တွေကို iterator က ကျော်သွားပါတယ်
		FallCounts.Add(*It, 0);
		if (UCharacterMovementComponent* CMC = It->GetCharacterMovement())
		{
			CMC->DisableMovement();
		}
	}
}

void AMatchManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (MatchState == EMatchState::Countdown)
	{
		CountdownTime -= DeltaTime;

		if (CountdownTime <= 0.f)
		{
			SetMatchState(EMatchState::Playing);

			for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
			{
				if (UCharacterMovementComponent* CMC = It->GetCharacterMovement())
				{
					CMC->SetMovementMode(MOVE_Walking);
				}
			}
		}
		return;
	}

	if (MatchState == EMatchState::Playing)
	{
		RemainingTime -= DeltaTime;

		if (RemainingTime <= 0.f)
		{
			FinishMatch();
		}
	}
}

void AMatchManager::NotifyPlayerFell(AActor* Player)
{
	if (MatchState != EMatchState::Playing || !Player)
	{
		return;
	}

	FallCounts.FindOrAdd(Player)++;
}

void AMatchManager::FinishMatch()
{
	if (MatchState == EMatchState::Finished)
	{
		return;
	}

	SetMatchState(EMatchState::Finished);

	AActor* Winner = nullptr;
	int32 BestFalls = MAX_int32;
	bool bDraw = false;

	UE_LOG(LogTemp, Warning, TEXT("===== MATCH RESULT ====="));
	for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
	{
		// လှုပ်ရှားမှု ရပ်
		if (UCharacterMovementComponent* CMC = It->GetCharacterMovement())
		{
			CMC->DisableMovement();
		}

		const int32 Count = GetFallCount(*It);
		UE_LOG(LogTemp, Warning, TEXT("%s : %d falls"), *It->GetName(), Count);

		// ကျနည်းသူ ရှာ
		if (Count < BestFalls)
		{
			BestFalls = Count;
			Winner = *It;
			bDraw = false;
		}
		else if (Count == BestFalls)
		{
			bDraw = true;
		}
	}

	if (bDraw)
	{
		UE_LOG(LogTemp, Warning, TEXT("DRAW (Falls: %d)"), BestFalls);
	}
	else if (Winner)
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