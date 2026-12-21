#pragma once

#include <array>
#include <optional>

#include "Game/Abilities/AbilitySlot.hpp"
#include "Game/Learning/SkillDefinition.hpp"

//-----------------------------------------------------------------------------------------
// Which slotted ability sits on which button while one weapon is held.
//
// The primary attack slot always belongs to the weapon's basic attack. The movement slot
// (shift) only takes movement abilities, and movement abilities only go there. A skill that
// belongs to a weapon only goes in that weapon's loadout.
//-----------------------------------------------------------------------------------------
class AbilityLoadout
{
public:
    AbilityLoadout() = default;
    explicit AbilityLoadout(WeaponKind weapon);

    bool TryEquip(SkillId skill, AbilitySlot slot);
    // The skill's preferred slot if it is open, otherwise the first open slot that fits.
    bool TryEquipInOpenSlot(SkillId skill);
    void Unequip(AbilitySlot slot);

    std::optional<SkillId> GetEquipped(AbilitySlot slot) const;
    bool IsEquippedIn(SkillId skill, AbilitySlot slot) const;
    std::optional<AbilitySlot> FindSlotOf(SkillId skill) const;
    bool CanHold(AbilitySlot slot, const SkillDefinition& skill) const;

    static const char* GetKeyLabel(AbilitySlot slot);

private:
    WeaponKind m_weapon = WeaponKind::Greatsword;
    std::array<std::optional<SkillId>, ABILITY_SLOT_COUNT> m_equipped = {};
};
