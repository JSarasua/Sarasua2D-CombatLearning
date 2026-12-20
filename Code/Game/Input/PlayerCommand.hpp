#pragma once

#include "Engine/Math/Vec2.hpp"
#include "Game/Abilities/AbilitySlot.hpp"
#include "Game/Input/ButtonState.hpp"

//-----------------------------------------------------------------------------------------
// Everything a player asked for during one simulation tick. Gameplay reads these and never
// the keyboard, so the same game can be driven by a person, a script or a network peer.
//-----------------------------------------------------------------------------------------
struct PlayerCommand
{
    Vec2 moveDirection;
    Vec2 aimWorldPosition;
    ButtonState slotButtons[ABILITY_SLOT_COUNT];
    ButtonState interactButton;
    int weaponScrollSteps = 0;

    const ButtonState& GetSlotButton(AbilitySlot slot) const
    {
        return slotButtons[static_cast<int>(slot)];
    }

    ButtonState& GetSlotButton(AbilitySlot slot)
    {
        return slotButtons[static_cast<int>(slot)];
    }
};
