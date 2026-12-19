// P1-P4 ရဲ့ penguin sprite (idle / push / throw / knockback / fall)
#include "BrawlerCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"

void ABrawlerCharacter::SetupSprite(int32 Slot)
{
	bSpriteTried = true;
	if (!SpriteMesh) return;

	if (!SpriteMaterial)
	{
		SpriteMaterial = LoadObject<UMaterialInterface>(
			nullptr, TEXT("/Game/Materials/M_PenguinSprite.M_PenguinSprite"));
	}
	if (!SpriteMaterial)
	{
		UE_LOG(LogTemp, Warning, TEXT("M_PenguinSprite not found in /Game/Materials"));
		return;
	}

	// Idle, Push, Throw, Knockback, Fall  (EPenguinPose အစဉ်အတိုင်း)
	static const TCHAR* Names[] = { TEXT("idle"), TEXT("push"), TEXT("throw"),
		TEXT("knockback"), TEXT("fall") };

	PoseTextures.Empty();
	for (const TCHAR* Name : Names)
	{
		const FString Path = FString::Printf(
			TEXT("/Game/Textures/Penguin/T_pc_p%d_%s.T_pc_p%d_%s"), Slot + 1, Name, Slot + 1, Name);
		PoseTextures.Add(LoadObject<UTexture2D>(nullptr, *Path));
	}

	// Idle မရှိရင် sprite မသုံး (အဝိုင်းဟောင်းအတိုင်း ထား)
	if (!PoseTextures[0])
	{
		UE_LOG(LogTemp, Log, TEXT("P%d has no sprite textures, using sphere body"), Slot + 1);
		return;
	}

	SpriteMID = UMaterialInstanceDynamic::Create(SpriteMaterial, this);
	SpriteMesh->SetMaterial(0, SpriteMID);
	SpriteMID->SetTextureParameterValue(TEXT("Sprite"), PoseTextures[0]);	// စစချင်း idle ပုံ
	CurrentPose = EPenguinPose::Idle;

	// Character လှည့်တဲ့အခါ sprite မလှည့်စေရန်
	SpriteMesh->SetAbsolute(false, true, false);
	SpriteMesh->SetRelativeLocation(FVector(0.f, 0.f, SpriteHeight));
	SpriteMesh->SetWorldRotation(FRotator(SpritePitch, SpriteYaw, 0.f));
	SpriteMesh->SetRelativeScale3D(FVector(PenguinScale));
	SpriteMesh->SetVisibility(true);

	if (BodyMesh)
	{
		BodyMesh->SetHiddenInGame(true);
	}
	bSpriteReady = true;
}

void ABrawlerCharacter::UpdateSprite()
{
	if (!bSpriteReady)
	{
		const int32 Slot = GetPlayerSlotIndex();
		if (!bSpriteTried && Slot >= 0)
		{
			SetupSprite(Slot);
		}
		if (!bSpriteReady) return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	const FVector Input = GetCharacterMovement()->GetLastInputVector();

	// ဦးစားပေးအစဉ်: Fall > Knockback > Throw > Push > Idle
	EPenguinPose Pose = EPenguinPose::Idle;
	if (bIsFalling)                         Pose = EPenguinPose::Fall;
	else if (Now < KnockbackPoseUntil)      Pose = EPenguinPose::Knockback;
	else if (Now < ThrowPoseUntil)          Pose = EPenguinPose::Throw;
	else if (!bInCastleMode && !Input.IsNearlyZero()) Pose = EPenguinPose::Push;

	// ဘယ်/ညာ လှည့်ရင် sprite ကို ပြန်လှန်
	if (Pose == EPenguinPose::Push && FMath::Abs(Input.Y) > 0.2f)
	{
		bSpriteFlip = (Input.Y < 0.f) == bPushArtFacesRight;
	}

	if (Pose != CurrentPose)
	{
		CurrentPose = Pose;
		UTexture2D* Tex = PoseTextures.IsValidIndex((int32)Pose) ? PoseTextures[(int32)Pose] : nullptr;
		if (!Tex) Tex = PoseTextures[0];
		SpriteMID->SetTextureParameterValue(TEXT("Sprite"), Tex);
	}

	FVector Scale(PenguinScale);
	if (bSpriteFlip && Pose != EPenguinPose::Idle)
	{
		// ကမ္ဘာ့ Y ဝင်ရိုးအတိုင်း မှန်ပြောင်း (yaw အလိုက် local axis ရွေး)
		const bool bQuarterYaw = FMath::Abs(FMath::Fmod(SpriteYaw, 180.f)) > 45.f;
		if (bQuarterYaw) Scale.X = -Scale.X; else Scale.Y = -Scale.Y;
	}
	SpriteMesh->SetRelativeScale3D(Scale);

	// 3D (2.5D) billboard: camera ကို အမြဲ မျက်နှာမူ (camera စောင်းရင် penguin ထောင်ရပ်လာ)
	if (bFaceCamera)
	{
		if (APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			const FRotator CamRot = Cam->GetCameraRotation();
			const FVector Normal = -CamRot.Vector();
			const FVector Up = FRotationMatrix(CamRot).GetUnitAxis(EAxis::Z);

			FQuat Q = FRotationMatrix::MakeFromZX(Normal, Up).ToQuat();
			Q = Q * FQuat(FVector::UpVector, FMath::DegreesToRadians(SpriteYaw));
			Q = Q * FQuat(FVector::RightVector, FMath::DegreesToRadians(SpritePitch));
			SpriteMesh->SetWorldRotation(Q);
		}
	}
}