#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BrawlerCharacter.generated.h"

class UStaticMeshComponent;

UCLASS()
class SNOWBRAWL_API ABrawlerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ABrawlerCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// ဆီးနှင်းလုံးကို သေးသွားစေတဲ့ function (တခြား class ကနေလည်း ခေါ်လို့ရအောင် public)
	UFUNCTION(BlueprintCallable, Category = "Snowball")
	void ShrinkBall(float Amount);

	// လက်ရှိ ဆီးနှင်းလုံး အရွယ်ကို ပြန်ပေးတဲ့ function (အမှတ်ပေးဖို့ နောက်ပိုင်း သုံးမယ်)
	UFUNCTION(BlueprintPure, Category = "Snowball")
	float GetBallSize() const { return BallSize; }

protected:
	virtual void BeginPlay() override;

	// ကစားသမားရဲ့ ကိုယ်ထည် (အဝိုင်းလေး)
	UPROPERTY(VisibleAnywhere, Category = "Brawler")
	UStaticMeshComponent* BodyMesh;

	// ရှေ့က တွန်းလှိမ့်နေတဲ့ ဆီးနှင်းလုံး
	UPROPERTY(VisibleAnywhere, Category = "Snowball")
	UStaticMeshComponent* RollBall;

	// ---------- ဆီးနှင်းလုံး Setting များ ----------

	// စတင်ချိန် အရွယ် (1.0 = အချင်း 100cm)
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float StartBallSize = 0.5f;

	// အကြီးဆုံး အရွယ်
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float MaxBallSize = 3.0f;

	// 1cm ရွှေ့တိုင်း ကြီးလာမယ့် ပမာဏ (0.0005 → 1000cm ရွှေ့ရင် 0.5 တိုး)
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float GrowthPerCm = 0.0005f;

	// ဆီးနှင်းလုံး ကြီးလာတာနဲ့အမျှ ဘယ်လောက်နှေးမလဲ (0 = မနှေး)
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float SlowFactor = 0.3f;

	// ဆီးနှင်းမြေ ဟုတ်မဟုတ် ခွဲခြားမယ့် Tag နာမည်
	UPROPERTY(EditAnywhere, Category = "Snowball")
	FName SnowTag = TEXT("Snow");

	// true ဆိုရင် Snow Tag ရှိတဲ့ မြေပေါ်မှာပဲ ကြီးမယ်၊ false ဆိုရင် ဘယ်မြေမှာမဆို ကြီးမယ်
	UPROPERTY(EditAnywhere, Category = "Snowball")
	bool bRequireSnowTag = true;

	// တိုက်ခံရတဲ့အခါ ဆီးနှင်းလုံး သေးသွားမယ့် ပမာဏ
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float PushShrinkAmount = 0.15f;

	// ဆက်တိုက် သေးမသွားအောင် စောင့်ချိန် (စက္ကန့်)
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float ShrinkCooldown = 0.5f;

	// ---------- ရွှေ့လျားမှု / တွန်းထုတ်မှု Setting များ ----------

	// ပုံမှန် ရွှေ့မြန်နှုန်း (ဆီးနှင်းလုံး အသေးဆုံးအချိန်)
	UPROPERTY(EditAnywhere, Category = "Move")
	float BaseSpeed = 600.f;

	// တွန်းထုတ်မှု အခြေခံ အားအရှိန်
	UPROPERTY(EditAnywhere, Category = "Push")
	float PushBase = 500.f;

	// ပြေးဝင်တိုက်တဲ့ အရှိန်ပေါ်မူတည်ပြီး ထပ်တိုးမယ့် အား
	UPROPERTY(EditAnywhere, Category = "Push")
	float PushVelocityScale = 1.5f;

	// ဒီအမြင့်ထက် ကျသွားရင် Start ကို ပြန်ရောက်မယ်
	UPROPERTY(EditAnywhere, Category = "Respawn")
	float FallZ = -1500.f;

private:
	FVector StartLocation;    // စတင်တဲ့နေရာ (Respawn အတွက်)
	FVector LastLocation;     // ပြီးခဲ့တဲ့ frame က နေရာ (ရွှေ့ခဲ့တဲ့ အကွာအဝေး တွက်ဖို့)
	float BallSize;           // လက်ရှိ ဆီးနှင်းလုံး အရွယ်
	float LastShrinkTime;     // နောက်ဆုံး သေးသွားခဲ့တဲ့ အချိန်

	// Gamepad stick အတွက် (Axis input)
	void MoveForward(float Value) { AddMovementInput(FVector::ForwardVector, Value); }
	void MoveRight(float Value) { AddMovementInput(FVector::RightVector, Value); }

	void UpdateRolling(float DeltaTime);   // လှိမ့်တာ၊ ကြီးတာ တွက်တဲ့ function
	void UpdateBallTransform();            // ဆီးနှင်းလုံး အရွယ်/နေရာ update လုပ်တဲ့ function
	void HandlePush();                     // တိုက်တွန်းမှု စစ်တဲ့ function
};