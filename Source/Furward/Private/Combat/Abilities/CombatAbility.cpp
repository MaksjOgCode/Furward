// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Исполняет разовые способности и запускает временные эффекты героя.
 */

#include "Combat/Abilities/CombatAbility.h"
#include "Combat/Abilities/CombatAbilityComponent.h"
#include "Combat/Abilities/CombatAbilityDefinition.h"
#include "Combat/Abilities/CombatEffect.h"
#include "Combat/Participants/CombatAttributesComponent.h"
#include "Combat/Participants/CombatHero.h"
#include "Combat/Session/CombatSession.h"

bool UCombatMedkitAbility::TryActivate(UCombatSession&, ACombatHero& Hero, const UCombatAbilityDefinition& Definition)
{
	return Hero.GetAttributes().ApplyHealing(Definition.Power) > 0.0f;
}

bool UCombatAutoClickAbility::TryActivate(UCombatSession& Session, ACombatHero& Hero, const UCombatAbilityDefinition& Definition)
{
	return Hero.GetAbilities().StartPeriodicEffect(*this, Definition,
		FSimpleDelegate::CreateUObject(&Session, &UCombatSession::SubmitAutoClick));
}

bool UCombatExplosiveAmmoAbility::TryActivate(UCombatSession&, ACombatHero& Hero,
	const UCombatAbilityDefinition& Definition)
{
	return Hero.GetAbilities().StartTimedModifier(*this, Definition, ECombatEffectModifier::OutgoingDamage);
}

bool UCombatBombAbility::TryActivate(UCombatSession& Session, ACombatHero&,
	const UCombatAbilityDefinition& Definition)
{
	return Session.TryUseBomb(Definition.Power);
}

bool UCombatToughnessSerumAbility::TryActivate(UCombatSession&, ACombatHero& Hero,
	const UCombatAbilityDefinition& Definition)
{
	return Hero.GetAbilities().StartTimedModifier(*this, Definition, ECombatEffectModifier::IncomingDamage);
}

bool UCombatMidasTouchAbility::TryActivate(UCombatSession&, ACombatHero& Hero,
	const UCombatAbilityDefinition& Definition)
{
	return Hero.GetAbilities().StartTimedModifier(*this, Definition, ECombatEffectModifier::ScrapOnHit);
}
