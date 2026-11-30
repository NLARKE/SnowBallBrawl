#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ThrownSnowball.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class AIceFloor;
class ABrawlerCharacter;

// ပစ်လိုက်တဲ့ ဆီးနှင်းလုံး။ ပြေးကွေးပြီး ကျသွားတဲ့အခါ PC ထိရင် knockback၊ မထိရင် Tile ကို crack/break လုပ်မယ်
UCLASS()
class SNOWBRAWL_API AThrownSnowball : public AActor
{
	GENERATED_BODY()

public:
	AThrownSnowball();

	virtual void Tick(float DeltaTime) override;

	// ပစ်မယ့် အချက်အလက်တွေ သတ်မှတ်ပေးမယ့် function (အရင် signature ထိန်းသိမ်းထားသည်)
	void Init(const FVector& InStart, const FVector& InTarget, float InFlightTime,
		float InArcHeight, float InScale, float InBreakRadius,
		AIceFloor* InFloor, UMaterialInterface* InMaterial);

	// 仕様書 ပါ Hit / Miss / つらら / Knockback အသေးစိတ်အတွက် ထပ်ဆောင်းသတ်မှတ်မှု
	void ConfigureThrowSpec(ABrawlerCharacter* InOwner, int32 InMissCrackStages,
		float InKnockbackForce, bool bInIsIcicle = false, bool bInCanBreakHoleOnMiss = false);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Snowball")
	UStaticMeshComponent* Mesh;

	// ထိမှန်ရင် knockback ပေးမယ့် အား (cm/s)
	UPROPERTY(EditAnywhere, Category = "Snowball|Combat")
	float KnockbackForce = 900.f;

	// 氷マス ပေါ် လွဲကျရင် တိုးမယ့် Crack Stage အရေအတွက် (小1/中1/大2/特大3)
	UPROPERTY(EditAnywhere, Category = "Snowball|Combat")
	int32 MissCrackStages = 1;

	// つらら item ဖြစ်မဖြစ် (外れて氷に落ちると一発で穴・PCに当たるとノックバック大)
	UPROPERTY(EditAnywhere, Category = "Snowball|Combat")
	bool bIsIcicle = false;

	// 穴 ဖြစ်သည်အထိ ခွဲခွင့်ရှိမရှိ
	UPROPERTY(EditAnywhere, Category = "Snowball|Combat")
	bool bCanBreakHoleOnMiss = true;

	// ပျံနေစဉ် PC ကို ထိမှန်စစ်ဆေးမယ့် အချင်းဝက် (cm)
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
	AIceFloor* Floor = nullptr;

	UPROPERTY()
	ABrawlerCharacter* Thrower = nullptr;

	// ပျံနေစဉ် အခြား ABrawlerCharacter ကို ထိမှန်မထိမှန် စစ်ဆေးခြင်း
	bool CheckAndApplyCharacterHit(const FVector& CurrentPos);
};