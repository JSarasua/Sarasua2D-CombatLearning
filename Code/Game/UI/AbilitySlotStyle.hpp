#pragma once

#include "Engine/Core/Rgba8.hpp"
#include "Game/Abilities/AbilitySlot.hpp"

//-----------------------------------------------------------------------------------------
// Each slot's own color, used wherever a slot is shown, so that the bar under the player and
// the button on the hotbar are recognised as the same key at a glance.
//-----------------------------------------------------------------------------------------
class AbilitySlotStyle
{
public:
    static Rgba8 GetColor(AbilitySlot slot);
};
