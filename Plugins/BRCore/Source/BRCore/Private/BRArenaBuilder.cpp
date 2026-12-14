#include "BRArenaBuilder.h"

#include "BRHudWidget.h"
#include "BRLootPoint.h"
#include "BRMatchManager.h"
#include "BRSafeZone.h"
#include "Blueprint/UserWidget.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameplayEffect.h"
#include "GameplayTagContainer.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

// ============================================================
// Setup
// ============================================================

ABRArenaBuilder::ABRArenaBuilder()
{
	PrimaryActorTick.bCanEverTick = false;

	// Engine shapes: always there, no import needed
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	BaseMaterial = ShapeMaterial.Object;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Ground = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ground"));
	Ground->SetupAttachment(RootComponent);
	Ground->SetStaticMesh(CubeMesh.Object);
	Ground->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	auto MakeSet = [this](const TCHAR* Name, UStaticMesh* Mesh, bool bCollide)
	{
		UInstancedStaticMeshComponent* Comp = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Comp->SetupAttachment(RootComponent);
		Comp->SetStaticMesh(Mesh);
		Comp->SetCollisionProfileName(bCollide ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		return Comp;
	};

	Walls   = MakeSet(TEXT("Walls"),   CubeMesh.Object,     true);
	Roofs   = MakeSet(TEXT("Roofs"),   CubeMesh.Object,     true);
	Crates  = MakeSet(TEXT("Crates"),  CubeMesh.Object,     true);
	Barrels = MakeSet(TEXT("Barrels"), CylinderMesh.Object, true);
	Trunks  = MakeSet(TEXT("Trunks"),  CylinderMesh.Object, true);
	Leaves  = MakeSet(TEXT("Leaves"),  ConeMesh.Object,     false);	// don't snag gliding players
	Rocks   = MakeSet(TEXT("Rocks"),   SphereMesh.Object,   true);
}

void ABRArenaBuilder::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Build();	// runs in the editor too, so you see the map and NavMesh can be built
}

void ABRArenaBuilder::BeginPlay()
{
	Super::BeginPlay();

	ApplyColors();

	if (HasAuthority())
	{
		SetupMatch();
	}

	// Local player may not exist yet, so keep trying until it does
	if (bAutoCreateHud && GetNetMode() != NM_DedicatedServer)
	{
		GetWorldTimerManager().SetTimer(HudTimer, this, &ABRArenaBuilder::TryCreateHud, 0.5f, true);
	}
}

void ABRArenaBuilder::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Hud)
	{
		Hud->RemoveFromParent();
		Hud = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

// ============================================================
// Build
// ============================================================

void ABRArenaBuilder::Build()
{
	LootSpots.Reset();
	for (UInstancedStaticMeshComponent* Comp : { Walls.Get(), Roofs.Get(), Crates.Get(), Barrels.Get(), Trunks.Get(), Leaves.Get(), Rocks.Get() })
	{
		Comp->ClearInstances();
	}

	// Flat ground, top surface at Z = 0 (engine cube is 100 cm)
	Ground->SetRelativeScale3D(FVector(ArenaSize / 100.f, ArenaSize / 100.f, 1.f));
	Ground->SetRelativeLocation(FVector(0.f, 0.f, -50.f));

	FRandomStream Rand(Seed);
	const int32 Cells = FMath::Max(1, FMath::FloorToInt(ArenaSize / CellSize));
	const float Start = -0.5f * Cells * CellSize + 0.5f * CellSize;

	for (int32 X = 0; X < Cells; ++X)
	{
		for (int32 Y = 0; Y < Cells; ++Y)
		{
			const FVector Center(Start + X * CellSize, Start + Y * CellSize, 0.f);

			// Keep the middle open
			if (Center.Size2D() < CellSize * 0.75f)
			{
				continue;
			}

			const float Roll = Rand.FRand();
			if (Roll < HouseChance)
			{
				AddHouse(Rand, Center);
			}
			else if (Roll < HouseChance + CoverChance)
			{
				AddCover(Rand, Center);
			}
			else if (Roll < HouseChance + CoverChance + TreeChance)
			{
				AddTrees(Rand, Center);
			}
			else if (Rand.FRand() < 0.4f)
			{
				AddRocks(Rand, Center);
			}
		}
	}

	ApplyColors();
}

void ABRArenaBuilder::AddBox(UInstancedStaticMeshComponent* Comp, const FTransform& Parent, const FVector& LocalCenter, const FVector& SizeCm)
{
	const FTransform Local(FRotator::ZeroRotator, LocalCenter, SizeCm / 100.f);
	Comp->AddInstance(Local * Parent);
}

void ABRArenaBuilder::AddHouse(FRandomStream& Rand, const FVector& Center)
{
	const float W = Rand.FRandRange(700.f, 1100.f);
	const float D = Rand.FRandRange(700.f, 1100.f);
	const float H = 380.f;		// wall height
	const float T = 25.f;		// wall thickness
	const float Door = 220.f;
	const float DoorHeight = 290.f;

	// Random spot inside the cell, door facing one of 4 directions
	const float Room = FMath::Max(0.f, CellSize * 0.5f - FMath::Max(W, D) * 0.5f - 150.f);
	const FVector Offset(Rand.FRandRange(-Room, Room), Rand.FRandRange(-Room, Room), 0.f);
	const FTransform House(FRotator(0.f, Rand.RandRange(0, 3) * 90.f, 0.f), Center + Offset);

	// Back + sides
	AddBox(Walls, House, FVector(0.f, D * 0.5f - T * 0.5f, H * 0.5f), FVector(W, T, H));
	AddBox(Walls, House, FVector(-W * 0.5f + T * 0.5f, 0.f, H * 0.5f), FVector(T, D, H));
	AddBox(Walls, House, FVector(W * 0.5f - T * 0.5f, 0.f, H * 0.5f), FVector(T, D, H));

	// Front with a door in the middle
	const float Side = (W - Door) * 0.5f;
	const float FrontY = -D * 0.5f + T * 0.5f;
	AddBox(Walls, House, FVector(-W * 0.5f + Side * 0.5f, FrontY, H * 0.5f), FVector(Side, T, H));
	AddBox(Walls, House, FVector(W * 0.5f - Side * 0.5f, FrontY, H * 0.5f), FVector(Side, T, H));
	AddBox(Walls, House, FVector(0.f, FrontY, (DoorHeight + H) * 0.5f), FVector(Door, T, H - DoorHeight));

	// Flat roof
	AddBox(Roofs, House, FVector(0.f, 0.f, H + T * 0.5f), FVector(W + 60.f, D + 60.f, T));

	// One crate inside for cover, two loot spots
	AddBox(Crates, House, FVector(W * 0.25f, D * 0.2f, 50.f), FVector(100.f, 100.f, 100.f));
	LootSpots.Add(House.TransformPosition(FVector(-W * 0.25f, D * 0.2f, 40.f)));
	LootSpots.Add(House.TransformPosition(FVector(-W * 0.2f, -D * 0.15f, 40.f)));
}

void ABRArenaBuilder::AddCover(FRandomStream& Rand, const FVector& Center)
{
	const int32 Count = Rand.RandRange(3, 6);
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector Pos = Center + FVector(Rand.FRandRange(-800.f, 800.f), Rand.FRandRange(-800.f, 800.f), 0.f);
		const FTransform Spot(FRotator(0.f, Rand.FRandRange(0.f, 360.f), 0.f), Pos);

		switch (Rand.RandRange(0, 2))
		{
		case 0:	// crate, sometimes stacked
			AddBox(Crates, Spot, FVector(0.f, 0.f, 60.f), FVector(120.f, 120.f, 120.f));
			if (Rand.FRand() < 0.4f)
			{
				AddBox(Crates, Spot, FVector(10.f, 5.f, 170.f), FVector(100.f, 100.f, 100.f));
			}
			break;
		case 1:	// low wall to crouch behind
			AddBox(Walls, Spot, FVector(0.f, 0.f, 65.f), FVector(320.f, 40.f, 130.f));
			break;
		default:	// barrel (engine cylinder: 100 wide, 100 tall)
			Barrels->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.f, 0.f, 60.f), FVector(0.8f, 0.8f, 1.2f)));
			break;
		}
	}

	LootSpots.Add(Center + FVector(0.f, 0.f, 40.f));
}

void ABRArenaBuilder::AddTrees(FRandomStream& Rand, const FVector& Center)
{
	const int32 Count = Rand.RandRange(2, 4);
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector Pos = Center + FVector(Rand.FRandRange(-900.f, 900.f), Rand.FRandRange(-900.f, 900.f), 0.f);
		const float TrunkH = Rand.FRandRange(300.f, 500.f);
		const float Crown = Rand.FRandRange(350.f, 550.f);

		Trunks->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.f, 0.f, TrunkH * 0.5f), FVector(0.45f, 0.45f, TrunkH / 100.f)));
		// Engine cone: 100 wide, 100 tall, pivot in the middle
		Leaves->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.f, 0.f, TrunkH + Crown * 0.4f), FVector(Crown / 100.f, Crown / 100.f, Crown * 1.4f / 100.f)));
	}
}

void ABRArenaBuilder::AddRocks(FRandomStream& Rand, const FVector& Center)
{
	const int32 Count = Rand.RandRange(1, 3);
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector Pos = Center + FVector(Rand.FRandRange(-900.f, 900.f), Rand.FRandRange(-900.f, 900.f), 0.f);
		const FVector Scale(Rand.FRandRange(2.f, 4.5f), Rand.FRandRange(2.f, 4.5f), Rand.FRandRange(1.f, 2.2f));
		// Half buried so it looks like a rock, not a ball
		Rocks->AddInstance(FTransform(FRotator(0.f, Rand.FRandRange(0.f, 360.f), 0.f), Pos + FVector(0.f, 0.f, Scale.Z * 15.f), Scale));
	}
}

void ABRArenaBuilder::ApplyColors()
{
	if (!BaseMaterial)
	{
		return;
	}

	auto Paint = [this](UPrimitiveComponent* Comp, const FLinearColor& Color)
	{
		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMaterial, Comp);
		Mat->SetVectorParameterValue(TEXT("Color"), Color);
		Comp->SetMaterial(0, Mat);
	};

	Paint(Ground, GroundColor);
	Paint(Walls, WallColor);
	Paint(Roofs, RoofColor);
	Paint(Crates, CrateColor);
	Paint(Barrels, BarrelColor);
	Paint(Trunks, TrunkColor);
	Paint(Leaves, LeafColor);
	Paint(Rocks, RockColor);
}

// ============================================================
// Match setup (server)
// ============================================================

void ABRArenaBuilder::SetupMatch()
{
	UWorld* World = GetWorld();

	// Loot points where the builder marked them
	for (const FVector& Spot : LootSpots)
	{
		World->SpawnActor<ABRLootPoint>(ABRLootPoint::StaticClass(), FTransform(GetActorTransform().TransformPosition(Spot)));
	}

	if (!bAutoSetupMatch)
	{
		return;
	}

	// ---- Safe zone: use the level's, or make one sized to this arena ----
	ABRSafeZone* Zone = nullptr;
	for (TActorIterator<ABRSafeZone> It(World); It; ++It)
	{
		Zone = *It;
		break;
	}

	if (!Zone)
	{
		Zone = World->SpawnActorDeferred<ABRSafeZone>(ABRSafeZone::StaticClass(), FTransform(GetActorLocation()));
		const float Half = ArenaSize * 0.5f;
		Zone->InitialRadius = Half * 1.45f;	// covers the corners

		auto Stage = [](float Wait, float Shrink, float Radius, float Dps)
		{
			FBRZoneStage S;
			S.WaitTime = Wait;
			S.ShrinkTime = Shrink;
			S.TargetRadius = Radius;
			S.DamagePerSecond = Dps;
			return S;
		};
		Zone->Stages = {
			Stage(60.f, 40.f, Half * 0.6f, 1.f),
			Stage(45.f, 35.f, Half * 0.35f, 2.f),
			Stage(30.f, 30.f, Half * 0.18f, 5.f),
			Stage(20.f, 25.f, Half * 0.06f, 10.f)
		};
		Zone->DamageEffect = ZoneDamageEffect;
		Zone->DamageSetByCallerTag = FGameplayTag::RequestGameplayTag(TEXT("SetByCaller.Damage"), false);
		Zone->FinishSpawning(FTransform(GetActorLocation()));
	}

	// ---- Match manager: use the level's, or make one ----
	ABRMatchManager* Match = nullptr;
	for (TActorIterator<ABRMatchManager> It(World); It; ++It)
	{
		Match = *It;
		break;
	}

	if (!Match)
	{
		Match = World->SpawnActorDeferred<ABRMatchManager>(ABRMatchManager::StaticClass(), FTransform(GetActorLocation()));
		Match->DropHeight = 15000.f;	// 150 m is plenty for a small arena
		Match->DropDuration = 20.f;
		Match->SafeZone = Zone;
		Match->LootTable = LootTable;
		Match->FinishSpawning(FTransform(GetActorLocation()));
	}
	else
	{
		if (!Match->SafeZone)
		{
			Match->SafeZone = Zone;
		}
		if (Match->LootTable.IsEmpty())
		{
			Match->LootTable = LootTable;
		}
	}
}

// ============================================================
// HUD (each player's machine)
// ============================================================

void ABRArenaBuilder::TryCreateHud()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(HudTimer);

	const TSubclassOf<UUserWidget> Class = HudClass ? HudClass : TSubclassOf<UUserWidget>(UBRHudWidget::StaticClass());
	Hud = CreateWidget<UUserWidget>(PC, Class);
	if (Hud)
	{
		Hud->AddToViewport(5);
	}
}
