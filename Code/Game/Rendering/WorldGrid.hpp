#pragma once

#include "Engine/Math/Rect.hpp"

//-----------------------------------------------------------------------------------------
// Floor lines, so that movement reads as movement in a world with no art yet.
//-----------------------------------------------------------------------------------------
class WorldGrid
{
public:
    static void Draw(const Rect& visibleWorld);

private:
    static constexpr float CELL_SIZE = 64.f;
};
