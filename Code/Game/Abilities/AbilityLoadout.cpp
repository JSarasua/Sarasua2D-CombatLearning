#include "Game/Abilities/AbilityLoadout.hpp"

//-----------------------------------------------------------------------------------------
AbilityLoadout::AbilityLoadout(WeaponKind weapon)
    : m_weapon(weapon)
{
}

//-----------------------------------------------------------------------------------------
bool AbilityLoadout::TryEquip(SkillId skill, AbilitySlot slot)
{
    if (!CanHold(slot, SkillDefinition::Get(skill))) return false;
    m_equipped[static_cast<int>(slot)] = skill;
    return true;
}

//-----------------------------------------------------------------------------------------
bool AbilityLoadout::TryEquipInOpenSlot(SkillId skill)
{
    const AbilitySlot preferredSlot = SkillDefinition::Get(skill).m_preferredSlot;
    if (preferredSlot != AbilitySlot::Count && !GetEquipped(preferredSlot) &&
        TryEquip(skill, preferredSlot))
    {
        return true;
    }

    for (int index = 0; index < ABILITY_SLOT_COUNT; ++index)
    {
        if (m_equipped[index]) continue;
        if (TryEquip(skill, static_cast<AbilitySlot>(index))) return true;
    }
    return false;
}

//-----------------------------------------------------------------------------------------
void AbilityLoadout::Unequip(AbilitySlot slot)
{
    m_equipped[static_cast<int>(slot)].reset();
}

//-----------------------------------------------------------------------------------------
std::optional<SkillId> AbilityLoadout::GetEquipped(AbilitySlot slot) const
{
    return m_equipped[static_cast<int>(slot)];
}

//-----------------------------------------------------------------------------------------
bool AbilityLoadout::IsEquippedIn(SkillId skill, AbilitySlot slot) const
{
    return GetEquipped(slot) == skill;
}

//-----------------------------------------------------------------------------------------
bool AbilityLoadout::CanHold(AbilitySlot slot, const SkillDefinition& skill) const
{
    if (skill.m_kind != SkillKind::SlottedAbility) return false;
    if (skill.m_weapon && *skill.m_weapon != m_weapon) return false;
    if (slot == AbilitySlot::PrimaryAttack) return false;
    return skill.m_isMovementOnly == (slot == AbilitySlot::Movement);
}

//-----------------------------------------------------------------------------------------
const char* AbilityLoadout::GetKeyLabel(AbilitySlot slot)
{
    switch (slot)
    {
    case AbilitySlot::PrimaryAttack: return "LMB";
    case AbilitySlot::SecondaryAttack: return "RMB";
    case AbilitySlot::Q: return "Q";
    case AbilitySlot::E: return "E";
    case AbilitySlot::R: return "R";
    case AbilitySlot::Movement: return "Shift";
    case AbilitySlot::Count: break;
    }
    return "?";
}

//-----------------------------------------------------------------------------------------
std::optional<AbilitySlot> AbilityLoadout::FindSlotOf(SkillId skill) const
{
    for (int index = 0; index < ABILITY_SLOT_COUNT; ++index)
    {
        if (m_equipped[index] == skill) return static_cast<AbilitySlot>(index);
    }
    return std::nullopt;
}
