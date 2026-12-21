#pragma once

#include <array>
#include <vector>

#include "Engine/Core/String.hpp"

#include "Game/Combat/DamageCredit.hpp"
#include "Game/Mobs/DamageDealt.hpp"

//-----------------------------------------------------------------------------------------
// Damage and kills added up by who gets the credit: each skill, and each weapon's basic
// attack.
//-----------------------------------------------------------------------------------------
class DamageLedger
{
public:
    struct Entry
    {
        float m_damage = 0.f;
        int m_kills = 0;
    };

    void Record(const DamageCredit& credit, const DamageDealt& dealt);
    void Add(const DamageLedger& other);

    struct NamedEntry
    {
        String m_name;
        Entry m_entry;
    };

    // Every skill and basic attack that did any damage, most damage first.
    std::vector<NamedEntry> GetSourcesByDamage() const;
    float GetTotalDamage() const;
    const Entry& GetSkillEntry(SkillId skill) const;
    const Entry& GetBasicAttackEntry(WeaponKind weapon) const;

private:
    static void AddTo(Entry& entry, const Entry& more);

    std::array<Entry, SKILL_COUNT> m_bySkill = {};
    std::array<Entry, WEAPON_KIND_COUNT> m_byBasicAttack = {};
};
