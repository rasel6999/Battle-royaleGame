#include "BRGlideComponent.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

// ============================================================
// Setup
// ============================================================

UBRGlideComponent::UBRGlideComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UBRGlideComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->LandedDelegate.AddDynamic(this, &UBRGlideComponent::HandleLanded);
	}
}

void UBRGlideComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBRGlideComponent, bGliding);
}

// ============================================================
// Control
// ============================================================

void UBRGlideComponent::StartGlide()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	bGliding = true;
	ApplyGlide(true);	// server applies now, clients via OnRep
}

void UBRGlideComponent::StopGlide()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	bGliding = false;
	ApplyGlide(false);
}

void UBRGlideComponent::OnRep_Gliding()
{
	ApplyGlide(bGliding);
}

void UBRGlideComponent::HandleLanded(const FHitResult& Hit)
{
	// Restore locally right away, server also clears the replicated flag
	ApplyGlide(false);
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		bGliding = false;
	}
}

// ============================================================
// Movement
// ============================================================

void UBRGlideComponent::ApplyGlide(bool bEnable)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Move || bEnable == bGlideApplied)
	{
		return;
	}

	if (bEnable)
	{
		SavedGravityScale = Move->GravityScale;
		SavedAirControl = Move->AirControl;
		Move->GravityScale = GlideGravityScale;
		Move->AirControl = GlideAirControl;
	}
	else
	{
		Move->GravityScale = SavedGravityScale;
		Move->AirControl = SavedAirControl;
	}
	bGlideApplied = bEnable;
}

void UBRGlideComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bGlideApplied)
	{
		return;
	}

	// Cap the fall speed so the drop feels like a glide
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (Move && Move->IsFalling() && Move->Velocity.Z < -MaxGlideFallSpeed)
	{
		Move->Velocity.Z = -MaxGlideFallSpeed;
	}
}
