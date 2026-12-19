#pragma once

#include <array>

#include "Game/Weapons/WeaponKind.hpp"

//-----------------------------------------------------------------------------------------
// How practised the player is with each weapon's basic attack. Each basic attack counts as
// one use, and level raises that weapon's damage.
//-----------------------------------------------------------------------------------------
class WeaponMastery
{
public:
    void RecordBasicAttack(WeaponKind weapon);

    int GetUseCount(WeaponKind weapon) const;
    int GetLevel(WeaponKind weapon) const;
    float GetDamageMultiplier(WeaponKind weapon) const;

private:
    std::array<int, WEAPON_KIND_COUNT> m_basicAttackCounts = {};
};
