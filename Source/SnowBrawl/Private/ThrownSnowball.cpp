#include "ThrownSnowball.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"
#include "BrawlerCharacter.h"
#include "IceFloorManager.h"
#include "IceCell.h"

AThrownSnowball::AThrownSnowball()
{
	PrimaryActorTick.bCanEverTick = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(
		TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereAsset.Succeeded())
	{
		Mesh->SetStaticMesh(SphereAsset.Object);
	}
}

void AThrownSnowball::Init(const FVector& InStart, const FVector& InTarget, float InFlightTime,
	float InArcHeight, float InScale, float InBreakRadius,
	class AIceFloor* InFloor, UMaterialInterface* InMaterial)
{
	Start = InStart;
	Target = InTarget;
	FlightTime = FMath::Max(0.1f, InFlightTime);
	ArcHeight = InArcHeight;
	BreakRadius = InBreakRadius;
	Elapsed = 0.f;
	bInitialized = true;

	KnockbackForce = FMath::Clamp(InScale * 900.f, 450.f, 2200.f);

	if (InScale >= 2.0f)
	{
		MissCrackStages = 3;
	}
	else if (InScale >= 1.3f)
	{
		MissCrackStages = 2;
	}
	else
	{
		MissCrackStages = 1;
	}

	Mesh->SetWorldScale3D(FVector(InScale));

	if (InMaterial)
	{
		Mesh->SetMaterial(0, InMaterial);
	}

	SetActorLocation(Start);

	// IceFloorManager ရှာမယ်
	for (TActorIterator<AIceFloorManager> It(GetWorld()); It; ++It)
	{
		FloorManager = *It;
		break;
	}
}

void AThrownSnowball::ConfigureThrowSpec(ABrawlerCharacter* InOwner, int32 InMissCrackStages,
	float InKnockbackForce, bool bInIsIcicle, bool bInCanBreakHoleOnMiss)
{
	Thrower = InOwner;
	MissCrackStages = FMath::Max(1, InMissCrackStages);
	KnockbackForce = FMath::Max(100.f, InKnockbackForce);
	bIsIcicle = bInIsIcicle;
	bCanBreakHoleOnMiss = bInCanBreakHoleOnMiss;
}

bool AThrownSnowball::CheckAndApplyCharacterHit(const FVector& CurrentPos)
{
	UWorld* World = GetWorld();
	if (!World) return false;

	const float EffectiveRadius = HitCheckRadius * Mesh->GetComponentScale().GetMax();

	for (TActorIterator<ABrawlerCharacter> It(World); It; ++It)
	{
		ABrawlerCharacter* Candidate = *It;
		if (!Candidate || Candidate == Thrower) continue;

		const FVector CandLoc = Candidate->GetActorLocation();
		const float Dist2D = FVector::Dist2D(CurrentPos, CandLoc);
		const float DistZ = FMath::Abs(CurrentPos.Z - CandLoc.Z);

		if (Dist2D <= EffectiveRadius && DistZ <= 120.f)
		{
			FVector PushDir = CandLoc - CurrentPos;
			PushDir.Z = 0.f;
			if (!PushDir.Normalize())
			{
				PushDir = FVector::ForwardVector;
			}

			const float FinalPush = bIsIcicle ? (KnockbackForce * 1.5f) : KnockbackForce;
			Candidate->ApplySnowballHit(PushDir * FinalPush);

			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Green,
					bIsIcicle ? TEXT("ICICLE HIT!") : TEXT("SNOWBALL HIT!"));
			}

			Destroy();
			return true;
		}
	}
	return false;
}

void AThrownSnowball::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bInitialized) return;

	Elapsed += DeltaTime;
	const float A = FMath::Clamp(Elapsed / FlightTime, 0.f, 1.f);

	// Parabolic arc
	FVector Pos = FMath::Lerp(Start, Target, A);
	Pos.Z += ArcHeight * 4.f * A * (1.f - A);
	SetActorLocation(Pos);

	// PC ကို ထိမှန်ရင်
	if (CheckAndApplyCharacterHit(Pos))
	{
		return;
	}

	// ကျသွားပြီ
	if (A >= 1.f)
	{
		/*if (FloorManager)
		{
			if (AIceCell* Cell = FloorManager->GetCellAtWorldLocation(Target))
			{
				float Damage = bIsIcicle ? 3.0f : (float)MissCrackStages;
				Cell->ApplyDamage(Damage);
			}
		}

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Yellow,
				FString::Printf(TEXT("CRACK! (+%.0f)"), bIsIcicle ? 3.f : (float)MissCrackStages));
		}*/

		Destroy();
	}
}