// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Переключает лампу зачистки и запускает блик в её Widget Blueprint.
 */

#include "Combat/UI/CombatProgressLampWidget.h"
#include "Components/Image.h"

void UCombatProgressLampWidget::SetLit(bool bLit)
{
	OffSprite->SetVisibility(bLit ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	OnSprite->SetVisibility(bLit ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}

void UCombatProgressLampWidget::PlayGlint()
{
	StopGlint();
	PlayAnimation(Glint, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, true);
}

void UCombatProgressLampWidget::StopGlint()
{
	StopAnimation(Glint);
}
