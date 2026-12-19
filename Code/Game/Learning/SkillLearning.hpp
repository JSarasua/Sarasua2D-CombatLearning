#pragma once

#include <vector>

#include "Game/Learning/SkillDefinition.hpp"

class ActionRecorder;
class RandomNumberGenerator;
class SkillBook;

//-----------------------------------------------------------------------------------------
// Turns habits into skills. Run it on a steady interval, not every tick: the chance it rolls
// is a chance per check.
//-----------------------------------------------------------------------------------------
class SkillLearning
{
public:
    static constexpr float SECONDS_BETWEEN_CHECKS = 1.f;

    // Learns into the book, and returns what was learned this check.
    static std::vector<SkillId> LearnFromHabits(const ActionRecorder& recorder, SkillBook& book,
                                                RandomNumberGenerator& rng);

    // 0 below half the threshold, rising to 1 at the threshold.
    static float GetChanceToLearn(const SkillDefinition& skill, float habitScore);

    static bool IsLearnable(const SkillDefinition& skill, const SkillBook& book);
};
