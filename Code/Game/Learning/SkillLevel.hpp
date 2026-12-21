#pragma once

//-----------------------------------------------------------------------------------------
// How use turns into level, and level into power. Skills and weapon mastery each have a
// curve: a basic attack is used far more often than a skill, so its curve is slower and
// gentler, or the basic attack outgrows everything else. Placeholder numbers.
//-----------------------------------------------------------------------------------------
class SkillLevel
{
public:
    static const SkillLevel& ForSkills();
    static const SkillLevel& ForWeaponMastery();

    // Level n needs usesPerLevelStep * (n-1)^2 uses, so each level costs more than the last.
    SkillLevel(int usesPerLevelStep, float powerPerLevel);

    int FromUseCount(int useCount) const;
    int GetUsesToReach(int level) const;
    float GetPowerMultiplier(int level) const;

private:
    int m_usesPerLevelStep = 1;
    float m_powerPerLevel = 0.f;
};
