#include "Game/Rendering/WorldGrid.hpp"

#include <cmath>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Renderer/Renderer.hpp"

//-----------------------------------------------------------------------------------------
void WorldGrid::Draw(const Rect& visibleWorld)
{
    const Rgba8 lineColor = Rgba8::FromHex(0xFFFFFF10);
    const float firstX = std::floor(visibleWorld.GetLeft() / CELL_SIZE) * CELL_SIZE;
    const float firstY = std::floor(visibleWorld.GetTop() / CELL_SIZE) * CELL_SIZE;

    for (float x = firstX; x <= visibleWorld.GetRight(); x += CELL_SIZE)
    {
        g_theRenderer->DrawLine(Vec2(x, visibleWorld.GetTop()), Vec2(x, visibleWorld.GetBottom()),
                                lineColor, 1.f);
    }
    for (float y = firstY; y <= visibleWorld.GetBottom(); y += CELL_SIZE)
    {
        g_theRenderer->DrawLine(Vec2(visibleWorld.GetLeft(), y), Vec2(visibleWorld.GetRight(), y),
                                lineColor, 1.f);
    }
}
