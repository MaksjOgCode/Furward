// Copyright © 2026 Maksj.OG

/** @file
 * @brief Приводит здоровье к общему формату полос и подписей боевого HUD.
 */

#pragma once

#include "CoreMinimal.h"

/** @brief Содержит точную долю HP и округлённые числа для одного обновления HUD. */
struct FCombatHealthReadout
{
	float Fraction;
	FText Text;

	/** @brief Ограничивает здоровье допустимым диапазоном и форматирует подпись. */
	static FCombatHealthReadout FromHealth(float CurrentHealth, float MaxHealth)
	{
		const float Maximum = FMath::IsFinite(MaxHealth) && MaxHealth > 0.0f ? MaxHealth : 0.0f;
		const float Current = FMath::IsFinite(CurrentHealth) ? FMath::Clamp(CurrentHealth, 0.0f, Maximum) : 0.0f;

		FNumberFormattingOptions Format;
		Format.SetUseGrouping(false).SetMaximumFractionalDigits(0).SetRoundingMode(ERoundingMode::HalfFromZero);
		return {
			Maximum > 0.0f ? Current / Maximum : 0.0f,
			FText::Format(NSLOCTEXT("FurwardCombatHUD", "HealthValue", "{0}/{1}"),
				FText::AsNumber(Current, &Format), FText::AsNumber(Maximum, &Format))
		};
	}
};
