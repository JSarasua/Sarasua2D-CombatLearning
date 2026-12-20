#pragma once

#include "Engine/Core/String.hpp"
#include "Engine/Math/Rect.hpp"
#include "Game/Abilities/AbilitySlot.hpp"

class Player;
class Run;

//-----------------------------------------------------------------------------------------
// The always-on display during a run: health, the mode's progress, the six ability slots,
// weapons, the moves the held weapon knows, and what F would do here.
//-----------------------------------------------------------------------------------------
class Hud
{
public:
    void Draw(const Run& run) const;

    static String FormatClock(float seconds);

private:
    void DrawHealth(const Player& player) const;
    void DrawRunStatus(const Run& run) const;
    void DrawAbilitySlots(const Player& player) const;
    void DrawAbilitySlot(const Rect& bounds, AbilitySlot slot, const Player& player) const;
    void DrawWeapons(const Player& player) const;
    void DrawKnownMoves(const Player& player) const;
    void DrawInteractionPrompt(const Run& run) const;
    void DrawControlsHint() const;

    static constexpr float MARGIN = 20.f;
    static constexpr float SLOT_WIDTH = 120.f;
    static constexpr float SLOT_HEIGHT = 64.f;
    static constexpr float SLOT_GAP = 8.f;
};
