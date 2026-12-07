#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IceFloorManager.generated.h"

class AIceCell;

UCLASS()
class SNOWBRAWL_API AIceFloorManager : public AActor
{
	GENERATED_BODY()

public:
	AIceFloorManager();

	virtual void BeginPlay() override;

	// ကမ္ဘာ့နေရာကနေ ဘယ် Cell လဲ ဆိုတာ ရှာပေးမယ်
	UFUNCTION(BlueprintCallable, Category = "Ice")
	AIceCell* GetCellAtWorldLocation(const FVector& WorldLocation) const;

	// Grid အရွယ်အစား
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ice|Grid")
	int32 GridWidth = 13;			// ဘယ်ကနေ ညာ

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ice|Grid")
	int32 GridHeight = 9;			// အရှေ့ကနေ နောက်

	// တစ်ကွက်ချင်းစီရဲ့ အရွယ်အစား (Unit)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ice|Grid")
	float CellSize = 100.f;

	// ဘယ် Blueprint ကို Spawn မလဲ
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ice|Grid")
	TSubclassOf<AIceCell> IceCellClass;

protected:

	// Spawn လုပ်ထားတဲ့ Cell တွေကို သိမ်းထားမယ်
	UPROPERTY()
	TArray<AIceCell*> AllCells;

	// Grid ကို ဖန်တီးမယ့် Function
	void SpawnGrid();
};