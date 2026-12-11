// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Настройки оформления кулдауна, доступные в Class Defaults боевого HUD.
 */

#pragma once

#include "CoreMinimal.h"
#include "CombatCooldownAppearance.generated.h"

class UFont;
class UTextBlock;
struct FSlateFontInfo;

/** @brief Стиль текста в цифре кулдауна или уведомлении. */
USTRUCT()
struct FCombatCooldownTextStyle
{
	GENERATED_BODY()

	FCombatCooldownTextStyle() = default;
	explicit FCombatCooldownTextStyle(int32 InFontSize)
		: FontSize(InFontSize)
	{
	}

	/** @brief Размер текста до применения масштаба интерфейса. */
	UPROPERTY(EditAnywhere, Category = "Text", meta = (ClampMin = "1"))
	int32 FontSize = 31;

	/** @brief Пустая ссылка использует шрифт цифр здоровья героя. */
	UPROPERTY(EditAnywhere, Category = "Text")
	TObjectPtr<UFont> FontOverride;

	UPROPERTY(EditAnywhere, Category = "Text")
	FLinearColor TextColor = FLinearColor::FromSRGBColor(FColor(0xF7, 0xE0, 0xBD));

	UPROPERTY(EditAnywhere, Category = "Text")
	FLinearColor ShadowColor = FLinearColor::FromSRGBColor(FColor(0x21, 0x1A, 0x13));

	UPROPERTY(EditAnywhere, Category = "Text")
	FVector2D ShadowOffset = FVector2D(1.0, 2.0);

	/** @brief Применяет настройки к тексту, используя шрифт шкалы HP по умолчанию. */
	void ApplyTo(UTextBlock& Label, FSlateFontInfo DefaultFont) const;
};

/** @brief Оформление отсчёта и затемнения внутри каждой иконки. */
USTRUCT()
struct FCombatCooldownSlotAppearance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Slot")
	FCombatCooldownTextStyle NumberStyle;

	/** @brief Смещение отсчёта от центра иконки. Положительный Y сдвигает его вниз. */
	UPROPERTY(EditAnywhere, Category = "Slot")
	FVector2D NumberOffset = FVector2D::ZeroVector;

	/** @brief Цвет затемнения. Альфа задаёт его непрозрачность. */
	UPROPERTY(EditAnywhere, Category = "Slot")
	FLinearColor MaskColor = FLinearColor(0.004f, 0.004f, 0.008f, 0.78f);
};

/** @brief Оформление сообщения, общего для всех слотов способностей. */
USTRUCT()
struct FCombatCooldownNoticeAppearance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Notice")
	FCombatCooldownTextStyle TextStyle{24};

	UPROPERTY(EditAnywhere, Category = "Notice")
	FText Message = NSLOCTEXT("FurwardCombatHUD", "AbilityCooldownNotice", "Перезарядка…");

	/** @brief Смещение относительно верхнего центра панели. Отрицательный Y поднимает сообщение. */
	UPROPERTY(EditAnywhere, Category = "Notice")
	FVector2D Offset = FVector2D(0.0, -8.0);

	/** @brief Длительность показа в секундах интерфейса. Ноль скрывает уведомление. */
	UPROPERTY(EditAnywhere, Category = "Notice", meta = (ClampMin = "0.0"))
	float DisplaySeconds = 1.0f;
};
