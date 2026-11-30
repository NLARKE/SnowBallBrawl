#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BrawlerCharacter.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class ASnowMaskManager;
class AIceFloor;

UCLASS()
class SNOWBRAWL_API ABrawlerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ABrawlerCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// ဆီးနှင်းလုံးကို သေးသွားစေတဲ့ function
	UFUNCTION(BlueprintCallable, Category = "Snowball")
	void ShrinkBall(float Amount);

	// လက်ရှိ ဆီးနှင်းလုံး အရွယ်ကို ပြန်ပေးတဲ့ function
	UFUNCTION(BlueprintPure, Category = "Snowball")
	float GetBallSize() const { return BallSize; }

	// 新雪 item など: လက်ရှိ ဆီးနှင်းလုံး အရွယ် တိုးစေခြင်း
	UFUNCTION(BlueprintCallable, Category = "Snowball")
	void GrowBallBy(float Amount);

	// つらら item: နောက်တစ်ကြိမ် ပစ်လျှင် つらら ဖြစ်စေခြင်း
	UFUNCTION(BlueprintCallable, Category = "Throw")
	void ArmNextThrowAsIcicle(bool bEnable = true) { bNextThrowIcicle = bEnable; }

	// ပစ်လိုက်သော ဆီးနှင်းလုံး ထိမှန်သည့်အခါ knockback နှင့် shrink ထည့်ခြင်း
	void ApplySnowballHit(const FVector& KnockbackVelocity);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Brawler")
	UStaticMeshComponent* BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Snowball")
	UStaticMeshComponent* RollBall;

	// 着地点の目印 (A ボタン 長押し中に前にのびる)
	UPROPERTY(VisibleAnywhere, Category = "Throw")
	UStaticMeshComponent* AimMarkerMesh;

	// ---------- ဆီးနှင်းလုံး Setting များ ----------
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float StartBallSize = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float MaxBallSize = 3.0f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float GrowthPerCm = 0.0005f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float GrowthPerArea = 0.00001f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float SlowFactor = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	FName SnowTag = TEXT("Snow");

	UPROPERTY(EditAnywhere, Category = "Snowball")
	bool bRequireSnowTag = true;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float PushShrinkAmount = 0.15f;

	UPROPERTY(EditAnywhere, Category = "Snowball")
	float ShrinkCooldown = 0.5f;

	// ---------- ရွှေ့လျားမှု / တွန်းထုတ်မှု Setting များ ----------
	UPROPERTY(EditAnywhere, Category = "Move")
	float BaseSpeed = 600.f;

	UPROPERTY(EditAnywhere, Category = "Push")
	bool bEnableBodyPush = false;

	UPROPERTY(EditAnywhere, Category = "Push")
	float PushBase = 500.f;

	UPROPERTY(EditAnywhere, Category = "Push")
	float PushVelocityScale = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	float FallZ = -800.f;

	// ---------- 投擲 (A ボタン 長押し→離す) ----------
	// ပစ်ပြီးနောက် ကိုင်ထားသော ဆီးနှင်းလုံး ကုန်ပြီး 初期サイズ (小) ပြန်ဖြစ်စေမလား
	UPROPERTY(EditAnywhere, Category = "Throw")
	bool bResetBallToStartOnThrow = true;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowCost = 0.4f;

	// 仕様書: 小 900 / 特大 400 (size ကြီးလေ max range တိုလေ)
	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowRangeAtMinSize = 900.f;

	UPROPERTY(EditAnywhere, Category = "Throw")
	float ThrowRangeAtMaxSize = 400.f;

	// 仕様書: 溜め時間 (最大) 1.0 秒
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

	// ---------- 重さで割れる (仕様書: 止まっていると 1.5 倍、特大で約3秒で穴) ----------
	UPROPERTY(EditAnywhere, Category = "Heavy")
	float HeavyBallSize = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Heavy")
	float HeavyCrackSeconds = 3.0f;

	UPROPERTY(EditAnywhere, Category = "Heavy")
	float StationaryDamageMultiplier = 1.5f;

private:
	FVector StartLocation;
	FVector LastLocation;
	FVector LastBallLocation;
	float BallSize = 0.5f;
	float LastShrinkTime = -100.f;
	float LastThrowTime = -100.f;

	// A ボタン 長押し 状態
	bool bIsChargingThrow = false;
	float CurrentChargeTime = 0.f;
	bool bNextThrowIcicle = false;

	UPROPERTY()
	ASnowMaskManager* SnowManager = nullptr;

	UPROPERTY()
	AIceFloor* IceFloor = nullptr;

	void MoveForward(float Value) { AddMovementInput(FVector::ForwardVector, Value); }
	void MoveRight(float Value) { AddMovementInput(FVector::RightVector, Value); }

	float GetCurrentMaxThrowRange() const;
	FVector ComputeAimTargetLocation() const;
	void UpdateAimMarker();
	void StartChargingThrow();
	void ReleaseAndThrow();

	void UpdateRolling(float DeltaTime);
	void UpdateBallTransform();
	void HandlePush();
	void ApplyHeavyWeight(float DeltaTime);
};