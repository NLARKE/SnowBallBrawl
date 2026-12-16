#include "IceCell.h"
#include "Components/StaticMeshComponent.h"

AIceCell::AIceCell()
{
	// Tick မလိုအပ်လို့ ပိတ်ထားမယ် (ပိုမြန်တယ်)
	PrimaryActorTick.bCanEverTick = false;

	// Mesh Component ဖန်တီး
	IceMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("IceMesh"));
	RootComponent = IceMesh;

	// Collision ဖွင့်ထားမယ် (ကစားသမား ရပ်နိုင်အောင်)
	IceMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	IceMesh->SetCollisionObjectType(ECollisionChannel::ECC_WorldStatic);
	IceMesh->SetCollisionResponseToAllChannels(ECR_Block);
}

void AIceCell::BeginPlay()
{
	Super::BeginPlay();

	// စတင်တဲ့အခါ Visual ကို မှန်အောင် လုပ်
	UpdateVisual();
}

void AIceCell::ApplyDamage(float Amount)
{
	/*// အပေါက် ဖြစ်ပြီးသား ဆိုရင် ဘာမှ မလုပ်ဘူး
	if (CurrentCrackLevel == ECrackLevel::Hole)
	{
		return;
	}

	// Damage စုမယ်
	AccumulatedDamage += Amount;

	// လုံလောက်တဲ့ Damage ရောက်ရင် Level တက်
	while (AccumulatedDamage >= DamagePerLevel && CurrentCrackLevel != ECrackLevel::Hole)
	{
		AccumulatedDamage -= DamagePerLevel;

		// နောက် Level ကို တက်မယ်
		switch (CurrentCrackLevel)
		{
		case ECrackLevel::Intact:
			CurrentCrackLevel = ECrackLevel::Crack1;
			break;

		case ECrackLevel::Crack1:
			CurrentCrackLevel = ECrackLevel::Crack2;
			break;

		case ECrackLevel::Crack2:
			CurrentCrackLevel = ECrackLevel::Hole;
			break;

		default:
			break;
		}
	}

	// Visual ပြောင်း
	UpdateVisual();*/

	return;
}

void AIceCell::UpdateVisual()
{
	if (!IceMesh)
	{
		return;
	}

	// အပေါက် ဖြစ်သွားရင် Mesh ကို ဖျောက် + Collision ပိတ်
	if (CurrentCrackLevel == ECrackLevel::Hole)
	{
		IceMesh->SetVisibility(false);
		IceMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	else
	{
		IceMesh->SetVisibility(true);
		IceMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	// မှတ်ချက်:
	// Crack1 နဲ့ Crack2 အတွက် Material ပြောင်းတာကို 
	// နောက်မှ Blueprint မှာ လုပ်မယ် (ပိုလွယ်တယ်)
}