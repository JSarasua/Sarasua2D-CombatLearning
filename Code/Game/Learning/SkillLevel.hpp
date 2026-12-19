#pragma once

//-----------------------------------------------------------------------------------------
// How use turns into level, and level into power. Shared by skills and weapon mastery so
// that "using it makes it stronger" means the same thing everywhere. Placeholder curve.
//-----------------------------------------------------------------------------------------
class SkillLevel
{
public:
    static int FromUseCount(int useCount);
    static int GetUsesToReach(int level);
    static float GetPowerMultiplier(int level);

private:
    static constexpr int USES_PER_LEVEL_STEP = 8;
    static constexpr float POWER_PER_LEVEL = 0.15f;
};
