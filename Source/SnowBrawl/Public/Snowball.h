#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Snowball.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class ABrawlerCharacter;
class AIceFloor;

// 仕様書 အတိုင်း အလုပ်လုပ်မည့် ဆီးနှင်းလုံး Actor
// ကစားသမား (PC) ကို ထိရင် knockback ပေးပြီး ကွဲကြေမည်၊ ရေခဲကြမ်းပြင်ပေါ် ကျရင် crack stage တိုးမည်
UCLASS()
class SNOWBRAWL_API ASnowball : public AActor
{
	GENERATED_BODY()

public:
	ASnowball();

	// ပစ်လိုက်သူ၊ အရွယ်အစား၊ စတင်အရှိန်၊ つらら ဟုတ်မဟုတ် နှင့် Material တို့ကို သတ်မှတ်ပေးမည့် function
	UFUNCTION(BlueprintCallable, Category = "Snowball")
	void InitSnowball(ABrawlerCharacter* InThrower, float InSize, const FVector& InVelocity,
		bool bInIsIcicle = false, UMaterialInterface* InMaterial = nullptr);

protected:
	virtual void BeginPlay() override;

	// ဆီးနှင်းလုံး၏ 3D ပုံသဏ္ဍာန် (Mesh) Component
	UPROPERTY(VisibleAnywhere, Category = "Snowball")
	UStaticMeshComponent* Mesh;

	// ဆီးနှင်းလုံး အရွယ်အစား (1.0 = အချင်း 100cm ယူဆချက်)
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float Size = 0.5f;

	// Knockback တွန်းထုတ်အား တွက်ချက်ရန် အခြေခံ multiplier (အချင်း × KnockbackMultiplier)
	UPROPERTY(EditAnywhere, Category = "Snowball|Combat")
	float KnockbackMultiplier = 300.f;

	// つらら item ဟုတ်မဟုတ် (ရေခဲပေါ် လွဲကျရင် တစ်ချက်တည်း 穴 ဖြစ်ပြီး၊ PC ကို ထိရင် knockback ပိုကြီးမည်)
	UPROPERTY(EditAnywhere, Category = "Snowball|Combat")
	bool bIsIcicle = false;

	// つらら ဖြင့် PC ကို ထိမှန်သည့်အခါ ထပ်တိုးမည့် knockback အဆ
	UPROPERTY(EditAnywhere, Category = "Snowball|Combat")
	float IcicleKnockbackScale = 1.5f;

	// စတင်ချိန် အရှိန် (InitSnowball မခေါ်ဘဲ Level ထဲ စမ်းသပ်ထားသည့်အခါ သုံးရန်)
	UPROPERTY(EditAnywhere, Category = "Snowball")
	FVector InitialVelocity = FVector(-500.f, 0.f, 0.f);

	// ပင်လယ်/အောက်ဘက် အလွန်အကျွံ ကျသွားလျှင် အလိုအလျောက် ဖျက်မည့် Z အမြင့်
	UPROPERTY(EditAnywhere, Category = "Snowball")
	float DestroyZ = -1000.f;

private:
	// တစ်ကြိမ် ထိမှန်ပြီးနောက် ထပ်ခါထပ်ခါ မတွက်မိစေရန် ကာကွယ်သည့် flag
	bool bHasImpacted = false;

	// ပစ်လိုက်သော ကစားသမား (ကိုယ့်ကိုယ်ကို ပြန်မထိစေရန်)
	UPROPERTY()
	ABrawlerCharacter* Thrower = nullptr;

	// Level ထဲရှိ ရေခဲကြမ်းပြင် (HitActor တွင် မပါလာခဲ့လျှင် fallback အဖြစ် သုံးရန်)
	UPROPERTY()
	AIceFloor* CachedFloor = nullptr;

	// တစ်ခုခုနှင့် တိုက်မိသည့်အခါ ခေါ်ယူမည့် event function
	UFUNCTION()
	void OnSnowballHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	// ဆီးနှင်းလုံး အရွယ်အစားအလိုက် ရေခဲ crack stage ဘယ်နှဆင့် တိုးမည်ကို တွက်ချက်ခြင်း
	int32 GetCrackStagesForSize() const;

	// ဆီးနှင်းလုံး အရွယ်အစားနှင့် つらら အခြေအနေအလိုက် knockback အရှိန် တွက်ချက်ခြင်း
	float GetKnockbackSpeed() const;
};