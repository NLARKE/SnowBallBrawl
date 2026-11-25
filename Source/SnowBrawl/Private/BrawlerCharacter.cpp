#include "BrawlerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"
#include "InputCoreTypes.h"

ABrawlerCharacter::ABrawlerCharacter()
{
	// Tick() ကို frame တိုင်း ခေါ်ခွင့်ပေးမယ်
	PrimaryActorTick.bCanEverTick = true;

	// Capsule အရွယ် (အချင်းဝက် 40, အမြင့်ဝက် 40)
	GetCapsuleComponent()->InitCapsuleSize(40.f, 40.f);
	// Player အချင်းချင်း ဖြတ်သွားလို့ရအောင် Overlap လုပ်ထားမယ် (တွန်းတာကို ကိုယ်တိုင် ရေးမယ်)
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	// ----- ကိုယ်ထည် (Engine ပါ Sphere ကို သုံးမယ်) -----
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeScale3D(FVector(0.8f));

	// ----- ရှေ့က တွန်းလှိမ့်မယ့် ဆီးနှင်းလုံး -----
	RollBall = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RollBall"));
	RollBall->SetupAttachment(GetCapsuleComponent());
	// ရိုးရှင်းအောင် ဆီးနှင်းလုံးကို collision မပါဘဲ ထားမယ်
	RollBall->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Engine ထဲက ပါပြီးသား Sphere mesh ကို ရှာမယ်
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(
		TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereAsset.Succeeded())
	{
		BodyMesh->SetStaticMesh(SphereAsset.Object);
		RollBall->SetStaticMesh(SphereAsset.Object);
	}

	// ရွှေ့လျားမှု setting
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true; // ရွှေ့တဲ့ဘက်ကို ကိုယ်ထည် လှည့်မယ်
	GetCharacterMovement()->MaxWalkSpeed = BaseSpeed;

	// စတင်တန်ဖိုးများ
	BallSize = StartBallSize;
	LastShrinkTime = -100.f;
}

void ABrawlerCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Blueprint မှာ တန်ဖိုး ပြောင်းထားနိုင်လို့ BeginPlay မှာ ပြန်သတ်မှတ်မယ်
	BallSize = StartBallSize;
	StartLocation = GetActorLocation();
	LastLocation = StartLocation;

	GetCharacterMovement()->MaxWalkSpeed = BaseSpeed;

	// ဆီးနှင်းလုံးကို စတင်အရွယ်နဲ့ နေရာချမယ်
	UpdateBallTransform();
}

void ABrawlerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Gamepad ဘယ်ဘက် stick သည် Axis ဖြစ်လို့ BindAxisKey သုံးလို့ရတယ်
	PlayerInputComponent->BindAxisKey(EKeys::Gamepad_LeftY, this, &ABrawlerCharacter::MoveForward);
	PlayerInputComponent->BindAxisKey(EKeys::Gamepad_LeftX, this, &ABrawlerCharacter::MoveRight);

	// ကီးဘုတ် WASD ကို Tick() ထဲမှာ တိုက်ရိုက်စစ်မယ် (W/A/S/D က Axis မဟုတ်လို့)
}

void ABrawlerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// ----- ကီးဘုတ် WASD ကို ဖတ်မယ် -----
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
	}

	// ----- ဆီးနှင်းလုံး လှိမ့်ခြင်း/ကြီးခြင်း -----
	UpdateRolling(DeltaTime);

	// ----- တခြား Player ကို တိုက်တွန်းခြင်း -----
	HandlePush();

	// ----- စင်မြင့်ပေါ်က ပြုတ်ကျရင် Start ကို ပြန်ပို့မယ် -----
	if (GetActorLocation().Z < FallZ)
	{
		GetCharacterMovement()->StopMovementImmediately();
		TeleportTo(StartLocation, GetActorRotation());
		LastLocation = StartLocation; // အကွာအဝေး မှားတွက်မှာကို ကာကွယ်ဖို့

		// ပြုတ်ကျရင် ဆီးနှင်းလုံး ပြန်သေးမယ် (အမှတ်ဆုံးရှုံးတာ ဖြစ်စေချင်ရင် ဒီစာကြောင်းထားပါ)
		BallSize = StartBallSize;
		UpdateBallTransform();
	}

	// ----- Screen ပေါ်မှာ လက်ရှိ အရွယ်ကို ပြမယ် (စမ်းသပ်ဖို့) -----
	if (GEngine && IsPlayerControlled())
	{
		GEngine->AddOnScreenDebugMessage(
			1, 0.f, FColor::Cyan,
			FString::Printf(TEXT("Snowball Size: %.2f"), BallSize));
	}
}

void ABrawlerCharacter::UpdateRolling(float DeltaTime)
{
	// ဒီ frame မှာ ရွှေ့ခဲ့တဲ့ အကွာအဝေး (ဘေးတိုက်ကိုပဲ တွက်မယ်၊ ဦးတည်ရာ Z မပါ)
	const FVector NowLocation = GetActorLocation();
	FVector Moved = NowLocation - LastLocation;
	Moved.Z = 0.f;
	const float Dist = Moved.Size();
	LastLocation = NowLocation;

	// မရွှေ့ရင် ဘာမှမလုပ်ဘူး
	if (Dist < KINDA_SMALL_NUMBER)
	{
		return;
	}

	// ကိုယ်တိုင် ရွှေ့ခိုင်းနေတာလား စစ်မယ် (တခြားသူ တွန်းလို့ လွင့်သွားတာနဲ့ မကြီးအောင်)
	const bool bHasInput = !GetCharacterMovement()->GetLastInputVector().IsNearlyZero();

	// ဆီးနှင်းလုံး လက်ရှိ အချင်းဝက် (Sphere မူလ အချင်းဝက် = 50cm)
	const float BallRadius = 50.f * BallSize;

	// ----- (၁) ဆီးနှင်းလုံးကို လှိမ့်စေမယ် -----
	// လှည့်ရမယ့် ဒီဂရီ = ရွှေ့တဲ့အကွာအဝေး ÷ အချင်းဝက် × (180/π)
	if (bHasInput)
	{
		const float RollDegrees = (Dist / BallRadius) * (180.f / PI);
		// ရှေ့ကို လှိမ့်တာမို့ Pitch ကို အနုတ် လှည့်မယ် (ဘယ်ဘက်လှည့်နေရင် ပြောင်းပြန်ဖြစ်ရင် အပေါင်းပြောင်းပါ)
		RollBall->AddLocalRotation(FRotator(-RollDegrees, 0.f, 0.f));
	}

	// ----- (၂) ဆီးနှင်းပေါ်မှာ ရွှေ့နေလား စစ်မယ် -----
	bool bOnSnow = true;
	if (bRequireSnowTag)
	{
		bOnSnow = false;

		// ခြေအောက်က မြေပြင် (Floor) အချက်အလက်ကို ယူမယ်
		const FFindFloorResult& Floor = GetCharacterMovement()->CurrentFloor;
		if (Floor.IsWalkableFloor())
		{
			AActor* FloorActor = Floor.HitResult.GetActor();
			// အဲဒီ Actor မှာ "Snow" Tag ရှိရင် ဆီးနှင်းမြေပဲ
			bOnSnow = (FloorActor != nullptr) && FloorActor->ActorHasTag(SnowTag);
		}
	}

	// ----- (၃) ဆီးနှင်းမြေပေါ် ရွှေ့နေရင် ကြီးမယ် -----
	if (bHasInput && bOnSnow)
	{
		BallSize += Dist * GrowthPerCm;
		BallSize = FMath::Clamp(BallSize, StartBallSize, MaxBallSize);
		UpdateBallTransform();
	}

	// ----- (၄) ကြီးလာလေ နှေးလာမယ် -----
	const float Growth = BallSize - StartBallSize;
	GetCharacterMovement()->MaxWalkSpeed = BaseSpeed / (1.f + Growth * SlowFactor);
}

void ABrawlerCharacter::UpdateBallTransform()
{
	const float BallRadius = 50.f * BallSize;
	const float CapRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float CapHalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	// အရွယ်ကို သတ်မှတ်မယ်
	RollBall->SetRelativeScale3D(FVector(BallSize));

	// နေရာ - Player ရဲ့ ရှေ့မှာ (X ဘက်) ကပ်ထားမယ်။ 0.8 ကိုမြှောက်တာက နည်းနည်းထပ်စေပြီး ကပ်နေတာ ပိုသဘာဝကျစေတယ်
	// Z - ဆီးနှင်းလုံးအောက်ခြေက မြေပြင်နဲ့ ကိုက်အောင် (အချင်းဝက် - Capsule အမြင့်ဝက်)
	const FVector Offset(CapRadius + BallRadius * 0.8f, 0.f, BallRadius - CapHalfHeight);
	RollBall->SetRelativeLocation(Offset);
}

void ABrawlerCharacter::ShrinkBall(float Amount)
{
	// ဆက်တိုက် frame တိုင်း သေးမသွားအောင် Cooldown စစ်မယ်
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastShrinkTime < ShrinkCooldown)
	{
		return;
	}
	LastShrinkTime = Now;

	// စတင်အရွယ်ထက် မသေးစေဘဲ လျှော့မယ်
	BallSize = FMath::Max(StartBallSize, BallSize - Amount);
	UpdateBallTransform();
}

void ABrawlerCharacter::HandlePush()
{
	const float MyRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();

	// Level ထဲက တခြား BrawlerCharacter အားလုံးကို တစ်ယောက်ချင်း စစ်မယ်
	for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
	{
		ABrawlerCharacter* Other = *It;
		if (Other == this) continue; // ကိုယ့်ကိုယ်ကို မစစ်ဘူး

		// နှစ်ယောက်ကြား အကွာအဝေး (ဘေးတိုက်ကိုပဲ တွက်မယ်)
		FVector Delta = Other->GetActorLocation() - GetActorLocation();
		Delta.Z = 0.f;
		const float Dist = Delta.Size();
		const float Touch = MyRadius + Other->GetCapsuleComponent()->GetScaledCapsuleRadius() + 5.f;

		// ဝေးနေရင် ကျော်မယ်
		if (Dist > Touch || Dist < KINDA_SMALL_NUMBER) continue;

		// ကိုယ်ကနေ တစ်ဖက်သူဆီ ဦးတည်ရာ
		const FVector Dir = Delta / Dist;

		// ကိုယ်က တစ်ဖက်သူဆီ ဦးတည်ပြီး ရွှေ့နေမှသာ တွန်းမယ် (Closing > 0)
		const float Closing = FVector::DotProduct(GetVelocity(), Dir);
		if (Closing <= 0.f) continue;

		// တွန်းအား = အခြေခံအား + အရှိန် × scale
		const FVector Push = Dir * (PushBase + Closing * PushVelocityScale);
		Other->LaunchCharacter(Push, true, false);

		// တိုက်ခံရသူရဲ့ ဆီးနှင်းလုံး သေးသွားမယ်
		Other->ShrinkBall(PushShrinkAmount);
	}
}