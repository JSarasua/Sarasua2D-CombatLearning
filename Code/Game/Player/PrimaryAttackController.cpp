#include "Game/Player/PrimaryAttackController.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Game/Abilities/FollowUpWindow.hpp"
#include "Game/Combat/CombatSystem.hpp"
#include "Game/Learning/ActionRecorder.hpp"
#include "Game/Learning/SkillBook.hpp"
#include "Game/Learning/WeaponMastery.hpp"
#include "Game/Player/RotationResources.hpp"
#include "Game/Weapons/HeldWeapon.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::Tick(const ButtonState& button, float seconds,
                                   const AttackContext& context)
{
    m_cooldownSeconds -= seconds;
    m_secondsSinceLastAttack += seconds;
    m_spinCooldownSeconds -= seconds;

    if (m_isSpinning)
    {
        TickSpin(button, seconds, context);
        return;
    }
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
bool PrimaryAttackController::IsSpinning() const
{
    return m_isSpinning;
}

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::OnPressed(const AttackContext& context)
{
    context.m_recorder.Record(ActionKind::AttackClicks, 1.f, context.m_weapon);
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

    context.m_recorder.Record(ActionKind::AttackHeldSeconds, seconds, context.m_weapon);
    if (context.m_heldWeapon.SpinsWhileHeld())
    {
        if (m_spinCooldownSeconds <= 0.f) StartSpin(context);
        return;
    }
    if (m_cooldownSeconds <= 0.f) PerformBasicAttack(context);
}

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::PerformBasicAttack(const AttackContext& context)
{
    const WeaponDefinition& weapon = WeaponDefinition::Get(context.m_weapon);

    AttackModifiers modifiers;
    modifiers.damageMultiplier = context.m_mastery.GetDamageMultiplier(context.m_weapon) *
                                 context.m_rotation.GetDamageMultiplier();
    modifiers.cooldownMultiplier = context.m_rotation.GetAttackCooldownMultiplier();
    modifiers = modifiers.CombinedWith(context.m_heldWeapon.GetBasicAttackModifiers())
                    .CombinedWith(TakeNextComboStep(context))
                    .CombinedWith(context.m_followUp.TakeForAttack(context.m_recorder,
                                                                   context.m_skills));

    // A combo's hits after the first are the combo's; everything else is the weapon's.
    const CombatSystem::CreditScope credit(context.m_combat, DamageCredit{context.m_weapon, m_creditedCombo});
    context.m_combat.PerformAttack(weapon, context.m_origin, context.m_aimDirection, modifiers,
                                   AttackSource::BasicAttack);
    context.m_mastery.RecordBasicAttack(context.m_weapon);
    if (context.m_isMoving) context.m_recorder.Record(ActionKind::AttacksWhileMoving);

    m_lastCooldownSeconds = weapon.m_secondsBetweenAttacks * modifiers.cooldownMultiplier;
    m_cooldownSeconds = m_lastCooldownSeconds;
    m_secondsSinceLastAttack = 0.f;
}

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::StartSpin(const AttackContext& context)
{
    const WeaponDefinition& weapon = context.m_heldWeapon.GetDefinition();
    SpinAttack::Shape shape;
    shape.m_radius = weapon.m_reach * SPIN_REACH_MULTIPLIER;
    shape.m_damage = weapon.m_damage * SPIN_DAMAGE_FRACTION * context.m_mastery.GetDamageMultiplier(context.m_weapon) *
                     context.m_rotation.GetDamageMultiplier();
    shape.m_knockback = SPIN_KNOCKBACK;
    shape.m_seconds = SPIN_SECONDS;
    shape.m_color = weapon.m_color;

    const CombatSystem::CreditScope credit(context.m_combat, DamageCredit{context.m_weapon, std::nullopt});
    context.m_combat.StartSpin(shape, context.m_origin, weapon, AttackModifiers());
    context.m_mastery.RecordBasicAttack(context.m_weapon);
    m_isSpinning = true;
}

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::TickSpin(const ButtonState& button, float seconds, const AttackContext& context)
{
    context.m_recorder.Record(ActionKind::AttackHeldSeconds, seconds, context.m_weapon);
    if (!button.isDown) context.m_combat.StopSpin();
    if (context.m_combat.IsSpinning()) return;

    m_isSpinning = false;
    m_heldSeconds = 0.f;
    m_spinCooldownSeconds = SPIN_COOLDOWN_SECONDS;
}

//-----------------------------------------------------------------------------------------
AttackModifiers PrimaryAttackController::TakeNextComboStep(const AttackContext& context)
{
    const bool isChainAlive = m_chainWeapon == context.m_weapon &&
                              m_secondsSinceLastAttack <= m_lastCooldownSeconds + COMBO_GRACE_SECONDS;
    m_creditedCombo.reset();
    if (!isChainAlive)
    {
        StartNewChain(context);
        return {};
    }

    const ActionKind chainAction = m_chainStance == ComboStance::Standing
                                       ? ActionKind::ChainedAttacksStanding
                                       : ActionKind::ChainedAttacksMoving;
    context.m_recorder.Record(chainAction, 1.f, context.m_weapon);

    const std::optional<SkillId> combo = SkillDefinition::FindCombo(context.m_weapon, m_chainStance);
    if (!combo || !context.m_skills.Knows(*combo))
    {
        m_comboStep = 0;
        return {};
    }

    const int nextStep = m_comboStep + 1;
    if (nextStep > GetUnlockedComboSteps(*combo, context.m_skills))
    {
        StartNewChain(context);
        return {};
    }

    m_comboStep = nextStep;
    m_creditedCombo = combo;
    context.m_skills.RecordUse(*combo);
    AttackModifiers modifiers = SkillDefinition::Get(*combo).m_comboFollowUps[nextStep - 1];
    modifiers.damageMultiplier *= context.m_skills.GetPowerMultiplier(*combo);
    return modifiers;
}

//-----------------------------------------------------------------------------------------
void PrimaryAttackController::StartNewChain(const AttackContext& context)
{
    m_comboStep = 0;
    m_chainWeapon = context.m_weapon;
    m_chainStance = context.m_isMoving ? ComboStance::Moving : ComboStance::Standing;
}

//-----------------------------------------------------------------------------------------
int PrimaryAttackController::GetUnlockedComboSteps(SkillId combo, const SkillBook& skills)
{
    const int stepCount = static_cast<int>(SkillDefinition::Get(combo).m_comboFollowUps.size());
    return Min(skills.GetLevel(combo), stepCount);
}
