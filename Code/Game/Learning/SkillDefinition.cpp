#include "Game/Learning/SkillDefinition.hpp"

//-----------------------------------------------------------------------------------------
const SkillDefinition& SkillDefinition::Get(SkillId id)
{
    static const SkillDefinition DEFINITIONS[SKILL_COUNT] = {
        {
            .m_id = SkillId::Sprint,
            .m_name = "Sprint",
            .m_description = "Hold Shift to run faster",
            .m_kind = SkillKind::SlottedAbility,
            .m_isMovementOnly = true,
            .m_learnedFrom = ActionKind::MovingSeconds,
            .m_habitScoreToLearn = 20.f,
            .m_preferredSlot = AbilitySlot::Movement,
        },
        {
            .m_id = SkillId::TwoHitCombo,
            .m_name = "Two-Hit Combo",
            .m_description = "Keep attacking: a stronger second strike",
            .m_kind = SkillKind::Combo,
            .m_learnedFrom = ActionKind::RapidAttackClicks,
            .m_habitScoreToLearn = 15.f,
        },
        {
            .m_id = SkillId::ThreeHitCombo,
            .m_name = "Three-Hit Combo",
            .m_description = "Keep the chain going: a crushing third strike",
            .m_kind = SkillKind::Combo,
            .m_learnedFrom = ActionKind::RapidAttackClicks,
            .m_habitScoreToLearn = 45.f,
            .m_prerequisite = SkillId::TwoHitCombo,
        },
        {
            .m_id = SkillId::HeavyAttack,
            .m_name = "Heavy Attack",
            .m_description = "Hold right click to charge, release to strike",
            .m_kind = SkillKind::SlottedAbility,
            .m_learnedFrom = ActionKind::AttackHeldSeconds,
            .m_habitScoreToLearn = 6.f,
            .m_preferredSlot = AbilitySlot::SecondaryAttack,
            .m_cooldownSeconds = 1.f,
            .m_chargeSeconds = 0.7f,
        },
        {
            .m_id = SkillId::Whirlwind,
            .m_name = "Whirlwind",
            .m_description = "Q: strike all around you",
            .m_kind = SkillKind::SlottedAbility,
            .m_learnedFrom = ActionKind::AttacksWhileMoving,
            .m_habitScoreToLearn = 15.f,
            .m_preferredSlot = AbilitySlot::Q,
            .m_cooldownSeconds = 6.f,
        },
        {
            .m_id = SkillId::Shockwave,
            .m_name = "Shockwave",
            .m_description = "E: blast nearby enemies away",
            .m_kind = SkillKind::SlottedAbility,
            .m_learnedFrom = ActionKind::SurroundedSeconds,
            .m_habitScoreToLearn = 4.f,
            .m_preferredSlot = AbilitySlot::E,
            .m_cooldownSeconds = 10.f,
        },
        {
            .m_id = SkillId::SecondWind,
            .m_name = "Second Wind",
            .m_description = "R: recover health",
            .m_kind = SkillKind::SlottedAbility,
            .m_learnedFrom = ActionKind::DamageTaken,
            .m_habitScoreToLearn = 35.f,
            .m_preferredSlot = AbilitySlot::R,
            .m_cooldownSeconds = 25.f,
        },
    };
    return DEFINITIONS[static_cast<int>(id)];
}
