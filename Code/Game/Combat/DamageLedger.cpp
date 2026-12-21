#include "Game/Combat/DamageLedger.hpp"

#include <algorithm>

#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
void DamageLedger::Record(const DamageCredit& credit, const DamageDealt& dealt)
{
    Entry& entry = credit.m_skill ? m_bySkill[static_cast<int>(*credit.m_skill)]
                                  : m_byBasicAttack[static_cast<int>(credit.m_weapon)];
    AddTo(entry, Entry{dealt.m_amount, dealt.m_wasKillingBlow ? 1 : 0});
}

//-----------------------------------------------------------------------------------------
void DamageLedger::Add(const DamageLedger& other)
{
    for (int index = 0; index < SKILL_COUNT; ++index)
    {
        AddTo(m_bySkill[index], other.m_bySkill[index]);
    }
    for (int index = 0; index < WEAPON_KIND_COUNT; ++index)
    {
        AddTo(m_byBasicAttack[index], other.m_byBasicAttack[index]);
    }
}

//-----------------------------------------------------------------------------------------
std::vector<DamageLedger::NamedEntry> DamageLedger::GetSourcesByDamage() const
{
    std::vector<NamedEntry> sources;
    for (int index = 0; index < WEAPON_KIND_COUNT; ++index)
    {
        const WeaponKind weapon = static_cast<WeaponKind>(index);
        sources.push_back({String::Format("%s basic attack", WeaponDefinition::Get(weapon).m_name),
                           m_byBasicAttack[index]});
    }
    for (int index = 0; index < SKILL_COUNT; ++index)
    {
        sources.push_back({SkillDefinition::Get(static_cast<SkillId>(index)).m_name, m_bySkill[index]});
    }
    std::erase_if(sources, [](const NamedEntry& source) { return source.m_entry.m_damage <= 0.f; });
    std::stable_sort(sources.begin(), sources.end(), [](const NamedEntry& first, const NamedEntry& second) {
        return first.m_entry.m_damage > second.m_entry.m_damage;
    });
    return sources;
}

//-----------------------------------------------------------------------------------------
float DamageLedger::GetTotalDamage() const
{
    float total = 0.f;
    for (const Entry& entry : m_bySkill) total += entry.m_damage;
    for (const Entry& entry : m_byBasicAttack) total += entry.m_damage;
    return total;
}

//-----------------------------------------------------------------------------------------
const DamageLedger::Entry& DamageLedger::GetSkillEntry(SkillId skill) const
{
    return m_bySkill[static_cast<int>(skill)];
}

//-----------------------------------------------------------------------------------------
const DamageLedger::Entry& DamageLedger::GetBasicAttackEntry(WeaponKind weapon) const
{
    return m_byBasicAttack[static_cast<int>(weapon)];
}

//-----------------------------------------------------------------------------------------
void DamageLedger::AddTo(Entry& entry, const Entry& more)
{
    entry.m_damage += more.m_damage;
    entry.m_kills += more.m_kills;
}
