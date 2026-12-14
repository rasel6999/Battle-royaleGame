#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BRTypes.h"
#include "BRArenaBuilder.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;
class UUserWidget;
class UGameplayEffect;

// Drop ONE of these in a level and you get a playable test arena:
// ground, houses, cover, trees, rocks, loot spots, safe zone, match manager and HUD.
// Everything is built from engine shapes in code, so no art is needed.
// Change Seed to get a different layout.
UCLASS()
class BRCORE_API ABRArenaBuilder : public AActor
{
	GENERATED_BODY()

public:
	ABRArenaBuilder();

	// ---- Layout ----

	// Same seed = same map on every machine
	UPROPERTY(EditAnywhere, Category = "BR|Arena")
	int32 Seed = 1234;

	// Width of the square arena (cm). 30000 = 300 m.
	UPROPERTY(EditAnywhere, Category = "BR|Arena", meta = (ClampMin = "5000"))
	float ArenaSize = 30000.f;

	// One cell = one house, cover group, trees or empty
	UPROPERTY(EditAnywhere, Category = "BR|Arena", meta = (ClampMin = "1500"))
	float CellSize = 2500.f;

	// Chance of each cell type (rest is empty)
	UPROPERTY(EditAnywhere, Category = "BR|Arena", meta = (ClampMin = "0", ClampMax = "1"))
	float HouseChance = 0.22f;

	UPROPERTY(EditAnywhere, Category = "BR|Arena", meta = (ClampMin = "0", ClampMax = "1"))
	float CoverChance = 0.25f;

	UPROPERTY(EditAnywhere, Category = "BR|Arena", meta = (ClampMin = "0", ClampMax = "1"))
	float TreeChance = 0.3f;

	// ---- Match setup ----

	// Spawn a safe zone + match manager sized to this arena if the level has none
	UPROPERTY(EditAnywhere, Category = "BR|Arena")
	bool bAutoSetupMatch = true;

	// Damage effect for the auto-spawned zone. In Lyra pick its damage GameplayEffect
	// (search "GE_Damage"); without it Lyra players take no zone damage.
	UPROPERTY(EditAnywhere, Category = "BR|Arena")
	TSubclassOf<UGameplayEffect> ZoneDamageEffect;

	// Loot for the match manager (pickup Blueprints or Lyra weapon spawners)
	UPROPERTY(EditAnywhere, Category = "BR|Arena")
	TArray<FBRLootEntry> LootTable;

	// Show the match HUD on each player's screen. Leave empty for the built-in one.
	UPROPERTY(EditAnywhere, Category = "BR|Arena")
	bool bAutoCreateHud = true;

	UPROPERTY(EditAnywhere, Category = "BR|Arena")
	TSubclassOf<UUserWidget> HudClass;

	// ---- Colors (BasicShapeMaterial "Color") ----

	UPROPERTY(EditAnywhere, Category = "BR|Arena|Colors") FLinearColor GroundColor = FLinearColor(0.32f, 0.38f, 0.2f);
	UPROPERTY(EditAnywhere, Category = "BR|Arena|Colors") FLinearColor WallColor   = FLinearColor(0.72f, 0.5f, 0.36f);
	UPROPERTY(EditAnywhere, Category = "BR|Arena|Colors") FLinearColor RoofColor   = FLinearColor(0.12f, 0.4f, 0.45f);
	UPROPERTY(EditAnywhere, Category = "BR|Arena|Colors") FLinearColor CrateColor  = FLinearColor(0.8f, 0.42f, 0.12f);
	UPROPERTY(EditAnywhere, Category = "BR|Arena|Colors") FLinearColor BarrelColor = FLinearColor(0.65f, 0.12f, 0.1f);
	UPROPERTY(EditAnywhere, Category = "BR|Arena|Colors") FLinearColor TrunkColor  = FLinearColor(0.3f, 0.18f, 0.1f);
	UPROPERTY(EditAnywhere, Category = "BR|Arena|Colors") FLinearColor LeafColor   = FLinearColor(0.15f, 0.45f, 0.18f);
	UPROPERTY(EditAnywhere, Category = "BR|Arena|Colors") FLinearColor RockColor   = FLinearColor(0.35f, 0.35f, 0.38f);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// ---- Build (runs in editor and game, same seed = same result) ----
	void Build();
	void AddHouse(FRandomStream& Rand, const FVector& Center);
	void AddCover(FRandomStream& Rand, const FVector& Center);
	void AddTrees(FRandomStream& Rand, const FVector& Center);
	void AddRocks(FRandomStream& Rand, const FVector& Center);
	void AddBox(UInstancedStaticMeshComponent* Comp, const FTransform& Parent, const FVector& LocalCenter, const FVector& SizeCm);
	void ApplyColors();

	// ---- Game start ----
	void SetupMatch();
	void TryCreateHud();

	// ---- Components ----
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Ground;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Walls;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Roofs;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Crates;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Barrels;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Trunks;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Leaves;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Rocks;

	UPROPERTY() TObjectPtr<UMaterialInterface> BaseMaterial;

	// Loot spots found while building (relative to the actor)
	UPROPERTY() TArray<FVector> LootSpots;

	UPROPERTY(Transient) TObjectPtr<UUserWidget> Hud;
	FTimerHandle HudTimer;
};
