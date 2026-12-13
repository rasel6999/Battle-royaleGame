#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BRLootPoint.generated.h"

// Marker for a loot spot. Drop many of these around the map.
// BRMatchManager spawns a random item from its loot table at each one.
UCLASS()
class BRCORE_API ABRLootPoint : public AActor
{
	GENERATED_BODY()

public:
	ABRLootPoint();

	// 0..1 chance that anything spawns here
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Loot", meta = (ClampMin = "0", ClampMax = "1"))
	float SpawnChance = 0.7f;
};
