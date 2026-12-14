#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "BRTypes.h"
#include "BRSafeZone.generated.h"

class UStaticMeshComponent;
class UGameplayEffect;
class APawn;

// Replicated zone state. Clients compute the live radius from this,
// so the circle shrinks smoothly without sending every frame.
USTRUCT()
struct FBRZoneState
{
	GENERATED_BODY()

	UPROPERTY() FVector StartCenter = FVector::ZeroVector;
	UPROPERTY() FVector TargetCenter = FVector::ZeroVector;
	UPROPERTY() float StartRadius = 0.f;
	UPROPERTY() float TargetRadius = 0.f;
	UPROPERTY() float PhaseStartTime = 0.f;
	UPROPERTY() float PhaseDuration = 0.f;
	UPROPERTY() bool bShrinking = false;
	UPROPERTY() bool bActive = false;
	UPROPERTY() int32 StageIndex = INDEX_NONE;
};

// Shrinking safe zone. Place ONE in the map, at the map's center.
UCLASS(Blueprintable)
class BRCORE_API ABRSafeZone : public AActor
{
	GENERATED_BODY()

public:
	ABRSafeZone();

	// ---- Config ----

	// Starting radius in cm (50000 = 500 m)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Zone", meta = (ClampMin = "0"))
	float InitialRadius = 50000.f;

	// Stages in order: wait, shrink, wait, shrink...
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Zone")
	TArray<FBRZoneStage> Stages;

	// How often damage is applied outside the zone (seconds)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Zone|Damage", meta = (ClampMin = "0.1"))
	float DamageInterval = 1.f;

	// Optional GAS damage effect (Lyra: your damage GameplayEffect).
	// If empty, normal Unreal ApplyDamage is used.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Zone|Damage")
	TSubclassOf<UGameplayEffect> DamageEffect;

	// SetByCaller tag the damage effect reads (Lyra: SetByCaller.Damage)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Zone|Damage")
	FGameplayTag DamageSetByCallerTag;

	// Radius of the zone mesh at scale 1 (engine Cylinder = 50)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Zone|Visual")
	float MeshBaseRadius = 50.f;

	// Z scale of the zone mesh (makes the wall tall)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Zone|Visual")
	float MeshHeightScale = 1000.f;

	// ---- Components ----

	// Zone wall. Set a cylinder mesh + translucent material in the Blueprint.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BR|Zone")
	TObjectPtr<UStaticMeshComponent> ZoneMesh;

	// ---- Control (server only) ----

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "BR|Zone")
	void StartZone();

	// ---- Queries (work on server and clients, e.g. for HUD and minimap) ----

	UFUNCTION(BlueprintPure, Category = "BR|Zone")
	FVector GetCurrentCenter() const;

	UFUNCTION(BlueprintPure, Category = "BR|Zone")
	float GetCurrentRadius() const;

	UFUNCTION(BlueprintPure, Category = "BR|Zone")
	FVector GetNextCenter() const { return State.TargetCenter; }

	UFUNCTION(BlueprintPure, Category = "BR|Zone")
	float GetNextRadius() const { return State.TargetRadius; }

	UFUNCTION(BlueprintPure, Category = "BR|Zone")
	bool IsInsideZone(const FVector& Location) const;

	// True once the match started the zone
	UFUNCTION(BlueprintPure, Category = "BR|Zone")
	bool IsActive() const { return State.bActive; }

	UFUNCTION(BlueprintPure, Category = "BR|Zone")
	bool IsShrinking() const { return State.bShrinking; }

	UFUNCTION(BlueprintPure, Category = "BR|Zone")
	int32 GetStageIndex() const { return State.StageIndex; }

	UFUNCTION(BlueprintPure, Category = "BR|Zone")
	float GetPhaseTimeRemaining() const;

	// ---- Damage hook ----

	// Default: GAS effect if set, else ApplyDamage. Override in Blueprint if needed.
	UFUNCTION(BlueprintNativeEvent, Category = "BR|Zone")
	void ApplyZoneDamage(APawn* Pawn, float Damage);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	void BeginWait(int32 NewStage);
	void BeginShrink();
	void FinishShrink();
	void DamageTick();
	float GetServerTime() const;
	void UpdateMeshScale();

	UPROPERTY(Replicated)
	FBRZoneState State;

	FTimerHandle PhaseTimer;
	FTimerHandle DamageTimer;
};
