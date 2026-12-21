#include <doctest/doctest.h>

#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Game/Abilities/FollowUpWindow.hpp"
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

TEST_CASE("an action with a weapon counts for that weapon and for any weapon, not for others")
{
    ActionRecorder recorder;
    recorder.Record(ActionKind::AttackHeldSeconds, 3.f, WeaponKind::Bow);
    CHECK(recorder.GetHabitScore(ActionKind::AttackHeldSeconds, WeaponKind::Bow) == 3.f);
    CHECK(recorder.GetHabitScore(ActionKind::AttackHeldSeconds) == 3.f);
    CHECK(recorder.GetHabitScore(ActionKind::AttackHeldSeconds, WeaponKind::Staff) == 0.f);
}

TEST_CASE("a skill cannot be learned below half its habit threshold")
{
    const SkillDefinition& dash = SkillDefinition::Get(SkillId::Dash);
    CHECK(SkillLearning::GetChanceToLearn(dash, dash.m_habitScoreToLearn * 0.49f) == 0.f);
}

TEST_CASE("the chance to learn rises with the habit and is certain at the threshold")
{
    const SkillDefinition& dash = SkillDefinition::Get(SkillId::Dash);
    const float low = SkillLearning::GetChanceToLearn(dash, dash.m_habitScoreToLearn * 0.6f);
    const float high = SkillLearning::GetChanceToLearn(dash, dash.m_habitScoreToLearn * 0.9f);
    CHECK(low > 0.f);
    CHECK(high > low);
    CHECK(SkillLearning::GetChanceToLearn(dash, dash.m_habitScoreToLearn) == 1.f);
}

TEST_CASE("holding attack with one weapon teaches only that weapon's heavy attack")
{
    ActionRecorder recorder;
    recorder.Record(ActionKind::AttackHeldSeconds,
                    SkillDefinition::Get(SkillId::GreatswordHeavy).m_habitScoreToLearn,
                    WeaponKind::Greatsword);
    SkillBook book;
    RandomNumberGenerator rng(7);
    SkillLearning::LearnFromHabits(recorder, book, rng);
    CHECK(book.Knows(SkillId::GreatswordHeavy));
    CHECK_FALSE(book.Knows(SkillId::BowHeavy));
    CHECK_FALSE(book.Knows(SkillId::Dash));
}

TEST_CASE("chaining attacks with one weapon teaches only that weapon's combo for that stance")
{
    ActionRecorder recorder;
    recorder.Record(ActionKind::ChainedAttacksMoving, 100.f, WeaponKind::Shortsword);
    SkillBook book;
    RandomNumberGenerator rng(7);
    SkillLearning::LearnFromHabits(recorder, book, rng);
    CHECK(book.Knows(SkillId::ShortswordDance));
    CHECK_FALSE(book.Knows(SkillId::ShortswordFlurry));
    CHECK_FALSE(book.Knows(SkillId::GreatswordRush));
}

TEST_CASE("every weapon has one standing and one moving combo")
{
    for (int index = 0; index < WEAPON_KIND_COUNT; ++index)
    {
        const WeaponKind weapon = static_cast<WeaponKind>(index);
        CHECK(SkillDefinition::FindCombo(weapon, ComboStance::Standing).has_value());
        CHECK(SkillDefinition::FindCombo(weapon, ComboStance::Moving).has_value());
    }
}

TEST_CASE("a follow-up strike waits for the movement it follows")
{
    SkillBook book;
    CHECK_FALSE(SkillLearning::IsLearnable(SkillDefinition::Get(SkillId::RollStrike), book));
    book.Learn(SkillId::Roll);
    CHECK(SkillLearning::IsLearnable(SkillDefinition::Get(SkillId::RollStrike), book));
}

TEST_CASE("an attack right after a roll is recorded, and hits harder once Roll Strike is known")
{
    ActionRecorder recorder;
    SkillBook book;
    FollowUpWindow window;

    window.Open(SkillEffect::Roll, 0.3f);
    CHECK(window.TakeForAttack(recorder, book).damageMultiplier == 1.f);
    CHECK(recorder.GetHabitScore(ActionKind::AttacksRightAfterRoll) == 1.f);

    book.Learn(SkillId::RollStrike);
    window.Open(SkillEffect::Roll, 0.3f);
    CHECK(window.TakeForAttack(recorder, book).damageMultiplier > 1.f);
    CHECK(window.TakeForAttack(recorder, book).damageMultiplier == 1.f);
}

TEST_CASE("the follow-up window closes on its own")
{
    ActionRecorder recorder;
    SkillBook book;
    book.Learn(SkillId::DashStrike);
    FollowUpWindow window;
    window.Open(SkillEffect::Dash, 0.2f);
    window.Tick(5.f);
    CHECK_FALSE(window.GetOpenMovement().has_value());
    CHECK(window.TakeForAttack(recorder, book).damageMultiplier == 1.f);
}

TEST_CASE("a skill already known is not learned again")
{
    SkillBook book;
    book.Learn(SkillId::Dash);
    CHECK_FALSE(SkillLearning::IsLearnable(SkillDefinition::Get(SkillId::Dash), book));
}

TEST_CASE("level never drops as use grows, and each level costs more uses than the last")
{
    int previousLevel = SkillLevel::ForSkills().FromUseCount(0);
    CHECK(previousLevel == 1);
    for (int uses = 1; uses < 1000; ++uses)
    {
        const int level = SkillLevel::ForSkills().FromUseCount(uses);
        CHECK(level >= previousLevel);
        previousLevel = level;
    }
    for (int level = 2; level < 10; ++level)
    {
        const int costOfThisLevel = SkillLevel::ForSkills().GetUsesToReach(level) - SkillLevel::ForSkills().GetUsesToReach(level - 1);
        const int costOfNextLevel = SkillLevel::ForSkills().GetUsesToReach(level + 1) - SkillLevel::ForSkills().GetUsesToReach(level);
        CHECK(costOfNextLevel > costOfThisLevel);
        CHECK(SkillLevel::ForSkills().FromUseCount(SkillLevel::ForSkills().GetUsesToReach(level)) == level);
    }
}

TEST_CASE("a weapon's basic attack levels more slowly than a skill, and gains less per level")
{
    const SkillLevel& skills = SkillLevel::ForSkills();
    const SkillLevel& mastery = SkillLevel::ForWeaponMastery();
    for (int level = 2; level <= 6; ++level)
    {
        CHECK(mastery.GetUsesToReach(level) > skills.GetUsesToReach(level));
        CHECK(mastery.GetPowerMultiplier(level) < skills.GetPowerMultiplier(level));
    }
    // About ten minutes of swinging a greatsword once a second.
    CHECK(mastery.FromUseCount(600) <= 5);
}
