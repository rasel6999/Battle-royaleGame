#include "BRHudWidget.h"

#include "BRAudio.h"
#include "BRMatchManager.h"
#include "BRSafeZone.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"

// ============================================================
// Layout
// ============================================================

void UBRHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// No Widget Blueprint layout? Build a simple one in code.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
}

void UBRHudWidget::BuildDefaultLayout()
{
	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Canvas;

	// Anchor = point on screen (0..1), Y = pixels down from it
	auto AddText = [this, Canvas](const TCHAR* Name, FVector2D Anchor, float Y, int32 Size, FLinearColor Color)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = Size;
		Text->SetFont(Font);
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetShadowOffset(FVector2D(2.f, 2.f));
		Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
		Text->SetJustification(ETextJustify::Center);

		UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Text);
		CanvasSlot->SetAnchors(FAnchors(Anchor.X, Anchor.Y));
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.f));
		CanvasSlot->SetPosition(FVector2D(0.f, Y));
		CanvasSlot->SetAutoSize(true);
		return Text;
	};

	PhaseText     = AddText(TEXT("PhaseText"),     FVector2D(0.5f, 0.f),  40.f, 28, FLinearColor::White);
	ZoneTimerText = AddText(TEXT("ZoneTimerText"), FVector2D(0.5f, 0.f),  80.f, 20, FLinearColor(0.6f, 0.85f, 1.f));
	AliveText     = AddText(TEXT("AliveText"),     FVector2D(0.88f, 0.f), 40.f, 24, FLinearColor::White);
	WarningText   = AddText(TEXT("WarningText"),   FVector2D(0.5f, 0.3f), 0.f,  26, FLinearColor(1.f, 0.3f, 0.2f));
	WinnerText    = AddText(TEXT("WinnerText"),    FVector2D(0.5f, 0.4f), 0.f,  44, FLinearColor(1.f, 0.85f, 0.2f));
}

// ============================================================
// Update
// ============================================================

void UBRHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Actors may replicate a bit after the HUD opens, so keep looking
	FindActors();
	UpdateSounds(InDeltaTime);

	const ABRMatchManager* Match = MatchManager.Get();
	const ABRSafeZone* Zone = SafeZone.Get();
	const EBRMatchPhase Phase = Match ? Match->GetPhase() : EBRMatchPhase::WaitingForPlayers;

	// ---- Phase / countdown ----
	if (PhaseText)
	{
		FText Text;
		switch (Phase)
		{
		case EBRMatchPhase::WaitingForPlayers:
			Text = (Match && Match->GetCountdownRemaining() > 0.f)
				? FText::Format(FText::FromString(TEXT("Starting in {0}")), FText::AsNumber(FMath::CeilToInt(Match->GetCountdownRemaining())))
				: FText::FromString(TEXT("Waiting for players"));
			break;
		case EBRMatchPhase::Dropping:   Text = FText::FromString(TEXT("Drop!")); break;
		case EBRMatchPhase::InProgress: Text = FText::GetEmpty(); break;
		case EBRMatchPhase::Ended:      Text = FText::FromString(TEXT("Match over")); break;
		}
		PhaseText->SetText(Text);
	}

	// ---- Players left ----
	if (AliveText)
	{
		const bool bShow = Match && Phase != EBRMatchPhase::WaitingForPlayers;
		AliveText->SetText(bShow
			? FText::Format(FText::FromString(TEXT("Alive: {0}")), FText::AsNumber(Match->GetAliveCount()))
			: FText::GetEmpty());
	}

	// ---- Zone timer ----
	if (ZoneTimerText)
	{
		FText Text;
		if (Zone && Zone->IsActive())
		{
			Text = FText::Format(FText::FromString(Zone->IsShrinking() ? TEXT("Zone closing {0}") : TEXT("Zone moves in {0}")),
				FormatTime(Zone->GetPhaseTimeRemaining()));
		}
		ZoneTimerText->SetText(Text);
	}

	// ---- Outside zone warning (own pawn only) ----
	if (WarningText)
	{
		const APawn* Pawn = GetOwningPlayerPawn();
		const bool bOutside = Zone && Zone->IsActive() && Pawn && !Zone->IsInsideZone(Pawn->GetActorLocation());
		FText Text;
		if (bOutside)
		{
			// Distance to the circle's edge, in meters
			const float Meters = (FVector::Dist2D(Pawn->GetActorLocation(), Zone->GetCurrentCenter()) - Zone->GetCurrentRadius()) / 100.f;
			Text = FText::Format(FText::FromString(TEXT("Outside the zone! {0} m to safety")), FText::AsNumber(FMath::CeilToInt(Meters)));
		}
		WarningText->SetText(Text);
	}

	// ---- Winner ----
	if (WinnerText)
	{
		FText Text;
		if (Phase == EBRMatchPhase::Ended)
		{
			const APlayerState* Winner = Match ? Match->GetWinner() : nullptr;
			if (!Winner)
			{
				Text = FText::FromString(TEXT("No winner"));
			}
			else if (Winner == GetOwningPlayerState())
			{
				Text = FText::FromString(TEXT("You win!"));
			}
			else
			{
				Text = FText::Format(FText::FromString(TEXT("Winner: {0}")), FText::FromString(Winner->GetPlayerName()));
			}
		}
		WinnerText->SetText(Text);
	}
}

// ============================================================
// Sounds (this player only)
// ============================================================

void UBRHudWidget::UpdateSounds(float DeltaTime)
{
	const ABRMatchManager* Match = MatchManager.Get();
	const ABRSafeZone* Zone = SafeZone.Get();

	// Phase changes: start horn, win / lose
	const EBRMatchPhase Phase = Match ? Match->GetPhase() : EBRMatchPhase::WaitingForPlayers;
	if (Phase != LastPhase)
	{
		if (Phase == EBRMatchPhase::Dropping)
		{
			BRAudio::Play2D(this, BRAudio::MatchStart);
		}
		else if (Phase == EBRMatchPhase::Ended)
		{
			const bool bWon = Match->GetWinner() && Match->GetWinner() == GetOwningPlayerState();
			BRAudio::Play2D(this, bWon ? BRAudio::Victory : BRAudio::Defeat);
		}
		LastPhase = Phase;
	}

	// Zone starts closing: alarm
	const bool bShrinking = Zone && Zone->IsActive() && Zone->IsShrinking();
	if (bShrinking && !bWasShrinking)
	{
		BRAudio::Play2D(this, BRAudio::ZoneWarning, 0.8f);
	}
	bWasShrinking = bShrinking;

	// Outside the zone: buzz once a second
	const APawn* Pawn = GetOwningPlayerPawn();
	const bool bOutside = Zone && Zone->IsActive() && Pawn && !Zone->IsInsideZone(Pawn->GetActorLocation());
	OutsideSoundTimer = bOutside ? OutsideSoundTimer - DeltaTime : 0.f;
	if (bOutside && OutsideSoundTimer <= 0.f)
	{
		BRAudio::Play2D(this, BRAudio::ZoneDamage, 0.6f);
		OutsideSoundTimer = 1.f;
	}
}

// ============================================================
// Helpers
// ============================================================

void UBRHudWidget::FindActors()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!MatchManager.IsValid())
	{
		for (TActorIterator<ABRMatchManager> It(World); It; ++It)
		{
			MatchManager = *It;
			break;
		}
	}

	if (!SafeZone.IsValid())
	{
		SafeZone = MatchManager.IsValid() ? MatchManager->SafeZone.Get() : nullptr;
		if (!SafeZone.IsValid())
		{
			for (TActorIterator<ABRSafeZone> It(World); It; ++It)
			{
				SafeZone = *It;
				break;
			}
		}
	}
}

FText UBRHudWidget::FormatTime(float Seconds)
{
	const int32 Total = FMath::CeilToInt(FMath::Max(Seconds, 0.f));
	return FText::FromString(FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60));
}
