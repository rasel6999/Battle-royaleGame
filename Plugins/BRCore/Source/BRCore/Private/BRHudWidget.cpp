#include "BRHudWidget.h"

#include "BRMatchManager.h"
#include "BRSafeZone.h"
#include "Components/TextBlock.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"

void UBRHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Actors may replicate a bit after the HUD opens, so keep looking
	FindActors();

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
		WarningText->SetText(bOutside ? FText::FromString(TEXT("Outside the zone! Move to the circle")) : FText::GetEmpty());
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
