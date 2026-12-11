// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Описывает кнопку способности, её слои, визуальные состояния и привязку к индексу.
 */

#pragma once

#include "Components/Button.h"
#include "CombatAbilitySlotButton.generated.h"

class UCombatCooldownMask;
class UImage;
class UTextBlock;
class UTexture2D;
struct FCombatAbilitySlotSnapshot;
struct FCombatAbilityTooltipAppearance;
struct FCombatCooldownSlotAppearance;

DECLARE_DELEGATE_OneParam(FCombatAbilitySlotPressed, int32);

/** @brief Показывает данные слота и передаёт нажатие в HUD по исходному индексу. */
UCLASS()
class UCombatAbilitySlotButton : public UButton
{
	GENERATED_BODY()

public:
	UCombatAbilitySlotButton(const FObjectInitializer& ObjectInitializer);

	/** @brief Привязывает кнопку к слоту, сохраняя исходный индекс героя. */
	void BindSlot(int32 InSlotIndex, FCombatAbilitySlotPressed InPressed);

	/** @brief Собирает рамку, иконку, индикатор кулдауна и подпись клавиши. */
	void BuildVisuals(UTexture2D* FrameTexture, FSlateFontInfo KeyFont, const FCombatCooldownSlotAppearance& Appearance,
		const FCombatAbilityTooltipAppearance& TooltipAppearance);

	/** @brief Записывает подпись активной клавиши. Пустой текст оставляет плашку свободной. */
	void SetKeyLabel(const FText& Text);

	/** @brief Показывает доступность и остатки времени из снимка сессии. nullptr означает пустой слот. */
	void UpdateAbility(const FCombatAbilitySlotSnapshot* Snapshot);

private:
	/** @brief Создаёт отдельную панель с заголовком и строкой состояния. */
	void BuildAbilityTooltip(FSlateFontInfo Font, const FCombatAbilityTooltipAppearance& Appearance);

	UFUNCTION()
	void HandleClicked();

	/** @brief Общая рамка, оттенок которой показывает состояние слота. */
	UPROPERTY(Transient)
	TObjectPtr<UImage> FrameImage;

	/** @brief Совмещённая с рамкой текстура конкретной способности. */
	UPROPERTY(Transient)
	TObjectPtr<UImage> AbilityImage;

	/** @brief Полупрозрачная маска над иконкой. Рамка и плашка остаются снаружи. */
	UPROPERTY(Transient)
	TObjectPtr<UCombatCooldownMask> CooldownMask;

	/** @brief Оставшиеся целые секунды поверх маски. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CooldownLabel;

	/** @brief Подпись клавиши внутри плашки рамки. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> KeyLabel;

	/** @brief Название способности или подпись пустого слота. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TooltipTitle;

	/** @brief Причина недоступности либо оставшееся время эффекта и перезарядки. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TooltipStatus;

	/** @brief Последние значения подсказки. Меняются только при изменении состояния или целых секунд. */
	FText ShownName;
	int32 ShownCooldownSeconds = INDEX_NONE;
	int32 ShownEffectSeconds = INDEX_NONE;
	bool bShownAvailable = false;
	bool bShownWaitingForFirstHit = false;
	bool bHasAbility = false;

	int32 SlotIndex = INDEX_NONE;
	FCombatAbilitySlotPressed Pressed;
};
