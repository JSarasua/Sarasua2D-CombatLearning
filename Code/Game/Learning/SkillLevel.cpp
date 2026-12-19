#include "Game/Learning/SkillLevel.hpp"

#include <cmath>

//-----------------------------------------------------------------------------------------
int SkillLevel::FromUseCount(int useCount)
{
    // Level n needs USES_PER_LEVEL_STEP * (n-1)^2 uses: each level costs more than the last.
    const float steps = std::sqrt(static_cast<float>(useCount) / USES_PER_LEVEL_STEP);
    return 1 + static_cast<int>(steps);
}

//-----------------------------------------------------------------------------------------
int SkillLevel::GetUsesToReach(int level)
{
    const int steps = level - 1;
    return USES_PER_LEVEL_STEP * steps * steps;
}

//-----------------------------------------------------------------------------------------
float SkillLevel::GetPowerMultiplier(int level)
{
    return 1.f + POWER_PER_LEVEL * static_cast<float>(level - 1);
}
