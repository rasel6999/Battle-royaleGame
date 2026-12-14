#include "BRMatchManager.h"

#include "BRDropPlane.h"
#include "BRGlideComponent.h"
#include "BRLootPoint.h"
#include "BRSafeZone.h"
#include "Components/SceneComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

// ============================================================
// Setup
// ============================================================

ABRMatchManager::ABRMatchManager()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;
	bAlwaysRelevant = true;	// every player needs match state
	SetReplicatingMovement(false);

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	DropPlaneClass = ABRDropPlane::StaticClass();
}

void ABRMatchManager::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		// One timer drives the lobby check and the "who is still in" check
		GetWorldTimerManager().SetTimer(HeartbeatTimer, this, &ABRMatchManager::Heartbeat, 1.f, true);
	}
}

void ABRMatchManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABRMatchManager, Phase);
	DOREPLIFETIME(ABRMatchManager, AliveCount);
	DOREPLIFETIME(ABRMatchManager, Winner);
	DOREPLIFETIME(ABRMatchManager, CountdownEndTime);
}

// ============================================================
// Flow (server)
// ============================================================

void ABRMatchManager::Heartbeat()
{
	if (Phase == EBRMatchPhase::WaitingForPlayers)
	{
		CheckStart();
	}
	else if (Phase == EBRMatchPhase::Dropping || Phase == EBRMatchPhase::InProgress)
	{
		CheckEnd();	// catches players who left the game
	}
}

void ABRMatchManager::CheckStart()
{
	// Countdown already running
	if (CountdownEndTime > 0.f)
	{
		return;
	}

	if (CountActivePawns() >= MinPlayersToStart)
	{
		CountdownEndTime = GetServerTime() + StartCountdown;
		GetWorldTimerManager().SetTimer(PhaseTimer, this, &ABRMatchManager::StartMatch, FMath::Max(StartCountdown, 0.01f), false);
	}
}

void ABRMatchManager::ForceStartMatch()
{
	if (HasAuthority())
	{
		StartMatch();
	}
}

void ABRMatchManager::StartMatch()
{
	if (Phase != EBRMatchPhase::WaitingForPlayers)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(PhaseTimer);
	CountdownEndTime = 0.f;

	SpawnLoot();

	// Everyone with a pawn right now is in the match (players + bots)
	AlivePlayers.Reset();
	for (TActorIterator<AController> It(GetWorld()); It; ++It)
	{
		if (APawn* Pawn = It->GetPawn())
		{
			AlivePlayers.Add(*It);
			DropPawn(Pawn);
		}
	}

	SetAliveCount(AlivePlayers.Num());
	SetPhase(EBRMatchPhase::Dropping);

	// Plane flies over while everyone glides down
	if (DropPlaneClass)
	{
		const FVector Center = SafeZone ? SafeZone->GetCurrentCenter() : GetActorLocation();
		const float Radius = SafeZone ? SafeZone->GetCurrentRadius() : 10000.f;
		if (ABRDropPlane* Plane = GetWorld()->SpawnActor<ABRDropPlane>(DropPlaneClass, FTransform(Center)))
		{
			Plane->StartFlight(Center, Radius, DropHeight + 1500.f, DropDuration);
		}
	}

	GetWorldTimerManager().SetTimer(PhaseTimer, this, &ABRMatchManager::BeginInProgress, FMath::Max(DropDuration, 0.01f), false);
}

void ABRMatchManager::BeginInProgress()
{
	SetPhase(EBRMatchPhase::InProgress);

	if (SafeZone)
	{
		SafeZone->StartZone();
	}

	CheckEnd();
}

void ABRMatchManager::ReportEliminated(AController* Victim)
{
	if (!HasAuthority() || !Victim)
	{
		return;
	}

	AlivePlayers.Remove(Victim);
	CheckEnd();
}

void ABRMatchManager::CheckEnd()
{
	if (Phase != EBRMatchPhase::Dropping && Phase != EBRMatchPhase::InProgress)
	{
		return;
	}

	// Drop anyone who left the game, or lost their pawn (died) if that option is on
	const bool bCheckPawn = bEliminateWhenPawnLost;
	AlivePlayers.RemoveAll([bCheckPawn](const TWeakObjectPtr<AController>& C)
	{
		return !C.IsValid() || (bCheckPawn && !C->GetPawn());
	});
	SetAliveCount(AlivePlayers.Num());

	if (AlivePlayers.Num() <= 1)
	{
		EndMatch(AlivePlayers.Num() == 1 ? AlivePlayers[0].Get() : nullptr);
	}
}

void ABRMatchManager::EndMatch(AController* WinnerController)
{
	GetWorldTimerManager().ClearTimer(PhaseTimer);
	Winner = WinnerController ? WinnerController->PlayerState : nullptr;
	SetPhase(EBRMatchPhase::Ended);
}

// ============================================================
// State helpers
// ============================================================

void ABRMatchManager::SetPhase(EBRMatchPhase NewPhase)
{
	if (Phase == NewPhase)
	{
		return;
	}
	Phase = NewPhase;
	ForceNetUpdate();
	OnPhaseChanged(Phase);	// server side; clients get it from OnRep
}

void ABRMatchManager::SetAliveCount(int32 NewCount)
{
	if (AliveCount == NewCount)
	{
		return;
	}
	AliveCount = NewCount;
	ForceNetUpdate();
	OnAliveCountChanged(AliveCount);
}

void ABRMatchManager::OnRep_Phase()
{
	OnPhaseChanged(Phase);
}

void ABRMatchManager::OnRep_AliveCount()
{
	OnAliveCountChanged(AliveCount);
}

float ABRMatchManager::GetCountdownRemaining() const
{
	return CountdownEndTime > 0.f ? FMath::Max(0.f, CountdownEndTime - GetServerTime()) : 0.f;
}

float ABRMatchManager::GetServerTime() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.f;
	}

	const AGameStateBase* GameState = World->GetGameState();
	return GameState ? GameState->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
}

int32 ABRMatchManager::CountActivePawns() const
{
	int32 Count = 0;
	for (TActorIterator<AController> It(GetWorld()); It; ++It)
	{
		if (It->GetPawn())
		{
			++Count;
		}
	}
	return Count;
}

// ============================================================
// Drop (server)
// ============================================================

void ABRMatchManager::DropPawn(APawn* Pawn)
{
	const FVector Center = SafeZone ? SafeZone->GetCurrentCenter() : GetActorLocation();
	const float Radius = (SafeZone ? SafeZone->GetCurrentRadius() : 10000.f) * DropAreaScale;

	// Random point inside the circle, high in the sky
	const float Angle = FMath::FRand() * 2.f * UE_PI;
	const float Dist = FMath::Sqrt(FMath::FRand()) * Radius;
	const FVector Location = Center + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, DropHeight);
	const FRotator Rotation(0.f, FMath::FRandRange(0.f, 360.f), 0.f);

	Pawn->TeleportTo(Location, Rotation);

	// Add the glide component if the character Blueprint doesn't have one
	UBRGlideComponent* Glide = Pawn->FindComponentByClass<UBRGlideComponent>();
	if (!Glide)
	{
		Glide = NewObject<UBRGlideComponent>(Pawn, TEXT("BRGlide"));
		Glide->SetIsReplicated(true);
		Glide->RegisterComponent();
	}
	Glide->StartGlide();
}

// ============================================================
// Loot (server)
// ============================================================

void ABRMatchManager::SpawnLoot()
{
	int32 TotalWeight = 0;
	for (const FBRLootEntry& Entry : LootTable)
	{
		if (Entry.ItemClass)
		{
			TotalWeight += FMath::Max(Entry.Weight, 1);
		}
	}
	if (TotalWeight <= 0)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	for (TActorIterator<ABRLootPoint> It(GetWorld()); It; ++It)
	{
		if (FMath::FRand() > It->SpawnChance)
		{
			continue;
		}

		// Weighted random pick
		int32 Roll = FMath::RandRange(1, TotalWeight);
		for (const FBRLootEntry& Entry : LootTable)
		{
			if (!Entry.ItemClass)
			{
				continue;
			}
			Roll -= FMath::Max(Entry.Weight, 1);
			if (Roll <= 0)
			{
				GetWorld()->SpawnActor<AActor>(Entry.ItemClass, It->GetActorTransform(), Params);
				break;
			}
		}
	}
}
