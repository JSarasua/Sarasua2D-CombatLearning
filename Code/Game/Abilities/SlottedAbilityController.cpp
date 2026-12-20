#include "Game/Abilities/SlottedAbilityController.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Game/Combat/CombatSystem.hpp"
#include "Game/Input/PlayerCommand.hpp"
#include "Game/Learning/SkillBook.hpp"
#include "Game/Learning/WeaponMastery.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
AbilityResults SlottedAbilityController::Tick(const PlayerCommand& command, float seconds,
                                              const AbilityContext& context)
{
    for (float& cooldown : m_cooldownSeconds)
    {
        cooldown = Max(0.f, cooldown - seconds);
    }

    AbilityResults results;
    for (AbilitySlot slot : {AbilitySlot::SecondaryAttack, AbilitySlot::Q, AbilitySlot::E,
                             AbilitySlot::R})
    {
        TickSlot(slot, command.GetSlotButton(slot), seconds, context, results);
    }
    return results;
}

//-----------------------------------------------------------------------------------------
float SlottedAbilityController::GetCooldownFraction(SkillId skill) const
{
    const float cooldown = SkillDefinition::Get(skill).m_cooldownSeconds;
    if (cooldown <= 0.f) return 0.f;
    return ClampZeroToOne(m_cooldownSeconds[static_cast<int>(skill)] / cooldown);
}

//-----------------------------------------------------------------------------------------
float SlottedAbilityController::GetChargeFraction() const
{
    if (!m_chargingSlot) return 0.f;
    const float chargeSeconds = SkillDefinition::Get(m_chargingSkill).m_chargeSeconds;
    return ClampZeroToOne(m_chargedSeconds / chargeSeconds);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::TickSlot(AbilitySlot slot, const ButtonState& button,
                                        float seconds, const AbilityContext& context,
                                        AbilityResults& results)
{
    const std::optional<SkillId> skill = context.m_loadout.GetEquipped(slot);
    const bool isChargingThisSlot = m_chargingSlot == slot;
    if (!skill)
    {
        if (isChargingThisSlot) m_chargingSlot.reset();
        return;
    }

    const SkillDefinition& definition = SkillDefinition::Get(*skill);
    const bool isReady = m_cooldownSeconds[static_cast<int>(*skill)] <= 0.f;

    if (definition.m_chargeSeconds <= 0.f)
    {
        if (button.wasPressed && isReady) Activate(*skill, context, results);
        return;
    }

    if (button.wasPressed && isReady && !m_chargingSlot)
    {
        m_chargingSlot = slot;
        m_chargingSkill = *skill;
        m_chargedSeconds = 0.f;
    }
    if (m_chargingSlot != slot) return;

    if (button.isDown) m_chargedSeconds += seconds;
    if (button.wasReleased || !button.isDown)
    {
        if (m_chargedSeconds >= definition.m_chargeSeconds) Activate(*skill, context, results);
        m_chargingSlot.reset();
        m_chargedSeconds = 0.f;
    }
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::Activate(SkillId skill, const AbilityContext& context,
                                        AbilityResults& results)
{
    switch (skill)
    {
    case SkillId::HeavyAttack: PerformHeavyAttack(context); break;
    case SkillId::Whirlwind: PerformWhirlwind(context); break;
    case SkillId::Shockwave: PerformShockwave(context); break;
    case SkillId::SecondWind: results.m_healing += GetSecondWindHealing(context); break;
    default: return;
    }

    m_cooldownSeconds[static_cast<int>(skill)] = SkillDefinition::Get(skill).m_cooldownSeconds;
    context.m_skills.RecordUse(skill);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::PerformHeavyAttack(const AbilityContext& context)
{
    const WeaponDefinition& weapon = WeaponDefinition::Get(context.m_weapon);

    AttackModifiers modifiers;
    modifiers.damageMultiplier = context.m_mastery.GetDamageMultiplier(context.m_weapon) * 2.6f *
                                 context.m_skills.GetPowerMultiplier(SkillId::HeavyAttack);
    modifiers.reachMultiplier = 1.35f;
    modifiers.knockbackMultiplier = 2.5f;
    modifiers.extraProjectiles = weapon.m_attackStyle == AttackStyle::Projectile ? 2 : 0;
    modifiers.color = Rgba8::FromHex(0xFFF3C4FF);

    context.m_combat.PerformAttack(weapon, context.m_origin, context.m_aimDirection, modifiers);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::PerformWhirlwind(const AbilityContext& context)
{
    constexpr int RING_PROJECTILES = 10;
    const WeaponDefinition& weapon = WeaponDefinition::Get(context.m_weapon);

    AttackModifiers modifiers;
    modifiers.damageMultiplier = context.m_mastery.GetDamageMultiplier(context.m_weapon) * 1.2f *
                                 context.m_skills.GetPowerMultiplier(SkillId::Whirlwind);
    modifiers.reachMultiplier = 1.1f;
    modifiers.arcRadians = TWO_PI;
    modifiers.ringProjectileCount = RING_PROJECTILES;
    modifiers.color = Rgba8::FromHex(0x7FE0FFFF);

    context.m_combat.PerformAttack(weapon, context.m_origin, context.m_aimDirection, modifiers);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::PerformShockwave(const AbilityContext& context)
{
    constexpr float RADIUS = 170.f;
    constexpr float DAMAGE = 12.f;
    constexpr float KNOCKBACK = 600.f;
    const float power = context.m_skills.GetPowerMultiplier(SkillId::Shockwave);
    context.m_combat.PerformBurst(context.m_origin, RADIUS * Min(power, 1.5f), DAMAGE * power,
                                  KNOCKBACK, Rgba8::FromHex(0xB0F0FFFF));
}

//-----------------------------------------------------------------------------------------
float SlottedAbilityController::GetSecondWindHealing(const AbilityContext& context)
{
    constexpr float HEALING = 30.f;
    return HEALING * context.m_skills.GetPowerMultiplier(SkillId::SecondWind);
}
