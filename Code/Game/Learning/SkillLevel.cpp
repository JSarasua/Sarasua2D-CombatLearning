#include "Game/Learning/SkillLevel.hpp"

#include <cmath>

//-----------------------------------------------------------------------------------------
const SkillLevel& SkillLevel::ForSkills()
{
    static const SkillLevel CURVE(8, 0.15f);
    return CURVE;
}

//-----------------------------------------------------------------------------------------
const SkillLevel& SkillLevel::ForWeaponMastery()
{
    static const SkillLevel CURVE(40, 0.08f);
    return CURVE;
}

//-----------------------------------------------------------------------------------------
SkillLevel::SkillLevel(int usesPerLevelStep, float powerPerLevel)
    : m_usesPerLevelStep(usesPerLevelStep)
    , m_powerPerLevel(powerPerLevel)
{
}

//-----------------------------------------------------------------------------------------
int SkillLevel::FromUseCount(int useCount) const
{
    const float steps = std::sqrt(static_cast<float>(useCount) / static_cast<float>(m_usesPerLevelStep));
    return 1 + static_cast<int>(steps);
}

//-----------------------------------------------------------------------------------------
int SkillLevel::GetUsesToReach(int level) const
{
    const int steps = level - 1;
    return m_usesPerLevelStep * steps * steps;
}

//-----------------------------------------------------------------------------------------
float SkillLevel::GetPowerMultiplier(int level) const
{
    return 1.f + m_powerPerLevel * static_cast<float>(level - 1);
}
