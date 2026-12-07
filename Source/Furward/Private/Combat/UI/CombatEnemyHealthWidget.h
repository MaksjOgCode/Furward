// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Показывает здоровье и портрет текущего противника в боевом HUD.
 */

#pragma once

#include "Blueprint/UserWidget.h"
#include "CombatEnemyHealthWidget.generated.h"

class UImage;
class UProgressBar;
class UTextBlock;
class UTexture2D;

/** @brief Представление цели из WBP_Combat_EnemyHealth, которым управляет корневой HUD. */
UCLASS(Abstract)
class UCombatEnemyHealthWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** @brief Показывает цель, обновляет точную долю HP и при наличии назначает портрет. */
	void SetTarget(float CurrentHealth, float MaxHealth, UTexture2D* Portrait);

	/** @brief Скрывает индикатор и освобождает ссылку на портрет ушедшей цели. */
	void ClearTarget();

protected:
	/** @brief Один раз задаёт цвет заполнения шкалы и скрывает индикатор до появления цели. */
	void NativeOnInitialized() override;

private:
	/** @brief Назначает текстуру параметру PortraitTexture в UI-материале с маской. */
	void SetPortrait(UTexture2D* Portrait);

	/** @brief Заполнение постоянного красного цвета с обрезкой по доле HP. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthFill;

	/** @brief Числа поверх центральной части ложа шкалы. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HealthValue;

	/** @brief Слой портрета с материалом, который ограничивает изображение формой вставки. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> EnemyPortrait;

	/** @brief Проверяет смену текстуры перед обновлением экземпляра материала. */
	TWeakObjectPtr<UTexture2D> DisplayedPortrait;
};
