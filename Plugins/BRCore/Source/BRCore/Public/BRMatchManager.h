#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BRTypes.h"
#include "BRMatchManager.generated.h"

class ABRDropPlane;
class ABRSafeZone;
class AController;
class APawn;
class APlayerState;

// Runs one battle royale match: lobby -> drop -> zone -> last one standing.
// Place ONE in the map and point it at the BRSafeZone.
UCLASS(Blueprintable)
class BRCORE_API ABRMatchManager : public AActor
{
	GENERATED_BODY()

public:
	ABRMatchManager();

	// ---- Config: lobby ----

	// Players (incl. bots) needed before the countdown starts
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Match", meta = (ClampMin = "1"))
	int32 MinPlayersToStart = 2;

	// Seconds of countdown once enough players are in
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Match", meta = (ClampMin = "0"))
	float StartCountdown = 10.f;

	// ---- Config: drop ----

	// Height above the zone center where players spawn (cm)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Match", meta = (ClampMin = "0"))
	float DropHeight = 30000.f;

	// Players land inside this share of the zone radius (0..1)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Match", meta = (ClampMin = "0", ClampMax = "1"))
	float DropAreaScale = 0.8f;

	// Seconds after the drop before the zone starts
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Match", meta = (ClampMin = "0"))
	float DropDuration = 30.f;

	// Plane that flies over during the drop (looks + sound). Empty = no plane.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Match")
	TSubclassOf<ABRDropPlane> DropPlaneClass;

	// ---- Config: elimination ----

	// Count a player as out when they no longer have a pawn (death destroyed it,
	// or they left). Works with no Blueprint hook if respawn is off.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Match")
	bool bEliminateWhenPawnLost = true;

	// ---- Config: loot ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Loot")
	TArray<FBRLootEntry> LootTable;

	// ---- References ----

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "BR|Match")
	TObjectPtr<ABRSafeZone> SafeZone;

	// ---- Server API ----

	// Call this when a player or bot dies (e.g. from Lyra's health component death event)
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "BR|Match")
	void ReportEliminated(AController* Victim);

	// Skip the lobby wait (for testing)
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "BR|Match")
	void ForceStartMatch();

	// ---- State (server + clients) ----

	UFUNCTION(BlueprintPure, Category = "BR|Match")
	EBRMatchPhase GetPhase() const { return Phase; }

	UFUNCTION(BlueprintPure, Category = "BR|Match")
	int32 GetAliveCount() const { return AliveCount; }

	UFUNCTION(BlueprintPure, Category = "BR|Match")
	APlayerState* GetWinner() const { return Winner; }

	// Seconds left in the lobby countdown (0 if not counting)
	UFUNCTION(BlueprintPure, Category = "BR|Match")
	float GetCountdownRemaining() const;

	// ---- Events for Blueprint / UI (fire on server and clients) ----

	UFUNCTION(BlueprintImplementableEvent, Category = "BR|Match")
	void OnPhaseChanged(EBRMatchPhase NewPhase);

	UFUNCTION(BlueprintImplementableEvent, Category = "BR|Match")
	void OnAliveCountChanged(int32 NewAliveCount);

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	// ---- Flow (server) ----
	void Heartbeat();
	void CheckStart();
	void StartMatch();
	void BeginInProgress();
	void CheckEnd();
	void EndMatch(AController* WinnerController);
	void SetPhase(EBRMatchPhase NewPhase);
	void SetAliveCount(int32 NewCount);

	// ---- Helpers (server) ----
	void SpawnLoot();
	void DropPawn(APawn* Pawn);
	int32 CountActivePawns() const;
	float GetServerTime() const;

	// ---- Rep notifies ----
	UFUNCTION() void OnRep_Phase();
	UFUNCTION() void OnRep_AliveCount();

	// ---- Replicated state ----
	UPROPERTY(ReplicatedUsing = OnRep_Phase)
	EBRMatchPhase Phase = EBRMatchPhase::WaitingForPlayers;

	UPROPERTY(ReplicatedUsing = OnRep_AliveCount)
	int32 AliveCount = 0;

	UPROPERTY(Replicated)
	TObjectPtr<APlayerState> Winner;

	UPROPERTY(Replicated)
	float CountdownEndTime = 0.f;

	// ---- Server only ----
	TArray<TWeakObjectPtr<AController>> AlivePlayers;
	FTimerHandle HeartbeatTimer;
	FTimerHandle PhaseTimer;
};
