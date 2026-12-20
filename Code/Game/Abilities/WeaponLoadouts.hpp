#pragma once

#include <array>

#include "Game/Abilities/AbilityLoadout.hpp"

//-----------------------------------------------------------------------------------------
// One loadout per weapon, so each weapon keeps its own buttons when you scroll to it. The
// movement slot is the exception: it is the same for every weapon.
//-----------------------------------------------------------------------------------------
class WeaponLoadouts
{
public:
    WeaponLoadouts();

    const AbilityLoadout& Get(WeaponKind weapon) const;

    bool TryEquip(WeaponKind weapon, SkillId skill, AbilitySlot slot);
    void Unequip(WeaponKind weapon, AbilitySlot slot);

    // Puts a skill just learned into an open slot of every loadout that can take it.
    void EquipNewlyLearned(SkillId skill);

private:
    std::array<AbilityLoadout, WEAPON_KIND_COUNT> m_loadouts;
};
