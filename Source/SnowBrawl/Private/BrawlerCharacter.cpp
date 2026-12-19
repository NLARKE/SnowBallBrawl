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
#include "IceFloorManager.h"
#include "IceCell.h"
#include "ThrownSnowball.h"
#include "HUDWidget.h"
#include "Blueprint/UserWidget.h"
#include "MatchManager.h"
#include "PlayerCastle.h"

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

	SpriteMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpriteMesh"));
	SpriteMesh->SetupAttachment(GetRootComponent());
	SpriteMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SpriteMesh->SetCastShadow(false);
	SpriteMesh->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneAsset(
		TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlaneAsset.Succeeded())
	{
		SpriteMesh->SetStaticMesh(PlaneAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(
		TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereAsset.Succeeded())
	{
		BodyMesh->SetStaticMesh(SphereAsset.Object);
		RollBall->SetStaticMesh(SphereAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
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
	bInCastleMode = false;
	MyCastle = nullptr;
	CurrentCastleInZone = nullptr;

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
	if (bInCastleMode || !CanAct()) return;
	AddMovementInput(FVector::ForwardVector, Value);
}

void ABrawlerCharacter::MoveRight(float Value)
{
	if (bInCastleMode || !CanAct()) return;
	AddMovementInput(FVector::RightVector, Value);
}

void ABrawlerCharacter::UpdateRolling(float DeltaTime)
{
	if (bInCastleMode) return;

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
	// ရေခဲ ပျက်စီးစနစ် ပိတ်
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
	const float ChargeRatio = FMath::Clamp(
		CurrentChargeTime / FMath::Max(0.1f, MaxChargeTime), 0.f, 1.f);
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
	if (bInCastleMode || !CanAct()) return;
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastThrowTime < ThrowCooldown) return;
	bIsChargingThrow = true;
	CurrentChargeTime = 0.f;
	UpdateAimMarker();
}

void ABrawlerCharacter::ReleaseAndThrow()
{
	if (bInCastleMode || !CanAct()) return;

	bIsChargingThrow = false;
	if (AimMarkerMesh)
	{
		AimMarkerMesh->SetVisibility(false);
	}

	const float Now = GetWorld()->GetTimeSeconds();
	LastThrowTime = Now;

	ThrowPoseUntil = Now + ThrowPoseTime;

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
			StartPos, Target, ThrowFlightTime, ThrowArcHeight,
			ThrowScale, BreakRadius, nullptr, ProjectileMaterial);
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
	if (bInCastleMode) return;

	KnockbackPoseUntil = GetWorld()->GetTimeSeconds() + KnockbackPoseTime;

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
				// Fall count မလုပ်
				DoRespawn();
			}
		}
		return;
	}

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
	if (bInCastleMode) ExitCastleMode();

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
	bInCastleMode = false;

	GetCharacterMovement()->GravityScale = 1.0f;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->Velocity = FVector::ZeroVector;

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	FVector Loc = RespawnLocation;
	if (Loc.IsNearlyZero() || Loc.Z < 50.f)
	{
		Loc = FVector(0.f, 0.f, 120.f);
	}
	else
	{
		Loc.Z = 120.f;
	}

	SetActorLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);
	RespawnLocation = Loc;

	BallSize = StartBallSize;
	UpdateBallTransform();

	bIsChargingThrow = false;
	CurrentChargeTime = 0.f;
	if (AimMarkerMesh)
	{
		AimMarkerMesh->SetVisibility(false);
	}

	SpawnProtectTime = GetWorld()->GetTimeSeconds() + 2.0f;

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

void ABrawlerCharacter::TryAutoDeposit()
{
	if (bInCastleMode || bIsFalling) return;
	if (BallSize < 0.55f) return;

	const int32 MyIndex = GetPlayerSlotIndex();
	if (MyIndex == INDEX_NONE) return;

	APlayerCastle* Found = nullptr;
	for (TActorIterator<APlayerCastle> It(GetWorld()); It; ++It)
	{
		APlayerCastle* Castle = *It;
		if (!Castle || !Castle->IsPlayerInZone(this)) continue;

		if (Castle->OwnerPlayerIndex != MyIndex)
		{
			// တခြားသူ့ ရဲတိုက် — ထည့်လို့ မရ
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(
					20 + MyIndex, 0.5f, FColor::Orange,
					FString::Printf(TEXT("P%d: Not your castle! (P%d's castle)"),
						MyIndex + 1, Castle->OwnerPlayerIndex + 1));
			}
			continue;
		}

		Found = Castle;
		break;
	}

	CurrentCastleInZone = Found;
	if (!Found) return;

	MyCastle = Found;

	const float Want = DepositAmountPerSecond * GetWorld()->GetDeltaSeconds();
	const float CanGive = BallSize - StartBallSize;
	if (CanGive <= 0.01f) return;

	const float Give = FMath::Min(Want, CanGive);
	const float Added = Found->DepositSnow(Give);
	if (Added > 0.f)
	{
		BallSize = FMath::Max(StartBallSize, BallSize - Added);
		UpdateBallTransform();
	}
}

void ABrawlerCharacter::TryEnterCastleMode()
{
	if (bInCastleMode || bIsFalling) return;

	const int32 MyIndex = GetPlayerSlotIndex();
	if (MyIndex == INDEX_NONE) return;

	for (TActorIterator<APlayerCastle> It(GetWorld()); It; ++It)
	{
		APlayerCastle* Castle = *It;
		if (!Castle || Castle->OwnerPlayerIndex != MyIndex) continue;
		if (!Castle->IsPlayerInZone(this)) continue;

		MyCastle = Castle;
		bInCastleMode = true;

		GetCharacterMovement()->DisableMovement();
		GetCharacterMovement()->StopMovementImmediately();

		FVector Loc = Castle->GetActorLocation();
		Loc.Z = 120.f;
		SetActorLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(5, 2.f, FColor::Cyan, TEXT("CASTLE MODE"));
		}
		return;
	}
}

void ABrawlerCharacter::ExitCastleMode()
{
	if (!bInCastleMode) return;

	bInCastleMode = false;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	if (AimMarkerMesh)
	{
		AimMarkerMesh->SetVisibility(false);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(5, 2.f, FColor::White, TEXT("EXIT CASTLE"));
	}
}

void ABrawlerCharacter::FireFromCastle()
{
	if (!bInCastleMode || !MyCastle) return;

	if (!MyCastle->TryConsumeSnow(CastleFireCost))
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(6, 1.5f, FColor::Red, TEXT("Not enough snow!"));
		}
		return;
	}

	const FVector StartPos = MyCastle->GetActorLocation() + FVector(0.f, 0.f, 200.f);
	const FVector Target = ComputeAimTargetLocation();

	ThrowPoseUntil = GetWorld()->GetTimeSeconds() + ThrowPoseTime;

	AThrownSnowball* Thrown = GetWorld()->SpawnActor<AThrownSnowball>(
		AThrownSnowball::StaticClass(), StartPos, FRotator::ZeroRotator);
	if (Thrown)
	{
		Thrown->Init(
			StartPos, Target, ThrowFlightTime, ThrowArcHeight,
			1.0f, 100.f, nullptr, ProjectileMaterial);
		Thrown->ConfigureThrowSpec(this, 1, 900.f, false, true);
	}
}