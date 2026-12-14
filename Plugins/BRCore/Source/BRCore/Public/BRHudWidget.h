#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BRHudWidget.generated.h"

class ABRMatchManager;
class ABRSafeZone;
class UTextBlock;

// Simple match HUD: phase, players left, zone timer, "outside zone" warning, winner.
// Make a Widget Blueprint with this as parent class. Add Text widgets with these
// exact names (all optional): PhaseText, AliveText, ZoneTimerText, WarningText, WinnerText.
UCLASS(Abstract)
class BRCORE_API UBRHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "BR|HUD")
	ABRMatchManager* GetMatchManager() const { return MatchManager.Get(); }

	UFUNCTION(BlueprintPure, Category = "BR|HUD")
	ABRSafeZone* GetSafeZone() const { return SafeZone.Get(); }

protected:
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
	static FText FormatTime(float Seconds);

	TWeakObjectPtr<ABRMatchManager> MatchManager;
	TWeakObjectPtr<ABRSafeZone> SafeZone;
};
