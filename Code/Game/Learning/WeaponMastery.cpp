#include "Game/Learning/WeaponMastery.hpp"

#include "Game/Learning/SkillLevel.hpp"

//-----------------------------------------------------------------------------------------
void WeaponMastery::RecordBasicAttack(WeaponKind weapon)
{
    ++m_basicAttackCounts[static_cast<int>(weapon)];
}

//-----------------------------------------------------------------------------------------
int WeaponMastery::GetUseCount(WeaponKind weapon) const
{
    return m_basicAttackCounts[static_cast<int>(weapon)];
}

//-----------------------------------------------------------------------------------------
int WeaponMastery::GetLevel(WeaponKind weapon) const
{
    return SkillLevel::ForWeaponMastery().FromUseCount(GetUseCount(weapon));
}

//-----------------------------------------------------------------------------------------
float WeaponMastery::GetDamageMultiplier(WeaponKind weapon) const
{
    return SkillLevel::ForWeaponMastery().GetPowerMultiplier(GetLevel(weapon));
}
