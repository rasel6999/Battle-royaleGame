#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_BRZone.generated.h"

class ABRSafeZone;

// Behavior Tree service for bots: tells the bot if it is outside the safe zone
// and gives it a point inside the next zone to run to.
// Add it to the bot's Behavior Tree, then use a Decorator on OutsideZone + MoveTo(ZoneTarget).
UCLASS(meta = (DisplayName = "BR Zone Check"))
class BRCORE_API UBTService_BRZone : public UBTService
{
	GENERATED_BODY()

public:
	UBTService_BRZone();

	// Bool key: true when the bot should run to the zone
	UPROPERTY(EditAnywhere, Category = "BR|Bot")
	FBlackboardKeySelector OutsideZoneKey;

	// Vector key: where to run
	UPROPERTY(EditAnywhere, Category = "BR|Bot")
	FBlackboardKeySelector ZoneTargetKey;

	// Start running when this close to the edge (cm), so bots don't wait until the last second
	UPROPERTY(EditAnywhere, Category = "BR|Bot", meta = (ClampMin = "0"))
	float EdgeMargin = 1500.f;

	// Target point sits at this share of the next radius from its center (0 = center)
	UPROPERTY(EditAnywhere, Category = "BR|Bot", meta = (ClampMin = "0", ClampMax = "1"))
	float TargetDepth = 0.6f;

protected:
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

private:
	ABRSafeZone* FindZone(UWorld* World);

	TWeakObjectPtr<ABRSafeZone> CachedZone;
};
