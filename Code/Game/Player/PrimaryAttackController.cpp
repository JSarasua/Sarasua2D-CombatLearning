#include "Game/Player/PrimaryAttackController.hpp"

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
    if (!button.isDown) m_heldSeconds = 0.f;

    if (m_hasBufferedClick && m_cooldownSeconds <= 0.f)
    {
        m_hasBufferedClick = false;
        PerformBasicAttack(context);
    }
}

//-----------------------------------------------------------------------------------------
int PrimaryAttackController::GetComboStep() const
{
    return m_comboStep;
}

//-----------------------------------------------------------------------------------------
Rgba8 PrimaryAttackController::GetComboStepColor(int comboStep)
{
    if (comboStep == 1) return Rgba8::FromHex(0xFFD54AFF);
    if (comboStep == 2) return Rgba8::FromHex(0xFF5A3CFF);
    return Rgba8::WHITE;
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
        PerformBasicAttack(context);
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
    if (m_heldSeconds <= HOLD_STARTS_AFTER_SECONDS) return;

    context.m_recorder.Record(ActionKind::AttackHeldSeconds, seconds);
    if (m_cooldownSeconds <= 0.f) PerformBasicAttack(context);
}

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::PerformBasicAttack(const AttackContext& context)
{
    const WeaponDefinition& weapon = WeaponDefinition::Get(context.m_weapon);

    AttackModifiers modifiers;
    modifiers.damageMultiplier = context.m_mastery.GetDamageMultiplier(context.m_weapon);
    ApplyNextComboStep(context, modifiers);

    context.m_combat.PerformAttack(weapon, context.m_origin, context.m_aimDirection, modifiers);
    context.m_mastery.RecordBasicAttack(context.m_weapon);
    if (context.m_isMoving) context.m_recorder.Record(ActionKind::AttacksWhileMoving);

    m_cooldownSeconds = weapon.m_secondsBetweenAttacks;
    m_secondsSinceLastAttack = 0.f;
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
        modifiers.damageMultiplier *=
            1.35f * context.m_skills.GetPowerMultiplier(SkillId::TwoHitCombo);
        modifiers.reachMultiplier *= 1.15f;
        modifiers.color = GetComboStepColor(step);
        context.m_skills.RecordUse(SkillId::TwoHitCombo);
    }
    else if (step == 2)
    {
        modifiers.damageMultiplier *=
            1.9f * context.m_skills.GetPowerMultiplier(SkillId::ThreeHitCombo);
        modifiers.reachMultiplier *= 1.3f;
        modifiers.knockbackMultiplier *= 2.f;
        modifiers.color = GetComboStepColor(step);
        context.m_skills.RecordUse(SkillId::ThreeHitCombo);
    }
}
