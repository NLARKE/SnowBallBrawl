#include "BrawlCamera.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "BrawlerCharacter.h"

ABrawlCamera::ABrawlCamera()
{
	// Tick() ကို frame တိုင်း ခေါ်မယ်
	PrimaryActorTick.bCanEverTick = true;

	// အမြစ် Component
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	// Camera ကို အမြစ်မှာ တပ်မယ်
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Camera->bUsePawnControlRotation = false; // Mouse နဲ့ Camera မလှည့်အောင်
}

void ABrawlCamera::BeginPlay()
{
	Super::BeginPlay();

	// ထောင့်ကို ပုံသေ သတ်မှတ်မယ် (Yaw = 0 ဆိုတော့ မျက်နှာပြင်ရဲ့ အပေါ်ဘက်က +X)
	SetActorRotation(FRotator(CameraPitch, 0.f, 0.f));
	Camera->SetFieldOfView(FieldOfView);

	ApplyToPlayers();
}

void ABrawlCamera::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Player အသစ် ပေါ်လာရင်လည်း ဒီ Camera ကို သုံးအောင် frame တိုင်း စစ်မယ်
	ApplyToPlayers();

	// Camera ရှိသင့်တဲ့ နေရာကို တွက်မယ်
	FVector IdealLocation;
	if (!ComputeIdealLocation(IdealLocation))
	{
		return; // ကစားသမား မရှိရင် မရွှေ့ဘူး
	}

	if (bFirstFrame)
	{
		// ပထမဆုံးအကြိမ်ဆိုရင် ချက်ချင်း အဲဒီနေရာကို ရောက်စေမယ်
		SetActorLocation(IdealLocation);
		bFirstFrame = false;
	}
	else
	{
		// နောက်ပိုင်း ဖြည်းဖြည်းချင်း ချောချောလိုက်မယ်
		SetActorLocation(FMath::VInterpTo(GetActorLocation(), IdealLocation, DeltaTime, FollowSpeed));
	}
}

bool ABrawlCamera::ComputeIdealLocation(FVector& OutLocation) const
{
	// ----- (၁) ကစားသမားအားလုံးရဲ့ X/Y အနည်းဆုံး၊ အများဆုံးကို ရှာမယ် -----
	FVector2D Min(FLT_MAX, FLT_MAX);
	FVector2D Max(-FLT_MAX, -FLT_MAX);
	int32 Count = 0;

	for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
	{
		const FVector Loc = It->GetActorLocation();
		Min.X = FMath::Min(Min.X, Loc.X);
		Min.Y = FMath::Min(Min.Y, Loc.Y);
		Max.X = FMath::Max(Max.X, Loc.X);
		Max.Y = FMath::Max(Max.Y, Loc.Y);
		++Count;
	}

	if (Count == 0)
	{
		return false;
	}

	// ----- (၂) အလယ်ဗဟို နဲ့ အကျယ်အဝန်း -----
	const FVector Center((Min.X + Max.X) * 0.5f, (Min.Y + Max.Y) * 0.5f, FocusZ);

	// Margin ကို နှစ်ဖက်စလုံးမှာ ပေါင်းထည့်မယ်
	// screen ရဲ့ ဘေးတိုက် = ကမ္ဘာ့ Y၊ screen ရဲ့ အပေါ်အောက် = ကမ္ဘာ့ X
	const float HalfWidth = (Max.Y - Min.Y) * 0.5f + Margin;
	const float HalfHeight = (Max.X - Min.X) * 0.5f + Margin;

	// ----- (၃) လိုအပ်တဲ့ အကွာအဝေး တွက်မယ် -----
	// ဘေးတိုက် FOV ရဲ့ tan(ထက်ဝက်)
	const float TanHalfH = FMath::Tan(FMath::DegreesToRadians(FieldOfView * 0.5f));
	// အပေါ်အောက် FOV ရဲ့ tan(ထက်ဝက်) = ဘေးတိုက် ÷ Aspect Ratio
	const float TanHalfV = TanHalfH / AspectRatio;

	// ထောင့်စောင်းကြည့်ရင် အပေါ်အောက်က တိုတောင်းသွားတယ် (sin ကိုမြှောက်မယ်)
	const float PitchSin = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(CameraPitch)));
	const float ProjectedHalfHeight = HalfHeight * PitchSin;

	const float DistForWidth = HalfWidth / TanHalfH;
	const float DistForHeight = ProjectedHalfHeight / TanHalfV;

	// နှစ်ခုထဲက ကြီးတာကို ယူမယ်၊ ပြီးရင် Min/Max နဲ့ ကန့်သတ်မယ်
	const float Distance = FMath::Clamp(
		FMath::Max(DistForWidth, DistForHeight), MinDistance, MaxDistance);

	// ----- (၄) Camera ရဲ့ နေရာ = အလယ်ကနေ ကြည့်တဲ့ဘက်ရဲ့ ပြောင်းပြန်ကို Distance အကွာ -----
	const FVector Forward = FRotator(CameraPitch, 0.f, 0.f).Vector();
	OutLocation = Center - Forward * Distance;
	return true;
}

void ABrawlCamera::ApplyToPlayers()
{
	// Level ထဲက Player Controller အားလုံးကို စစ်မယ်
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		// ဒီ Camera မဟုတ်သေးရင် ပြောင်းပေးမယ် (ချက်ချင်း၊ blend မပါ)
		if (PC && PC->GetViewTarget() != this)
		{
			PC->SetViewTarget(this);
		}
	}
}