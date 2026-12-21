#pragma once

#include "Engine/Math/Vec2.hpp"

class Player;
class Run;

//-----------------------------------------------------------------------------------------
// The summary over a finished run: how it went, what you learned, and what did your damage
// and kills, so you can see which abilities carried you.
//-----------------------------------------------------------------------------------------
class RunOverScreen
{
public:
    // Shows the player in this seat. Returns true when the player asks to go again.
    bool Show(const Run& run, int localSeat) const;

private:
    // Each returns the height it reached.
    static float ShowLearned(const Player& player, const Vec2& topLeft);
    static float ShowDamageBySource(const Player& player, const Vec2& topLeft);

    static constexpr float LINE_HEIGHT = 22.f;
    static constexpr int MAX_DAMAGE_SOURCES_SHOWN = 10;
};
