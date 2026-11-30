#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BrawlCamera.generated.h"

class UCameraComponent;
class USceneComponent;

// ကစားသမားအားလုံးကို မြင်ကွင်းထဲ ထည့်ပေးတဲ့ Camera (仕様書: カメラ固定・真上視点 option ပါဝင်)
UCLASS()
class SNOWBRAWL_API ABrawlCamera : public AActor
{
	GENERATED_BODY()

public:
	ABrawlCamera();

	virtual void Tick(float DeltaTime) override;

	// PlayerController များသို့ view target ကို သတ်မှတ်ခြင်း
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ApplyToPlayers();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	UCameraComponent* Camera;

	// true ဆိုလျှင် 仕様書 အတိုင်း FixedLocation / FixedRotation တွင် ငြိမ်နေမည်
	UPROPERTY(EditAnywhere, Category = "Camera|Mode")
	bool bFixedCamera = false;

	// bFixedCamera == true ဖြစ်သည့်အခါ သုံးမည့် နေရာနှင့် ထောင့် (真上視点 = Pitch -90.f)
	UPROPERTY(EditAnywhere, Category = "Camera|Mode", meta = (EditCondition = "bFixedCamera"))
	FVector FixedLocation = FVector(0.f, 0.f, 2200.f);

	UPROPERTY(EditAnywhere, Category = "Camera|Mode", meta = (EditCondition = "bFixedCamera"))
	FRotator FixedRotation = FRotator(-90.f, 0.f, 0.f);

	// Dynamic mode တွင် ApplyToPlayers() ကို စစ်ဆေးမည့် ကြာချိန် (စက္ကန့်)
	UPROPERTY(EditAnywhere, Category = "Camera|Mode")
	float ViewTargetSyncInterval = 0.25f;

	// Camera ထောင့် (-90 = 真上視点 / -65 = အနည်းငယ်စောင်း)
	UPROPERTY(EditAnywhere, Category = "Camera|Follow")
	float CameraPitch = -65.f;

	UPROPERTY(EditAnywhere, Category = "Camera|Follow")
	float FieldOfView = 60.f;

	UPROPERTY(EditAnywhere, Category = "Camera|Follow")
	float MinDistance = 1200.f;

	UPROPERTY(EditAnywhere, Category = "Camera|Follow")
	float MaxDistance = 4000.f;

	UPROPERTY(EditAnywhere, Category = "Camera|Follow")
	float Margin = 500.f;

	UPROPERTY(EditAnywhere, Category = "Camera|Follow")
	float FollowSpeed = 3.f;

	UPROPERTY(EditAnywhere, Category = "Camera|Follow")
	float FocusZ = 0.f;

	UPROPERTY(EditAnywhere, Category = "Camera|Follow")
	float AspectRatio = 1.777f;

private:
	bool bFirstFrame = true;
	float SyncTimer = 0.f;

	float ResolveAspectRatio() const;
	bool ComputeIdealLocation(FVector& OutLocation) const;
};