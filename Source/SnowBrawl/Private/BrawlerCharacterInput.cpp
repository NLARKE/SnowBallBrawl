// ABrawlerCharacter ရဲ့ Tick နဲ့ player ၄ ယောက်လုံးရဲ့ input
#include "BrawlerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HUDWidget.h"
#include "MatchManager.h"
#include "PlayerCastle.h"

bool ABrawlerCharacter::CanAct() const
{
	for (TActorIterator<AMatchManager> It(GetWorld()); It; ++It)
	{
		return It->GetMatchState() == EMatchState::Playing;
	}
	return true;
}

// Slot 0-3 = local player ID (P1-P4)
int32 ABrawlerCharacter::GetPlayerSlotIndex() const
{
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (const ULocalPlayer* LP = PC->GetLocalPlayer())
		{
			return LP->GetControllerId();
		}
	}
	return INDEX_NONE;
}

void ABrawlerCharacter::ControlPlayer(APlayerController* Keyboard, const FBrawlerKeys& Keys, float DeltaTime)
{
	if (bIsFalling) return;

	float Forward = 0.f, Right = 0.f;
	if (Keyboard->IsInputKeyDown(Keys.Up))    Forward += 1.f;
	if (Keyboard->IsInputKeyDown(Keys.Down))  Forward -= 1.f;
	if (Keyboard->IsInputKeyDown(Keys.Right)) Right += 1.f;
	if (Keyboard->IsInputKeyDown(Keys.Left))  Right -= 1.f;

	const bool bPressed = Keyboard->WasInputKeyJustPressed(Keys.Throw)
		|| Keyboard->WasInputKeyJustPressed(Keys.AltThrow);
	const bool bHeld = Keyboard->IsInputKeyDown(Keys.Throw)
		|| Keyboard->IsInputKeyDown(Keys.AltThrow);

	if (Keyboard->WasInputKeyJustPressed(Keys.Castle))
	{
		if (bInCastleMode)
		{
			ExitCastleMode();
		}
		else
		{
			TryEnterCastleMode();
		}
		bIsChargingThrow = false;
		CurrentChargeTime = 0.f;
		AimMarkerMesh->SetVisibility(false);
	}

	if (bInCastleMode)
	{
		// ရဲတိုက်ထဲမှာ လှည့်ရုံပဲ
		AddActorWorldRotation(FRotator(0.f, Right * 90.f * DeltaTime, 0.f));
	}
	else
	{
		// AddMovementInput သုံးမှ ဘောလုံး ကြီးလာမယ်
		AddMovementInput(FVector::ForwardVector, Forward);
		AddMovementInput(FVector::RightVector, Right);
	}

	if (bPressed && !bIsChargingThrow)
	{
		if (bInCastleMode)
		{
			bIsChargingThrow = true;
			CurrentChargeTime = 0.f;
		}
		else
		{
			StartChargingThrow();
		}
	}

	if (!bIsChargingThrow) return;

	if (bHeld)
	{
		CurrentChargeTime = FMath::Min(CurrentChargeTime + DeltaTime, MaxChargeTime);
		UpdateAimMarker();
		return;
	}

	// ခလုတ် လွှတ်လိုက်ရင် ပစ် (အမြန်နှိပ်ရင်လည်း အနည်းဆုံး အကွာအဝေး ရောက်)
	CurrentChargeTime = FMath::Max(CurrentChargeTime, MaxChargeTime * 0.2f);
	if (bInCastleMode)
	{
		FireFromCastle();
		bIsChargingThrow = false;
		CurrentChargeTime = 0.f;
		AimMarkerMesh->SetVisibility(false);
	}
	else
	{
		ReleaseAndThrow();
	}
}

void ABrawlerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const int32 Slot = GetPlayerSlotIndex();

	// ========== 1) Spawn (2P/3P/4P အားလုံး) ==========
	if (!bHasSetSpawnLocation && Slot >= 0 && Slot < 4)
	{
		const FVector Spawns[] = {
			FVector(700.f, -700.f, 50.f), FVector(-700.f, -700.f, 50.f),
			FVector(-700.f, 700.f, 50.f), FVector(700.f, 700.f, 50.f) };

		SetActorLocation(Spawns[Slot], false, nullptr, ETeleportType::TeleportPhysics);
		RespawnLocation = Spawns[Slot];
		LastLocation = Spawns[Slot];
		bHasSetSpawnLocation = true;
	}

	// ========== 2) Input (P1 ရဲ့ controller က keyboard ကို ဖတ်) ==========
	APlayerController* PC = Cast<APlayerController>(GetController());
	const bool bPlaying = CanAct();

	if (!bPlaying)
	{
		bIsChargingThrow = false;
		CurrentChargeTime = 0.f;
		AimMarkerMesh->SetVisibility(false);
	}
	else if (PC && Slot == 0)
	{
		// Up, Down, Left, Right, Throw, AltThrow, Castle
		const FBrawlerKeys Keys[] = {
			{ EKeys::W, EKeys::S, EKeys::A, EKeys::D,
				EKeys::LeftMouseButton, EKeys::SpaceBar, EKeys::F },
			{ EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right,
				EKeys::RightMouseButton, EKeys::RightControl, EKeys::RightShift },
			{ EKeys::I, EKeys::K, EKeys::J, EKeys::L,
				EKeys::U, EKeys::U, EKeys::O },
			{ EKeys::NumPadEight, EKeys::NumPadFive, EKeys::NumPadFour, EKeys::NumPadSix,
				EKeys::NumPadZero, EKeys::NumPadZero, EKeys::Decimal } };

		for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
		{
			const int32 OtherSlot = It->GetPlayerSlotIndex();
			if (OtherSlot >= 0 && OtherSlot < 4)
			{
				It->ControlPlayer(PC, Keys[OtherSlot], DeltaTime);
			}
		}
	}

	// ========== 3) အားလုံး ==========
	TryAutoDeposit();
	UpdateRolling(DeltaTime);
	ApplyHeavyWeight(DeltaTime);
	CheckFallAndRespawn(DeltaTime);

	UpdateSprite();

	// ========== 4) HUD ==========
	if (!HUDWidgetInstance) return;

	HUDWidgetInstance->UpdateBallSize(BallSize);
	if (MyCastle)
	{
		HUDWidgetInstance->UpdateCastleSnow(MyCastle->GetStoredSnow(), MyCastle->MaxStoredSnow);
	}

	for (TActorIterator<AMatchManager> It(GetWorld()); It; ++It)
	{
		const EMatchState State = It->GetMatchState();
		if (State == EMatchState::Countdown)
		{
			HUDWidgetInstance->HideResult();
			HUDWidgetInstance->UpdateCountdown(
				FMath::Max(0, FMath::CeilToInt(It->GetCountdownTime())));
		}
		else if (State == EMatchState::Playing)
		{
			HUDWidgetInstance->HideCountdown();
			HUDWidgetInstance->HideResult();
			HUDWidgetInstance->UpdateTimer(It->GetRemainingTime());
		}
		else if (State == EMatchState::Finished)
		{
			HUDWidgetInstance->HideCountdown();
			HUDWidgetInstance->ShowResult(TEXT("TIME UP!"));
		}
		break;
	}
}