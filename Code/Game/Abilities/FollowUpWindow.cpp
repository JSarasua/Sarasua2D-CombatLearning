#include "Game/Abilities/FollowUpWindow.hpp"

#include "Game/Learning/ActionRecorder.hpp"
#include "Game/Learning/SkillBook.hpp"

//-----------------------------------------------------------------------------------------
void FollowUpWindow::Open(SkillEffect movement, float movementSeconds)
{
    m_movement = movement;
    m_secondsLeft = movementSeconds + SECONDS_AFTER_MOVEMENT;
}

//-----------------------------------------------------------------------------------------
void FollowUpWindow::Tick(float seconds)
{
    if (!m_movement) return;
    m_secondsLeft -= seconds;
    if (m_secondsLeft <= 0.f) m_movement.reset();
}

//-----------------------------------------------------------------------------------------
AttackModifiers FollowUpWindow::TakeForAttack(ActionRecorder& recorder, SkillBook& skills)
{
    if (!m_movement) return {};

    const bool isDash = *m_movement == SkillEffect::Dash;
    m_movement.reset();
    recorder.Record(isDash ? ActionKind::AttacksRightAfterDash : ActionKind::AttacksRightAfterRoll);

    const SkillId followUp = isDash ? SkillId::DashStrike : SkillId::RollStrike;
    if (!skills.Knows(followUp)) return {};

    skills.RecordUse(followUp);
    AttackModifiers modifiers = SkillDefinition::Get(followUp).m_attack;
    modifiers.damageMultiplier *= skills.GetPowerMultiplier(followUp);
    return modifiers;
}

//-----------------------------------------------------------------------------------------
std::optional<SkillEffect> FollowUpWindow::GetOpenMovement() const
{
    return m_movement;
}
