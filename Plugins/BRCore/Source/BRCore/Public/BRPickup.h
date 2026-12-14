#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "BRPickup.generated.h"

class APawn;
class UBRItemData;
class USphereComponent;
class UStaticMeshComponent;

// An item lying on the ground. Walk over it to pick it up (server decides).
// Make a Blueprint child per item, set ItemData, and override GiveToPawn
// to add the item to Lyra's inventory. Put these children in the LootTable.
UCLASS(Blueprintable)
class BRCORE_API ABRPickup : public AActor
{
	GENERATED_BODY()

public:
	ABRPickup();

	// ---- Config ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Pickup")
	TObjectPtr<UBRItemData> ItemData;

	// 0 = use ItemData's DefaultAmount
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Pickup", meta = (ClampMin = "0"))
	int32 Amount = 0;

	// Pick up on touch. Turn off if you want a "Pick up" button instead.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Pickup")
	bool bAutoPickup = true;

	// ---- Components ----

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BR|Pickup")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BR|Pickup")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// ---- API ----

	// Try to give this item to a pawn. Server only. Destroys the pickup on success.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "BR|Pickup")
	bool TryPickup(APawn* Pawn);

	UFUNCTION(BlueprintPure, Category = "BR|Pickup")
	int32 GetAmount() const;

protected:
	// Default: applies ItemData's PickupEffect (heals, armor...).
	// Override in Blueprint for weapons/ammo: add the item to Lyra's inventory.
	// Return true if it was taken, false if the pawn can't take it (full etc.).
	UFUNCTION(BlueprintNativeEvent, Category = "BR|Pickup")
	bool GiveToPawn(APawn* Pawn);

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	// Pickup sound for everyone nearby
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayPickupSound();

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool bTaken = false;
};
