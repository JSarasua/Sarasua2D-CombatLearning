#include "Game/Abilities/WeaponLoadouts.hpp"

//-----------------------------------------------------------------------------------------
WeaponLoadouts::WeaponLoadouts()
{
    for (int index = 0; index < WEAPON_KIND_COUNT; ++index)
    {
        m_loadouts[index] = AbilityLoadout(static_cast<WeaponKind>(index));
    }
}

//-----------------------------------------------------------------------------------------
const AbilityLoadout& WeaponLoadouts::Get(WeaponKind weapon) const
{
    return m_loadouts[static_cast<int>(weapon)];
}

//-----------------------------------------------------------------------------------------
bool WeaponLoadouts::TryEquip(WeaponKind weapon, SkillId skill, AbilitySlot slot)
{
    if (slot != AbilitySlot::Movement) return m_loadouts[static_cast<int>(weapon)].TryEquip(skill, slot);

    bool hasEquipped = false;
    for (AbilityLoadout& loadout : m_loadouts)
    {
        hasEquipped = loadout.TryEquip(skill, slot) || hasEquipped;
    }
    return hasEquipped;
}

//-----------------------------------------------------------------------------------------
void WeaponLoadouts::Unequip(WeaponKind weapon, AbilitySlot slot)
{
    if (slot != AbilitySlot::Movement)
    {
        m_loadouts[static_cast<int>(weapon)].Unequip(slot);
        return;
    }
    for (AbilityLoadout& loadout : m_loadouts)
    {
        loadout.Unequip(slot);
    }
}

//-----------------------------------------------------------------------------------------
void WeaponLoadouts::EquipNewlyLearned(SkillId skill)
{
    for (AbilityLoadout& loadout : m_loadouts)
    {
        loadout.TryEquipInOpenSlot(skill);
    }
}
