#include "Snowball.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "BrawlerCharacter.h"

ASnowball::ASnowball()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(
		TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereAsset.Succeeded())
	{
		Mesh->SetStaticMesh(SphereAsset.Object);
	}

	Mesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	Mesh->SetSimulatePhysics(true);
	Mesh->SetNotifyRigidBodyCollision(true); // Hitイベントを出す
}

void ASnowball::BeginPlay()
{
	Super::BeginPlay();

	Mesh->SetWorldScale3D(FVector(Size));
	Mesh->OnComponentHit.AddDynamic(this, &ASnowball::OnSnowballHit);
	Mesh->SetPhysicsLinearVelocity(InitialVelocity);
}

void ASnowball::OnSnowballHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// プレイヤーに当たった時だけ小さくする
	if (!OtherActor || !OtherActor->IsA<ABrawlerCharacter>()) return;

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastHitTime < HitCooldown) return;
	LastHitTime = Now;

	Shrink();
}

void ASnowball::Shrink()
{
	Size -= ShrinkAmount;

	if (Size < MinSize)
	{
		Destroy(); // 小さくなりすぎたら消える
		return;
	}

	Mesh->SetWorldScale3D(FVector(Size));
}