#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BRDropPlane.generated.h"

class UAudioComponent;
class UMaterialInterface;
class UStaticMeshComponent;

// Flight path, sent once to clients. Each machine moves the plane itself.
USTRUCT()
struct FBRFlight
{
	GENERATED_BODY()

	UPROPERTY() FVector Start = FVector::ZeroVector;
	UPROPERTY() FVector End = FVector::ZeroVector;
	UPROPERTY() float StartTime = 0.f;
	UPROPERTY() float Duration = 0.f;
};

// Plane that flies across the map during the drop. Looks only (built from engine shapes).
// The match manager spawns it; you don't need to place it.
UCLASS(Blueprintable)
class BRCORE_API ABRDropPlane : public AActor
{
	GENERATED_BODY()

public:
	ABRDropPlane();

	// Server: fly over Center from one side to the other
	void StartFlight(const FVector& Center, float Radius, float Height, float Duration);

	UPROPERTY(EditAnywhere, Category = "BR|Plane") FLinearColor BodyColor = FLinearColor(0.85f, 0.85f, 0.8f);
	UPROPERTY(EditAnywhere, Category = "BR|Plane") FLinearColor WingColor = FLinearColor(0.9f, 0.45f, 0.1f);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION() void OnRep_Flight();
	UFUNCTION() void RestartEngineSound();

	float GetServerTime() const;

	UPROPERTY(ReplicatedUsing = OnRep_Flight)
	FBRFlight Flight;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Wings;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> TailWing;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> TailFin;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UAudioComponent> EngineSound;
	UPROPERTY() TObjectPtr<UMaterialInterface> BaseMaterial;
};
