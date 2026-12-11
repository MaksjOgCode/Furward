// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Управляет спрайтом одной лампы и её локальной анимацией блика.
 */

#pragma once

#include "Blueprint/UserWidget.h"
#include "CombatProgressLampWidget.generated.h"

class UImage;
class UWidgetAnimation;

/** @brief Один сегмент зачистки из WBP_Combat_ProgressLamp. */
UCLASS(Abstract)
class UCombatProgressLampWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** @brief Переключает видимый спрайт лампы. */
	void SetLit(bool bLit);

	/** @brief Запускает один проход блика по линзе. */
	void PlayGlint();

	/** @brief Останавливает блик при сбросе прогресса экрана. */
	void StopGlint();

private:
	/** @brief Спрайты выключенной и включённой лампы с одинаковым размещением. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> OffSprite;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> OnSprite;

	/** @brief Анимация слоя блика внутри маски линзы. */
	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Glint;
};
