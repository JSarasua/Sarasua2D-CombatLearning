#include "Game/Learning/SkillLearning.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Game/Learning/ActionRecorder.hpp"
#include "Game/Learning/SkillBook.hpp"

//-----------------------------------------------------------------------------------------
std::vector<SkillId> SkillLearning::LearnFromHabits(const ActionRecorder& recorder,
                                                    SkillBook& book, RandomNumberGenerator& rng)
{
    std::vector<SkillId> learnedNow;
    for (int index = 0; index < SKILL_COUNT; ++index)
    {
        const SkillDefinition& skill = SkillDefinition::Get(static_cast<SkillId>(index));
        if (!IsLearnable(skill, book)) continue;

        const float chance = GetChanceToLearn(skill, recorder.GetHabitScore(skill.m_learnedFrom, skill.m_weapon));
        if (chance <= 0.f) continue;
        if (chance < 1.f && !rng.RollChance(chance)) continue;

        book.Learn(skill.m_id);
        learnedNow.push_back(skill.m_id);
    }
    return learnedNow;
}

//-----------------------------------------------------------------------------------------
float SkillLearning::GetChanceToLearn(const SkillDefinition& skill, float habitScore)
{
    const float halfway = skill.m_habitScoreToLearn * 0.5f;
    const float progressPastHalfway = InverseLerp(halfway, skill.m_habitScoreToLearn, habitScore);
    const float clampedProgress = ClampZeroToOne(progressPastHalfway);
    return clampedProgress * clampedProgress;
}

//-----------------------------------------------------------------------------------------
bool SkillLearning::IsLearnable(const SkillDefinition& skill, const SkillBook& book)
{
    if (book.Knows(skill.m_id) || skill.m_isRotationKit) return false;
    if (skill.m_prerequisite && !book.Knows(*skill.m_prerequisite)) return false;
    return true;
}
