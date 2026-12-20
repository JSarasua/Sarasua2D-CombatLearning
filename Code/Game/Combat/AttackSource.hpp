#pragma once

// Where a hit came from. The player's habits and rewards care: basic-attack hits shorten
// ability cooldowns, and ward hits teach ward traits.
enum class AttackSource : int
{
    BasicAttack,
    Ability,
    Wards,
    Wave,
    Count
};

constexpr int ATTACK_SOURCE_COUNT = static_cast<int>(AttackSource::Count);
