#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BrawlerCharacter.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class ASnowMaskManager;
class AIceFloor;
class AIceFloorManager;
class AIceCell;

UCLASS()
class SNOWBRAWL_API ABrawlerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ABrawlerCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable, Category = "Snowball")
	void ShrinkBall(float Amount);

	UFUNCTION(BlueprintPure, Category = "Snowball")
	float GetBallSize() const { return BallSize; }

	UFUNCTION(BlueprintCallable, Category = "Snowball")
	void GrowBallBy(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Throw")
	void ArmNextThrowAsIcicle(bool bEnable = true) { bNextThrowIcicle = bEnable; }

	void ApplySnowballHit(const FVector& KnockbackVelocity);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Brawler")
	UStaticMeshComponent* BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Snowball")
	UStaticMeshComponent* RollBall;

	UPROPERTY(VisibleAnywhere, Category = "Throw")
	UStaticMeshComponent* AimMarkerMesh;

	// ---------- Snowball ----------
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float StartBallSize = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float MaxBallSize = 3.0f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float GrowthPerCm = 0.0015f;          // ပိုကြီးလာအောင် တန်ဖိုး မြှင့်ထားတယ်

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float GrowthPerArea = 0.00001f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float SlowFactor = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float PushShrinkAmount = 0.15f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float ShrinkCooldown = 0.5f;

	// ---------- Move ----------
	UPROPERTY(EditAnywhere, Category = "Move")
	float BaseSpeed = 600.f;

	// ---------- Throw ----------
	UPROPERTY(EditAnywhere, Category = "Throw")
	bool bResetBallToStartOnThrow = true;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowCost = 0.4f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowRangeAtMinSize = 900.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowRangeAtMaxSize = 400.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float MaxChargeTime = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowFlightTime = 0.8f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowArcHeight = 350.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowCooldown = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float BreakRadiusBase = 80.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float BreakRadiusPerSize = 60.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	UMaterialInterface* ProjectileMaterial = nullptr;

	// ---------- Heavy Weight (ရေခဲကွဲ) ----------
	UPROPERTY(EditAnywhere, Category = "Heavy")
	float HeavyBallSize = 1.2f;

	UPROPERTY(EditAnywhere, Category = "Heavy")
	float HeavyCrackSeconds = 2.5f;

	UPROPERTY(EditAnywhere, Category = "Heavy")
	float StationaryDamageMultiplier = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Heavy")
	float DamagePerSecondWhenHeavy = 0.8f;

private:
	FVector StartLocation;
	FVector LastLocation;
	FVector LastBallLocation;

	float BallSize = 0.5f;
	float LastShrinkTime = -100.f;
	float LastThrowTime = -100.f;

	bool bIsChargingThrow = false;
	float CurrentChargeTime = 0.f;
	bool bNextThrowIcicle = false;

	UPROPERTY()
	ASnowMaskManager* SnowManager = nullptr;

	UPROPERTY()
	AIceFloorManager* FloorManager = nullptr;

	void MoveForward(float Value);
	void MoveRight(float Value);

	float GetCurrentMaxThrowRange() const;
	FVector ComputeAimTargetLocation() const;
	void UpdateAimMarker();
	void StartChargingThrow();
	void ReleaseAndThrow();
	void UpdateRolling(float DeltaTime);
	void UpdateBallTransform();
	void ApplyHeavyWeight(float DeltaTime);
};