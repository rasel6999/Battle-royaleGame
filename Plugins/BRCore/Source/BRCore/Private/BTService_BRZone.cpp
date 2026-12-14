#include "BTService_BRZone.h"

#include "AIController.h"
#include "BRSafeZone.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

UBTService_BRZone::UBTService_BRZone()
{
	NodeName = TEXT("BR Zone Check");
	Interval = 1.f;
	RandomDeviation = 0.2f;

	// Only allow the right key types in the editor dropdown
	OutsideZoneKey.AddBoolFilter(this, GET_MEMBER_NAME_CHECKED(UBTService_BRZone, OutsideZoneKey));
	ZoneTargetKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTService_BRZone, ZoneTargetKey));
}

void UBTService_BRZone::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);

	if (UBlackboardData* BB = GetBlackboardAsset())
	{
		OutsideZoneKey.ResolveSelectedKey(*BB);
		ZoneTargetKey.ResolveSelectedKey(*BB);
	}
}

void UBTService_BRZone::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	const AAIController* AI = OwnerComp.GetAIOwner();
	const APawn* Pawn = AI ? AI->GetPawn() : nullptr;
	ABRSafeZone* Zone = FindZone(OwnerComp.GetWorld());
	if (!BB || !Pawn)
	{
		return;
	}

	// No zone yet (lobby / drop): nothing to run from
	if (!Zone || !Zone->IsActive())
	{
		BB->SetValueAsBool(OutsideZoneKey.SelectedKeyName, false);
		return;
	}

	const FVector PawnLoc = Pawn->GetActorLocation();

	// Use the NEXT circle so bots move early, not only when taking damage
	const FVector NextCenter = Zone->GetNextCenter();
	const float NextRadius = Zone->GetNextRadius();
	const float Dist2D = FVector::Dist2D(PawnLoc, NextCenter);

	const bool bOutside = !Zone->IsInsideZone(PawnLoc) || Dist2D > NextRadius - EdgeMargin;
	BB->SetValueAsBool(OutsideZoneKey.SelectedKeyName, bOutside);

	if (bOutside)
	{
		// Point inside the next circle, on the bot's side (shortest run)
		FVector Dir = PawnLoc - NextCenter;
		Dir.Z = 0.f;
		Dir = Dir.GetSafeNormal();
		FVector Target = NextCenter + Dir * NextRadius * TargetDepth;
		Target.Z = PawnLoc.Z;	// MoveTo projects this onto the NavMesh
		BB->SetValueAsVector(ZoneTargetKey.SelectedKeyName, Target);
	}
}

ABRSafeZone* UBTService_BRZone::FindZone(UWorld* World)
{
	if (!CachedZone.IsValid() && World)
	{
		for (TActorIterator<ABRSafeZone> It(World); It; ++It)
		{
			CachedZone = *It;
			break;
		}
	}
	return CachedZone.Get();
}
