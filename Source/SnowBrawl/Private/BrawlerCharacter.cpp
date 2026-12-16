#include "BrawlerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"
#include "InputCoreTypes.h"
#include "SnowMaskManager.h"
#include "IceFloorManager.h"
#include "IceCell.h"
#include "ThrownSnowball.h"
#include "HUDWidget.h"
#include "Blueprint/UserWidget.h"
#include "MatchManager.h"

ABrawlerCharacter::ABrawlerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 40.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeScale3D(FVector(0.8f));

	RollBall = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RollBall"));
	RollBall->SetupAttachment(GetCapsuleComponent());
	RollBall->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	AimMarkerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AimMarkerMesh"));
	AimMarkerMesh->SetupAttachment(GetRootComponent());
	AimMarkerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AimMarkerMesh->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereAsset.Succeeded())
	{
		BodyMesh->SetStaticMesh(SphereAsset.Object);
		RollBall->SetStaticMesh(SphereAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderAsset.Succeeded())
	{
		AimMarkerMesh->SetStaticMesh(CylinderAsset.Object);
		AimMarkerMesh->SetRelativeScale3D(FVector(0.9f, 0.9f, 0.05f));
	}

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = BaseSpeed;
	BallSize = StartBallSize;
}

void ABrawlerCharacter::BeginPlay()
{
	Super::BeginPlay();

	BallSize = StartBallSize;
	StartLocation = GetActorLocation();
	LastLocation = StartLocation;
	GetCharacterMovement()->MaxWalkSpeed = BaseSpeed;
	UpdateBallTransform();
	GetCharacterMovement()->bRunPhysicsWithNoController = true;

	for (TActorIterator<ASnowMaskManager> It(GetWorld()); It; ++It)
	{
		SnowManager = *It;
		break;
	}
	for (TActorIterator<AIceFloorManager> It(GetWorld()); It; ++It)
	{
		FloorManager = *It;
		break;
	}

	LastBallLocation = RollBall->GetComponentLocation();
	if (AimMarkerMesh)
	{
		AimMarkerMesh->SetVisibility(false);
	}

	bHasSetSpawnLocation = false;
	SpawnProtectTime = GetWorld()->GetTimeSeconds() + 2.5f;
	bIsFalling = false;

	if (IsLocallyControlled() && HUDWidgetClass && !HUDWidgetInstance)
	{
		APlayerController* PC = Cast<APlayerController>(GetController());
		if (PC)
		{
			HUDWidgetInstance = CreateWidget<UHUDWidget>(PC, HUDWidgetClass);
			if (HUDWidgetInstance)
			{
				HUDWidgetInstance->AddToViewport();
				HUDWidgetInstance->UpdateBallSize(BallSize);
				HUDWidgetInstance->HideCountdown();
				HUDWidgetInstance->HideResult();
			}
		}
	}
}

void ABrawlerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindAxisKey(EKeys::Gamepad_LeftY, this, &ABrawlerCharacter::MoveForward);
	PlayerInputComponent->BindAxisKey(EKeys::Gamepad_LeftX, this, &ABrawlerCharacter::MoveRight);
}

void ABrawlerCharacter::MoveForward(float Value)
{
	AddMovementInput(FVector::ForwardVector, Value);
}

void ABrawlerCharacter::MoveRight(float Value)
{
	AddMovementInput(FVector::RightVector, Value);
}

void ABrawlerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// ========== ၁) Spawn Location (နာမည် Sort + ၄ ယောက် စုံမှ) ==========
	if (!bHasSetSpawnLocation)
	{
		TArray<ABrawlerCharacter*> AllBrawlers;
		for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
		{
			if (*It)
			{
				AllBrawlers.Add(*It);
			}
		}

		if (AllBrawlers.Num() >= 4)
		{
			AllBrawlers.Sort([](const ABrawlerCharacter& A, const ABrawlerCharacter& B)
				{
					return A.GetName() < B.GetName();
				});

			const int32 MyIndex = AllBrawlers.IndexOfByKey(this);

			FVector FixedSpawn = FVector(0.f, 0.f, 100.f);
			switch (MyIndex)
			{
			case 0: FixedSpawn = FVector(300.f, -200.f, 120.f); break;
			case 1: FixedSpawn = FVector(-300.f, -200.f, 120.f); break;
			case 2: FixedSpawn = FVector(-300.f, 200.f, 120.f); break;
			case 3: FixedSpawn = FVector(300.f, 200.f, 120.f); break;
			default: FixedSpawn = FVector(0.f, 0.f, 120.f); break;
			}

			SetActorLocation(FixedSpawn, false, nullptr, ETeleportType::TeleportPhysics);
			RespawnLocation = FixedSpawn;
			bHasSetSpawnLocation = true;

			if (GEngine && MyIndex != INDEX_NONE)
			{
				GEngine->AddOnScreenDebugMessage(
					MyIndex, 8.f, FColor::Cyan,
					FString::Printf(TEXT("%s → Slot %d  %s"),
						*GetName(), MyIndex, *FixedSpawn.ToString()));
			}
		}
	}

	// ========== ၂) Input (P1 Controller ပဲ) ==========
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC)
	{
		int32 PlayerIndex = 0;
		if (ULocalPlayer* LP = PC->GetLocalPlayer())
		{
			PlayerIndex = LP->GetControllerId();
		}

		if (PlayerIndex == 0)
		{
			float Forward1 = 0.f, Right1 = 0.f;
			if (PC->IsInputKeyDown(EKeys::W)) Forward1 += 1.f;
			if (PC->IsInputKeyDown(EKeys::S)) Forward1 -= 1.f;
			if (PC->IsInputKeyDown(EKeys::D)) Right1 += 1.f;
			if (PC->IsInputKeyDown(EKeys::A)) Right1 -= 1.f;

			if (Forward1 != 0.f) AddMovementInput(FVector::ForwardVector, Forward1);
			if (Right1 != 0.f)   AddMovementInput(FVector::RightVector, Right1);

			const bool bThrowHeld1 = PC->IsInputKeyDown(EKeys::LeftMouseButton);
			const bool bThrowPressed1 = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);

			if (bThrowPressed1) StartChargingThrow();
			if (bIsChargingThrow && bThrowHeld1)
			{
				CurrentChargeTime = FMath::Clamp(CurrentChargeTime + DeltaTime, 0.f, FMath::Max(0.1f, MaxChargeTime));
				UpdateAimMarker();
			}
			if (bIsChargingThrow && !bThrowHeld1)
			{
				ReleaseAndThrow();
			}

			TArray<ABrawlerCharacter*> Others;
			for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
			{
				ABrawlerCharacter* Other = *It;
				if (Other && Other != this)
				{
					Others.Add(Other);
				}
			}

			// နာမည်နဲ့ စဉ် → P2/P3/P4 တည်ငြိမ်
			Others.Sort([](const ABrawlerCharacter& A, const ABrawlerCharacter& B)
				{
					return A.GetName() < B.GetName();
				});

			auto DrivePlayer = [&](ABrawlerCharacter* Target, float F, float R, bool bThrowPressed, bool bThrowHeld)
				{
					if (!Target) return;

					if (F != 0.f || R != 0.f)
					{
						const FVector Dir = (FVector::ForwardVector * F + FVector::RightVector * R).GetSafeNormal();
						const float Speed = Target->GetCharacterMovement()
							? Target->GetCharacterMovement()->MaxWalkSpeed : 600.f;
						Target->AddActorWorldOffset(Dir * Speed * DeltaTime, true);
						Target->SetActorRotation(Dir.Rotation());
					}

					if (bThrowPressed) Target->StartChargingThrow();
					if (Target->bIsChargingThrow && bThrowHeld)
					{
						Target->CurrentChargeTime = FMath::Clamp(
							Target->CurrentChargeTime + DeltaTime, 0.f, FMath::Max(0.1f, Target->MaxChargeTime));
						Target->UpdateAimMarker();
					}
					if (Target->bIsChargingThrow && !bThrowHeld)
					{
						Target->ReleaseAndThrow();
					}
				};

			// P2 — Arrow + Right Mouse
			if (Others.IsValidIndex(0))
			{
				float F = 0.f, R = 0.f;
				if (PC->IsInputKeyDown(EKeys::Up))    F += 1.f;
				if (PC->IsInputKeyDown(EKeys::Down))  F -= 1.f;
				if (PC->IsInputKeyDown(EKeys::Right)) R += 1.f;
				if (PC->IsInputKeyDown(EKeys::Left))  R -= 1.f;
				DrivePlayer(Others[0], F, R,
					PC->WasInputKeyJustPressed(EKeys::RightMouseButton),
					PC->IsInputKeyDown(EKeys::RightMouseButton));
			}

			// P3 — IJKL + U
			if (Others.IsValidIndex(1))
			{
				float F = 0.f, R = 0.f;
				if (PC->IsInputKeyDown(EKeys::I)) F += 1.f;
				if (PC->IsInputKeyDown(EKeys::K)) F -= 1.f;
				if (PC->IsInputKeyDown(EKeys::L)) R += 1.f;
				if (PC->IsInputKeyDown(EKeys::J)) R -= 1.f;
				DrivePlayer(Others[1], F, R,
					PC->WasInputKeyJustPressed(EKeys::U),
					PC->IsInputKeyDown(EKeys::U));
			}

			// P4 — Numpad 8456 + Numpad 0
			if (Others.IsValidIndex(2))
			{
				float F = 0.f, R = 0.f;
				if (PC->IsInputKeyDown(EKeys::NumPadEight))  F += 1.f;
				if (PC->IsInputKeyDown(EKeys::NumPadFive))  F -= 1.f;
				if (PC->IsInputKeyDown(EKeys::NumPadSix))   R += 1.f;
				if (PC->IsInputKeyDown(EKeys::NumPadFour))   R -= 1.f;
				DrivePlayer(Others[2], F, R,
					PC->WasInputKeyJustPressed(EKeys::NumPadZero),
					PC->IsInputKeyDown(EKeys::NumPadZero));
			}
		}
	}

	// ========== ၃) အားလုံး ==========
	UpdateRolling(DeltaTime);
	ApplyHeavyWeight(DeltaTime);
	CheckFallAndRespawn(DeltaTime);

	// ========== ၄) HUD ==========
	if (HUDWidgetInstance)
	{
		HUDWidgetInstance->UpdateBallSize(BallSize);

		for (TActorIterator<AMatchManager> It(GetWorld()); It; ++It)
		{
			AMatchManager* MM = *It;
			if (!MM) continue;

			const EMatchState State = MM->GetMatchState();

			if (State == EMatchState::Countdown)
			{
				HUDWidgetInstance->HideResult();
				const int32 Sec = FMath::CeilToInt(MM->GetCountdownTime());
				HUDWidgetInstance->UpdateCountdown(FMath::Max(0, Sec));
			}
			else if (State == EMatchState::Playing)
			{
				HUDWidgetInstance->HideCountdown();
				HUDWidgetInstance->HideResult();
				HUDWidgetInstance->UpdateTimer(MM->GetRemainingTime());
			}
			else if (State == EMatchState::Finished)
			{
				HUDWidgetInstance->HideCountdown();

				AActor* Winner = nullptr;
				int32 BestFalls = 999999;
				for (TActorIterator<ABrawlerCharacter> CharIt(GetWorld()); CharIt; ++CharIt)
				{
					ABrawlerCharacter* Char = *CharIt;
					if (!Char) continue;
					const int32 Falls = MM->GetFallCount(Char);
					if (Falls < BestFalls)
					{
						BestFalls = Falls;
						Winner = Char;
					}
				}

				if (Winner)
				{
					HUDWidgetInstance->ShowResult(
						FString::Printf(TEXT("WINNER!\n%s\n(Falls: %d)"),
							*Winner->GetName(), BestFalls));
				}
				else
				{
					HUDWidgetInstance->ShowResult(TEXT("DRAW!"));
				}
			}

			int32 Index = 0;
			for (TActorIterator<ABrawlerCharacter> CharIt(GetWorld()); CharIt; ++CharIt)
			{
				if (ABrawlerCharacter* Char = *CharIt)
				{
					HUDWidgetInstance->UpdateFallCount(Index, MM->GetFallCount(Char));
					++Index;
				}
			}
			break;
		}
	}
}

void ABrawlerCharacter::UpdateRolling(float DeltaTime)
{
	const FVector NowLocation = GetActorLocation();
	FVector Moved = NowLocation - LastLocation;
	Moved.Z = 0.f;
	const float Dist = Moved.Size();
	LastLocation = NowLocation;

	if (Dist < KINDA_SMALL_NUMBER)
	{
		return;
	}

	const bool bHasInput = !GetCharacterMovement()->GetLastInputVector().IsNearlyZero();
	const float BallRadius = 50.f * BallSize;

	if (bHasInput)
	{
		const float RollDegrees = (Dist / FMath::Max(1.f, BallRadius)) * (180.f / PI);
		RollBall->AddLocalRotation(FRotator(-RollDegrees, 0.f, 0.f));
	}

	if (bHasInput)
	{
		BallSize += Dist * GrowthPerCm;
		BallSize = FMath::Clamp(BallSize, StartBallSize, MaxBallSize);
		UpdateBallTransform();
	}

	const float Growth = BallSize - StartBallSize;
	GetCharacterMovement()->MaxWalkSpeed = BaseSpeed / (1.f + Growth * SlowFactor);
}

void ABrawlerCharacter::UpdateBallTransform()
{
	const float BallRadius = 50.f * BallSize;
	const float CapRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float CapHalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	RollBall->SetRelativeScale3D(FVector(BallSize));
	const FVector Offset(CapRadius + BallRadius * 0.9f, 0.f, BallRadius - CapHalfHeight + 10.f);
	RollBall->SetRelativeLocation(Offset);
}

void ABrawlerCharacter::ApplyHeavyWeight(float DeltaTime)
{
	/*if (!FloorManager || BallSize < HeavyBallSize)
	{
		return;
	}
	if (!GetCharacterMovement()->IsMovingOnGround())
	{
		return;
	}

	/*const bool bIsStationary = GetVelocity().SizeSquared2D() < 25.f;
	const float Mult = bIsStationary ? StationaryDamageMultiplier : 0.6f;
	const float DamageAmount = DamagePerSecondWhenHeavy * Mult * DeltaTime;

	if (AIceCell* Cell = FloorManager->GetCellAtWorldLocation(GetActorLocation()))
	{
		Cell->ApplyDamage(DamageAmount);
	}*/
	return;
}

float ABrawlerCharacter::GetCurrentMaxThrowRange() const
{
	const float Denom = FMath::Max(0.01f, MaxBallSize - StartBallSize);
	const float Alpha = FMath::Clamp((BallSize - StartBallSize) / Denom, 0.f, 1.f);
	return FMath::Lerp(ThrowRangeAtMinSize, ThrowRangeAtMaxSize, Alpha);
}

FVector ABrawlerCharacter::ComputeAimTargetLocation() const
{
	const float ChargeRatio = FMath::Clamp(CurrentChargeTime / FMath::Max(0.1f, MaxChargeTime), 0.f, 1.f);
	const float MaxRange = GetCurrentMaxThrowRange();
	const float Distance = MaxRange * ChargeRatio;

	FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	if (Forward.IsNearlyZero())
	{
		Forward = FVector::ForwardVector;
	}

	FVector Target = GetActorLocation() + Forward * Distance;
	Target.Z = GetActorLocation().Z;
	return Target;
}

void ABrawlerCharacter::UpdateAimMarker()
{
	if (!AimMarkerMesh) return;
	AimMarkerMesh->SetVisibility(true);
	AimMarkerMesh->SetWorldLocation(ComputeAimTargetLocation());
}

void ABrawlerCharacter::StartChargingThrow()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastThrowTime < ThrowCooldown) return;

	bIsChargingThrow = true;
	CurrentChargeTime = 0.f;
	UpdateAimMarker();
}

void ABrawlerCharacter::ReleaseAndThrow()
{
	bIsChargingThrow = false;
	if (AimMarkerMesh)
	{
		AimMarkerMesh->SetVisibility(false);
	}

	const float Now = GetWorld()->GetTimeSeconds();
	LastThrowTime = Now;

	const FVector Target = ComputeAimTargetLocation();
	const float BallRadius = 50.f * BallSize;
	const FVector StartPos = RollBall->GetComponentLocation() + FVector(0.f, 0.f, BallRadius + 30.f);
	const float ThrowScale = FMath::Max(0.4f, BallSize * 0.65f);
	const float BreakRadius = BreakRadiusBase + BallSize * BreakRadiusPerSize;

	int32 MissStages = 1;
	if (BallSize >= 2.0f) MissStages = 3;
	else if (BallSize >= 1.3f) MissStages = 2;

	const float Knockback = FMath::Clamp(BallSize * 900.f, 450.f, 2200.f);

	AThrownSnowball* Thrown = GetWorld()->SpawnActor<AThrownSnowball>(
		AThrownSnowball::StaticClass(), StartPos, FRotator::ZeroRotator);

	if (Thrown)
	{
		Thrown->Init(
			StartPos,
			Target,
			ThrowFlightTime,
			ThrowArcHeight,
			ThrowScale,
			BreakRadius,
			nullptr,
			ProjectileMaterial
		);
		Thrown->ConfigureThrowSpec(this, MissStages, Knockback, bNextThrowIcicle, true);
	}

	bNextThrowIcicle = false;

	if (bResetBallToStartOnThrow)
	{
		BallSize = StartBallSize;
	}
	else
	{
		BallSize = FMath::Max(StartBallSize, BallSize - ThrowCost);
	}

	CurrentChargeTime = 0.f;
	UpdateBallTransform();
}

void ABrawlerCharacter::ShrinkBall(float Amount)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastShrinkTime < ShrinkCooldown) return;

	LastShrinkTime = Now;
	BallSize = FMath::Max(StartBallSize, BallSize - Amount);
	UpdateBallTransform();
}

void ABrawlerCharacter::GrowBallBy(float Amount)
{
	BallSize = FMath::Clamp(BallSize + Amount, StartBallSize, MaxBallSize);
	UpdateBallTransform();
}

void ABrawlerCharacter::ApplySnowballHit(const FVector& KnockbackVelocity)
{
	LaunchCharacter(KnockbackVelocity, true, false);
	ShrinkBall(PushShrinkAmount);
}

void ABrawlerCharacter::CheckFallAndRespawn(float DeltaTime)
{
	if (GetWorld()->GetTimeSeconds() < SpawnProtectTime)
	{
		return;
	}

	for (TActorIterator<AMatchManager> It(GetWorld()); It; ++It)
	{
		if ((*It)->GetMatchState() != EMatchState::Playing)
		{
			return;
		}
		break;
	}

	if (bIsFalling)
	{
		if (GetActorLocation().Z < FallZ)
		{
			const float Now = GetWorld()->GetTimeSeconds();
			if (Now - FallStartTime >= RespawnDelay)
			{
				for (TActorIterator<AMatchManager> It(GetWorld()); It; ++It)
				{
					(*It)->NotifyPlayerFell(this);
					break;
				}
				DoRespawn();
			}
		}
		return;
	}

	// Hole မစစ် — Cell မရှိမှသာ (Ice အပြင်) ကျ
	if (FloorManager)
	{
		AIceCell* Cell = FloorManager->GetCellAtWorldLocation(GetActorLocation());
		if (!Cell)
		{
			StartFalling();
		}
	}
}

void ABrawlerCharacter::StartFalling()
{
	if (bIsFalling) return;

	bIsFalling = true;
	FallStartTime = GetWorld()->GetTimeSeconds();

	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	GetCharacterMovement()->GravityScale = FallGravityScale;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Overlap);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(3, 2.f, FColor::Red, TEXT("FALLING!"));
	}
}

void ABrawlerCharacter::DoRespawn()
{
	bIsFalling = false;

	// Movement + Collision ပြန်ပုံမှန်
	GetCharacterMovement()->GravityScale = 1.0f;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->Velocity = FVector::ZeroVector;

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	// Respawn နေရာ မမှန်ရင် Ice အလယ်သုံး
	FVector Loc = RespawnLocation;
	if (Loc.IsNearlyZero() || Loc.Z < 50.f)
	{
		Loc = FVector(0.f, 0.f, 120.f);
	}
	else
	{
		Loc.Z = 120.f; // ရေခဲအပေါ် သေချာတင်
	}

	// Teleport (physics နဲ့)
	SetActorLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);
	RespawnLocation = Loc;

	// နှင်းလုံး ပြန်သေး
	BallSize = StartBallSize;
	UpdateBallTransform();

	bIsChargingThrow = false;
	CurrentChargeTime = 0.f;
	if (AimMarkerMesh)
	{
		AimMarkerMesh->SetVisibility(false);
	}

	// ခဏ မကျအောင်
	SpawnProtectTime = GetWorld()->GetTimeSeconds() + 2.0f;

	// Mesh မြင်ရအောင်
	if (BodyMesh) BodyMesh->SetVisibility(true);
	if (RollBall) RollBall->SetVisibility(true);
	SetActorHiddenInGame(false);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			3, 3.f, FColor::Green,
			FString::Printf(TEXT("RESPAWN at %s"), *Loc.ToString()));
	}
}