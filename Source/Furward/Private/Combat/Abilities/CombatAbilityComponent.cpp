// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Создаёт способности, управляет их кулдаунами и удерживает активные эффекты.
 */

#include "Combat/Abilities/CombatAbilityComponent.h"
#include "Combat/Abilities/CombatAbility.h"
#include "Combat/Abilities/CombatAbilityDefinition.h"
#include "Combat/Abilities/CombatEffect.h"
#include "Combat/Participants/CombatHero.h"
#include "Engine/World.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogCombatAbility, Log, All);

void UCombatAbilityComponent::ConfigureSlots(const TArray<TObjectPtr<UCombatAbilityDefinition>>& Definitions)
{
	ClearSlots();
	Slots.SetNum(Definitions.Num());
	for (int32 SlotIndex = 0; SlotIndex < Definitions.Num(); ++SlotIndex)
	{
		UCombatAbilityDefinition* Definition = Definitions[SlotIndex].Get();
		UClass* AbilityClass = IsValid(Definition) ? Definition->AbilityClass.Get() : nullptr;
		if (!AbilityClass || AbilityClass->HasAnyClassFlags(CLASS_Abstract) ||
			!FMath::IsFinite(Definition->CooldownSeconds) || Definition->CooldownSeconds < 0.0f)
		{
			continue;
		}

		FCombatAbilitySlot& Slot = Slots[SlotIndex];
		Slot.Definition = Definition;
		Slot.Ability = NewObject<UCombatAbility>(this, AbilityClass);
	}
}

ECombatAbilityActivationResult UCombatAbilityComponent::TryActivateSlot(int32 SlotIndex, UCombatSession& Session,
	bool bSessionAllowsActivation)
{
	ACombatHero* Hero = Cast<ACombatHero>(GetOwner());
	UWorld* World = GetWorld();
	if (bActivating || !IsValid(Hero) || !World || !Slots.IsValidIndex(SlotIndex))
	{
		return ECombatAbilityActivationResult::Rejected;
	}

	FCombatAbilitySlot& Slot = Slots[SlotIndex];
	UCombatAbility* Ability = Slot.Ability.Get();
	const UCombatAbilityDefinition* Definition = Slot.Definition.Get();
	if (!IsValid(Ability) || !IsValid(Definition))
	{
		return ECombatAbilityActivationResult::Rejected;
	}

	FTimerManager& Timers = World->GetTimerManager();
	if (Timers.TimerExists(Slot.Cooldown))
	{
		UE_LOG(LogCombatAbility, Display, TEXT("Ability rejected: slot %d is on cooldown."), SlotIndex + 1);
		return ECombatAbilityActivationResult::OnCooldown;
	}
	if (bCombatTimePaused || !bSessionAllowsActivation)
	{
		return ECombatAbilityActivationResult::Rejected;
	}

	TGuardValue<bool> Activating(bActivating, true);
	if (!Ability->TryActivate(Session, *Hero, *Definition))
	{
		UE_LOG(LogCombatAbility, Display, TEXT("Ability rejected: slot %d had no effect."), SlotIndex + 1);
		return ECombatAbilityActivationResult::Rejected;
	}

	// Подписчики изменения HP вызываются синхронно и могут завершить сессию.
	if (Slots.IsValidIndex(SlotIndex) && Slots[SlotIndex].Ability.Get() == Ability)
	{
		FTimerHandle& Cooldown = Slots[SlotIndex].Cooldown;
		Timers.SetTimer(Cooldown, Definition->CooldownSeconds, false);
		if (bCombatTimePaused)
		{
			Timers.PauseTimer(Cooldown);
		}
	}

	UE_LOG(LogCombatAbility, Display, TEXT("Ability activated: %s; Slot: %d; Cooldown: %.2fs"),
		*Definition->GetName(), SlotIndex + 1, Definition->CooldownSeconds);
	return ECombatAbilityActivationResult::Activated;
}

const UCombatAbilityDefinition* UCombatAbilityComponent::GetSlotDefinition(int32 SlotIndex) const
{
	if (!Slots.IsValidIndex(SlotIndex) || !IsValid(Slots[SlotIndex].Ability.Get()))
	{
		return nullptr;
	}

	const UCombatAbilityDefinition* Definition = Slots[SlotIndex].Definition.Get();
	return IsValid(Definition) ? Definition : nullptr;
}

FCombatAbilityCooldown UCombatAbilityComponent::GetSlotCooldown(int32 SlotIndex) const
{
	const UWorld* World = GetWorld();
	if (!World || !Slots.IsValidIndex(SlotIndex))
	{
		return {};
	}

	const FTimerHandle& Handle = Slots[SlotIndex].Cooldown;
	const FTimerManager& Timers = World->GetTimerManager();
	return {FMath::Max(0.0f, Timers.GetTimerRemaining(Handle)), FMath::Max(0.0f, Timers.GetTimerRate(Handle))};
}

float UCombatAbilityComponent::GetSlotEffectRemaining(int32 SlotIndex) const
{
	const UCombatAbility* Ability = Slots.IsValidIndex(SlotIndex) ? Slots[SlotIndex].Ability.Get() : nullptr;
	if (!IsValid(Ability))
	{
		return 0.0f;
	}

	for (const UCombatEffect* Effect : ActiveEffects)
	{
		if (Effect->IsFrom(*Ability))
		{
			return Effect->GetRemainingSeconds();
		}
	}
	return 0.0f;
}

void UCombatAbilityComponent::SetCombatTimePaused(bool bPaused)
{
	bCombatTimePaused = bPaused;
	for (UCombatEffect* Effect : ActiveEffects)
	{
		Effect->SetPaused(bPaused);
	}
	if (UWorld* World = GetWorld())
	{
		FTimerManager& Timers = World->GetTimerManager();
		for (FCombatAbilitySlot& Slot : Slots)
		{
			if (bPaused)
			{
				Timers.PauseTimer(Slot.Cooldown);
			}
			else
			{
				Timers.UnPauseTimer(Slot.Cooldown);
			}
		}
	}
}

bool UCombatAbilityComponent::StartPeriodicEffect(UCombatAbility& Source,
	const UCombatAbilityDefinition& Definition, FSimpleDelegate PeriodicAction)
{
	if (!PeriodicAction.IsBound() || !FMath::IsFinite(Definition.TickIntervalSeconds) ||
		Definition.TickIntervalSeconds <= 0.0f || Definition.DurationSeconds <= Definition.TickIntervalSeconds)
	{
		return false;
	}
	return StartEffect(Source, Definition, ECombatEffectModifier::None, MoveTemp(PeriodicAction));
}

bool UCombatAbilityComponent::StartTimedModifier(UCombatAbility& Source,
	const UCombatAbilityDefinition& Definition, ECombatEffectModifier Modifier)
{
	const float Power = Definition.Power;
	if (!FMath::IsFinite(Power))
	{
		return false;
	}

	switch (Modifier)
	{
	case ECombatEffectModifier::OutgoingDamage:
		if (Power <= 1.0f)
		{
			return false;
		}
		break;
	case ECombatEffectModifier::IncomingDamage:
		if (Power < 0.0f || Power >= 1.0f)
		{
			return false;
		}
		break;
	case ECombatEffectModifier::ScrapOnHit:
		if (Power < 1.0f || Power > 100.0f || FMath::FloorToFloat(Power) != Power)
		{
			return false;
		}
		break;
	default:
		return false;
	}

	return StartEffect(Source, Definition, Modifier, {});
}

float UCombatAbilityComponent::GetModifierPower(ECombatEffectModifier Modifier, float DefaultPower) const
{
	if (!bCombatTimePaused)
	{
		for (const UCombatEffect* Effect : ActiveEffects)
		{
			if (Effect->Modifier == Modifier && Effect->GetRemainingSeconds() > 0.0f)
			{
				return Effect->Power;
			}
		}
	}
	return DefaultPower;
}

bool UCombatAbilityComponent::StartEffect(UCombatAbility& Source, const UCombatAbilityDefinition& Definition,
	ECombatEffectModifier Modifier, FSimpleDelegate PeriodicAction)
{
	ACombatHero* Hero = Cast<ACombatHero>(GetOwner());
	UWorld* World = GetWorld();
	if (bCombatTimePaused || !IsValid(Hero) || !World ||
		!FMath::IsFinite(Definition.DurationSeconds) || Definition.DurationSeconds <= 0.0f)
	{
		return false;
	}
	if (ActiveEffects.ContainsByPredicate([&Source, Modifier](const UCombatEffect* Effect)
	{
		return Effect->IsFrom(Source) || (Modifier != ECombatEffectModifier::None && Effect->Modifier == Modifier);
	}))
	{
		return false;
	}

	UCombatEffect* Effect = NewObject<UCombatEffect>(this);
	ActiveEffects.Add(Effect);
	Effect->Start(World->GetTimerManager(), Source, *Hero, Definition, Modifier, MoveTemp(PeriodicAction));
	return true;
}

void UCombatAbilityComponent::FinishEffect(UCombatEffect& Effect)
{
	if (ActiveEffects.RemoveSingle(&Effect) > 0)
	{
		Effect.Stop();
	}
}

void UCombatAbilityComponent::ClearEffects()
{
	for (UCombatEffect* Effect : ActiveEffects)
	{
		Effect->Stop();
	}
	ActiveEffects.Reset();
}

void UCombatAbilityComponent::ClearSlots()
{
	ClearEffects();
	if (UWorld* World = GetWorld())
	{
		FTimerManager& Timers = World->GetTimerManager();
		for (FCombatAbilitySlot& Slot : Slots)
		{
			Timers.ClearTimer(Slot.Cooldown);
		}
	}
	Slots.Reset();
}

void UCombatAbilityComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearSlots();
	Super::EndPlay(EndPlayReason);
}
