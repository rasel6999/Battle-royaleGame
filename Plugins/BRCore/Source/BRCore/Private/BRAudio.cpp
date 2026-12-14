#include "BRAudio.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

USoundBase* BRAudio::Get(const TCHAR* Name)
{
	// Remember sounds that are not imported, so we don't try (and log) every time
	static TSet<FName> Missing;
	const FName Key(Name);
	if (Missing.Contains(Key))
	{
		return nullptr;
	}

	const FString Path = FString::Printf(TEXT("/BRCore/Audio/%s.%s"), Name, Name);
	USoundBase* Sound = Cast<USoundBase>(FSoftObjectPath(Path).TryLoad());
	if (!Sound)
	{
		Missing.Add(Key);
	}
	return Sound;
}

static bool CanHear(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World && World->GetNetMode() != NM_DedicatedServer;
}

void BRAudio::Play2D(const UObject* WorldContext, const TCHAR* Name, float Volume)
{
	if (!CanHear(WorldContext))
	{
		return;
	}
	if (USoundBase* Sound = Get(Name))
	{
		UGameplayStatics::PlaySound2D(WorldContext, Sound, Volume);
	}
}

void BRAudio::PlayAt(const UObject* WorldContext, const TCHAR* Name, const FVector& Location, float Volume)
{
	if (!CanHear(WorldContext))
	{
		return;
	}
	if (USoundBase* Sound = Get(Name))
	{
		UGameplayStatics::PlaySoundAtLocation(WorldContext, Sound, Location, Volume);
	}
}
