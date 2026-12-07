#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IceCell.generated.h"

UENUM(BlueprintType)
enum class ECrackLevel : uint8
{
	Intact		UMETA(DisplayName = "Intact"),		// ပုံမှန်
	Crack1		UMETA(DisplayName = "Crack 1"),		// အက်ကြောင်း အနည်းငယ်
	Crack2		UMETA(DisplayName = "Crack 2"),		// အက်ကြောင်း များ
	Hole		UMETA(DisplayName = "Hole")			// အပေါက် (ကျသွားမယ်)
};

UCLASS()
class SNOWBRAWL_API AIceCell : public AActor
{
	GENERATED_BODY()

public:
	AIceCell();

	// Damage ပေးမယ့် Function (အပြင်ကနေ ခေါ်လို့ရအောင်)
	UFUNCTION(BlueprintCallable, Category = "Ice")
	void ApplyDamage(float Amount);

	// လက်ရှိ Crack Level ကို ယူမယ်
	UFUNCTION(BlueprintPure, Category = "Ice")
	ECrackLevel GetCrackLevel() const { return CurrentCrackLevel; }

	// အပေါက် ဖြစ်သွားပြီလား စစ်မယ်
	UFUNCTION(BlueprintPure, Category = "Ice")
	bool IsHole() const { return CurrentCrackLevel == ECrackLevel::Hole; }

protected:
	virtual void BeginPlay() override;

	// ရေခဲရဲ့ Mesh
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* IceMesh;

	// လက်ရှိ အက်ကြောင်း အဆင့်
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ice")
	ECrackLevel CurrentCrackLevel = ECrackLevel::Intact;

	// စုစုပေါင်း Damage
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ice")
	float AccumulatedDamage = 0.f;

	// တစ်ဆင့် တက်ဖို့ လိုအပ်တဲ့ Damage
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ice")
	float DamagePerLevel = 1.0f;

	// Visual ပြောင်းတဲ့ Function
	void UpdateVisual();
};