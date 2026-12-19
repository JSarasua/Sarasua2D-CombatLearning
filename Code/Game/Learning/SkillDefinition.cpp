#include "Game/Learning/SkillDefinition.hpp"

//-----------------------------------------------------------------------------------------
const SkillDefinition& SkillDefinition::Get(SkillId id)
{
    static const SkillDefinition DEFINITIONS[SKILL_COUNT] = {
        {
            .m_id = SkillId::Sprint,
            .m_name = "Sprint",
            .m_description = "Hold to run faster",
            .m_kind = SkillKind::SlottedAbility,
            .m_isMovementOnly = true,
            .m_learnedFrom = ActionKind::MovingSeconds,
            .m_habitScoreToLearn = 45.f,
        },
        {
            .m_id = SkillId::TwoHitCombo,
            .m_name = "Two-Hit Combo",
            .m_description = "Click again quickly: a stronger second strike",
            .m_kind = SkillKind::Combo,
            .m_learnedFrom = ActionKind::RapidAttackClicks,
            .m_habitScoreToLearn = 25.f,
        },
        {
            .m_id = SkillId::ThreeHitCombo,
            .m_name = "Three-Hit Combo",
            .m_description = "Keep the chain going: a crushing third strike",
            .m_kind = SkillKind::Combo,
            .m_learnedFrom = ActionKind::RapidAttackClicks,
            .m_habitScoreToLearn = 70.f,
            .m_prerequisite = SkillId::TwoHitCombo,
        },
        {
            .m_id = SkillId::HeavyAttack,
            .m_name = "Heavy Attack",
            .m_description = "Hold attack to charge, release to strike",
            .m_kind = SkillKind::Combo,
            .m_learnedFrom = ActionKind::AttackHeldSeconds,
            .m_habitScoreToLearn = 12.f,
        },
    };
    return DEFINITIONS[static_cast<int>(id)];
}
