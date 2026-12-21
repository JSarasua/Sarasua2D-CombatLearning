#pragma once

#include <optional>

#include "Game/Learning/SkillDefinition.hpp"
#include "Game/Weapons/WeaponKind.hpp"

//-----------------------------------------------------------------------------------------
// Who gets the credit for an attack's damage: a skill, or, with none, the basic attack of
// the weapon that made it. Play reports add these up to show what did the killing.
//-----------------------------------------------------------------------------------------
struct DamageCredit
{
    WeaponKind m_weapon = WeaponKind::Greatsword;
    std::optional<SkillId> m_skill;
};
