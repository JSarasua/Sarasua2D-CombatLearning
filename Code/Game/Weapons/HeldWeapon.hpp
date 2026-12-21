#pragma once

#include <optional>

#include "Game/Combat/AttackModifiers.hpp"
#include "Game/Weapons/WeaponKind.hpp"
#include "Game/Weapons/WeaponUpgrade.hpp"

struct WeaponDefinition;

//-----------------------------------------------------------------------------------------
// The one weapon a player carries for a whole run, and the upgrade it has, if any. An
// upgrade changes how the basic attack works; taking a new one replaces the old.
//-----------------------------------------------------------------------------------------
class HeldWeapon
{
public:
    explicit HeldWeapon(WeaponKind kind);

    WeaponKind GetKind() const;
    const WeaponDefinition& GetDefinition() const;
    std::optional<WeaponUpgradeId> GetUpgrade() const;
    // The upgrade's name if it has one, otherwise the weapon's.
    const char* GetName() const;

    // An upgrade for this kind of weapon that it does not already have.
    bool CanTake(WeaponUpgradeId upgrade) const;
    // Returns the upgrade it replaced, if any.
    std::optional<WeaponUpgradeId> Take(WeaponUpgradeId upgrade);

    AttackModifiers GetBasicAttackModifiers() const;
    bool SpinsWhileHeld() const;

private:
    WeaponKind m_kind = WeaponKind::Greatsword;
    std::optional<WeaponUpgradeId> m_upgrade;
};
