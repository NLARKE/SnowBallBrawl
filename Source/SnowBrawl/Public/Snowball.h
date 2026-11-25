#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Snowball.generated.h"

class UStaticMeshComponent;

UCLASS()
class SNOWBRAWL_API ASnowball : public AActor
{
	GENERATED_BODY()

public:
	ASnowball();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Snowball")
	UStaticMeshComponent* Mesh;

	// 最初の大きさ (1.0 = 直径100cm)
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float Size = 1.0f;

	// 1回当たるたびに小さくなる量
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float ShrinkAmount = 0.2f;

	// これより小さくなったら消える
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float MinSize = 0.3f;

	// 連続ヒット防止 (秒)
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float HitCooldown = 0.3f;

	// 開始時の初速 (テスト用)
	UPROPERTY(EditAnywhere, Category = "Snowball")
	FVector InitialVelocity = FVector(-500.f, 0.f, 0.f);

private:
	float LastHitTime = -100.f;

	UFUNCTION()
	void OnSnowballHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	void Shrink();
};