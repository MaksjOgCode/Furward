// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Оформление подсказки способности для Class Defaults боевого HUD.
 */

#pragma once

#include "CoreMinimal.h"
#include "CombatAbilityTooltipAppearance.generated.h"

/** @brief Цвет рамки и фона, параметры заголовка и строки состояния. */
USTRUCT()
struct FCombatAbilityTooltipAppearance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Panel")
	FLinearColor BackgroundColor = FLinearColor::FromSRGBColor(FColor(0x21, 0x1A, 0x13, 0xF8));

	UPROPERTY(EditAnywhere, Category = "Panel")
	FLinearColor BorderColor = FLinearColor::FromSRGBColor(FColor(0x91, 0x74, 0x56));

	UPROPERTY(EditAnywhere, Category = "Text")
	FLinearColor TitleColor = FLinearColor::FromSRGBColor(FColor(0xF7, 0xE0, 0xBD));

	UPROPERTY(EditAnywhere, Category = "Text")
	FLinearColor StatusColor = FLinearColor::FromSRGBColor(FColor(0xD8, 0xC4, 0xA6));

	UPROPERTY(EditAnywhere, Category = "Text", meta = (ClampMin = "1"))
	int32 TitleFontSize = 15;

	UPROPERTY(EditAnywhere, Category = "Text", meta = (ClampMin = "1"))
	int32 StatusFontSize = 12;
};
