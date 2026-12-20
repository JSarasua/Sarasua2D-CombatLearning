#pragma once

enum class CombatStyle : int
{
    LearnByUse,  // abilities are learned from how you play
    Rotation,    // a fixed kit from the start, played as a rotation of builders, spenders and procs
    Count
};

constexpr int COMBAT_STYLE_COUNT = static_cast<int>(CombatStyle::Count);

struct CombatStyleInfo
{
    static const CombatStyleInfo& Get(CombatStyle style);

    CombatStyle m_style = CombatStyle::LearnByUse;
    const char* m_name = "";
    const char* m_description = "";
};
