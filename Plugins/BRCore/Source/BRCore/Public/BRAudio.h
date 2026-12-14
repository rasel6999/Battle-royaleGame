#pragma once

#include "CoreMinimal.h"

class USoundBase;
class UObject;

// Game sounds live in /BRCore/Audio/ (import SourceAssets/Audio/*.wav there, see README).
// If a sound is not imported yet, these just do nothing.
namespace BRAudio
{
	// Names match the WAV file names
	inline const TCHAR* Pickup      = TEXT("SFX_Pickup");
	inline const TCHAR* ZoneWarning = TEXT("SFX_ZoneWarning");
	inline const TCHAR* ZoneDamage  = TEXT("SFX_ZoneDamage");
	inline const TCHAR* MatchStart  = TEXT("SFX_MatchStart");
	inline const TCHAR* Victory     = TEXT("SFX_Victory");
	inline const TCHAR* Defeat      = TEXT("SFX_Defeat");
	inline const TCHAR* PlaneLoop   = TEXT("SFX_PlaneLoop");
	inline const TCHAR* WindLoop    = TEXT("SFX_WindLoop");

	// Load /BRCore/Audio/<Name> (cached by the engine after the first load)
	BRCORE_API USoundBase* Get(const TCHAR* Name);

	// Fire-and-forget helpers. Skip on a dedicated server (no one hears it).
	BRCORE_API void Play2D(const UObject* WorldContext, const TCHAR* Name, float Volume = 1.f);
	BRCORE_API void PlayAt(const UObject* WorldContext, const TCHAR* Name, const FVector& Location, float Volume = 1.f);
}
