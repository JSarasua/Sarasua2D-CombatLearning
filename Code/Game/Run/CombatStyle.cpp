#include "Game/Run/CombatStyle.hpp"

//-----------------------------------------------------------------------------------------
const CombatStyleInfo& CombatStyleInfo::Get(CombatStyle style)
{
    static const CombatStyleInfo STYLES[COMBAT_STYLE_COUNT] = {
        {CombatStyle::LearnByUse, "Learn by use", "Abilities come from how you fight"},
        {CombatStyle::Rotation, "Rotation",
         "Fixed kit: hits build Momentum, Finisher spends it, procs and Fury on cooldown"},
    };
    return STYLES[static_cast<int>(style)];
}
