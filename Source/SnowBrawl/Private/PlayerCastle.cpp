#include "PlayerCastle.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "BrawlerCharacter.h"

APlayerCastle::APlayerCastle()
{
	PrimaryActorTick.bCanEverTick = true;

	CastleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CastleMesh"));
	RootComponent = CastleMesh;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(
		TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAsset.Succeeded())
	{
		CastleMesh->SetStaticMesh(CubeAsset.Object);
		CastleMesh->SetRelativeScale3D(FVector(1.5f, 1.5f, 2.0f));
	}
	CastleMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	StoredBallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StoredBallMesh"));
	StoredBallMesh->SetupAttachment(RootComponent);
	StoredBallMesh->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	StoredBallMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(
		TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereAsset.Succeeded())
	{
		StoredBallMesh->SetStaticMesh(SphereAsset.Object);
	}

	DepositZone = CreateDefaultSubobject<USphereComponent>(TEXT("DepositZone"));
	DepositZone->SetupAttachment(RootComponent);
	DepositZone->SetSphereRadius(180.f);
	DepositZone->SetRelativeLocation(FVector(0.f, 0.f, 50.f));
	DepositZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DepositZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	DepositZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void APlayerCastle::BeginPlay()
{
	Super::BeginPlay();
	UpdateStoredBallVisual();
}

void APlayerCastle::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

float APlayerCastle::DepositSnow(float Amount)
{
	if (Amount <= 0.f) return 0.f;

	const float Room = MaxStoredSnow - StoredSnow;
	const float Added = FMath::Clamp(Amount, 0.f, Room);
	StoredSnow += Added;
	UpdateStoredBallVisual();
	return Added;
}

bool APlayerCastle::TryConsumeSnow(float Cost)
{
	if (StoredSnow < Cost) return false;
	StoredSnow -= Cost;
	UpdateStoredBallVisual();
	return true;
}

bool APlayerCastle::IsPlayerInZone(ABrawlerCharacter* Player) const
{
	if (!Player || !DepositZone) return false;
	return DepositZone->IsOverlappingActor(Player);
}

void APlayerCastle::UpdateStoredBallVisual()
{
	if (!StoredBallMesh) return;

	if (StoredSnow <= 0.01f)
	{
		StoredBallMesh->SetVisibility(false);
		return;
	}

	StoredBallMesh->SetVisibility(true);
	// 0 → သေး, Max → ကြီး
	const float T = FMath::Clamp(StoredSnow / FMath::Max(1.f, MaxStoredSnow), 0.f, 1.f);
	const float Scale = FMath::Lerp(0.3f, 2.5f, T);
	StoredBallMesh->SetRelativeScale3D(FVector(Scale));
}