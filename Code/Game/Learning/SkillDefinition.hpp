#pragma once

#include <optional>

#include "Game/Abilities/AbilitySlot.hpp"
#include "Game/Learning/ActionKind.hpp"

enum class SkillId : int
{
    Sprint,
    TwoHitCombo,
    ThreeHitCombo,
    HeavyAttack,
    Whirlwind,
    Shockwave,
    SecondWind,
    Count
};

constexpr int SKILL_COUNT = static_cast<int>(SkillId::Count);

enum class SkillKind
{
    SlottedAbility,  // lives on a button
    Combo,           // fires from a pattern of other inputs
    Passive,         // always on
};

//-----------------------------------------------------------------------------------------
// One learnable skill, and the habit that teaches it.
//
// A skill becomes possible to learn once the habit reaches half of m_habitScoreToLearn, gets
// likelier as the habit grows, and is certain at the full score. The scores in the table are
// placeholders to tune by playing.
//-----------------------------------------------------------------------------------------
struct SkillDefinition
{
    static const SkillDefinition& Get(SkillId id);

    SkillId m_id = SkillId::Sprint;
    const char* m_name = "";
    const char* m_description = "";
    SkillKind m_kind = SkillKind::SlottedAbility;
    bool m_isMovementOnly = false;
    ActionKind m_learnedFrom = ActionKind::MovingSeconds;
    float m_habitScoreToLearn = 0.f;
    std::optional<SkillId> m_prerequisite;

    // Slotted abilities only.
    AbilitySlot m_preferredSlot = AbilitySlot::Count;
    float m_cooldownSeconds = 0.f;
    float m_chargeSeconds = 0.f;  // 0 fires on press; otherwise hold, then release
};
