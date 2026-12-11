// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Описывает результат победы и снимок столкновения при поражении.
 */

#pragma once

#include "Containers/Map.h"
#include "Misc/Guid.h"
#include "UObject/PrimaryAssetId.h"

/**
 * @brief Фиксирует победу над противником как значение, пригодное после удаления актора.
 *
 * Сессия создаёт результат после OnDeath. EncounterID отличает повторную обработку той же победы
 * от победы над другим экземпляром противника с тем же описанием.
 */
struct FCombatEncounterResult
{
	/** @brief Идентификатор столкновения, выделенный сессией при регистрации противника. */
	FGuid EncounterID;

	/** @brief Идентификатор Data Asset вида побеждённого противника. */
	FPrimaryAssetId EnemyDefinitionID;

	/** @brief Признак победы над боссом этапа для отдельной обработки результата. */
	bool bDefeatedBoss = false;

	/** @brief Копия рассчитанных валют по идентификаторам, которую профиль применяет один раз. */
	TMap<FName, int64> CurrencyRewards;
};

/** @brief Итог попытки, зафиксированный после применения последнего результата боя. */
struct FCombatDefeatSnapshot
{
	/** @brief Целый скрап, начисленный за попытку до поражения. */
	int64 ScrapEarned = 0;
};
