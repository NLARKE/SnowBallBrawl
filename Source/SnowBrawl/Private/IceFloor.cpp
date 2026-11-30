#include "IceFloor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AIceFloor::AIceFloor()
{
	PrimaryActorTick.bCanEverTick = true;

	Tiles = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Tiles"));
	RootComponent = Tiles;
	Tiles->SetMobility(EComponentMobility::Movable);
	Tiles->SetCollisionProfileName(TEXT("BlockAll"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(
		TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAsset.Succeeded())
	{
		Tiles->SetStaticMesh(CubeAsset.Object);
	}
}

void AIceFloor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (FloorMaterial)
	{
		Tiles->SetMaterial(0, FloorMaterial);
	}

	Tiles->ClearInstances();

	const float SafeTileSize = FMath::Max(16.f, TileSize);
	const float SafeRadius = FMath::Max(SafeTileSize * 2.f, FloorRadius);

	GridN = FMath::Max(4, FMath::CeilToInt(SafeRadius * 2.f / SafeTileSize));
	if (GridN % 2 != 0)
	{
		++GridN;
	}

	const int32 TotalCells = GridN * GridN;
	Alive.Init(false, TotalCells);
	BorderMask.Init(false, TotalCells);
	CrackStage.Init(0, TotalCells);
	Stress.Init(0.f, TotalCells);
	CellToInstance.Init(INDEX_NONE, TotalCells);

	// 浮島 の ဝိုင်းဝိုင်းပုံစံ နှင့် 外周 (outer border) ကို မှတ်သားမည်
	for (int32 Y = 0; Y < GridN; ++Y)
	{
		for (int32 X = 0; X < GridN; ++X)
		{
			const float LX = (X + 0.5f - GridN * 0.5f) * SafeTileSize;
			const float LY = (Y + 0.5f - GridN * 0.5f) * SafeTileSize;
			const float Dist = FMath::Sqrt(LX * LX + LY * LY);

			if (Dist > SafeRadius)
			{
				continue;
			}

			// Outer border: ဝန်းကျင် 4-neighbor ထဲတွင် floor အပြင်ဘက် ရှိနေလျှင် 外周 tile ဟု သတ်မှတ်
			const bool bOutLeft = (X == 0) || (FMath::Sqrt(FMath::Square((X - 0.5f - GridN * 0.5f) * SafeTileSize) + LY * LY) > SafeRadius);
			const bool bOutRight = (X == GridN - 1) || (FMath::Sqrt(FMath::Square((X + 1.5f - GridN * 0.5f) * SafeTileSize) + LY * LY) > SafeRadius);
			const bool bOutDown = (Y == 0) || (FMath::Sqrt(LX * LX + FMath::Square((Y - 0.5f - GridN * 0.5f) * SafeTileSize)) > SafeRadius);
			const bool bOutUp = (Y == GridN - 1) || (FMath::Sqrt(LX * LX + FMath::Square((Y + 1.5f - GridN * 0.5f) * SafeTileSize)) > SafeRadius);

			BorderMask[Y * GridN + X] = (bOutLeft || bOutRight || bOutDown || bOutUp);
		}
	}

	const FVector TileScale(SafeTileSize / 100.f, SafeTileSize / 100.f, FMath::Max(1.f, TileThickness) / 100.f);

	for (int32 Y = 0; Y < GridN; ++Y)
	{
		for (int32 X = 0; X < GridN; ++X)
		{
			const int32 Idx = Y * GridN + X;
			const float LX = (X + 0.5f - GridN * 0.5f) * SafeTileSize;
			const float LY = (Y + 0.5f - GridN * 0.5f) * SafeTileSize;

			if (FMath::Sqrt(LX * LX + LY * LY) > SafeRadius)
			{
				continue;
			}

			Alive[Idx] = true;
			CrackStage[Idx] = 0;
			Stress[Idx] = 0.f;

			const FVector Local(LX, LY, -TileThickness * 0.5f);
			const int32 InstIdx = Tiles->AddInstance(FTransform(FRotator::ZeroRotator, Local, TileScale));
			CellToInstance[Idx] = InstIdx;
		}
	}
}

void AIceFloor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GridN <= 0 || Stage2ShakeAmplitude <= 0.f)
	{
		return;
	}

	ShakeTimer += DeltaTime * 35.f;
	const float ShakeOffsetX = FMath::Sin(ShakeTimer) * Stage2ShakeAmplitude;
	const float ShakeOffsetY = FMath::Cos(ShakeTimer * 1.3f) * Stage2ShakeAmplitude;

	const float SafeTileSize = FMath::Max(16.f, TileSize);
	const FVector TileScale(SafeTileSize / 100.f, SafeTileSize / 100.f, FMath::Max(1.f, TileThickness) / 100.f);

	for (int32 Y = 0; Y < GridN; ++Y)
	{
		for (int32 X = 0; X < GridN; ++X)
		{
			const int32 Idx = Y * GridN + X;
			if (!Alive[Idx] || CrackStage[Idx] != 2)
			{
				continue;
			}

			const int32 InstIdx = CellToInstance[Idx];
			if (!Tiles->IsValidInstance(InstIdx))
			{
				continue;
			}

			const float LX = (X + 0.5f - GridN * 0.5f) * SafeTileSize + ShakeOffsetX;
			const float LY = (Y + 0.5f - GridN * 0.5f) * SafeTileSize + ShakeOffsetY;
			const float SinkZ = -TileThickness * 0.5f - SinkDepth * Stress[Idx];

			Tiles->UpdateInstanceTransform(InstIdx, FTransform(FRotator::ZeroRotator, FVector(LX, LY, SinkZ), TileScale), false, false, true);
		}
	}
}

void AIceFloor::ApplyPlayerCountScale(int32 PlayerCount)
{
	float ScaleMultiplier = FourPlayerScale;
	if (PlayerCount <= 2)
	{
		ScaleMultiplier = TwoPlayerScale;
	}
	else if (PlayerCount == 3)
	{
		ScaleMultiplier = ThreePlayerScale;
	}

	SetActorScale3D(FVector(ScaleMultiplier, ScaleMultiplier, 1.f));
}

void AIceFloor::RebuildInstanceIndexMap()
{
	const int32 TotalCells = GridN * GridN;
	CellToInstance.Init(INDEX_NONE, TotalCells);

	const float SafeTileSize = FMath::Max(16.f, TileSize);
	const float Tolerance = SafeTileSize * 0.35f;
	const int32 Count = Tiles->GetInstanceCount();

	for (int32 InstIdx = 0; InstIdx < Count; ++InstIdx)
	{
		FTransform T;
		if (!Tiles->GetInstanceTransform(InstIdx, T, false))
		{
			continue;
		}

		const FVector Local = T.GetLocation();
		const int32 X = FMath::FloorToInt(Local.X / SafeTileSize + GridN * 0.5f);
		const int32 Y = FMath::FloorToInt(Local.Y / SafeTileSize + GridN * 0.5f);
		if (X >= 0 && X < GridN && Y >= 0 && Y < GridN)
		{
			const float CenterX = (X + 0.5f - GridN * 0.5f) * SafeTileSize;
			const float CenterY = (Y + 0.5f - GridN * 0.5f) * SafeTileSize;
			if (FMath::Abs(Local.X - CenterX) <= Tolerance && FMath::Abs(Local.Y - CenterY) <= Tolerance)
			{
				CellToInstance[Y * GridN + X] = InstIdx;
			}
		}
	}
}

void AIceFloor::UpdateCellVisual(int32 X, int32 Y)
{
	const int32 Idx = Y * GridN + X;
	if (!Alive.IsValidIndex(Idx) || !Alive[Idx])
	{
		return;
	}

	const int32 Stage = CrackStage[Idx];
	if (Stage == 1 && CrackSmallMaterial)
	{
		Tiles->SetMaterial(0, CrackSmallMaterial);
	}
	else if (Stage == 2 && CrackLargeMaterial)
	{
		Tiles->SetMaterial(0, CrackLargeMaterial);
	}
	else if (Stage == 0 && FloorMaterial)
	{
		Tiles->SetMaterial(0, FloorMaterial);
	}
}

bool AIceFloor::CellFromWorld(const FVector& World, int32& OutX, int32& OutY) const
{
	if (GridN <= 0)
	{
		return false;
	}

	const FVector Scale = GetActorScale3D();
	const float EffectiveTileSize = FMath::Max(1.f, TileSize * Scale.X);
	const FVector L = World - GetActorLocation();

	OutX = FMath::FloorToInt(L.X / EffectiveTileSize + GridN * 0.5f);
	OutY = FMath::FloorToInt(L.Y / EffectiveTileSize + GridN * 0.5f);

	return OutX >= 0 && OutX < GridN && OutY >= 0 && OutY < GridN;
}

FVector AIceFloor::CellCenterWorld(int32 X, int32 Y) const
{
	const FVector Scale = GetActorScale3D();
	const float EffectiveTileSize = FMath::Max(1.f, TileSize * Scale.X);
	const float LX = (X + 0.5f - GridN * 0.5f) * EffectiveTileSize;
	const float LY = (Y + 0.5f - GridN * 0.5f) * EffectiveTileSize;
	return GetActorLocation() + FVector(LX, LY, 0.f);
}

void AIceFloor::BreakCell(int32 X, int32 Y)
{
	const int32 Idx = Y * GridN + X;
	if (!Alive.IsValidIndex(Idx) || !Alive[Idx])
	{
		return;
	}

	// 仕様書: 浮島 の 外周 は自然には崩れない
	if (BorderMask.IsValidIndex(Idx) && BorderMask[Idx])
	{
		return;
	}

	Alive[Idx] = false;
	CrackStage[Idx] = 3;
	Stress[Idx] = 1.f;

	const int32 InstIdx = CellToInstance.IsValidIndex(Idx) ? CellToInstance[Idx] : INDEX_NONE;
	if (InstIdx != INDEX_NONE && Tiles->IsValidInstance(InstIdx))
	{
		Tiles->RemoveInstance(InstIdx);
		RebuildInstanceIndexMap();
	}
}

bool AIceFloor::ApplyStageDeltaToCell(int32 X, int32 Y, int32 StagesToAdd, bool bAllowOpenHole)
{
	const int32 Idx = Y * GridN + X;
	if (!Alive.IsValidIndex(Idx) || !Alive[Idx])
	{
		return false;
	}

	// 外周 tile သည် မပြိုကွဲရ
	if (BorderMask.IsValidIndex(Idx) && BorderMask[Idx])
	{
		return false;
	}

	int32 NewStage = CrackStage[Idx] + FMath::Max(0, StagesToAdd);
	if (!bAllowOpenHole)
	{
		// アザラシ つつき など: 一発で穴にはできない (Stage 2 ヒビ大 止まり)
		NewStage = FMath::Min(NewStage, 2);
	}

	CrackStage[Idx] = FMath::Clamp(NewStage, 0, 3);
	Stress[Idx] = FMath::Clamp(CrackStage[Idx] / 3.f, 0.f, 1.f);

	if (CrackStage[Idx] >= 3 && bAllowOpenHole)
	{
		BreakCell(X, Y);
		return true;
	}

	const int32 InstIdx = CellToInstance.IsValidIndex(Idx) ? CellToInstance[Idx] : INDEX_NONE;
	if (InstIdx != INDEX_NONE && Tiles->IsValidInstance(InstIdx))
	{
		const float SafeTileSize = FMath::Max(16.f, TileSize);
		const FVector TileScale(SafeTileSize / 100.f, SafeTileSize / 100.f, FMath::Max(1.f, TileThickness) / 100.f);
		const float LX = (X + 0.5f - GridN * 0.5f) * SafeTileSize;
		const float LY = (Y + 0.5f - GridN * 0.5f) * SafeTileSize;
		const float SinkZ = -TileThickness * 0.5f - SinkDepth * Stress[Idx];

		Tiles->UpdateInstanceTransform(InstIdx, FTransform(FRotator::ZeroRotator, FVector(LX, LY, SinkZ), TileScale), false, false, true);
	}

	UpdateCellVisual(X, Y);
	return true;
}

int32 AIceFloor::AddCrackStageAt(const FVector& WorldLocation, int32 StagesToAdd, bool bAllowOpenHole)
{
	int32 X, Y;
	if (!CellFromWorld(WorldLocation, X, Y))
	{
		return 0;
	}

	return ApplyStageDeltaToCell(X, Y, StagesToAdd, bAllowOpenHole) ? 1 : 0;
}

int32 AIceFloor::BreakTilesInRadius(const FVector& WorldCenter, float Radius)
{
	if (GridN <= 0)
	{
		return 0;
	}

	const FVector Scale = GetActorScale3D();
	const float EffectiveTileSize = FMath::Max(1.f, TileSize * Scale.X);
	const FVector L = WorldCenter - GetActorLocation();

	const int32 MinX = FMath::Max(0, FMath::FloorToInt((L.X - Radius) / EffectiveTileSize + GridN * 0.5f));
	const int32 MaxX = FMath::Min(GridN - 1, FMath::CeilToInt((L.X + Radius) / EffectiveTileSize + GridN * 0.5f));
	const int32 MinY = FMath::Max(0, FMath::FloorToInt((L.Y - Radius) / EffectiveTileSize + GridN * 0.5f));
	const int32 MaxY = FMath::Min(GridN - 1, FMath::CeilToInt((L.Y + Radius) / EffectiveTileSize + GridN * 0.5f));

	int32 Broken = 0;
	for (int32 Y = MinY; Y <= MaxY; ++Y)
	{
		for (int32 X = MinX; X <= MaxX; ++X)
		{
			const int32 Idx = Y * GridN + X;
			if (!Alive[Idx])
			{
				continue;
			}

			if (FVector::Dist2D(CellCenterWorld(X, Y), WorldCenter) > Radius)
			{
				continue;
			}

			if (ApplyStageDeltaToCell(X, Y, 1, true))
			{
				++Broken;
			}
		}
	}
	return Broken;
}

void AIceFloor::AddStressAt(const FVector& WorldLocation, float Amount)
{
	int32 X, Y;
	if (!CellFromWorld(WorldLocation, X, Y))
	{
		return;
	}

	const int32 Idx = Y * GridN + X;
	if (!Alive.IsValidIndex(Idx) || !Alive[Idx])
	{
		return;
	}

	if (BorderMask.IsValidIndex(Idx) && BorderMask[Idx])
	{
		return;
	}

	Stress[Idx] += Amount;

	// Stress 1.0 ပြည့်တိုင်း Crack Stage တစ်ဆင့် တိုးမယ် (0 -> 1 -> 2 -> 3 穴)
	while (Stress[Idx] >= 1.f && Alive[Idx])
	{
		Stress[Idx] -= 1.f;
		CrackStage[Idx] = FMath::Clamp(CrackStage[Idx] + 1, 0, 3);
		UpdateCellVisual(X, Y);

		if (CrackStage[Idx] >= 3)
		{
			BreakCell(X, Y);
			return;
		}
	}

	if (SinkDepth > 0.f && Alive[Idx])
	{
		const int32 InstIdx = CellToInstance.IsValidIndex(Idx) ? CellToInstance[Idx] : INDEX_NONE;
		if (InstIdx != INDEX_NONE && Tiles->IsValidInstance(InstIdx))
		{
			const float SafeTileSize = FMath::Max(16.f, TileSize);
			const FVector TileScale(SafeTileSize / 100.f, SafeTileSize / 100.f, FMath::Max(1.f, TileThickness) / 100.f);
			const float LX = (X + 0.5f - GridN * 0.5f) * SafeTileSize;
			const float LY = (Y + 0.5f - GridN * 0.5f) * SafeTileSize;
			const float SinkZ = -TileThickness * 0.5f - SinkDepth * FMath::Clamp((CrackStage[Idx] + Stress[Idx]) / 3.f, 0.f, 1.f);

			Tiles->UpdateInstanceTransform(InstIdx, FTransform(FRotator::ZeroRotator, FVector(LX, LY, SinkZ), TileScale), false, false, true);
		}
	}
}

FVector AIceFloor::GetRandomSafeLocation() const
{
	TArray<int32> Candidates;
	for (int32 i = 0; i < Alive.Num(); ++i)
	{
		if (Alive[i] && CrackStage[i] < 3)
		{
			Candidates.Add(i);
		}
	}

	if (Candidates.Num() == 0)
	{
		return GetActorLocation() + FVector(0.f, 0.f, 100.f);
	}

	const int32 Pick = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
	FVector Loc = CellCenterWorld(Pick % GridN, Pick / GridN);
	Loc.Z += 100.f;
	return Loc;
}

bool AIceFloor::GetRandomEdgeSafeLocation(FVector& OutLocation, int32 MaxDistanceFromEdge) const
{
	if (GridN <= 0)
	{
		return false;
	}

	TArray<int32> EdgeCandidates;
	for (int32 Y = 0; Y < GridN; ++Y)
	{
		for (int32 X = 0; X < GridN; ++X)
		{
			const int32 Idx = Y * GridN + X;
			if (!Alive[Idx] || CrackStage[Idx] >= 3)
			{
				continue;
			}

			// 外周 から MaxDistanceFromEdge マス以内 ရှိမရှိ စစ်မည်
			bool bNearEdge = false;
			for (int32 DY = -MaxDistanceFromEdge; DY <= MaxDistanceFromEdge && !bNearEdge; ++DY)
			{
				for (int32 DX = -MaxDistanceFromEdge; DX <= MaxDistanceFromEdge; ++DX)
				{
					const int32 NX = X + DX;
					const int32 NY = Y + DY;
					if (NX < 0 || NX >= GridN || NY < 0 || NY >= GridN || !Alive[NY * GridN + NX])
					{
						bNearEdge = true;
						break;
					}
				}
			}

			if (bNearEdge)
			{
				EdgeCandidates.Add(Idx);
			}
		}
	}

	if (EdgeCandidates.Num() == 0)
	{
		return false;
	}

	const int32 Pick = EdgeCandidates[FMath::RandRange(0, EdgeCandidates.Num() - 1)];
	OutLocation = CellCenterWorld(Pick % GridN, Pick / GridN);
	OutLocation.Z += 40.f;
	return true;
}

bool AIceFloor::IsHoleAtWorld(const FVector& WorldLocation) const
{
	int32 X, Y;
	if (!CellFromWorld(WorldLocation, X, Y))
	{
		return false;
	}

	const int32 Idx = Y * GridN + X;
	return !Alive.IsValidIndex(Idx) || !Alive[Idx] || CrackStage[Idx] >= 3;
}

bool AIceFloor::IsOutsideIsland(const FVector& WorldLocation) const
{
	int32 X, Y;
	return !CellFromWorld(WorldLocation, X, Y);
}