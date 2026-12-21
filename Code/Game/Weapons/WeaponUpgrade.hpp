#pragma once

#include <optional>

#include "Game/Combat/AttackModifiers.hpp"
#include "Game/Weapons/WeaponKind.hpp"

enum class WeaponUpgradeId : int
{
    RicochetBow,
    BlastBow,
    Lance,
    WhirlingGreatsword,
    TwinDaggers,
    HookedBlade,
    StormStaff,
    FrostStaff,
    Count
};

constexpr int WEAPON_UPGRADE_COUNT = static_cast<int>(WeaponUpgradeId::Count);

//-----------------------------------------------------------------------------------------
// A better version of one weapon, found during a run, that changes how its basic attack
// works. A player carries one upgrade at a time. All of them live in one table in
// WeaponUpgrade.cpp.
//-----------------------------------------------------------------------------------------
struct WeaponUpgrade
{
    static const WeaponUpgrade& Get(WeaponUpgradeId id);

    WeaponUpgradeId m_id = WeaponUpgradeId::RicochetBow;
    WeaponKind m_weapon = WeaponKind::Bow;
    const char* m_name = "";
    const char* m_description = "";
    // Applied to every basic attack.
    AttackModifiers m_basicAttack;
    // Holding the attack button spins the weapon around you instead of swinging again.
    bool m_spinsWhileHeld = false;
};
