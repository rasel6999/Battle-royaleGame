#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/HitResult.h"
#include "BRGlideComponent.generated.h"

class UAudioComponent;

// Slow, steerable fall for the drop at match start.
// Add this to your player character Blueprint. Turns itself off on landing.
UCLASS(ClassGroup = (BR), meta = (BlueprintSpawnableComponent))
class BRCORE_API UBRGlideComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBRGlideComponent();

	// ---- Config ----

	// Gravity while gliding (1 = normal)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Glide", meta = (ClampMin = "0"))
	float GlideGravityScale = 0.2f;

	// Max fall speed while gliding (cm/s)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Glide", meta = (ClampMin = "0"))
	float MaxGlideFallSpeed = 1500.f;

	// Steering in the air (0..1)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BR|Glide", meta = (ClampMin = "0", ClampMax = "1"))
	float GlideAirControl = 0.9f;

	// ---- Control (server) ----

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "BR|Glide")
	void StartGlide();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "BR|Glide")
	void StopGlide();

	UFUNCTION(BlueprintPure, Category = "BR|Glide")
	bool IsGliding() const { return bGliding; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Gliding();

	UFUNCTION()
	void HandleLanded(const FHitResult& Hit);

	void ApplyGlide(bool bEnable);
	void UpdateWindSound(bool bEnable);

	UFUNCTION()
	void RestartWindSound();

	// Wind while falling, only on the gliding player's own machine
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> WindSound;

	UPROPERTY(ReplicatedUsing = OnRep_Gliding)
	bool bGliding = false;

	// Movement values before the glide, restored on landing
	float SavedGravityScale = 1.f;
	float SavedAirControl = 0.05f;
	bool bGlideApplied = false;
};
