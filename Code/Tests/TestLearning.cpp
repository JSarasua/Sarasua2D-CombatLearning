#include <doctest/doctest.h>

#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Game/Learning/ActionRecorder.hpp"
#include "Game/Learning/SkillBook.hpp"
#include "Game/Learning/SkillLearning.hpp"
#include "Game/Learning/SkillLevel.hpp"

TEST_CASE("a habit halves after one half-life but the lifetime total does not")
{
    ActionRecorder recorder;
    recorder.Record(ActionKind::MovingSeconds, 40.f);
    recorder.Update(ActionRecorder::HABIT_HALF_LIFE_SECONDS);
    CHECK(recorder.GetHabitScore(ActionKind::MovingSeconds) == doctest::Approx(20.f));
    CHECK(recorder.GetLifetimeTotal(ActionKind::MovingSeconds) == doctest::Approx(40.f));
}

TEST_CASE("a skill cannot be learned below half its habit threshold")
{
    const SkillDefinition& sprint = SkillDefinition::Get(SkillId::Sprint);
    CHECK(SkillLearning::GetChanceToLearn(sprint, sprint.m_habitScoreToLearn * 0.49f) == 0.f);
}

TEST_CASE("the chance to learn rises with the habit and is certain at the threshold")
{
    const SkillDefinition& sprint = SkillDefinition::Get(SkillId::Sprint);
    const float low = SkillLearning::GetChanceToLearn(sprint, sprint.m_habitScoreToLearn * 0.6f);
    const float high = SkillLearning::GetChanceToLearn(sprint, sprint.m_habitScoreToLearn * 0.9f);
    CHECK(low > 0.f);
    CHECK(high > low);
    CHECK(SkillLearning::GetChanceToLearn(sprint, sprint.m_habitScoreToLearn) == 1.f);
}

TEST_CASE("a habit at the threshold always teaches its skill")
{
    ActionRecorder recorder;
    recorder.Record(ActionKind::AttackHeldSeconds,
                    SkillDefinition::Get(SkillId::HeavyAttack).m_habitScoreToLearn);
    SkillBook book;
    RandomNumberGenerator rng(7);
    SkillLearning::LearnFromHabits(recorder, book, rng);
    CHECK(book.Knows(SkillId::HeavyAttack));
    CHECK_FALSE(book.Knows(SkillId::Sprint));
}

TEST_CASE("the three-hit combo waits for the two-hit combo")
{
    SkillBook book;
    CHECK_FALSE(SkillLearning::IsLearnable(SkillDefinition::Get(SkillId::ThreeHitCombo), book));
    book.Learn(SkillId::TwoHitCombo);
    CHECK(SkillLearning::IsLearnable(SkillDefinition::Get(SkillId::ThreeHitCombo), book));
}

TEST_CASE("a skill already known is not learned again")
{
    SkillBook book;
    book.Learn(SkillId::Sprint);
    CHECK_FALSE(SkillLearning::IsLearnable(SkillDefinition::Get(SkillId::Sprint), book));
}

TEST_CASE("level never drops as use grows, and each level costs more uses than the last")
{
    int previousLevel = SkillLevel::FromUseCount(0);
    CHECK(previousLevel == 1);
    for (int uses = 1; uses < 1000; ++uses)
    {
        const int level = SkillLevel::FromUseCount(uses);
        CHECK(level >= previousLevel);
        previousLevel = level;
    }
    for (int level = 2; level < 10; ++level)
    {
        const int costOfThisLevel = SkillLevel::GetUsesToReach(level) - SkillLevel::GetUsesToReach(level - 1);
        const int costOfNextLevel = SkillLevel::GetUsesToReach(level + 1) - SkillLevel::GetUsesToReach(level);
        CHECK(costOfNextLevel > costOfThisLevel);
        CHECK(SkillLevel::FromUseCount(SkillLevel::GetUsesToReach(level)) == level);
    }
}
