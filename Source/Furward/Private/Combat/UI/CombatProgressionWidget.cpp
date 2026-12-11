// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Обновляет представление зачистки по подтверждённым данным профиля и сессии.
 */

#include "Combat/UI/CombatProgressionWidget.h"
#include "Combat/UI/CombatProgressLampWidget.h"
#include "Combat/Session/CombatSession.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "String/LexFromString.h"

#define LOCTEXT_NAMESPACE "FurwardCombatProgression"

namespace
{
FText GetStageNumber(FName StageID)
{
	FString Number = StageID.ToString();
	int32 Value = 0;
	if (Number.RemoveFromStart(TEXT("Stage_")) && Number.IsNumeric() &&
		LexTryParseString(Value, *Number) && Value > 0)
	{
		return FText::AsNumber(Value);
	}
	return FText::FromName(StageID);
}
}

void UCombatProgressionWidget::ShowProgress(const FCombatProgressionSnapshot& Snapshot)
{
	const bool bSameStage = Snapshot.StageID == DisplayedStage;
	const bool bClearsChanged = !bSameStage || Snapshot.ClearedEnemies != DisplayedClears ||
		Snapshot.RequiredClears != DisplayedRequiredClears;
	const bool bBossOpen = Snapshot.BossStatus != ECombatBossStatus::Locked;

	if (!bSameStage || Snapshot.ClearedEnemies < DisplayedClears)
	{
		StopProgressAnimations();
	}
	if (!bSameStage)
	{
		StageText->SetText(FText::Format(LOCTEXT("StageNumber", "ЭТАП {0}"), GetStageNumber(Snapshot.StageID)));
	}
	if (bClearsChanged)
	{
		ExpeditionClearText->SetText(FText::Format(LOCTEXT("ClearCount", "ЗАЧИСТКА {0}/{1}"),
			FText::AsNumber(Snapshot.ClearedEnemies), FText::AsNumber(Snapshot.RequiredClears)));

		const int32 LampCount = LampRow->GetChildrenCount();
		const int32 LitCount = FMath::Clamp(Snapshot.ClearedEnemies, 0, LampCount);
		for (int32 Index = 0; Index < LampCount; ++Index)
		{
			if (UCombatProgressLampWidget* Lamp = Cast<UCombatProgressLampWidget>(LampRow->GetChildAt(Index)))
			{
				Lamp->SetLit(Index < LitCount);
				if (bSameStage && LitCount > DisplayedClears && Index == LitCount - 1)
				{
					Lamp->PlayGlint();
				}
			}
		}
	}

	if (!bSameStage || bBossOpen != bDisplayedBossOpen)
	{
		BossLocked->SetVisibility(bBossOpen ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
		BossOpen->SetVisibility(bBossOpen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		if (bSameStage && bBossOpen)
		{
			PlayAnimation(UnlockPulse, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, true);
		}
		else
		{
			StopAnimation(UnlockPulse);
		}
	}

	DisplayedStage = Snapshot.StageID;
	DisplayedClears = Snapshot.ClearedEnemies;
	DisplayedRequiredClears = Snapshot.RequiredClears;
	bDisplayedBossOpen = bBossOpen;
	ProgressDisplay->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UCombatProgressionWidget::HideProgress()
{
	if (!DisplayedStage.IsNone())
	{
		StopProgressAnimations();
		DisplayedStage = NAME_None;
	}
	ProgressDisplay->SetVisibility(ESlateVisibility::Collapsed);
}

void UCombatProgressionWidget::StopProgressAnimations()
{
	StopAnimation(UnlockPulse);
	for (UWidget* Child : LampRow->GetAllChildren())
	{
		if (UCombatProgressLampWidget* Lamp = Cast<UCombatProgressLampWidget>(Child))
		{
			Lamp->StopGlint();
		}
	}
}

#undef LOCTEXT_NAMESPACE
