#include "Game/Learning/ActionRecorder.hpp"

#include <cmath>

//-----------------------------------------------------------------------------------------
void ActionRecorder::Record(ActionKind kind, float amount)
{
    const int index = static_cast<int>(kind);
    m_habitScores[index] += amount;
    m_lifetimeTotals[index] += amount;
}

//-----------------------------------------------------------------------------------------
void ActionRecorder::Update(float seconds)
{
    const float remainingFraction = std::exp2(-seconds / HABIT_HALF_LIFE_SECONDS);
    for (float& score : m_habitScores)
    {
        score *= remainingFraction;
    }
}

//-----------------------------------------------------------------------------------------
float ActionRecorder::GetHabitScore(ActionKind kind) const
{
    return m_habitScores[static_cast<int>(kind)];
}

//-----------------------------------------------------------------------------------------
float ActionRecorder::GetLifetimeTotal(ActionKind kind) const
{
    return m_lifetimeTotals[static_cast<int>(kind)];
}

//-----------------------------------------------------------------------------------------
const char* ActionRecorder::GetActionName(ActionKind kind)
{
    switch (kind)
    {
    case ActionKind::MovingSeconds: return "Moving (s)";
    case ActionKind::SprintingSeconds: return "Sprinting (s)";
    case ActionKind::AttackClicks: return "Attack clicks";
    case ActionKind::RapidAttackClicks: return "Rapid clicks";
    case ActionKind::AttackHeldSeconds: return "Attack held (s)";
    case ActionKind::AttacksWhileMoving: return "Attacks on the move";
    case ActionKind::SurroundedSeconds: return "Surrounded (s)";
    case ActionKind::DamageTaken: return "Damage taken";
    case ActionKind::WeaponSwaps: return "Weapon swaps";
    case ActionKind::Count: break;
    }
    return "?";
}
