#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlayerCastle.generated.h"

class UStaticMeshComponent;
class USphereComponent;
class ABrawlerCharacter;

UCLASS()
class SNOWBRAWL_API APlayerCastle : public AActor
{
	GENERATED_BODY()

public:
	APlayerCastle();

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Castle")
	int32 OwnerPlayerIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Castle")
	float StoredSnow = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Castle")
	float MaxStoredSnow = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Castle")
	float MinDepositBallSize = 0.6f;

	UFUNCTION(BlueprintCallable, Category = "Castle")
	float DepositSnow(float Amount);

	UFUNCTION(BlueprintPure, Category = "Castle")
	float GetStoredSnow() const { return StoredSnow; }

	UFUNCTION(BlueprintCallable, Category = "Castle")
	bool TryConsumeSnow(float Cost);

	bool IsPlayerInZone(ABrawlerCharacter* Player) const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Castle")
	UStaticMeshComponent* CastleMesh;

	// Castle ပေါ်က နှင်းလုံး (StoredSnow အလိုက် ကြီး)
	UPROPERTY(VisibleAnywhere, Category = "Castle")
	UStaticMeshComponent* StoredBallMesh;

	UPROPERTY(VisibleAnywhere, Category = "Castle")
	USphereComponent* DepositZone;

	void UpdateStoredBallVisual();
};