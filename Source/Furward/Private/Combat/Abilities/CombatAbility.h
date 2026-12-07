// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Объявляет контракт способности и реализации эффектов для слотов героя.
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CombatAbility.generated.h"

class ACombatHero;
class UCombatSession;
class UCombatAbilityDefinition;

/** @brief Экземпляр способности, создаваемый компонентом для одного слота героя. */
UCLASS(Abstract)
class UCombatAbility : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * @brief Применяет эффект после проверки фазы и кулдауна.
	 * @param[in,out] Session Сессия, которая разрешила команду слота.
	 * @param[in,out] Hero Герой, использующий способность.
	 * @param[in] Definition Настройки эффекта из Data Asset.
	 * @return true, если эффект изменил состояние и слот должен запустить кулдаун.
	 */
	virtual bool TryActivate(UCombatSession& Session, ACombatHero& Hero, const UCombatAbilityDefinition& Definition)
		PURE_VIRTUAL(UCombatAbility::TryActivate, return false;);
};

/** @brief Лечит героя в пределах его максимального здоровья. */
UCLASS()
class UCombatMedkitAbility : public UCombatAbility
{
	GENERATED_BODY()

public:
	/** @brief Использует Power как запрошенное лечение и сообщает о фактическом эффекте. */
	bool TryActivate(UCombatSession& Session, ACombatHero& Hero, const UCombatAbilityDefinition& Definition) override;
};

/** @brief Даёт герою периодические атаки по актуальному противнику сессии. */
UCLASS()
class UCombatAutoClickAbility : public UCombatAbility
{
	GENERATED_BODY()

public:
	/** @brief Запускает эффект с длительностью и интервалом из описания способности. */
	bool TryActivate(UCombatSession& Session, ACombatHero& Hero, const UCombatAbilityDefinition& Definition) override;
};

/** @brief Усиливает обычные попадания героя, включая автоклики. */
UCLASS()
class UCombatExplosiveAmmoAbility : public UCombatAbility
{
	GENERATED_BODY()

public:
	bool TryActivate(UCombatSession& Session, ACombatHero& Hero, const UCombatAbilityDefinition& Definition) override;
};

/** @brief Наносит текущему противнику разовый усиленный удар. */
UCLASS()
class UCombatBombAbility : public UCombatAbility
{
	GENERATED_BODY()

public:
	bool TryActivate(UCombatSession& Session, ACombatHero& Hero, const UCombatAbilityDefinition& Definition) override;
};

/** @brief Снижает входящий урон героя после учёта брони. */
UCLASS()
class UCombatToughnessSerumAbility : public UCombatAbility
{
	GENERATED_BODY()

public:
	bool TryActivate(UCombatSession& Session, ACombatHero& Hero, const UCombatAbilityDefinition& Definition) override;
};

/** @brief Начисляет часть награды Scrap за ручные попадания по живой цели. */
UCLASS()
class UCombatMidasTouchAbility : public UCombatAbility
{
	GENERATED_BODY()

public:
	bool TryActivate(UCombatSession& Session, ACombatHero& Hero, const UCombatAbilityDefinition& Definition) override;
};
