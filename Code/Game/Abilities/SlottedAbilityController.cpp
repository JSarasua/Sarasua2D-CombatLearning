#include "Game/Abilities/SlottedAbilityController.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Game/Abilities/FollowUpWindow.hpp"
#include "Game/Combat/CombatSystem.hpp"
#include "Game/Input/PlayerCommand.hpp"
#include "Game/Learning/ActionRecorder.hpp"
#include "Game/Learning/SkillBook.hpp"
#include "Game/Learning/WeaponMastery.hpp"
#include "Game/Player/RotationResources.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
SlottedAbilityController::SlottedAbilityController(CombatStyle style)
    : m_hasGlobalCooldown(style == CombatStyle::Rotation)
{
}

//-----------------------------------------------------------------------------------------
AbilityResults SlottedAbilityController::Tick(const PlayerCommand& command, float seconds,
                                              const AbilityContext& context)
{
    for (float& cooldown : m_cooldownSeconds)
    {
        cooldown = Max(0.f, cooldown - seconds);
    }
    m_globalCooldownSeconds = Max(0.f, m_globalCooldownSeconds - seconds);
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
    TickCast(seconds, context, results);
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
void SlottedAbilityController::ResetCooldown(SkillId skill)
{
    m_cooldownSeconds[static_cast<int>(skill)] = 0.f;
}

//-----------------------------------------------------------------------------------------
bool SlottedAbilityController::IsUsable(SkillId skill, const RotationResources& rotation) const
{
    const SkillDefinition& definition = SkillDefinition::Get(skill);
    if (m_cooldownSeconds[static_cast<int>(skill)] > 0.f) return false;
    if (IsOnGlobalCooldown(definition) && m_globalCooldownSeconds > 0.f) return false;
    if (m_cast && !IsMovementAbility(definition)) return false;
    if (definition.m_spendsMomentum && rotation.GetMomentum() <= 0) return false;
    if (definition.m_needsOpportunity && !rotation.HasOpportunity()) return false;
    return true;
}

//-----------------------------------------------------------------------------------------
float SlottedAbilityController::GetCooldownFraction(SkillId skill) const
{
    const int index = static_cast<int>(skill);
    const float ownFraction = m_fullCooldownSeconds[index] > 0.f ? m_cooldownSeconds[index] / m_fullCooldownSeconds[index] : 0.f;
    const float globalFraction = IsOnGlobalCooldown(SkillDefinition::Get(skill))
                                     ? m_globalCooldownSeconds / m_fullGlobalCooldownSeconds
                                     : 0.f;
    return ClampZeroToOne(Max(ownFraction, globalFraction));
}

//-----------------------------------------------------------------------------------------
bool SlottedAbilityController::IsCasting() const
{
    return m_cast.has_value();
}

//-----------------------------------------------------------------------------------------
std::optional<SkillId> SlottedAbilityController::GetCastingSkill() const
{
    if (!m_cast) return std::nullopt;
    return m_cast->m_skill;
}

//-----------------------------------------------------------------------------------------
float SlottedAbilityController::GetCastFraction() const
{
    if (!m_cast) return 0.f;
    return ClampZeroToOne(m_cast->m_elapsedSeconds / SkillDefinition::Get(m_cast->m_skill).m_castSeconds);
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
bool SlottedAbilityController::IsUntouchable() const
{
    if (!m_movementBurst) return false;
    const SkillEffect effect = m_movementBurst->m_effect;
    return effect == SkillEffect::Roll || effect == SkillEffect::LeapSlam || effect == SkillEffect::BladeRush;
}

//-----------------------------------------------------------------------------------------
bool SlottedAbilityController::IsSpinning() const
{
    return m_spinningSlot.has_value();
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
    const bool isReady = IsUsable(*skill, context.m_rotation);

    if (definition.m_effect == SkillEffect::Whirlwind)
    {
        if (button.wasPressed && isReady && !m_spinningSlot) StartSpin(definition, slot, context);
        TickSpin(slot, *skill, button, context);
        return;
    }
    if (definition.m_castSeconds > 0.f)
    {
        if (button.wasPressed && isReady && !m_chargingSlot) StartCast(*skill, slot, context);
        return;
    }
    if (definition.m_chargeSeconds <= 0.f)
    {
        if (button.wasPressed && isReady)
        {
            if (IsMovementAbility(definition)) m_cast.reset();
            Activate(*skill, context, results);
        }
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
    // A full charge fires at once; letting go early wastes it.
    if (button.isDown) m_chargedSeconds += seconds;
    const bool isFullyCharged = m_chargedSeconds >= definition.m_chargeSeconds;
    if (isFullyCharged) Activate(*skill, context, results);
    if (isFullyCharged || button.wasReleased || !button.isDown)
    {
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
    const CombatSystem::CreditScope credit(context.m_combat, DamageCredit{context.m_weapon, skill});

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
    case SkillEffect::CallMeteor:
        CallDownMeteor(definition, context);
        break;
    case SkillEffect::LeapSlam:
        LeapAndSlam(definition, context);
        break;
    case SkillEffect::BladeRush:
        RushThrough(definition, context);
        break;
    case SkillEffect::Whirlwind:
        return;
    case SkillEffect::BattleFury:
        context.m_rotation.StartFury(definition.m_effectSeconds);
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

    context.m_rotation.GainMomentum(definition.m_momentumGained);
    if (definition.m_needsOpportunity)
    {
        context.m_rotation.ConsumeOpportunity();
        ResetCooldown(SkillId::PowerStrike);
    }

    StartCooldown(definition, context.m_skills);
    // A cast's global cooldown began when the cast did.
    if (definition.m_castSeconds <= 0.f) StartGlobalCooldown(definition, context);
    context.m_skills.RecordUse(skill);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::StartCast(SkillId skill, AbilitySlot slot, const AbilityContext& context)
{
    m_cast = Cast{skill, slot, 0.f};
    StartGlobalCooldown(SkillDefinition::Get(skill), context);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::TickCast(float seconds, const AbilityContext& context, AbilityResults& results)
{
    if (!m_cast) return;
    // Swapping to a weapon without it, or taking it off the button, ends the cast.
    if (context.m_loadout.GetEquipped(m_cast->m_slot) != m_cast->m_skill)
    {
        m_cast.reset();
        return;
    }

    m_cast->m_elapsedSeconds += seconds;
    if (m_cast->m_elapsedSeconds < SkillDefinition::Get(m_cast->m_skill).m_castSeconds) return;
    const SkillId skill = m_cast->m_skill;
    m_cast.reset();
    Activate(skill, context, results);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::StartGlobalCooldown(const SkillDefinition& skill, const AbilityContext& context)
{
    if (!IsOnGlobalCooldown(skill)) return;
    // Fury's haste shortens it, as it does everything else.
    m_fullGlobalCooldownSeconds = GLOBAL_COOLDOWN_SECONDS * context.m_rotation.GetAttackCooldownMultiplier();
    m_globalCooldownSeconds = m_fullGlobalCooldownSeconds;
}

//-----------------------------------------------------------------------------------------
bool SlottedAbilityController::IsOnGlobalCooldown(const SkillDefinition& skill) const
{
    return m_hasGlobalCooldown && !IsMovementAbility(skill);
}

//-----------------------------------------------------------------------------------------
bool SlottedAbilityController::IsMovementAbility(const SkillDefinition& skill)
{
    return skill.m_effect == SkillEffect::Dash || skill.m_effect == SkillEffect::Roll;
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::StartCooldown(const SkillDefinition& skill, const SkillBook& skills)
{
    const int index = static_cast<int>(skill.m_id);
    m_fullCooldownSeconds[index] = GetCooldownSeconds(skill, skills);
    m_cooldownSeconds[index] = m_fullCooldownSeconds[index];
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::StartSpin(const SkillDefinition& skill, AbilitySlot slot,
                                         const AbilityContext& context)
{
    const CombatSystem::CreditScope credit(context.m_combat, DamageCredit{context.m_weapon, skill.m_id});
    constexpr float MELEE_REACH_MULTIPLIER = 1.1f;
    constexpr float KNOCKBACK = 140.f;
    constexpr float RANGED_DAMAGE_MULTIPLIER = 0.6f;

    const WeaponDefinition& weapon = WeaponDefinition::Get(context.m_weapon);
    SpinAttack::Shape shape;
    shape.m_isRanged = weapon.m_attackStyle == AttackStyle::Projectile;
    shape.m_radius = weapon.m_reach * MELEE_REACH_MULTIPLIER;
    shape.m_damage = GetStrikeDamage(skill, context);
    shape.m_knockback = KNOCKBACK;
    shape.m_seconds = skill.m_effectSeconds;
    shape.m_color = weapon.m_color;

    AttackModifiers shots;
    shots.damageMultiplier = skill.m_effectAmount * RANGED_DAMAGE_MULTIPLIER *
                             context.m_mastery.GetDamageMultiplier(context.m_weapon) *
                             context.m_skills.GetPowerMultiplier(skill.m_id);
    context.m_combat.StartSpin(shape, context.m_origin, weapon, shots);
    m_spinningSlot = slot;
    StartGlobalCooldown(skill, context);
    context.m_skills.RecordUse(skill.m_id);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::TickSpin(AbilitySlot slot, SkillId skill, const ButtonState& button,
                                        const AbilityContext& context)
{
    if (m_spinningSlot != slot) return;
    const bool hasRunOut = !context.m_combat.IsSpinning();
    if (button.isDown && !hasRunOut) return;

    context.m_combat.StopSpin();
    m_spinningSlot.reset();
    StartCooldown(SkillDefinition::Get(skill), context.m_skills);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::StartMovementBurst(const SkillDefinition& skill,
                                                  const AbilityContext& context)
{
    const Vec2 direction = context.m_moveDirection != Vec2::ZERO ? context.m_moveDirection
                                                                 : context.m_aimDirection;
    StartMovementBurst(skill.m_effect, direction.GetNormalized() * context.m_walkSpeed * skill.m_effectAmount,
                       skill.m_effectSeconds);
    context.m_followUp.Open(skill.m_effect, skill.m_effectSeconds);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::StartMovementBurst(SkillEffect effect, const Vec2& velocity, float seconds)
{
    MovementBurst burst;
    burst.m_effect = effect;
    burst.m_velocity = velocity;
    burst.m_secondsLeft = seconds;
    m_movementBurst = burst;
}

//-----------------------------------------------------------------------------------------
Vec2 SlottedAbilityController::GetTargetInRange(const SkillDefinition& skill, const AbilityContext& context)
{
    const Vec2 toAim = context.m_aimPoint - context.m_origin;
    if (toAim.GetLength() <= skill.m_effectRange) return context.m_aimPoint;
    return context.m_origin + toAim.GetNormalized() * skill.m_effectRange;
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::CallDownMeteor(const SkillDefinition& skill, const AbilityContext& context)
{
    constexpr float KNOCKBACK = 500.f;
    DelayedBlast::Shape shape;
    shape.m_target = GetTargetInRange(skill, context);
    shape.m_radius = skill.m_effectRadius;
    shape.m_damage = GetStrikeDamage(skill, context);
    shape.m_knockback = KNOCKBACK;
    shape.m_delaySeconds = skill.m_effectSeconds;
    shape.m_isFallingFromAbove = true;
    shape.m_color = Rgba8::FromHex(0xFF8A3DFF);
    context.m_combat.CallDownBlast(shape);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::LeapAndSlam(const SkillDefinition& skill, const AbilityContext& context)
{
    constexpr float KNOCKBACK = 260.f;
    constexpr float STUN_SECONDS = 1.f;

    const Vec2 landing = GetTargetInRange(skill, context);
    StartMovementBurst(SkillEffect::LeapSlam, (landing - context.m_origin) / skill.m_effectSeconds,
                       skill.m_effectSeconds);

    DelayedBlast::Shape shape;
    shape.m_target = landing;
    shape.m_radius = skill.m_effectRadius;
    shape.m_damage = GetStrikeDamage(skill, context);
    shape.m_knockback = KNOCKBACK;
    shape.m_delaySeconds = skill.m_effectSeconds;
    shape.m_slowFraction = 1.f;
    shape.m_slowSeconds = STUN_SECONDS;
    shape.m_color = WeaponDefinition::Get(context.m_weapon).m_color;
    context.m_combat.CallDownBlast(shape);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::RushThrough(const SkillDefinition& skill, const AbilityContext& context)
{
    constexpr float OVERSHOOT = 40.f;
    constexpr float KNOCKBACK = 120.f;

    const float speed = skill.m_effectRange / skill.m_effectSeconds;
    StartMovementBurst(SkillEffect::BladeRush, context.m_aimDirection * speed, skill.m_effectSeconds);

    TravellingWave::Launch cut;
    cut.m_origin = context.m_origin;
    cut.m_direction = context.m_aimDirection;
    cut.m_startWidth = skill.m_effectWidth;
    cut.m_endWidth = skill.m_effectWidth;
    cut.m_speed = speed;
    cut.m_range = skill.m_effectRange + OVERSHOOT;
    cut.m_damage = GetStrikeDamage(skill, context);
    cut.m_knockback = KNOCKBACK;
    cut.m_color = WeaponDefinition::Get(context.m_weapon).m_color;
    context.m_combat.LaunchWave(cut);
}

//-----------------------------------------------------------------------------------------
void SlottedAbilityController::PerformWeaponAttack(const SkillDefinition& skill,
                                                   const AbilityContext& context)
{
    AttackModifiers modifiers = skill.m_attack;
    modifiers.damageMultiplier *= context.m_mastery.GetDamageMultiplier(context.m_weapon) *
                                  context.m_skills.GetPowerMultiplier(skill.m_id) *
                                  context.m_rotation.GetDamageMultiplier();
    if (skill.m_spendsMomentum)
    {
        const int momentum = context.m_rotation.SpendAllMomentum();
        modifiers.damageMultiplier *= 1.f + skill.m_effectAmount * static_cast<float>(momentum);
        if (momentum >= RotationResources::MAX_MOMENTUM) modifiers.arcRadians = TWO_PI * 0.75f;
    }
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
    constexpr float FROST_SLOW_FRACTION = 0.55f;
    context.m_combat.PerformBurst(context.m_origin, skill.m_effectRadius, GetStrikeDamage(skill, context),
                                  KNOCKBACK, Rgba8::FromHex(0x9FE8FFFF), FROST_SLOW_FRACTION, skill.m_effectSeconds);
}

//-----------------------------------------------------------------------------------------
float SlottedAbilityController::GetStrikeDamage(const SkillDefinition& skill, const AbilityContext& context)
{
    return WeaponDefinition::Get(context.m_weapon).m_damage * skill.m_effectAmount *
           context.m_mastery.GetDamageMultiplier(context.m_weapon) *
           context.m_skills.GetPowerMultiplier(skill.m_id) * context.m_rotation.GetDamageMultiplier();
}

//-----------------------------------------------------------------------------------------
float SlottedAbilityController::GetCooldownSeconds(const SkillDefinition& skill,
                                                   const SkillBook& skills)
{
    return skill.m_cooldownSeconds / skills.GetPowerMultiplier(skill.m_id);
}
