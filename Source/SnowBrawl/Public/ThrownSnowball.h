#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ThrownSnowball.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class AIceFloorManager;
class ABrawlerCharacter;

UCLASS()
class SNOWBRAWL_API AThrownSnowball : public AActor
{
	GENERATED_BODY()

public:
	AThrownSnowball();
	virtual void Tick(float DeltaTime) override;

	// အဟောင်း signature ကို ထိန်းသိမ်းထားတယ် (AIceFloor* ကို nullptr ပေးလို့ရအောင်)
	void Init(const FVector& InStart, const FVector& InTarget, float InFlightTime,
		float InArcHeight, float InScale, float InBreakRadius,
		class AIceFloor* InFloor, UMaterialInterface* InMaterial);

	void ConfigureThrowSpec(ABrawlerCharacter* InOwner, int32 InMissCrackStages,
		float InKnockbackForce, bool bInIsIcicle = false, bool bInCanBreakHoleOnMiss = false);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Snowball")
	UStaticMeshComponent* Mesh;

	UPROPERTY(EditAnywhere, Category = "Snowball|Combat")
	float KnockbackForce = 900.f;

	UPROPERTY(EditAnywhere, Category = "Snowball|Combat")
	int32 MissCrackStages = 1;

	UPROPERTY(EditAnywhere, Category = "Snowball|Combat")
	bool bIsIcicle = false;

	UPROPERTY(EditAnywhere, Category = "Snowball|Combat")
	bool bCanBreakHoleOnMiss = true;

	UPROPERTY(EditAnywhere, Category = "Snowball|Combat")
	float HitCheckRadius = 55.f;

private:
	FVector Start = FVector::ZeroVector;
	FVector Target = FVector::ZeroVector;
	float FlightTime = 0.8f;
	float ArcHeight = 350.f;
	float BreakRadius = 150.f;
	float Elapsed = 0.f;
	bool bInitialized = false;

	UPROPERTY()
	AIceFloorManager* FloorManager = nullptr;

	UPROPERTY()
	ABrawlerCharacter* Thrower = nullptr;

	bool CheckAndApplyCharacterHit(const FVector& CurrentPos);
};