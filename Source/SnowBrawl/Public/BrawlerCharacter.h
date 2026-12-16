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
class UHUDWidget;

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

	// Player 2 က ခေါ်နိုင်အောင် public
	void StartChargingThrow();
	void ReleaseAndThrow();
	void UpdateAimMarker();

	bool bIsChargingThrow = false;
	float CurrentChargeTime = 0.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float MaxChargeTime = 1.0f;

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
	float GrowthPerCm = 0.0015f;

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

	// ---------- Heavy Weight ----------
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

	void CheckFallAndRespawn(float DeltaTime);
	void StartFalling();
	void DoRespawn();

	float BallSize = 0.5f;
	float LastShrinkTime = -100.f;
	float LastThrowTime = -100.f;
	bool bNextThrowIcicle = false;

	bool bHasSetSpawnLocation = false;

	float SpawnProtectTime = 0.f;

	UPROPERTY()
	ASnowMaskManager* SnowManager = nullptr;

	UPROPERTY()
	AIceFloorManager* FloorManager = nullptr;

	void MoveForward(float Value);
	void MoveRight(float Value);

	float GetCurrentMaxThrowRange() const;
	FVector ComputeAimTargetLocation() const;
	void UpdateRolling(float DeltaTime);
	void UpdateBallTransform();
	void ApplyHeavyWeight(float DeltaTime);

	UPROPERTY()
	UHUDWidget* HUDWidgetInstance = nullptr;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UHUDWidget> HUDWidgetClass;

	// ---------- Fall & Respawn ----------
	UPROPERTY(EditAnywhere, Category = "Respawn")
	float FallZ = -500.f;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	float RespawnDelay = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	float FallGravityScale = 2.5f;

	bool bIsFalling = false;
	float FallStartTime = 0.f;
	FVector RespawnLocation;
};