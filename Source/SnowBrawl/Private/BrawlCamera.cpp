#include "BrawlCamera.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "BrawlerCharacter.h"

ABrawlCamera::ABrawlCamera()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Camera->bUsePawnControlRotation = false;
}

void ABrawlCamera::BeginPlay()
{
	Super::BeginPlay();

	Camera->SetFieldOfView(FieldOfView);

	if (bFixedCamera)
	{
		SetActorLocation(FixedLocation);
		SetActorRotation(FixedRotation);
	}
	else
	{
		SetActorRotation(FRotator(CameraPitch, 0.f, 0.f));
	}

	ApplyToPlayers();
}

void ABrawlCamera::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	SyncTimer += DeltaTime;
	if (SyncTimer >= FMath::Max(0.05f, ViewTargetSyncInterval))
	{
		SyncTimer = 0.f;
		ApplyToPlayers();
	}

	if (bFixedCamera)
	{
		SetActorLocation(FixedLocation);
		SetActorRotation(FixedRotation);
		return;
	}

	// Dynamic follow
	SetActorRotation(FRotator(CameraPitch, 0.f, 0.f));

	FVector IdealLocation;
	if (!ComputeIdealLocation(IdealLocation))
	{
		return;
	}

	if (bFirstFrame)
	{
		SetActorLocation(IdealLocation);
		bFirstFrame = false;
	}
	else
	{
		SetActorLocation(FMath::VInterpTo(GetActorLocation(), IdealLocation, DeltaTime, FollowSpeed));
	}

	// Orthographic မသုံးတော့ဘူး — Perspective နဲ့ Distance ညှိမယ်
	Camera->SetProjectionMode(ECameraProjectionMode::Perspective);
	Camera->SetFieldOfView(FieldOfView);
}

float ABrawlCamera::ResolveAspectRatio() const
{
	if (GEngine && GEngine->GameViewport)
	{
		FVector2D ViewportSize;
		GEngine->GameViewport->GetViewportSize(ViewportSize);
		if (ViewportSize.Y > 0.f)
		{
			return ViewportSize.X / ViewportSize.Y;
		}
	}
	return FMath::Max(0.1f, AspectRatio);
}

bool ABrawlCamera::ComputeIdealLocation(FVector& OutLocation) const
{
	FVector2D Min(FLT_MAX, FLT_MAX);
	FVector2D Max(-FLT_MAX, -FLT_MAX);
	int32 Count = 0;

	for (TActorIterator<ABrawlerCharacter> It(GetWorld()); It; ++It)
	{
		const ABrawlerCharacter* Char = *It;
		if (!Char)
		{
			continue;
		}

		const FVector Loc = Char->GetActorLocation();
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

	const FVector Center((Min.X + Max.X) * 0.5f, (Min.Y + Max.Y) * 0.5f, FocusZ);

	const float HalfWidth = (Max.Y - Min.Y) * 0.5f + Margin;
	const float HalfHeight = (Max.X - Min.X) * 0.5f + Margin;

	const float ActiveAspect = ResolveAspectRatio();
	const float TanHalfH = FMath::Tan(FMath::DegreesToRadians(FieldOfView * 0.5f));
	const float TanHalfV = TanHalfH / ActiveAspect;

	const float PitchSin = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(CameraPitch)));
	const float ProjectedHalfHeight = HalfHeight * PitchSin;

	const float DistForWidth = HalfWidth / TanHalfH;
	const float DistForHeight = ProjectedHalfHeight / TanHalfV;

	const float Distance = FMath::Clamp(
		FMath::Max(DistForWidth, DistForHeight), MinDistance, MaxDistance);

	const FVector Forward = FRotator(CameraPitch, 0.f, 0.f).Vector();
	OutLocation = Center - Forward * Distance;
	return true;
}

void ABrawlCamera::ApplyToPlayers()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (PC && PC->GetViewTarget() != this)
		{
			PC->SetViewTarget(this);
		}
	}
}