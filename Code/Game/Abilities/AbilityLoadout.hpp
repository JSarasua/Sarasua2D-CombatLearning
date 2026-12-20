#pragma once

#include <array>
#include <optional>

#include "Game/Abilities/AbilitySlot.hpp"
#include "Game/Learning/SkillDefinition.hpp"

//-----------------------------------------------------------------------------------------
// Which slotted ability sits on which button.
//
// The primary attack slot always belongs to the held weapon's basic attack. The movement
// slot (shift) only takes movement abilities, and movement abilities only go there.
//-----------------------------------------------------------------------------------------
class AbilityLoadout
{
public:
    bool TryEquip(SkillId skill, AbilitySlot slot);
    // The skill's preferred slot if it is open, otherwise the first open slot that fits.
    bool TryEquipInOpenSlot(SkillId skill);

    std::optional<SkillId> GetEquipped(AbilitySlot slot) const;
    bool IsEquippedIn(SkillId skill, AbilitySlot slot) const;

    static bool CanHold(AbilitySlot slot, const SkillDefinition& skill);
    static const char* GetKeyLabel(AbilitySlot slot);

private:
    std::array<std::optional<SkillId>, ABILITY_SLOT_COUNT> m_equipped = {};
};
