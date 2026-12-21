#pragma once

#include <optional>

#include "Game/Abilities/AbilitySlot.hpp"
#include "Game/Learning/SkillDefinition.hpp"

// A request to put a skill on a button of the held weapon, or to empty it.
struct LoadoutChange
{
    AbilitySlot m_slot = AbilitySlot::SecondaryAttack;
    std::optional<SkillId> m_skill;
};
