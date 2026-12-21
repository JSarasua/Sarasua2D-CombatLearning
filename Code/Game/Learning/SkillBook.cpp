#include "Game/Learning/SkillBook.hpp"

#include "Game/Learning/SkillLevel.hpp"

//-----------------------------------------------------------------------------------------
bool SkillBook::Knows(SkillId id) const
{
    return m_progress[static_cast<int>(id)].m_isLearned;
}

//-----------------------------------------------------------------------------------------
void SkillBook::Learn(SkillId id)
{
    m_progress[static_cast<int>(id)].m_isLearned = true;
}

//-----------------------------------------------------------------------------------------
void SkillBook::RecordUse(SkillId id)
{
    ++m_progress[static_cast<int>(id)].m_useCount;
}

//-----------------------------------------------------------------------------------------
int SkillBook::GetUseCount(SkillId id) const
{
    return m_progress[static_cast<int>(id)].m_useCount;
}

//-----------------------------------------------------------------------------------------
int SkillBook::GetLevel(SkillId id) const
{
    return SkillLevel::ForSkills().FromUseCount(GetUseCount(id));
}

//-----------------------------------------------------------------------------------------
float SkillBook::GetPowerMultiplier(SkillId id) const
{
    return SkillLevel::ForSkills().GetPowerMultiplier(GetLevel(id));
}

//-----------------------------------------------------------------------------------------
std::vector<SkillId> SkillBook::GetLearnedSkills() const
{
    std::vector<SkillId> learned;
    for (int index = 0; index < SKILL_COUNT; ++index)
    {
        if (m_progress[index].m_isLearned) learned.push_back(static_cast<SkillId>(index));
    }
    return learned;
}
