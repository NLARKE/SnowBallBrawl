#include "Snowball.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"
#include "BrawlerCharacter.h"
#include "IceFloor.h"

ASnowball::ASnowball()
{
	// Physics event ဖြင့် အလုပ်လုပ်မည်ဖြစ်၍ frame တိုင်း Tick မလိုအပ်ပါ
	PrimaryActorTick.bCanEverTick = false;

	// Mesh component ဖန်တီးပြီး Root အဖြစ် သတ်မှတ်မည်
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;

	// Engine တွင် ပါဝင်သော Sphere mesh ကို ရှာပြီး ထည့်သွင်းမည်
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(
		TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereAsset.Succeeded())
	{
		Mesh->SetStaticMesh(SphereAsset.Object);
	}

	// Physics collision ဖွင့်ပြီး Hit event ရရှိရန် သတ်မှတ်မည်
	Mesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	Mesh->SetSimulatePhysics(true);
	Mesh->SetNotifyRigidBodyCollision(true);
}

void ASnowball::BeginPlay()
{
	Super::BeginPlay();

	// Level ထဲရှိ AIceFloor ကို ရှာပြီး သိမ်းဆည်းထားမည်
	for (TActorIterator<AIceFloor> It(GetWorld()); It; ++It)
	{
		CachedFloor = *It;
		break;
	}

	// Physics simulation မတည်ငြိမ်မှု မဖြစ်စေရန် စတင်ချိန် scale ကို သတ်မှတ်မည်
	Mesh->SetWorldScale3D(FVector(FMath::Max(0.1f, Size)));
	Mesh->OnComponentHit.AddDynamic(this, &ASnowball::OnSnowballHit);

	// စတင်အရှိန် သတ်မှတ်ထားလျှင် တွန်းပေးမည်
	if (!InitialVelocity.IsNearlyZero())
	{
		Mesh->SetPhysicsLinearVelocity(InitialVelocity);
	}
}

void ASnowball::InitSnowball(ABrawlerCharacter* InThrower, float InSize, const FVector& InVelocity,
	bool bInIsIcicle, UMaterialInterface* InMaterial)
{
	Thrower = InThrower;
	Size = FMath::Max(0.1f, InSize);
	bIsIcicle = bInIsIcicle;
	InitialVelocity = InVelocity;

	// ပစ်လိုက်သူကို ကျော်ခွသွားစေရန် ignore သတ်မှတ်မည်
	if (Thrower)
	{
		Mesh->IgnoreActorWhenMoving(Thrower, true);
	}

	Mesh->SetWorldScale3D(FVector(Size));
	if (InMaterial)
	{
		Mesh->SetMaterial(0, InMaterial);
	}

	Mesh->SetPhysicsLinearVelocity(InitialVelocity);
}

int32 ASnowball::GetCrackStagesForSize() const
{
	// つらら ဖြစ်လျှင် ရေခဲပေါ် ကျသည်နှင့် တစ်ချက်တည်း အပေါက် (3 stage) ဖြစ်စေမည်
	if (bIsIcicle)
	{
		return 3;
	}

	// အရွယ်အစားအလိုက် crack stage တိုးနှုန်း (အကြီးဆုံး 3 stage / အလတ် 2 stage / အသေး 1 stage)
	if (Size > 1.7f)
	{
		return 3;
	}
	if (Size > 1.1f)
	{
		return 2;
	}
	return 1;
}

float ASnowball::GetKnockbackSpeed() const
{
	// အရွယ်အစားအလိုက် knockback တွက်ချက်ပြီး つらら ဖြစ်လျှင် ပိုပြင်းစေမည်
	const float BaseKnockback = (Size * 100.f) * (KnockbackMultiplier / 100.f);
	return bIsIcicle ? (BaseKnockback * IcicleKnockbackScale) : BaseKnockback;
}

void ASnowball::OnSnowballHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// ပြီးစီးသွားပြီ သို့မဟုတ် ပစ်လိုက်သူကိုယ်တိုင် ဖြစ်နေလျှင် ကျော်မည်
	if (bHasImpacted || !OtherActor || OtherActor == Thrower)
	{
		return;
	}

	// (၁) ကစားသမား (PC) ကို ထိမှန်လျှင်: knockback ပေးပြီး ဆီးနှင်းလုံး ကွဲကြေပျောက်ကွယ်မည်
	if (ABrawlerCharacter* HitCharacter = Cast<ABrawlerCharacter>(OtherActor))
	{
		bHasImpacted = true;

		FVector PushDir = HitCharacter->GetActorLocation() - GetActorLocation();
		PushDir.Z = 0.f;
		if (!PushDir.Normalize())
		{
			PushDir = Mesh->GetPhysicsLinearVelocity().GetSafeNormal2D();
			if (PushDir.IsNearlyZero())
			{
				PushDir = FVector::ForwardVector;
			}
		}

		HitCharacter->ApplySnowballHit(PushDir * GetKnockbackSpeed());
		Destroy();
		return;
	}

	// (၂) ရေခဲကြမ်းပြင် (IceFloor) ပေါ် ကျရောက်လျှင်: အရွယ်အစားအလိုက် crack stage တိုးပြီး ကွဲကြေမည်
	AIceFloor* HitFloor = Cast<AIceFloor>(OtherActor);
	if (!HitFloor)
	{
		HitFloor = CachedFloor;
	}

	if (HitFloor)
	{
		bHasImpacted = true;

		const FVector ImpactLoc = Hit.bBlockingHit ? FVector(Hit.ImpactPoint) : GetActorLocation();
		HitFloor->AddCrackStageAt(ImpactLoc, GetCrackStagesForSize(), true);
		Destroy();
	}
}