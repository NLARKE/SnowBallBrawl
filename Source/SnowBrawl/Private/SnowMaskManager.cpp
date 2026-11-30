#include "SnowMaskManager.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "Engine/Canvas.h"
#include "Kismet/KismetRenderingLibrary.h"

ASnowMaskManager::ASnowMaskManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ASnowMaskManager::BeginPlay()
{
	Super::BeginPlay();

	const int32 SafeRes = FMath::Max(16, GridResolution);
	GridResolution = SafeRes;
	Grid.Init(1, GridResolution * GridResolution);

	const int32 SafeRTSize = FMath::Clamp(RenderTargetSize, 128, 4096);
	RenderTargetSize = SafeRTSize;

	MaskRT = UKismetRenderingLibrary::CreateRenderTarget2D(
		this, RenderTargetSize, RenderTargetSize, RTF_RGBA8, FLinearColor::White);

	if (!StageActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("SnowMaskManager: StageActor မရွေးရသေးပါ"));
		return;
	}

	UStaticMeshComponent* SelectedMesh = nullptr;
	TArray<UStaticMeshComponent*> MeshComps;
	StageActor->GetComponents<UStaticMeshComponent>(MeshComps);

	for (UStaticMeshComponent* Comp : MeshComps)
	{
		if (Comp && !TargetMeshTag.IsNone() && Comp->ComponentHasTag(TargetMeshTag))
		{
			SelectedMesh = Comp;
			break;
		}
	}

	if (!SelectedMesh && MeshComps.Num() > 0)
	{
		SelectedMesh = MeshComps[0];
	}

	if (!SelectedMesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("SnowMaskManager: Stage မှာ StaticMesh မရှိပါ"));
		return;
	}

	StageMID = SelectedMesh->CreateAndSetMaterialInstanceDynamic(0);
	ApplyMaterialParameters();
	ResetMask();
}

void ASnowMaskManager::ApplyMaterialParameters()
{
	if (StageMID)
	{
		if (MaskRT)
		{
			StageMID->SetTextureParameterValue(MaskParamName, MaskRT);
		}
		StageMID->SetVectorParameterValue(CenterParamName, FLinearColor(MapCenter.X, MapCenter.Y, 0.f, 0.f));
		StageMID->SetScalarParameterValue(SizeParamName, MapSize);
	}
}

void ASnowMaskManager::SyncMapBounds(const FVector2D& NewCenter, float NewSize)
{
	MapCenter = NewCenter;
	MapSize = FMath::Max(1.f, NewSize);
	ApplyMaterialParameters();
}

void ASnowMaskManager::ResetMask()
{
	if (GridResolution > 0)
	{
		Grid.Init(1, GridResolution * GridResolution);
	}

	if (MaskRT)
	{
		UKismetRenderingLibrary::ClearRenderTarget2D(this, MaskRT, FLinearColor::White);
	}
}

FVector2D ASnowMaskManager::WorldToUV(const FVector& World) const
{
	const float SafeMapSize = FMath::Max(1.f, MapSize);
	return FVector2D(
		(World.X - MapCenter.X) / SafeMapSize + 0.5f,
		(World.Y - MapCenter.Y) / SafeMapSize + 0.5f);
}

float ASnowMaskManager::ClearSnow(const FVector& From, const FVector& To, float Radius)
{
	if (Grid.Num() == 0 || !MaskRT)
	{
		return 0.f;
	}

	const FVector2D UV0 = WorldToUV(From);
	const FVector2D UV1 = WorldToUV(To);
	const float RadiusUV = Radius / FMath::Max(1.f, MapSize);

	const float CellUV = 1.f / GridResolution;
	const float SegLen = (UV1 - UV0).Size();
	const int32 Steps = FMath::Max(1, FMath::CeilToInt(SegLen / (CellUV * 0.5f)));

	int32 NewlyCleared = 0;
	for (int32 i = 0; i <= Steps; ++i)
	{
		const FVector2D P = FMath::Lerp(UV0, UV1, (float)i / (float)Steps);
		NewlyCleared += StampGrid(P, RadiusUV);
	}

	if (NewlyCleared > 0)
	{
		DrawLineToMask(UV0, UV1, RadiusUV);
	}

	const float CellCm = MapSize / GridResolution;
	return NewlyCleared * CellCm * CellCm;
}

int32 ASnowMaskManager::StampGrid(const FVector2D& UV, float RadiusUV)
{
	const float CX = UV.X * GridResolution;
	const float CY = UV.Y * GridResolution;
	const float R = RadiusUV * GridResolution;

	const int32 MinX = FMath::Max(0, FMath::FloorToInt(CX - R));
	const int32 MaxX = FMath::Min(GridResolution - 1, FMath::CeilToInt(CX + R));
	const int32 MinY = FMath::Max(0, FMath::FloorToInt(CY - R));
	const int32 MaxY = FMath::Min(GridResolution - 1, FMath::CeilToInt(CY + R));

	int32 Count = 0;
	for (int32 Y = MinY; Y <= MaxY; ++Y)
	{
		for (int32 X = MinX; X <= MaxX; ++X)
		{
			const float DX = (X + 0.5f) - CX;
			const float DY = (Y + 0.5f) - CY;
			if (DX * DX + DY * DY > R * R) continue;

			uint8& Cell = Grid[Y * GridResolution + X];
			if (Cell == 1)
			{
				Cell = 0;
				++Count;
			}
		}
	}
	return Count;
}

void ASnowMaskManager::DrawLineToMask(const FVector2D& UV0, const FVector2D& UV1, float RadiusUV)
{
	UCanvas* Canvas = nullptr;
	FVector2D CanvasSize;
	FDrawToRenderTargetContext Context;

	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, MaskRT, Canvas, CanvasSize, Context);

	if (Canvas)
	{
		const FVector2D P0(UV0.X * CanvasSize.X, UV0.Y * CanvasSize.Y);
		const FVector2D P1(UV1.X * CanvasSize.X, UV1.Y * CanvasSize.Y);

		const float DiameterPx = FMath::Max(2.f, RadiusUV * 2.f * CanvasSize.X);
		const float HalfDiam = DiameterPx * 0.5f;

		// အစွန်းနှစ်ဖက် ပြတ်တောက်မှု မရှိစေရန် end-cap ဆွဲပြီး မျဉ်းဆွဲမည်
		if (CircleBrushTexture)
		{
			Canvas->K2_DrawTexture(CircleBrushTexture, P0 - FVector2D(HalfDiam), FVector2D(DiameterPx), FVector2D(0.f, 0.f), FVector2D(1.f, 1.f), FLinearColor::Black);
			Canvas->K2_DrawTexture(CircleBrushTexture, P1 - FVector2D(HalfDiam), FVector2D(DiameterPx), FVector2D(0.f, 0.f), FVector2D(1.f, 1.f), FLinearColor::Black);
		}
		else
		{
			Canvas->K2_DrawBox(P0 - FVector2D(HalfDiam), FVector2D(DiameterPx), 1.f, FLinearColor::Black);
			Canvas->K2_DrawBox(P1 - FVector2D(HalfDiam), FVector2D(DiameterPx), 1.f, FLinearColor::Black);
		}

		Canvas->K2_DrawLine(P0, P1, DiameterPx, FLinearColor::Black);
	}

	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, Context);
}