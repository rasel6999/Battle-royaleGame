#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BRTypes.h"
#include "BRHudWidget.generated.h"

class ABRMatchManager;
class ABRSafeZone;
class UTextBlock;

// Simple match HUD: phase, players left, zone timer, "outside zone" warning, winner.
// Works as-is (builds its own text layout). For your own look, make a Widget Blueprint
// with this as parent class and add Text widgets with these exact names (all optional):
// PhaseText, AliveText, ZoneTimerText, WarningText, WinnerText.
// Also plays the match sounds (zone alarm, zone damage, start, win/lose).
UCLASS()
class BRCORE_API UBRHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "BR|HUD")
	ABRMatchManager* GetMatchManager() const { return MatchManager.Get(); }

	UFUNCTION(BlueprintPure, Category = "BR|HUD")
	ABRSafeZone* GetSafeZone() const { return SafeZone.Get(); }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// ---- Optional text widgets (bound by name) ----

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PhaseText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AliveText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ZoneTimerText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WarningText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WinnerText;

private:
	void FindActors();
	void BuildDefaultLayout();
	void UpdateSounds(float DeltaTime);
	static FText FormatTime(float Seconds);

	// Last seen state, to play a sound once when it changes
	EBRMatchPhase LastPhase = EBRMatchPhase::WaitingForPlayers;
	bool bWasShrinking = false;
	float OutsideSoundTimer = 0.f;

	TWeakObjectPtr<ABRMatchManager> MatchManager;
	TWeakObjectPtr<ABRSafeZone> SafeZone;
};
