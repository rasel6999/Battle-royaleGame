#include "BRLootPoint.h"

#include "Components/BillboardComponent.h"
#include "Components/SceneComponent.h"

ABRLootPoint::ABRLootPoint()
{
	PrimaryActorTick.bCanEverTick = false;
	SetHidden(true);	// marker only, nothing to see in game

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

#if WITH_EDITORONLY_DATA
	// Icon so the point is easy to see in the editor
	if (UBillboardComponent* Icon = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Icon")))
	{
		Icon->SetupAttachment(RootComponent);
	}
#endif
}
