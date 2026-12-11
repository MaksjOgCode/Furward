// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Преобразует снимок экспедиции в текст, лампы зачистки и состояние значка босса.
 */

#pragma once

#include "Blueprint/UserWidget.h"
#include "CombatProgressionWidget.generated.h"

class UImage;
class UPanelWidget;
class UTextBlock;
class UWidgetAnimation;
struct FCombatProgressionSnapshot;

/** @brief Представление этапа в WBP_Combat_Progression. Снимки передаёт корневой HUD. */
UCLASS(Abstract)
class UCombatProgressionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** @brief Отображает снимок и запускает акценты только для новых достижений текущего этапа. */
	void ShowProgress(const FCombatProgressionSnapshot& Snapshot);

	/** @brief Скрывает декор, останавливает эффекты и сбрасывает историю сравнения снимков. */
	void HideProgress();

private:
	/** @brief Останавливает оставшиеся анимации ламп и значка при смене этапа. */
	void StopProgressAnimations();

	/** @brief Декоративная область. Кнопка перехода этапа размещена отдельно. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> ProgressDisplay;

	/** @brief Верхняя подпись этапа и счётчик зачистки. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StageText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ExpeditionClearText;

	/** @brief Лампы из Blueprint в порядке зачистки слева направо. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> LampRow;

	/** @brief Два изображения одного значка в общей точке привязки. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> BossLocked;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> BossOpen;

	/** @brief Однократный янтарный акцент при получении доступа к боссу. */
	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> UnlockPulse;

	/** @brief Последний показанный этап и прогресс для выбора анимации по изменению. */
	FName DisplayedStage;
	int32 DisplayedClears = 0;
	int32 DisplayedRequiredClears = 0;
	bool bDisplayedBossOpen = false;
};
