#include "BRPickup.h"

#include "BRItemData.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"

// ============================================================
// Setup
// ============================================================

ABRPickup::ABRPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	// Overlap only with pawns
	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->InitSphereRadius(80.f);
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	RootComponent = Trigger;

	// Just for looks
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Trigger);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABRPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Show the item's mesh if the Blueprint didn't set one
	if (ItemData && ItemData->WorldMesh && !Mesh->GetStaticMesh())
	{
		Mesh->SetStaticMesh(ItemData->WorldMesh);
	}
}

void ABRPickup::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		Trigger->OnComponentBeginOverlap.AddDynamic(this, &ABRPickup::HandleOverlap);
	}
}

// ============================================================
// Pickup (server)
// ============================================================

void ABRPickup::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bAutoPickup)
	{
		TryPickup(Cast<APawn>(OtherActor));
	}
}

bool ABRPickup::TryPickup(APawn* Pawn)
{
	if (!HasAuthority() || bTaken || !Pawn)
	{
		return false;
	}

	if (!GiveToPawn(Pawn))
	{
		return false;
	}

	bTaken = true;
	Destroy();
	return true;
}

bool ABRPickup::GiveToPawn_Implementation(APawn* Pawn)
{
	// No inventory hooked up yet: do nothing so the item stays on the ground
	UE_LOG(LogTemp, Warning, TEXT("%s: override GiveToPawn in Blueprint to add the item to the inventory."), *GetName());
	return false;
}

int32 ABRPickup::GetAmount() const
{
	if (Amount > 0)
	{
		return Amount;
	}
	return ItemData ? ItemData->DefaultAmount : 1;
}
