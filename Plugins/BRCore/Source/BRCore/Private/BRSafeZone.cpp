#include "BRSafeZone.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameplayEffect.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

// ============================================================
// Setup
// ============================================================

ABRSafeZone::ABRSafeZone()
{
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;
	bAlwaysRelevant = true;	// every player needs the zone, however far away
	SetReplicatingMovement(false);

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	ZoneMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ZoneMesh"));
	ZoneMesh->SetupAttachment(RootComponent);
	ZoneMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ZoneMesh->SetCastShadow(false);

	// Default stages: 4 shrinks down to a small final circle
	auto AddStage = [this](float Wait, float Shrink, float Radius, float Dps)
	{
		FBRZoneStage Stage;
		Stage.WaitTime = Wait;
		Stage.ShrinkTime = Shrink;
		Stage.TargetRadius = Radius;
		Stage.DamagePerSecond = Dps;
		Stages.Add(Stage);
	};
	AddStage(90.f, 60.f, 30000.f, 1.f);
	AddStage(60.f, 45.f, 15000.f, 2.f);
	AddStage(45.f, 30.f, 6000.f, 5.f);
	AddStage(30.f, 30.f, 1500.f, 10.f);
}

void ABRSafeZone::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		State.StartCenter = GetActorLocation();
		State.TargetCenter = State.StartCenter;
		State.StartRadius = InitialRadius;
		State.TargetRadius = InitialRadius;
	}

	UpdateMeshScale();
}

void ABRSafeZone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABRSafeZone, State);
}

void ABRSafeZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateMeshScale();
}

// ============================================================
// Stage flow (server)
// ============================================================

void ABRSafeZone::StartZone()
{
	if (!HasAuthority() || State.bActive)
	{
		return;
	}

	State.bActive = true;
	GetWorldTimerManager().SetTimer(DamageTimer, this, &ABRSafeZone::DamageTick, DamageInterval, true);
	BeginWait(0);
}

void ABRSafeZone::BeginWait(int32 NewStage)
{
	State.StageIndex = NewStage;
	State.bShrinking = false;
	State.PhaseStartTime = GetServerTime();

	// All stages done: final circle stays as it is
	if (!Stages.IsValidIndex(NewStage))
	{
		State.PhaseDuration = 0.f;
		State.TargetCenter = State.StartCenter;
		State.TargetRadius = State.StartRadius;
		ForceNetUpdate();
		return;
	}

	const FBRZoneStage& Stage = Stages[NewStage];
	State.PhaseDuration = Stage.WaitTime;

	// Pick the next circle now, fully inside the current one, so the HUD can show it
	const float NewRadius = FMath::Min(Stage.TargetRadius, State.StartRadius);
	const float MaxOffset = State.StartRadius - NewRadius;
	const float Angle = FMath::FRand() * 2.f * UE_PI;
	const float Dist = FMath::Sqrt(FMath::FRand()) * MaxOffset;

	State.TargetRadius = NewRadius;
	State.TargetCenter = State.StartCenter + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, 0.f);
	ForceNetUpdate();

	GetWorldTimerManager().SetTimer(PhaseTimer, this, &ABRSafeZone::BeginShrink, FMath::Max(Stage.WaitTime, 0.01f), false);
}

void ABRSafeZone::BeginShrink()
{
	const FBRZoneStage& Stage = Stages[State.StageIndex];

	State.bShrinking = true;
	State.PhaseStartTime = GetServerTime();
	State.PhaseDuration = Stage.ShrinkTime;
	ForceNetUpdate();

	GetWorldTimerManager().SetTimer(PhaseTimer, this, &ABRSafeZone::FinishShrink, FMath::Max(Stage.ShrinkTime, 0.01f), false);
}

void ABRSafeZone::FinishShrink()
{
	State.StartCenter = State.TargetCenter;
	State.StartRadius = State.TargetRadius;
	BeginWait(State.StageIndex + 1);
}

// ============================================================
// Damage (server)
// ============================================================

void ABRSafeZone::DamageTick()
{
	const int32 StageForDamage = FMath::Clamp(State.StageIndex, 0, Stages.Num() - 1);
	if (!Stages.IsValidIndex(StageForDamage))
	{
		return;
	}

	const float Damage = Stages[StageForDamage].DamagePerSecond * DamageInterval;

	// Players and bots: every controller that has a pawn
	for (TActorIterator<AController> It(GetWorld()); It; ++It)
	{
		APawn* Pawn = It->GetPawn();
		if (Pawn && !IsInsideZone(Pawn->GetActorLocation()))
		{
			ApplyZoneDamage(Pawn, Damage);
		}
	}
}

void ABRSafeZone::ApplyZoneDamage_Implementation(APawn* Pawn, float Damage)
{
	if (!Pawn || Damage <= 0.f)
	{
		return;
	}

	// GAS path (Lyra uses this)
	if (DamageEffect)
	{
		if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn))
		{
			FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
			Context.AddSourceObject(this);

			FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(DamageEffect, 1.f, Context);
			if (Spec.IsValid())
			{
				if (DamageSetByCallerTag.IsValid())
				{
					Spec.Data->SetSetByCallerMagnitude(DamageSetByCallerTag, Damage);
				}
				ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
				return;
			}
		}
	}

	// Fallback: plain Unreal damage
	UGameplayStatics::ApplyDamage(Pawn, Damage, nullptr, this, nullptr);
}

// ============================================================
// Queries (server + clients)
// ============================================================

float ABRSafeZone::GetServerTime() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.f;
	}

	const AGameStateBase* GameState = World->GetGameState();
	return GameState ? GameState->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
}

static float GetShrinkAlpha(const FBRZoneState& State, float Now)
{
	if (!State.bShrinking || State.PhaseDuration <= 0.f)
	{
		return 0.f;
	}
	return FMath::Clamp((Now - State.PhaseStartTime) / State.PhaseDuration, 0.f, 1.f);
}

FVector ABRSafeZone::GetCurrentCenter() const
{
	const float Alpha = GetShrinkAlpha(State, GetServerTime());
	return FMath::Lerp(State.StartCenter, State.TargetCenter, Alpha);
}

float ABRSafeZone::GetCurrentRadius() const
{
	const float Alpha = GetShrinkAlpha(State, GetServerTime());
	return FMath::Lerp(State.StartRadius, State.TargetRadius, Alpha);
}

bool ABRSafeZone::IsInsideZone(const FVector& Location) const
{
	const float Radius = GetCurrentRadius();
	return FVector::DistSquared2D(Location, GetCurrentCenter()) <= Radius * Radius;
}

float ABRSafeZone::GetPhaseTimeRemaining() const
{
	if (!State.bActive || State.PhaseDuration <= 0.f)
	{
		return 0.f;
	}
	return FMath::Max(0.f, State.PhaseStartTime + State.PhaseDuration - GetServerTime());
}

// ============================================================
// Visual
// ============================================================

void ABRSafeZone::UpdateMeshScale()
{
	if (!ZoneMesh || GetNetMode() == NM_DedicatedServer || MeshBaseRadius <= 0.f)
	{
		return;
	}

	const float Scale = GetCurrentRadius() / MeshBaseRadius;
	const FVector Center = GetCurrentCenter();

	ZoneMesh->SetWorldLocation(FVector(Center.X, Center.Y, GetActorLocation().Z));
	ZoneMesh->SetWorldScale3D(FVector(Scale, Scale, MeshHeightScale));
}
