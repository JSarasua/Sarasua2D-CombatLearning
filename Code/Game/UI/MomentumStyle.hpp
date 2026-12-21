#pragma once

#include "Engine/Core/Rgba8.hpp"

//-----------------------------------------------------------------------------------------
// How Momentum looks wherever it is drawn: gold while it builds, and a pulse between gold and
// white once it is full, so a full bar is hard to miss.
//-----------------------------------------------------------------------------------------
class MomentumStyle
{
public:
    static Rgba8 GetBuildingColor();
    static Rgba8 GetEmptyColor();
    // Changes over time; call it each frame.
    static Rgba8 GetFullColor();
    // 0 to 1 and back, about twice a second.
    static float GetPulse();
};
