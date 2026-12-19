#pragma once

#include <array>
#include <vector>

#include "Game/Learning/SkillDefinition.hpp"

//-----------------------------------------------------------------------------------------
// Which skills the player has learned, and how much each has been used.
//-----------------------------------------------------------------------------------------
class SkillBook
{
public:
    bool Knows(SkillId id) const;
    void Learn(SkillId id);
    void RecordUse(SkillId id);

    int GetUseCount(SkillId id) const;
    int GetLevel(SkillId id) const;
    float GetPowerMultiplier(SkillId id) const;

    std::vector<SkillId> GetLearnedSkills() const;

private:
    struct SkillProgress
    {
        bool m_isLearned = false;
        int m_useCount = 0;
    };

    std::array<SkillProgress, SKILL_COUNT> m_progress = {};
};
