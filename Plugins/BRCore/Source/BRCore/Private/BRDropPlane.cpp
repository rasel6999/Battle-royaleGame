#include "BRDropPlane.h"

#include "BRAudio.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

// ============================================================
// Setup
// ============================================================

ABRDropPlane::ABRDropPlane()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);	// clients move it from Flight

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	BaseMaterial = ShapeMaterial.Object;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// Simple plane from boxes (position and size in meters), nose points +X
	auto Part = [this, &CubeMesh](const TCHAR* Name, const FVector& PosM, const FVector& SizeM)
	{
		UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Comp->SetupAttachment(RootComponent);
		Comp->SetStaticMesh(CubeMesh.Object);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetRelativeLocation(PosM * 100.f);
		Comp->SetRelativeScale3D(SizeM);	// engine cube is 1 m
		return Comp;
	};

	Body     = Part(TEXT("Body"),     FVector(0.f, 0.f, 0.f),    FVector(14.f, 2.2f, 2.2f));
	Wings    = Part(TEXT("Wings"),    FVector(1.f, 0.f, 0.f),    FVector(3.f, 20.f, 0.3f));
	TailWing = Part(TEXT("TailWing"), FVector(-6.f, 0.f, 0.5f),  FVector(1.5f, 6.f, 0.25f));
	TailFin  = Part(TEXT("TailFin"),  FVector(-6.f, 0.f, 1.8f),  FVector(1.8f, 0.25f, 2.5f));

	EngineSound = CreateDefaultSubobject<UAudioComponent>(TEXT("EngineSound"));
	EngineSound->SetupAttachment(RootComponent);
	EngineSound->bAutoActivate = false;

	// Hear it from far away, fades with distance
	EngineSound->bOverrideAttenuation = true;
	EngineSound->AttenuationOverrides.bAttenuate = true;
	EngineSound->AttenuationOverrides.bSpatialize = true;
	EngineSound->AttenuationOverrides.AttenuationShapeExtents = FVector(4000.f);
	EngineSound->AttenuationOverrides.FalloffDistance = 25000.f;
}

void ABRDropPlane::BeginPlay()
{
	Super::BeginPlay();

	// Colors
	if (BaseMaterial)
	{
		for (UStaticMeshComponent* Comp : { Body.Get(), Wings.Get(), TailWing.Get(), TailFin.Get() })
		{
			UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMaterial, Comp);
			Mat->SetVectorParameterValue(TEXT("Color"), Comp == Body ? BodyColor : WingColor);
			Comp->SetMaterial(0, Mat);
		}
	}

	// Engine hum, looped by restarting when it ends
	if (GetNetMode() != NM_DedicatedServer)
	{
		if (USoundBase* Sound = BRAudio::Get(BRAudio::PlaneLoop))
		{
			EngineSound->SetSound(Sound);
			EngineSound->OnAudioFinished.AddDynamic(this, &ABRDropPlane::RestartEngineSound);
			EngineSound->Play();
		}
	}

	SetActorHiddenInGame(Flight.Duration <= 0.f);
}

void ABRDropPlane::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABRDropPlane, Flight);
}

// ============================================================
// Flight
// ============================================================

void ABRDropPlane::StartFlight(const FVector& Center, float Radius, float Height, float Duration)
{
	if (!HasAuthority())
	{
		return;
	}

	// Random straight line through the middle, starting outside the circle
	const float Angle = FMath::FRand() * 2.f * UE_PI;
	const FVector Dir(FMath::Cos(Angle), FMath::Sin(Angle), 0.f);
	const float Reach = Radius * 1.3f;

	Flight.Start = Center - Dir * Reach + FVector(0.f, 0.f, Height);
	Flight.End = Center + Dir * Reach + FVector(0.f, 0.f, Height);
	Flight.StartTime = GetServerTime();
	Flight.Duration = FMath::Max(Duration, 1.f);

	SetActorRotation(Dir.Rotation());
	SetLifeSpan(Flight.Duration + 1.f);
	OnRep_Flight();
	ForceNetUpdate();
}

void ABRDropPlane::OnRep_Flight()
{
	SetActorRotation((Flight.End - Flight.Start).GetSafeNormal2D().Rotation());
	SetActorHiddenInGame(Flight.Duration <= 0.f);
}

void ABRDropPlane::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Flight.Duration <= 0.f)
	{
		return;
	}

	const float Alpha = FMath::Clamp((GetServerTime() - Flight.StartTime) / Flight.Duration, 0.f, 1.f);
	SetActorLocation(FMath::Lerp(Flight.Start, Flight.End, Alpha));
}

void ABRDropPlane::RestartEngineSound()
{
	if (EngineSound && !IsActorBeingDestroyed())
	{
		EngineSound->Play();
	}
}

float ABRDropPlane::GetServerTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState ? GameState->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.f);
}
