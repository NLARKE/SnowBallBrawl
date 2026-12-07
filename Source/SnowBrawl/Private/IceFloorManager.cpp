#include "IceFloorManager.h"
#include "IceCell.h"
#include "Engine/World.h"

AIceFloorManager::AIceFloorManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AIceFloorManager::BeginPlay()
{
	Super::BeginPlay();

	// ဂိမ်းစတဲ့အခါ Grid ကို ထုတ်မယ်
	SpawnGrid();
}

void AIceFloorManager::SpawnGrid()
{
	// IceCellClass မသတ်မှတ်ရသေးရင် ဘာမှ မလုပ်ဘူး
	if (!IceCellClass)
	{
		UE_LOG(LogTemp, Error, TEXT("IceFloorManager: IceCellClass is not set!"));
		return;
	}

	UWorld* World = GetWorld();
	if (!World) return;

	// အဟောင်း Cell တွေ ရှိရင် ရှင်းမယ်
	for (AIceCell* Cell : AllCells)
	{
		if (Cell)
		{
			Cell->Destroy();
		}
	}
	AllCells.Empty();

	// Grid ရဲ့ အလယ်ကို တွက်မယ်
	const float TotalWidth = GridWidth * CellSize;
	const float TotalHeight = GridHeight * CellSize;
	const FVector Origin = GetActorLocation();

	const float StartX = Origin.X - (TotalWidth * 0.5f) + (CellSize * 0.5f);
	const float StartY = Origin.Y - (TotalHeight * 0.5f) + (CellSize * 0.5f);

	// Grid ကို တစ်ကွက်ချင်းစီ ထုတ်မယ်
	for (int32 Y = 0; Y < GridHeight; ++Y)
	{
		for (int32 X = 0; X < GridWidth; ++X)
		{
			FVector Location;
			Location.X = StartX + (X * CellSize);
			Location.Y = StartY + (Y * CellSize);
			Location.Z = Origin.Z;

			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = this;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			AIceCell* NewCell = World->SpawnActor<AIceCell>(IceCellClass, Location, FRotator::ZeroRotator, SpawnParams);

			if (NewCell)
			{
				AllCells.Add(NewCell);
			}
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("IceFloorManager: Spawned %d cells"), AllCells.Num());
}

AIceCell* AIceFloorManager::GetCellAtWorldLocation(const FVector& WorldLocation) const
{
	if (AllCells.Num() == 0 || CellSize <= 0.f)
	{
		return nullptr;
	}

	const FVector Origin = GetActorLocation();
	const float TotalWidth = GridWidth * CellSize;
	const float TotalHeight = GridHeight * CellSize;

	const float StartX = Origin.X - (TotalWidth * 0.5f);
	const float StartY = Origin.Y - (TotalHeight * 0.5f);

	// ဘယ် Index လဲ တွက်မယ်
	const int32 IndexX = FMath::FloorToInt((WorldLocation.X - StartX) / CellSize);
	const int32 IndexY = FMath::FloorToInt((WorldLocation.Y - StartY) / CellSize);

	// ဘောင်အပြင် ထွက်ရင် nullptr ပြန်မယ်
	if (IndexX < 0 || IndexX >= GridWidth || IndexY < 0 || IndexY >= GridHeight)
	{
		return nullptr;
	}

	const int32 ArrayIndex = IndexY * GridWidth + IndexX;

	if (AllCells.IsValidIndex(ArrayIndex))
	{
		return AllCells[ArrayIndex];
	}

	return nullptr;
}