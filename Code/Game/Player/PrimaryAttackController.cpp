#include "Game/Player/PrimaryAttackController.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Game/Combat/CombatSystem.hpp"
#include "Game/Learning/ActionRecorder.hpp"
#include "Game/Learning/SkillBook.hpp"
#include "Game/Learning/WeaponMastery.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::Tick(const ButtonState& button, float seconds,
                                   const AttackContext& context)
{
    m_cooldownSeconds -= seconds;
    m_secondsSinceLastClick += seconds;
    m_secondsSinceLastAttack += seconds;

    if (button.wasPressed) OnPressed(context);
    if (button.isDown && !button.wasPressed) OnHeld(seconds, context);
    if (button.wasReleased) OnReleased(context);

    if (m_hasBufferedClick && m_cooldownSeconds <= 0.f)
    {
        m_hasBufferedClick = false;
        PerformBasicAttack(context, true);
    }
}

//-----------------------------------------------------------------------------------------
float PrimaryAttackController::GetHeavyChargeFraction() const
{
    return m_isChargingHeavy ? ClampZeroToOne(m_heldSeconds / HEAVY_CHARGE_SECONDS) : 0.f;
}

//-----------------------------------------------------------------------------------------
int PrimaryAttackController::GetComboStep() const
{
    return m_comboStep;
}

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::OnPressed(const AttackContext& context)
{
    context.m_recorder.Record(ActionKind::AttackClicks);
    if (m_secondsSinceLastClick < RAPID_CLICK_WINDOW_SECONDS)
    {
        context.m_recorder.Record(ActionKind::RapidAttackClicks);
    }
    m_secondsSinceLastClick = 0.f;
    m_heldSeconds = 0.f;

    if (m_cooldownSeconds <= 0.f)
    {
        PerformBasicAttack(context, true);
    }
    else
    {
        m_hasBufferedClick = true;
    }
}

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::OnHeld(float seconds, const AttackContext& context)
{
    m_heldSeconds += seconds;
    const bool isHolding = m_heldSeconds > HOLD_STARTS_AFTER_SECONDS;
    if (isHolding) context.m_recorder.Record(ActionKind::AttackHeldSeconds, seconds);

    m_isChargingHeavy = isHolding && context.m_skills.Knows(SkillId::HeavyAttack);
    if (m_isChargingHeavy) return;

    if (isHolding && m_cooldownSeconds <= 0.f)
    {
        PerformBasicAttack(context, false);
    }
}

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::OnReleased(const AttackContext& context)
{
    if (m_isChargingHeavy && m_heldSeconds >= HEAVY_CHARGE_SECONDS)
    {
        PerformHeavyAttack(context);
    }
    m_isChargingHeavy = false;
    m_heldSeconds = 0.f;
}

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::PerformBasicAttack(const AttackContext& context,
                                                 bool canChainCombo)
{
    const WeaponDefinition& weapon = WeaponDefinition::Get(context.m_weapon);

    AttackModifiers modifiers;
    modifiers.damageMultiplier = context.m_mastery.GetDamageMultiplier(context.m_weapon);
    if (canChainCombo)
    {
        ApplyNextComboStep(context, modifiers);
    }
    else
    {
        m_comboStep = 0;
    }

    context.m_combat.PerformAttack(weapon, context.m_origin, context.m_aimDirection, modifiers);
    context.m_mastery.RecordBasicAttack(context.m_weapon);
    m_cooldownSeconds = weapon.m_secondsBetweenAttacks;
    m_secondsSinceLastAttack = 0.f;
}

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::PerformHeavyAttack(const AttackContext& context)
{
    const WeaponDefinition& weapon = WeaponDefinition::Get(context.m_weapon);

    AttackModifiers modifiers;
    modifiers.damageMultiplier = context.m_mastery.GetDamageMultiplier(context.m_weapon) * 2.6f *
                                 context.m_skills.GetPowerMultiplier(SkillId::HeavyAttack);
    modifiers.reachMultiplier = 1.35f;
    modifiers.knockbackMultiplier = 2.5f;
    modifiers.extraProjectiles = weapon.m_attackStyle == AttackStyle::Projectile ? 2 : 0;

    context.m_combat.PerformAttack(weapon, context.m_origin, context.m_aimDirection, modifiers);
    context.m_skills.RecordUse(SkillId::HeavyAttack);
    m_cooldownSeconds = weapon.m_secondsBetweenAttacks;
    m_secondsSinceLastAttack = 0.f;
    m_comboStep = 0;
}

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::ApplyNextComboStep(const AttackContext& context,
                                                 AttackModifiers& modifiers)
{
    const WeaponDefinition& weapon = WeaponDefinition::Get(context.m_weapon);
    const bool isChainAlive =
        m_secondsSinceLastAttack <= weapon.m_secondsBetweenAttacks + COMBO_GRACE_SECONDS;

    int step = isChainAlive ? m_comboStep + 1 : 0;
    if (step == 1 && !context.m_skills.Knows(SkillId::TwoHitCombo)) step = 0;
    if (step == 2 && !context.m_skills.Knows(SkillId::ThreeHitCombo)) step = 0;
    if (step > 2) step = 0;
    m_comboStep = step;

    if (step == 1)
    {
        modifiers.damageMultiplier *= 1.35f * context.m_skills.GetPowerMultiplier(SkillId::TwoHitCombo);
        modifiers.reachMultiplier *= 1.15f;
        context.m_skills.RecordUse(SkillId::TwoHitCombo);
    }
    else if (step == 2)
    {
        modifiers.damageMultiplier *=
            1.9f * context.m_skills.GetPowerMultiplier(SkillId::ThreeHitCombo);
        modifiers.reachMultiplier *= 1.3f;
        modifiers.knockbackMultiplier *= 2.f;
        context.m_skills.RecordUse(SkillId::ThreeHitCombo);
    }
}
