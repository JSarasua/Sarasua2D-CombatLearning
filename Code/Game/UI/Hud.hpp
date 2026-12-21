#pragma once

#include "Engine/Core/String.hpp"
#include "Engine/Math/Rect.hpp"
#include "Game/Abilities/AbilitySlot.hpp"

class Player;
class Run;

//-----------------------------------------------------------------------------------------
// The always-on display during a run: health, the mode's progress, the six ability slots,
// weapons, and the moves the held weapon knows.
//-----------------------------------------------------------------------------------------
class Hud
{
public:
    // Shows the player in this seat: the one at this keyboard.
    void Draw(const Run& run, int localSeat = 0) const;

    static String FormatClock(float seconds);

private:
    void DrawHealth(const Player& player) const;
    // Rotation style only: a big Momentum bar over the health bar that pulses when full.
    void DrawMomentum(const Player& player) const;
    void DrawRunStatus(const Run& run) const;
    void DrawAbilitySlots(const Player& player) const;
    void DrawAbilitySlot(const Rect& bounds, AbilitySlot slot, const Player& player) const;
    void DrawWeapons(const Player& player) const;
    void DrawKnownMoves(const Player& player) const;
    void DrawControlsHint() const;
    static Rect GetAbilityRowBounds();

    static constexpr float MARGIN = 20.f;
    static constexpr float SLOT_WIDTH = 120.f;
    static constexpr float SLOT_HEIGHT = 64.f;
    static constexpr float SLOT_GAP = 8.f;
    static constexpr float ROW_BOTTOM_MARGIN = 40.f;
    static constexpr float HEALTH_BAR_HEIGHT = 22.f;
    static constexpr float MOMENTUM_BAR_HEIGHT = 18.f;
};
