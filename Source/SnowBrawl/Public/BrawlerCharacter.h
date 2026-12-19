#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputCoreTypes.h"
#include "BrawlerCharacter.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class ASnowMaskManager;
class AIceFloorManager;
class AIceCell;
class UHUDWidget;

class UMaterialInstanceDynamic;
class UTexture2D;

enum class EPenguinPose : uint8 { Idle, Push, Throw, Knockback, Fall };

class APlayerCastle;

struct FBrawlerKeys
{
	FKey Up, Down, Left, Right, Throw, AltThrow, Castle;
};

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

	void StartChargingThrow();
	void ReleaseAndThrow();
	void UpdateAimMarker();

	bool bIsChargingThrow = false;
	bool bInCastleMode = false;
	float CurrentChargeTime = 0.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float MaxChargeTime = 1.0f;

	bool CanAct() const;
	void ControlPlayer(APlayerController* Keyboard, const FBrawlerKeys& Keys, float DeltaTime);

	int32 GetPlayerSlotIndex() const;

	void SetupSprite(int32 Slot);
	void UpdateSprite();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Brawler")
	UStaticMeshComponent* BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Snowball")
	UStaticMeshComponent* RollBall;

	UPROPERTY(VisibleAnywhere, Category = "Throw")
	UStaticMeshComponent* AimMarkerMesh;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float StartBallSize = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float MaxBallSize = 3.0f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float GrowthPerCm = 0.0015f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float SlowFactor = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float PushShrinkAmount = 0.15f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float ShrinkCooldown = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Move")
	float BaseSpeed = 600.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	bool bResetBallToStartOnThrow = true;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowCost = 0.4f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowRangeAtMinSize = 2500.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowRangeAtMaxSize = 2500.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowFlightTime = 0.8f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowArcHeight = 600.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowCooldown = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float BreakRadiusBase = 80.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float BreakRadiusPerSize = 60.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	UMaterialInterface* ProjectileMaterial = nullptr;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UHUDWidget> HUDWidgetClass;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	float FallZ = -500.f;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	float RespawnDelay = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	float FallGravityScale = 2.5f;

	UPROPERTY(EditAnywhere, Category = "Castle")
	float DepositAmountPerSecond = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Castle")
	float CastleFireCost = 2.f;

	UPROPERTY(VisibleAnywhere, Category = "Sprite")
	UStaticMeshComponent* SpriteMesh;

	UPROPERTY(EditAnywhere, Category = "Sprite")
	UMaterialInterface* SpriteMaterial = nullptr;

	UPROPERTY(EditAnywhere, Category = "Sprite")
	float PenguinScale = 1.6f;

	UPROPERTY(EditAnywhere, Category = "Sprite")
	float SpriteHeight = 150.f;

	UPROPERTY(EditAnywhere, Category = "Sprite")
	float SpriteYaw = 0.f;

	UPROPERTY(EditAnywhere, Category = "Sprite")
	float SpritePitch = 0.f;

	UPROPERTY(EditAnywhere, Category = "Sprite")
	bool bFaceCamera = true;

	UPROPERTY(EditAnywhere, Category = "Sprite")
	bool bPushArtFacesRight = true;

	UPROPERTY(EditAnywhere, Category = "Sprite")
	float ThrowPoseTime = 0.4f;

	UPROPERTY(EditAnywhere, Category = "Sprite")
	float KnockbackPoseTime = 0.6f;

private:
	FVector StartLocation;
	FVector LastLocation;
	FVector LastBallLocation;
	FVector RespawnLocation;

	float BallSize = 0.5f;
	float LastShrinkTime = -100.f;
	float LastThrowTime = -100.f;
	float SpawnProtectTime = 0.f;
	float FallStartTime = 0.f;

	bool bNextThrowIcicle = false;
	bool bHasSetSpawnLocation = false;
	bool bIsFalling = false;

	UPROPERTY()
	AIceFloorManager* FloorManager = nullptr;

	UPROPERTY()
	UHUDWidget* HUDWidgetInstance = nullptr;

	UPROPERTY()
	APlayerCastle* MyCastle = nullptr;

	UPROPERTY()
	APlayerCastle* CurrentCastleInZone = nullptr;

	void MoveForward(float Value);
	void MoveRight(float Value);
	void UpdateRolling(float DeltaTime);
	void UpdateBallTransform();
	void ApplyHeavyWeight(float DeltaTime);
	void CheckFallAndRespawn(float DeltaTime);
	void StartFalling();
	void DoRespawn();

	float GetCurrentMaxThrowRange() const;
	FVector ComputeAimTargetLocation() const;

	void TryAutoDeposit();
	void TryEnterCastleMode();
	void ExitCastleMode();
	void FireFromCastle();

	UPROPERTY()
	UMaterialInstanceDynamic* SpriteMID = nullptr;

	UPROPERTY()
	TArray<UTexture2D*> PoseTextures;

	bool bSpriteReady = false;
	bool bSpriteTried = false;
	bool bSpriteFlip = false;
	float ThrowPoseUntil = 0.f;
	float KnockbackPoseUntil = 0.f;
	EPenguinPose CurrentPose = EPenguinPose::Idle;
};