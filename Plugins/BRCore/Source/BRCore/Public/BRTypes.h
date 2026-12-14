#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "BRTypes.generated.h"

class AActor;

// ============================================================
// Match phases
// ============================================================
// What kind of item a pickup holds
UENUM(BlueprintType)
enum class EBRItemType : uint8
{
	Weapon,
	Ammo,
	Heal,
	Armor,
	Other
};

UENUM(BlueprintType)
enum class EBRMatchPhase : uint8
{
	WaitingForPlayers,	// Lobby: waiting for enough players
	Dropping,			// Players dropped from the sky, gliding down
	InProgress,			// Zone is running, fight until one is left
	Ended				// Winner decided
};

// ============================================================
// One row of the loot table
// ============================================================
USTRUCT(BlueprintType)
struct FBRLootEntry
{
	GENERATED_BODY()

	// Pickup actor to spawn (must be a replicated actor, e.g. a weapon pickup BP)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BR|Loot")
	TSubclassOf<AActor> ItemClass;

	// Higher weight = spawns more often
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BR|Loot", meta = (ClampMin = "1"))
	int32 Weight = 1;
};

// ============================================================
// One stage of the safe zone
// ============================================================
USTRUCT(BlueprintType)
struct FBRZoneStage
{
	GENERATED_BODY()

	// Seconds the circle waits before it starts shrinking
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BR|Zone", meta = (ClampMin = "0"))
	float WaitTime = 60.f;

	// Seconds the shrink takes
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BR|Zone", meta = (ClampMin = "0"))
	float ShrinkTime = 45.f;

	// Radius after this stage (cm, 100 cm = 1 m)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BR|Zone", meta = (ClampMin = "0"))
	float TargetRadius = 20000.f;

	// Damage per second to anyone outside the circle during this stage
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BR|Zone", meta = (ClampMin = "0"))
	float DamagePerSecond = 2.f;
};
