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
#include "IceFloor.h"
#include "ThrownSnowball.h"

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
	LastShrinkTime = -100.f;
	LastThrowTime = -100.f;
}

void ABrawlerCharacter::BeginPlay()
{
	Super::BeginPlay();

	BallSize = StartBallSize;
	StartLocation = GetActorLocation();
	LastLocation = StartLocation;

	GetCharacterMovement()->MaxWalkSpeed = BaseSpeed;
	UpdateBallTransform();

	for (TActorIterator<ASnowMaskManager> It(GetWorld()); It; ++It)
	{
		SnowManager = *It;
		break;
	}

	for (TActorIterator<AIceFloor> It(GetWorld()); It; ++It)
	{
		IceFloor = *It;
		break;
	}

	LastBallLocation = RollBall->GetComponentLocation();
	if (AimMarkerMesh)
	{
		AimMarkerMesh->SetVisibility(false);
	}
}

void ABrawlerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxisKey(EKeys::Gamepad_LeftY, this, &ABrawlerCharacter::MoveForward);
	PlayerInputComponent->BindAxisKey(EKeys::Gamepad_LeftX, this, &ABrawlerCharacter::MoveRight);
}

void ABrawlerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		float Forward = 0.f;
		float Right = 0.f;

		if (PC->IsInputKeyDown(EKeys::W)) Forward += 1.f;
		if (PC->IsInputKeyDown(EKeys::S)) Forward -= 1.f;
		if (PC->IsInputKeyDown(EKeys::D)) Right += 1.f;
		if (PC->IsInputKeyDown(EKeys::A)) Right -= 1.f;

		if (Forward != 0.f) AddMovementInput(FVector::ForwardVector, Forward);
		if (Right != 0.f)   AddMovementInput(FVector::RightVector, Right);

		// A ボタン (Gamepad Bottom / SpaceBar): 長押しで着地点目印が伸び、離すと投げる
		const bool bThrowHeldNow =
			PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom) ||
			PC->IsInputKeyDown(EKeys::SpaceBar);

		const bool bThrowJustPressed =
			PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom) ||
			PC->WasInputKeyJustPressed(EKeys::SpaceBar);

		if (bThrowJustPressed)
		{
			StartChargingThrow();
		}

		if (bIsChargingThrow && bThrowHeldNow)
		{
			CurrentChargeTime = FMath::Clamp(CurrentChargeTime + DeltaTime, 0.f, FMath::Max(0.1f, MaxChargeTime));
			UpdateAimMarker();
		}

		// ဖိထားရာမှ လွှတ်လိုက်သည်နှင့် (!bThrowHeldNow) ပစ်လွှတ်မည်
		if (bIsChargingThrow && !bThrowHeldNow)
		{
			ReleaseAndThrow();
		}
	}

	UpdateRolling(DeltaTime);
	ApplyHeavyWeight(DeltaTime);

	if (bEnableBodyPush)
	{
		HandlePush();
	}

	// 穴 သို့မဟုတ် 浮島 外 / FallZ ကျသွားလျှင် Respawn (နောက်ပိုင်း Seal state သို့ ပြောင်းနိုင်ရန် hook ထားသည်)
	const bool bFellByZ = GetActorLocation().Z < FallZ;
	const bool bFellInHoleOrOut = IceFloor ? (IceFloor->IsOutsideIsland(GetActorLocation()) || IceFloor->IsHoleAtWorld(GetActorLocation())) : false;

	if (bFellByZ || (bFellInHoleOrOut && GetActorLocation().Z < (IceFloor->GetTopZ() - 120.f)))
	{
		const FVector RespawnLoc = IceFloor ? IceFloor->GetRandomSafeLocation() : StartLocation;

		GetCharacterMovement()->StopMovementImmediately();
		TeleportTo(RespawnLoc, GetActorRotation());
		LastLocation = RespawnLoc;

		BallSize = StartBallSize;
		bNextThrowIcicle = false;
		bIsChargingThrow = false;
		CurrentChargeTime = 0.f;
		if (AimMarkerMesh)
		{
			AimMarkerMesh->SetVisibility(false);
		}
		UpdateBallTransform();
		LastBallLocation = RollBall->GetComponentLocation();
	}

	if (GEngine && IsPlayerControlled())
	{
		GEngine->AddOnScreenDebugMessage(
			1, 0.f, FColor::Cyan,
			FString::Printf(TEXT("Snowball Size: %.2f%s"), BallSize, bNextThrowIcicle ? TEXT(" [ICICLE]") : TEXT("")));
	}
}

float ABrawlerCharacter::GetCurrentMaxThrowRange() const
{
	const float Denom = FMath::Max(0.01f, MaxBallSize - StartBallSize);
	const float Alpha = FMath::Clamp((BallSize - StartBallSize) / Denom, 0.f, 1.f);
	// 雪玉 ကြီးလေ 最大距離 တိုလေ (小: 900 -> 特大: 400)
	return FMath::Lerp(ThrowRangeAtMinSize, ThrowRangeAtMaxSize, Alpha);
}

FVector ABrawlerCharacter::ComputeAimTargetLocation() const
{
	const float SafeMaxCharge = FMath::Max(0.1f, MaxChargeTime);
	const float ChargeRatio = FMath::Clamp(CurrentChargeTime / SafeMaxCharge, 0.f, 1.f);
	const float MaxRange = GetCurrentMaxThrowRange();
	const float Distance = MaxRange * ChargeRatio;

	FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	if (Forward.IsNearlyZero())
	{
		Forward = FVector::ForwardVector;
	}

	FVector Target = GetActorLocation() + Forward * Distance;
	if (IceFloor)
	{
		Target.Z = IceFloor->GetTopZ() + 2.f;
	}
	return Target;
}

void ABrawlerCharacter::UpdateAimMarker()
{
	if (!AimMarkerMesh)
	{
		return;
	}

	AimMarkerMesh->SetVisibility(true);
	AimMarkerMesh->SetWorldLocation(ComputeAimTargetLocation());
}

void ABrawlerCharacter::StartChargingThrow()
{
	if (!IceFloor)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastThrowTime < ThrowCooldown)
	{
		return;
	}

	if (!bNextThrowIcicle && !bResetBallToStartOnThrow && (BallSize - ThrowCost < StartBallSize))
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(2, 1.f, FColor::Red, TEXT("Snowball is too small to throw"));
		}
		return;
	}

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

	if (!IceFloor)
	{
		CurrentChargeTime = 0.f;
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	LastThrowTime = Now;

	const FVector Target = ComputeAimTargetLocation();
	const float BallRadius = 50.f * BallSize;
	const FVector StartPos = RollBall->GetComponentLocation() + FVector(0.f, 0.f, BallRadius);

	const float BreakRadius = BreakRadiusBase + BallSize * BreakRadiusPerSize;
	const float ThrowScale = bNextThrowIcicle ? 1.0f : FMath::Max(0.35f, BallSize * 0.65f);

	int32 MissStages = 1;
	if (BallSize >= 2.0f)
	{
		MissStages = 3;
	}
	else if (BallSize >= 1.3f)
	{
		MissStages = 2;
	}

	const float Knockback = FMath::Clamp(BallSize * 900.f, 450.f, 2200.f);

	AThrownSnowball* Thrown = GetWorld()->SpawnActor<AThrownSnowball>(
		AThrownSnowball::StaticClass(), StartPos, FRotator::ZeroRotator);
	if (Thrown)
	{
		Thrown->Init(StartPos, Target, ThrowFlightTime, ThrowArcHeight,
			ThrowScale, BreakRadius, IceFloor, ProjectileMaterial);
		Thrown->ConfigureThrowSpec(this, MissStages, Knockback, bNextThrowIcicle, true);
	}

	// 仕様書: 投げると手元からなくなり、すぐに小さい雪玉 (初期サイズ) が出てくる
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

	if (SnowManager)
	{
		const FVector BallNow = RollBall->GetComponentLocation();

		if (bHasInput)
		{
			const float ClearedArea = SnowManager->ClearSnow(LastBallLocation, BallNow, BallRadius);
			if (ClearedArea > 0.f)
			{
				BallSize += ClearedArea * GrowthPerArea;
				BallSize = FMath::Clamp(BallSize, StartBallSize, MaxBallSize);
				UpdateBallTransform();
			}
		}

		LastBallLocation = RollBall->GetComponentLocation();
	}
	else
	{
		bool bOnSnow = true;
		if (bRequireSnowTag)
		{
			bOnSnow = false;
			const FFindFloorResult& Floor = GetCharacterMovement()->CurrentFloor;
			if (Floor.IsWalkableFloor())
			{
				AActor* FloorActor = Floor.HitResult.GetActor();
				bOnSnow = (FloorActor != nullptr) && FloorActor->ActorHasTag(SnowTag);
			}
		}

		if (bHasInput && bOnSnow)
		{
			BallSize += Dist * GrowthPerCm;
			BallSize = FMath::Clamp(BallSize, StartBallSize, MaxBallSize);
			UpdateBallTransform();
		}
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

	const FVector Offset(CapRadius + BallRadius * 0.8f, 0.f, BallRadius - CapHalfHeight);
	RollBall->SetRelativeLocation(Offset);
}

void ABrawlerCharacter::ShrinkBall(float Amount)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastShrinkTime < ShrinkCooldown)
	{
		return;
	}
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

void ABrawlerCharacter::ApplyHeavyWeight(float DeltaTime)
{
	if (!IceFloor || BallSize < HeavyBallSize)
	{
		return;
	}
	if (!GetCharacterMovement()->IsMovingOnGround())
	{
		return;
	}

	const float Range = FMath::Max(0.01f, MaxBallSize - HeavyBallSize);
	const float Heaviness = FMath::Clamp((BallSize - HeavyBallSize) / Range, 0.f, 1.f);

	// 仕様書: 止まっているとダメージが 1.5 倍、特大で約 3 秒で穴
	const bool bIsStationary = GetVelocity().SizeSquared2D() < 25.f;
	const float StationaryMult = bIsStationary ? StationaryDamageMultiplier : 1.f;

	const float BaseRate = FMath::Lerp(0.4f, 1.f, Heaviness) / FMath::Max(0.1f, HeavyCrackSeconds);
	IceFloor->AddStressAt(GetActorLocation(), BaseRate * StationaryMult * DeltaTime);
}

void ABrawlerCharacter::HandlePush()
{
	const float MyRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();

	for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
	{
		ABrawlerCharacter* Other = *It;
		if (Other == this) continue;

		FVector Delta = Other->GetActorLocation() - GetActorLocation();
		Delta.Z = 0.f;
		const float Dist = Delta.Size();
		const float Touch = MyRadius + Other->GetCapsuleComponent()->GetScaledCapsuleRadius() + 5.f;

		if (Dist > Touch || Dist < KINDA_SMALL_NUMBER) continue;

		const FVector Dir = Delta / Dist;
		const float Closing = FVector::DotProduct(GetVelocity(), Dir);
		if (Closing <= 0.f) continue;

		const FVector Push = Dir * (PushBase + Closing * PushVelocityScale);
		Other->LaunchCharacter(Push, true, false);
		Other->ShrinkBall(PushShrinkAmount);
	}
}