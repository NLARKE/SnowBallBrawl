#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BrawlCamera.generated.h"

class UCameraComponent;
class USceneComponent;

// ကစားသမားအားလုံးကို မြင်ကွင်းထဲ ထည့်ပေးတဲ့ မာရီယိုပါတီ ပုံစံ Camera
UCLASS()
class SNOWBRAWL_API ABrawlCamera : public AActor
{
	GENERATED_BODY()

public:
	ABrawlCamera();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	// Camera ရဲ့ အမြစ် (နေရာအတွက်)
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	USceneComponent* Root;

	// တကယ့် Camera
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	UCameraComponent* Camera;

	// Camera ထောင့် (-90 = တည့်တည့်အပေါ်ကနေ၊ -65 = အနည်းငယ်စောင်း)
	UPROPERTY(EditAnywhere, Category = "Camera")
	float CameraPitch = -65.f;

	// မြင်ကွင်း ကျယ်ဝန်း (FOV ဒီဂရီ)
	UPROPERTY(EditAnywhere, Category = "Camera")
	float FieldOfView = 60.f;

	// ကစားသမားတွေ အနီးကပ်ဆုံးဖြစ်နေရင်တောင် ဒီထက်ပိုနီးအောင် မဝင်ဘူး (cm)
	UPROPERTY(EditAnywhere, Category = "Camera")
	float MinDistance = 1200.f;

	// ဝေးလွန်းရင် ဒီထက်ပိုမဆုတ်ဘူး (cm)
	UPROPERTY(EditAnywhere, Category = "Camera")
	float MaxDistance = 4000.f;

	// ကစားသမားတွေ အစွန်းဆုံးကို မြင်ကွင်း အစွန်းနဲ့ မကပ်အောင် ချန်မယ့် နေရာ (cm)
	UPROPERTY(EditAnywhere, Category = "Camera")
	float Margin = 500.f;

	// Camera လိုက်တဲ့ မြန်နှုန်း (များရင် မြန်ပြီး ပိုတင်း၊ နည်းရင် ပိုနူးညံ့)
	UPROPERTY(EditAnywhere, Category = "Camera")
	float FollowSpeed = 3.f;

	// မြင်ကွင်းရဲ့ အလယ်ကို ကြည့်မယ့် မြေပြင် အမြင့် (စင်မြင့်ရဲ့ အပေါ်မျက်နှာပြင် Z=0)
	UPROPERTY(EditAnywhere, Category = "Camera")
	float FocusZ = 0.f;

	// Screen အချိုး (16:9 = 1.777)
	UPROPERTY(EditAnywhere, Category = "Camera")
	float AspectRatio = 1.777f;

private:
	bool bFirstFrame = true; // ပထမ frame မှာ ချက်ချင်း ရောက်သွားအောင် (ဖြည်းဖြည်း မလိုက်ဘဲ)

	// Camera ရှိသင့်တဲ့ နေရာကို တွက်ပေးတဲ့ function (ကစားသမားမရှိရင် false ပြန်)
	bool ComputeIdealLocation(FVector& OutLocation) const;

	// ကစားသမားအားလုံးရဲ့ မြင်ကွင်းကို ဒီ Camera ပြောင်းပေးတဲ့ function
	void ApplyToPlayers();
};