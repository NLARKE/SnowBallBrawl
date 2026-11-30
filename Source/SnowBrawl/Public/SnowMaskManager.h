#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SnowMaskManager.generated.h"

class UTextureRenderTarget2D;
class UMaterialInstanceDynamic;
class UTexture2D;

// မြေပေါ်က ဆီးနှင်း ကျန်/မကျန် ကို စီမံတဲ့ Actor
UCLASS()
class SNOWBRAWL_API ASnowMaskManager : public AActor
{
	GENERATED_BODY()

public:
	ASnowMaskManager();

	// From -> To လမ်းကြောင်းပေါ်က ဆီးနှင်းကို Radius အကျယ်နဲ့ ခွာမယ်
	// ပြန်ပေးတဲ့တန်ဖိုး = အသစ်ခွာလိုက်တဲ့ ဧရိယာ (cm^2)
	float ClearSnow(const FVector& From, const FVector& To, float Radius);

	// 試合開始時 / 再戦時 တွင် Mask & Grid ကို ဆီးနှင်းအပြည့် (အဖြူ) ပြန်သတ်မှတ်ခြင်း
	UFUNCTION(BlueprintCallable, Category = "Snow")
	void ResetMask();

	// 浮島 အရွယ်အစား ပြောင်းလဲသည့်အခါ MapCenter / MapSize ကို sync လုပ်ခြင်း
	UFUNCTION(BlueprintCallable, Category = "Snow")
	void SyncMapBounds(const FVector2D& NewCenter, float NewSize);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Snow")
	AActor* StageActor = nullptr;

	// StageActor ထဲတွင် StaticMeshComponent တစ်ခုထက်ပိုလျှင် ဤ Tag ရှိသော component ကို ဦးစားပေးရွေးမည်
	UPROPERTY(EditAnywhere, Category = "Snow")
	FName TargetMeshTag = TEXT("SnowSurface");

	UPROPERTY(EditAnywhere, Category = "Snow")
	FVector2D MapCenter = FVector2D(0.f, 0.f);

	UPROPERTY(EditAnywhere, Category = "Snow")
	float MapSize = 1600.f;

	UPROPERTY(EditAnywhere, Category = "Snow")
	int32 RenderTargetSize = 1024;

	UPROPERTY(EditAnywhere, Category = "Snow")
	int32 GridResolution = 256;

	// End-cap (စက်ဝိုင်းပုံ) ဆွဲရန် Optional Texture (မထည့်ထားလျှင် K2_DrawBox ဖြင့် အစွန်းချောမွေ့စေမည်)
	UPROPERTY(EditAnywhere, Category = "Snow")
	UTexture2D* CircleBrushTexture = nullptr;

	UPROPERTY(EditAnywhere, Category = "Snow")
	FName MaskParamName = TEXT("SnowMask");

	UPROPERTY(EditAnywhere, Category = "Snow")
	FName CenterParamName = TEXT("MapCenter");

	UPROPERTY(EditAnywhere, Category = "Snow")
	FName SizeParamName = TEXT("MapSize");

private:
	UPROPERTY()
	UTextureRenderTarget2D* MaskRT = nullptr;

	UPROPERTY()
	UMaterialInstanceDynamic* StageMID = nullptr;

	TArray<uint8> Grid;

	FVector2D WorldToUV(const FVector& World) const;
	int32 StampGrid(const FVector2D& UV, float RadiusUV);
	void DrawLineToMask(const FVector2D& UV0, const FVector2D& UV1, float RadiusUV);
	void ApplyMaterialParameters();
};