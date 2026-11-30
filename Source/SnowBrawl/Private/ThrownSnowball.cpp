#include "ThrownSnowball.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"
#include "IceFloor.h"
#include "BrawlerCharacter.h"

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
	AIceFloor* InFloor, UMaterialInterface* InMaterial)
{
	Start = InStart;
	Target = InTarget;
	FlightTime = FMath::Max(0.1f, InFlightTime);
	ArcHeight = InArcHeight;
	BreakRadius = BreakRadius;
	Floor = InFloor;
	Elapsed = 0.f;
	bInitialized = true;

	// အရွယ်အစားအလိုက် ပုံသေ knockback နှင့် crack stage ကိုလည်း သင့်တင့်စွာ ညှိပေးမည်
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
	if (!World)
	{
		return false;
	}

	const float EffectiveRadius = HitCheckRadius * Mesh->GetComponentScale().GetMax();

	for (TActorIterator<ABrawlerCharacter> It(World); It; ++It)
	{
		ABrawlerCharacter* Candidate = *It;
		if (!Candidate || Candidate == Thrower)
		{
			continue;
		}

		// အမြင့်ပိုင်း ပျံသန်းနေချိန် (Z ခြားနားချက် များလွန်းလျှင်) မထိစေရန် စစ်မည်
		const FVector CandLoc = Candidate->GetActorLocation();
		const float Dist2D = FVector::Dist2D(CurrentPos, CandLoc);
		const float DistZ = FMath::Abs(CurrentPos.Z - CandLoc.Z);

		if (Dist2D <= EffectiveRadius && DistZ <= 120.f)
		{
			FVector PushDir = CandLoc - CurrentPos;
			PushDir.Z = 0.f;
			if (!PushDir.Normalize())
			{
				PushDir = GetActorForwardVector().GetSafeNormal2D();
				if (PushDir.IsNearlyZero())
				{
					PushDir = FVector::ForwardVector;
				}
			}

			const float FinalPush = bIsIcicle ? (KnockbackForce * 1.5f) : KnockbackForce;
			Candidate->ApplySnowballHit(PushDir * FinalPush);

			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(
					-1, 1.5f, FColor::Green,
					bIsIcicle ? TEXT("ICICLE HIT! BIG KNOCKBACK!") : TEXT("SNOWBALL HIT! KNOCKBACK!"));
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

	if (!bInitialized)
	{
		return;
	}

	Elapsed += DeltaTime;

	// A = 0 (စတင်) -> 1 (ကျသွား)
	const float A = FMath::Clamp(Elapsed / FlightTime, 0.f, 1.f);

	// Parabolic arc
	FVector Pos = FMath::Lerp(Start, Target, A);
	Pos.Z += ArcHeight * 4.f * A * (1.f - A);
	SetActorLocation(Pos);

	// ပျံသန်းနေစဉ် PC ကို ထိမှန်လျှင် knockback ပေးပြီး ဆီးနှင်းလုံး ကွဲကြေမည်
	if (CheckAndApplyCharacterHit(Pos))
	{
		return;
	}

	// ကျသွားပြီ -> PC မထိဘဲ မြေပြင်ကျလျှင် 氷マス の Crack Stage ကို တိုးမည်
	if (A >= 1.f)
	{
		int32 AffectedCount = 0;
		if (Floor)
		{
			if (bIsIcicle)
			{
				// つらら 外れて 氷 に落ちると 一発で穴 (Stage 3)
				AffectedCount = Floor->AddCrackStageAt(Target, 3, bCanBreakHoleOnMiss);
			}
			else
			{
				AffectedCount = Floor->AddCrackStageAt(Target, MissCrackStages, bCanBreakHoleOnMiss);
			}
		}

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1, 1.5f, FColor::Yellow,
				FString::Printf(TEXT("CRACK! (%d tiles, +%d stage)"), AffectedCount, bIsIcicle ? 3 : MissCrackStages));
		}

		Destroy();
	}
}