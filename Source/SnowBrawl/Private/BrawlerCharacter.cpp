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
	// SnowMaskManager ရှာမယ်
	for (TActorIterator<ASnowMaskManager> It(GetWorld()); It; ++It)
	{
		SnowManager = *It;
		break;
	}
	// IceFloorManager ရှာမယ် (အသစ်)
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
	RespawnLocation = GetActorLocation();
	bIsFalling = false;
	// HUD ဖန်တီး
	if (IsLocallyControlled() && HUDWidgetClass && !HUDWidgetInstance)
	{
		APlayerController* PC = Cast<APlayerController>(GetController());
		if (PC)
		{
			HUDWidgetInstance = CreateWidget<UHUDWidget>(PC, HUDWidgetClass);
			if (HUDWidgetInstance)
			{
				HUDWidgetInstance->AddToViewport();
				HUDWidgetInstance->UpdateSnowballSize(BallSize);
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

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;

	int32 PlayerIndex = 0;
	if (ULocalPlayer* LP = PC->GetLocalPlayer())
	{
		PlayerIndex = LP->GetControllerId();
	}

	// ========== Player 1 ပဲ Input ဖတ်မယ် ==========
	if (PlayerIndex == 0)
	{
		// --- Player 1 ရွေ့ (WASD) ---
		float Forward1 = 0.f;
		float Right1 = 0.f;
		if (PC->IsInputKeyDown(EKeys::W)) Forward1 += 1.f;
		if (PC->IsInputKeyDown(EKeys::S)) Forward1 -= 1.f;
		if (PC->IsInputKeyDown(EKeys::D)) Right1 += 1.f;
		if (PC->IsInputKeyDown(EKeys::A)) Right1 -= 1.f;

		if (Forward1 != 0.f) AddMovementInput(FVector::ForwardVector, Forward1);
		if (Right1 != 0.f)   AddMovementInput(FVector::RightVector, Right1);

		// --- Player 1 ပစ် (Left Mouse) ---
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

		// ========== Player 2 ကို Arrow Keys နဲ့ ထိန်း ==========
		ABrawlerCharacter* Player2 = nullptr;
		for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
		{
			ABrawlerCharacter* Other = *It;
			if (Other && Other != this)
			{
				Player2 = Other;
				break;
			}
		}

		if (Player2)
		{
			float Forward2 = 0.f;
			float Right2 = 0.f;
			if (PC->IsInputKeyDown(EKeys::Up))    Forward2 += 1.f;
			if (PC->IsInputKeyDown(EKeys::Down))  Forward2 -= 1.f;
			if (PC->IsInputKeyDown(EKeys::Right)) Right2 += 1.f;
			if (PC->IsInputKeyDown(EKeys::Left))  Right2 -= 1.f;

			// ★ Velocity တိုက်ရိုက် ပေးမယ် (AddMovementInput အစား)
			if (Forward2 != 0.f || Right2 != 0.f)
			{
				const FVector Dir = (FVector::ForwardVector * Forward2 + FVector::RightVector * Right2).GetSafeNormal();
				UCharacterMovementComponent* CMC = Player2->GetCharacterMovement();
				if (CMC)
				{
					FVector NewVel = Dir * CMC->MaxWalkSpeed;
					NewVel.Z = CMC->Velocity.Z;
					CMC->Velocity = NewVel;

					// မျက်နှာမူရာ လှည့်
					Player2->SetActorRotation(Dir.Rotation());
				}
			}

			// Player 2 ပစ် (Right Mouse)
			const bool bThrowHeld2 = PC->IsInputKeyDown(EKeys::RightMouseButton);
			const bool bThrowPressed2 = PC->WasInputKeyJustPressed(EKeys::RightMouseButton);

			if (bThrowPressed2) Player2->StartChargingThrow();

			if (Player2->bIsChargingThrow && bThrowHeld2)
			{
				Player2->CurrentChargeTime = FMath::Clamp(
					Player2->CurrentChargeTime + DeltaTime, 0.f, FMath::Max(0.1f, Player2->MaxChargeTime));
				Player2->UpdateAimMarker();
			}

			if (Player2->bIsChargingThrow && !bThrowHeld2)
			{
				Player2->ReleaseAndThrow();
			}
		}
	}

	// အားလုံး အတွက်
	UpdateRolling(DeltaTime);
	ApplyHeavyWeight(DeltaTime);
	CheckFallAndRespawn(DeltaTime);

	if (HUDWidgetInstance)
	{
		HUDWidgetInstance->UpdateSnowballSize(BallSize);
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
	// လှည့်တာ
	if (bHasInput)
	{
		const float RollDegrees = (Dist / FMath::Max(1.f, BallRadius)) * (180.f / PI);
		RollBall->AddLocalRotation(FRotator(-RollDegrees, 0.f, 0.f));
	}
	// နှင်းလုံး ကြီးလာအောင် (ယာယီ - Tag မလိုဘူး)
	if (bHasInput)
	{
		BallSize += Dist * GrowthPerCm;
		BallSize = FMath::Clamp(BallSize, StartBallSize, MaxBallSize);
		UpdateBallTransform();
	}
	// မြန်နှုန်း လျော့ချ
	const float Growth = BallSize - StartBallSize;
	GetCharacterMovement()->MaxWalkSpeed = BaseSpeed / (1.f + Growth * SlowFactor);
}
void ABrawlerCharacter::UpdateBallTransform()
{
	const float BallRadius = 50.f * BallSize;
	const float CapRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float CapHalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	RollBall->SetRelativeScale3D(FVector(BallSize));
	// ကစားသမား ရှေ့မှာ ပေါ်အောင်
	const FVector Offset(CapRadius + BallRadius * 0.9f, 0.f, BallRadius - CapHalfHeight + 10.f);
	RollBall->SetRelativeLocation(Offset);
}
void ABrawlerCharacter::ApplyHeavyWeight(float DeltaTime)
{
	if (!FloorManager || BallSize < HeavyBallSize)
	{
		return;
	}
	if (!GetCharacterMovement()->IsMovingOnGround())
	{
		return;
	}
	// ရပ်နေရင် ပိုပြီး Damage ပေး
	const bool bIsStationary = GetVelocity().SizeSquared2D() < 25.f;
	const float Mult = bIsStationary ? StationaryDamageMultiplier : 0.6f;
	const float DamageAmount = DamagePerSecondWhenHeavy * Mult * DeltaTime;
	// လက်ရှိ ရပ်နေတဲ့ Cell ကို ရှာပြီး Damage ပေး
	if (AIceCell* Cell = FloorManager->GetCellAtWorldLocation(GetActorLocation()))
	{
		Cell->ApplyDamage(DamageAmount);
	}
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
	Target.Z = GetActorLocation().Z;  // ယာယီ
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
		// Parameter အပြည့်အစုံ ပေးမယ်
		Thrown->Init(
			StartPos,
			Target,
			ThrowFlightTime,
			ThrowArcHeight,
			ThrowScale,
			BreakRadius,
			nullptr,                // AIceFloor* (အဟောင်း မသုံးတော့ဘူး)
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
	if (bIsFalling)
	{
		// ကျနေတုန်း အောက်ကို ရောက်ရင် Respawn
		if (GetActorLocation().Z < FallZ)
		{
			const float Now = GetWorld()->GetTimeSeconds();
			if (Now - FallStartTime >= RespawnDelay)
			{
				DoRespawn();
			}
		}
		return;
	}
	// ရပ်နေတဲ့ Cell က Hole ဖြစ်နေရဲ့လား စစ်မယ်
	if (FloorManager)
	{
		AIceCell* Cell = FloorManager->GetCellAtWorldLocation(GetActorLocation());
		// Cell မရှိတာ သို့မဟုတ် Hole ဖြစ်နေရင် ကျမယ်
		if (!Cell || Cell->IsHole())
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
	// လှုပ်ရှားမှု ရပ်
	GetCharacterMovement()->StopMovementImmediately();
	// အရေးကြီးဆုံး - Falling Mode အတင်း ပြောင်း
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	// ဒြပ်ဆွဲအား တိုး
	GetCharacterMovement()->GravityScale = FallGravityScale;
	// Collision ကို Query Only လုပ် (ကြမ်းပြင် မထိအောင်)
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Overlap);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(3, 2.f, FColor::Red, TEXT("FALLING!"));
	}
}
void ABrawlerCharacter::DoRespawn()
{
	bIsFalling = false;
	// ဒြပ်ဆွဲအား + Movement Mode ပြန်ပုံမှန်
	GetCharacterMovement()->GravityScale = 1.0f;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	// Collision ပြန်ပုံမှန်
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	// နေရာ ပြန်ရောက်
	GetCharacterMovement()->StopMovementImmediately();
	TeleportTo(RespawnLocation, GetActorRotation());
	// နှင်းလုံး ပြန်သေး
	BallSize = StartBallSize;
	UpdateBallTransform();
	// Aim ပြန်ပိတ်
	bIsChargingThrow = false;
	CurrentChargeTime = 0.f;
	if (AimMarkerMesh)
	{
		AimMarkerMesh->SetVisibility(false);
	}
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(3, 2.f, FColor::Green, TEXT("RESPAWN!"));
	}
}