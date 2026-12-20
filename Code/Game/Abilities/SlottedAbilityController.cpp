#include "Game/Abilities/SlottedAbilityController.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Game/Abilities/FollowUpWindow.hpp"
#include "Game/Combat/CombatSystem.hpp"
#include "Game/Input/PlayerCommand.hpp"
#include "Game/Learning/ActionRecorder.hpp"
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
    if (m_movementBurst)
    {
        m_movementBurst->m_secondsLeft -= seconds;
        if (m_movementBurst->m_secondsLeft <= 0.f) m_movementBurst.reset();
    }

    AbilityResults results;
    for (AbilitySlot slot : {AbilitySlot::SecondaryAttack, AbilitySlot::Q, AbilitySlot::E,
                             AbilitySlot::R, AbilitySlot::Movement})
    {
        TickSlot(slot, command.GetSlotButton(slot), seconds, context, results);
    }
    return results;
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::ShortenCooldowns(float seconds)
{
    for (float& cooldown : m_cooldownSeconds)
    {
        cooldown = Max(0.f, cooldown - seconds);
    }
}

//-----------------------------------------------------------------------------------------
float SlottedAbilityController::GetCooldownFraction(SkillId skill) const
{
    const int index = static_cast<int>(skill);
    if (m_fullCooldownSeconds[index] <= 0.f) return 0.f;
    return ClampZeroToOne(m_cooldownSeconds[index] / m_fullCooldownSeconds[index]);
}

//-----------------------------------------------------------------------------------------
float SlottedAbilityController::GetChargeFraction() const
{
    if (!m_chargingSlot) return 0.f;
    const float chargeSeconds = SkillDefinition::Get(m_chargingSkill).m_chargeSeconds;
    return ClampZeroToOne(m_chargedSeconds / chargeSeconds);
}

//-----------------------------------------------------------------------------------------
bool SlottedAbilityController::IsMovementBurstActive() const
{
    return m_movementBurst.has_value();
}

//-----------------------------------------------------------------------------------------
Vec2 SlottedAbilityController::GetMovementBurstVelocity() const
{
    return m_movementBurst ? m_movementBurst->m_velocity : Vec2::ZERO;
}

//-----------------------------------------------------------------------------------------
bool SlottedAbilityController::IsRolling() const
{
    return m_movementBurst && m_movementBurst->m_effect == SkillEffect::Roll;
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::TickSlot(AbilitySlot slot, const ButtonState& button,
                                        float seconds, const AbilityContext& context,
                                        AbilityResults& results)
{
    const std::optional<SkillId> skill = context.m_loadout.GetEquipped(slot);
    if (!skill)
    {
        if (m_chargingSlot == slot) m_chargingSlot.reset();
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

    if (m_chargingSkill != *skill)
    {
        m_chargingSlot.reset();
        return;
    }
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
    const SkillDefinition& definition = SkillDefinition::Get(skill);
    const float power = context.m_skills.GetPowerMultiplier(skill);

    switch (definition.m_effect)
    {
    case SkillEffect::WeaponAttack:
        PerformWeaponAttack(definition, context);
        break;
    case SkillEffect::TravellingWave:
        LaunchWave(definition, context);
        break;
    case SkillEffect::OrbitingWards:
        RaiseWards(definition, context);
        break;
    case SkillEffect::FrostNova:
        CastFrostNova(definition, context);
        break;
    case SkillEffect::Heal:
        results.m_healing += definition.m_effectAmount * power;
        break;
    case SkillEffect::ArcaneShield:
        results.m_shieldAmount = definition.m_effectAmount * power;
        results.m_shieldSeconds = definition.m_effectSeconds;
        break;
    case SkillEffect::Dash:
    case SkillEffect::Roll:
        StartMovementBurst(definition, context);
        break;
    case SkillEffect::FasterLockpicking:
    case SkillEffect::BreakWalls:
    case SkillEffect::None:
        return;
    }

    if (definition.m_chargeSeconds > 0.f)
    {
        context.m_recorder.Record(ActionKind::HeavyAttacks, 1.f, context.m_weapon);
        // A charged blow builds Strength once you have it.
        if (context.m_skills.Knows(SkillId::Strength)) context.m_skills.RecordUse(SkillId::Strength);
    }

    const int index = static_cast<int>(skill);
    m_fullCooldownSeconds[index] = GetCooldownSeconds(definition, context.m_skills);
    m_cooldownSeconds[index] = m_fullCooldownSeconds[index];
    context.m_skills.RecordUse(skill);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::StartMovementBurst(const SkillDefinition& skill,
                                                  const AbilityContext& context)
{
    const Vec2 direction = context.m_moveDirection != Vec2::ZERO ? context.m_moveDirection
                                                                 : context.m_aimDirection;
    MovementBurst burst;
    burst.m_effect = skill.m_effect;
    burst.m_velocity = direction.GetNormalized() * context.m_walkSpeed * skill.m_effectAmount;
    burst.m_secondsLeft = skill.m_effectSeconds;
    m_movementBurst = burst;

    context.m_followUp.Open(skill.m_effect, skill.m_effectSeconds);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::PerformWeaponAttack(const SkillDefinition& skill,
                                                   const AbilityContext& context)
{
    AttackModifiers modifiers = skill.m_attack;
    modifiers.damageMultiplier *= context.m_mastery.GetDamageMultiplier(context.m_weapon) *
                                  context.m_skills.GetPowerMultiplier(skill.m_id);
    modifiers = modifiers.CombinedWith(
        context.m_followUp.TakeForAttack(context.m_recorder, context.m_skills));

    context.m_combat.PerformAttack(WeaponDefinition::Get(context.m_weapon), context.m_origin,
                                   context.m_aimDirection, modifiers, AttackSource::Ability);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::LaunchWave(const SkillDefinition& skill, const AbilityContext& context)
{
    constexpr float START_WIDTH = 60.f;
    constexpr float SPEED = 760.f;
    constexpr float KNOCKBACK = 420.f;

    float widthMultiplier = 1.f;
    if (context.m_skills.Knows(SkillId::WideShockwave))
    {
        widthMultiplier = SkillDefinition::Get(SkillId::WideShockwave).m_effectAmount;
    }

    TravellingWave::Launch launch;
    launch.m_origin = context.m_origin;
    launch.m_direction = context.m_aimDirection;
    launch.m_startWidth = START_WIDTH * widthMultiplier;
    launch.m_endWidth = skill.m_effectWidth * widthMultiplier;
    launch.m_speed = SPEED;
    launch.m_range = skill.m_effectRange;
    launch.m_damage = GetStrikeDamage(skill, context);
    launch.m_knockback = KNOCKBACK;
    launch.m_color = Rgba8::FromHex(0xB0F0FFFF);
    context.m_combat.LaunchWave(launch);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::RaiseWards(const SkillDefinition& skill, const AbilityContext& context)
{
    constexpr float ORB_RADIUS = 11.f;
    constexpr float RADIANS_PER_SECOND = 3.2f;
    constexpr float KNOCKBACK = 160.f;

    WardRing::Shape shape;
    shape.m_orbCount = skill.m_effectCount;
    shape.m_orbitRadius = skill.m_effectRadius;
    shape.m_orbRadius = ORB_RADIUS;
    shape.m_radiansPerSecond = RADIANS_PER_SECOND;
    shape.m_damage = GetStrikeDamage(skill, context);
    shape.m_knockback = KNOCKBACK;
    shape.m_seconds = skill.m_effectSeconds;
    shape.m_color = Rgba8::FromHex(0xC9A7FFFF);
    if (context.m_skills.Knows(SkillId::MoreWards))
    {
        shape.m_orbCount += SkillDefinition::Get(SkillId::MoreWards).m_effectCount;
    }
    if (context.m_skills.Knows(SkillId::SwiftWards))
    {
        shape.m_radiansPerSecond *= SkillDefinition::Get(SkillId::SwiftWards).m_effectAmount;
    }
    context.m_combat.RaiseWards(shape, context.m_origin);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::CastFrostNova(const SkillDefinition& skill, const AbilityContext& context)
{
    constexpr float KNOCKBACK = 250.f;
    context.m_combat.PerformBurst(context.m_origin, skill.m_effectRadius, GetStrikeDamage(skill, context),
                                  KNOCKBACK, Rgba8::FromHex(0x9FE8FFFF), skill.m_effectSeconds);
}

//-----------------------------------------------------------------------------------------
float SlottedAbilityController::GetStrikeDamage(const SkillDefinition& skill, const AbilityContext& context)
{
    return WeaponDefinition::Get(context.m_weapon).m_damage * skill.m_effectAmount *
           context.m_mastery.GetDamageMultiplier(context.m_weapon) *
           context.m_skills.GetPowerMultiplier(skill.m_id);
}

//-----------------------------------------------------------------------------------------
float SlottedAbilityController::GetCooldownSeconds(const SkillDefinition& skill,
                                                   const SkillBook& skills)
{
    return skill.m_cooldownSeconds / skills.GetPowerMultiplier(skill.m_id);
}
