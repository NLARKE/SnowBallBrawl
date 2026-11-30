#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IceFloor.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;

// 浮島 (64x64 氷マス の集まり) နှင့် 4-Stage Crack (0:むきず / 1:ヒビ小 / 2:ヒビ大 / 3:穴)
// ※ Level ထဲမှာ Rotation (0,0,0) / Scale (1,1,1) ထားပါ
UCLASS()
class SNOWBRAWL_API AIceFloor : public AActor
{
	GENERATED_BODY()

public:
	AIceFloor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	// ကစားသမား အရေအတွက် (2〜4人) အလိုက် 浮島 အရွယ်အစား ပြောင်းလဲခြင်း (2人:70%, 3人:85%, 4人:100%)
	UFUNCTION(BlueprintCallable, Category = "Ice")
	void ApplyPlayerCountScale(int32 PlayerCount);

	// 仕様書 ပါ Crack Stage (0..3) တိုးစေမယ့် function (Snowball miss / つらら / Seal つつき)
	int32 AddCrackStageAt(const FVector& WorldLocation, int32 StagesToAdd = 1, bool bAllowOpenHole = true);

	// Radius အတွင်းရှိ tile များကို crack stage တိုးစေခြင်း (အရင် BreakTilesInRadius signature နှင့် တွဲသုံးနိုင်ရန်)
	int32 BreakTilesInRadius(const FVector& WorldCenter, float Radius);

	// ခြေအောက် tile ကို ဝန် (stress) ပေးခြင်း (重さで割れる)
	void AddStressAt(const FVector& WorldLocation, float Amount);

	// မကွဲသေးတဲ့ Tile တစ်ခုရဲ့ အပေါ်က နေရာ (Respawn / Fallback)
	FVector GetRandomSafeLocation() const;

	// 浮島 はしっこ (外周から 2 マス以内) မှ လွတ်နေသော safe tile နေရာ ရယူခြင်း (ナゾの箱 用)
	bool GetRandomEdgeSafeLocation(FVector& OutLocation, int32 MaxDistanceFromEdge = 2) const;

	// မြေပြင်အပေါ်မျက်နှာပြင်ရဲ့ အမြင့် (World Z)
	float GetTopZ() const { return GetActorLocation().Z; }

	// ဇယားကွက် (X, Y) သည် 穴 (Stage >= 3) သို့မဟုတ် မရှိတော့သော tile ဖြစ်မဖြစ် စစ်ခြင်း
	bool IsHoleAtWorld(const FVector& WorldLocation) const;

	// 浮島 အပြင်ဘက် ဖြစ်မဖြစ် စစ်ခြင်း (海へ落ちる 判定)
	bool IsOutsideIsland(const FVector& WorldLocation) const;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Ice")
	UInstancedStaticMeshComponent* Tiles;

	// Stage 0 (むきず) Material
	UPROPERTY(EditAnywhere, Category = "Ice|Materials")
	UMaterialInterface* FloorMaterial = nullptr;

	// Stage 1 (ヒビ小・細い青いヒビ) Material
	UPROPERTY(EditAnywhere, Category = "Ice|Materials")
	UMaterialInterface* CrackSmallMaterial = nullptr;

	// Stage 2 (ヒビ大・オレンジのヒビ) Material
	UPROPERTY(EditAnywhere, Category = "Ice|Materials")
	UMaterialInterface* CrackLargeMaterial = nullptr;

	// 浮島 アチーブ / スケール設定 (仕様書: 約1300x780px 基準、64x64 氷マス)
	UPROPERTY(EditAnywhere, Category = "Ice|Layout")
	float FloorRadius = 650.f;

	// 2/3/4 人 時の 浮島 大きさ倍率
	UPROPERTY(EditAnywhere, Category = "Ice|Layout")
	float TwoPlayerScale = 0.70f;

	UPROPERTY(EditAnywhere, Category = "Ice|Layout")
	float ThreePlayerScale = 0.85f;

	UPROPERTY(EditAnywhere, Category = "Ice|Layout")
	float FourPlayerScale = 1.00f;

	// Tile တစ်ခုရဲ့ အကျယ် (仕様書: 64x64)
	UPROPERTY(EditAnywhere, Category = "Ice|Layout")
	float TileSize = 64.f;

	// Tile ရဲ့ အထူ (cm)
	UPROPERTY(EditAnywhere, Category = "Ice|Layout")
	float TileThickness = 64.f;

	// Stage 2 (ヒビ大) တွင် 小刻みに揺れる (micro-shake) ပမာဏ
	UPROPERTY(EditAnywhere, Category = "Ice|Crack")
	float Stage2ShakeAmplitude = 2.5f;

	// 穴 (Stage 3) ဖြစ်ပြီးနောက် ပြန်မပိတ်ရန် (仕様書: 穴は元に戻らない)
	UPROPERTY(EditAnywhere, Category = "Ice|Crack")
	bool bPermanentHole = true;

	// ဝန်ပြည့်လုနီးတဲ့ Tile ကို အောက်ကိုနှစ်စေမယ့် အနက်ဆုံး (cm)
	UPROPERTY(EditAnywhere, Category = "Ice|Crack")
	float SinkDepth = 6.f;

private:
	int32 GridN = 0;
	TArray<bool> Alive;        // true = မကွဲသေးဘူး (Stage < 3)
	TArray<bool> BorderMask;   // true = 浮島 の 外周 (自然には崩れない)
	TArray<int32> CrackStage;  // 0:むきず, 1:ヒビ小, 2:ヒビ大, 3:穴
	TArray<float> Stress;      // 0..1 (Stage 0 -> 1 -> 2 -> 3)
	TArray<int32> CellToInstance; // Cell index -> InstancedStaticMesh index

	float ShakeTimer = 0.f;

	bool CellFromWorld(const FVector& World, int32& OutX, int32& OutY) const;
	FVector CellCenterWorld(int32 X, int32 Y) const;
	void RebuildInstanceIndexMap();
	void UpdateCellVisual(int32 X, int32 Y);
	bool ApplyStageDeltaToCell(int32 X, int32 Y, int32 StagesToAdd, bool bAllowOpenHole);
	void BreakCell(int32 X, int32 Y);
};