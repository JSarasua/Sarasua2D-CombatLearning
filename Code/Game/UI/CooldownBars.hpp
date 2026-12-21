#pragma once

#include "Game/Abilities/AbilitySlot.hpp"

class Player;

//-----------------------------------------------------------------------------------------
// Small bars just under the player, one per ability key, that fill as each ability comes
// back and light up when it is ready, so the eyes can stay on the fight. Drawn in the world,
// so it rides along with the player. In the Rotation style a row of Momentum pips and the
// Fury timer sit under the bars.
//-----------------------------------------------------------------------------------------
class CooldownBars
{
public:
    void Draw(const Player& player) const;

private:
    void DrawBar(const Player& player, AbilitySlot slot, float left, float top) const;
    void DrawRotation(const Player& player, float centerX, float top) const;

    static constexpr float BAR_WIDTH = 22.f;
    static constexpr float BAR_HEIGHT = 6.f;
    static constexpr float BAR_GAP = 4.f;
    static constexpr float GAP_BELOW_PLAYER = 26.f;
    static constexpr float PIP_SIZE = 10.f;
    static constexpr float PIP_GAP = 4.f;
};
