#include "Game/Learning/ActionRecorder.hpp"

#include <cmath>

#include "Engine/Math/DeterministicMath.hpp"

//-----------------------------------------------------------------------------------------
void ActionRecorder::Record(ActionKind kind, float amount, std::optional<WeaponKind> weapon)
{
    const int actionIndex = static_cast<int>(kind);
    m_habitScores[actionIndex][ANY_WEAPON_INDEX] += amount;
    m_lifetimeTotals[actionIndex][ANY_WEAPON_INDEX] += amount;
    if (!weapon) return;

    const int weaponIndex = GetWeaponIndex(weapon);
    m_habitScores[actionIndex][weaponIndex] += amount;
    m_lifetimeTotals[actionIndex][weaponIndex] += amount;
}

//-----------------------------------------------------------------------------------------
void ActionRecorder::Update(float seconds)
{
    const float remainingFraction = DeterministicMath::Exp2(-seconds / HABIT_HALF_LIFE_SECONDS);
    for (PerWeaponScores& scores : m_habitScores)
    {
        for (float& score : scores)
        {
            score *= remainingFraction;
        }
    }
}

//-----------------------------------------------------------------------------------------
float ActionRecorder::GetHabitScore(ActionKind kind, std::optional<WeaponKind> weapon) const
{
    return m_habitScores[static_cast<int>(kind)][GetWeaponIndex(weapon)];
}

//-----------------------------------------------------------------------------------------
float ActionRecorder::GetLifetimeTotal(ActionKind kind, std::optional<WeaponKind> weapon) const
{
    return m_lifetimeTotals[static_cast<int>(kind)][GetWeaponIndex(weapon)];
}

//-----------------------------------------------------------------------------------------
const char* ActionRecorder::GetActionName(ActionKind kind)
{
    switch (kind)
    {
    case ActionKind::MovingSeconds: return "Moving (s)";
    case ActionKind::AttackClicks: return "Attack clicks";
    case ActionKind::ChainedAttacksStanding: return "Chained attacks, standing";
    case ActionKind::ChainedAttacksMoving: return "Chained attacks, moving";
    case ActionKind::AttackHeldSeconds: return "Attack held (s)";
    case ActionKind::AttacksWhileMoving: return "Attacks on the move";
    case ActionKind::AttacksRightAfterDash: return "Attacks right after a dash";
    case ActionKind::AttacksRightAfterRoll: return "Attacks right after a roll";
    case ActionKind::SurroundedSeconds: return "Surrounded (s)";
    case ActionKind::DamageTaken: return "Damage taken";
    case ActionKind::WeaponSwaps: return "Weapon swaps";
    case ActionKind::LockpickingSeconds: return "Picking locks (s)";
    case ActionKind::ForcingSeconds: return "Forcing walls (s)";
    case ActionKind::HeavyAttacks: return "Heavy attacks";
    case ActionKind::CloseCallSeconds: return "Enemy at arm's length (s)";
    case ActionKind::WardHits: return "Ward hits";
    case ActionKind::MovingWithWardsSeconds: return "Moving with wards up (s)";
    case ActionKind::HitsWhileShielded: return "Hits on your shield";
    case ActionKind::CrowdedWaves: return "Shockwaves through a crowd";
    case ActionKind::Count: break;
    }
    return "?";
}

//-----------------------------------------------------------------------------------------
int ActionRecorder::GetWeaponIndex(std::optional<WeaponKind> weapon)
{
    return weapon ? static_cast<int>(*weapon) : ANY_WEAPON_INDEX;
}
