// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Отображает незавершённую долю кулдауна поверх иконки способности.
 */

#pragma once

#include "Components/Widget.h"
#include "CombatCooldownMask.generated.h"

class SCombatCooldownMask;

/** @brief Рисует полупрозрачное затемнение по переданной доле кулдауна. */
UCLASS()
class UCombatCooldownMask : public UWidget
{
	GENERATED_BODY()

public:
	/** @brief Принимает дробный остаток кулдауна и скрывает маску при нуле. */
	void SetRemainingFraction(float Fraction);

	/** @brief Задаёт цвет и непрозрачность затемнения из настроек HUD. */
	void SetMaskColor(FLinearColor Color);

	/** @brief Освобождает связанный виджет Slate при пересоздании HUD. */
	void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	/** @brief Создаёт Slate-представление с последней полученной долей. */
	TSharedRef<SWidget> RebuildWidget() override;

private:
	/** @brief Доля текущего кулдауна, прочитанная из снимка сессии. */
	UPROPERTY(Transient)
	float RemainingFraction = 0.0f;

	FLinearColor MaskColor = FLinearColor::Transparent;
	TSharedPtr<SCombatCooldownMask> Mask;
};
