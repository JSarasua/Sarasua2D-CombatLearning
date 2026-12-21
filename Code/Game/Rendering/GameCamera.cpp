#include "Game/Rendering/GameCamera.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Window/Window.hpp"

//-----------------------------------------------------------------------------------------
void GameCamera::Follow(const Vec2& target)
{
    m_center = target;
}

//-----------------------------------------------------------------------------------------
void GameCamera::KeepInFollowBox(std::span<const Vec2> positions)
{
    if (positions.empty()) return;

    Vec2 lowest = positions.front();
    Vec2 highest = positions.front();
    for (const Vec2& position : positions)
    {
        lowest = Vec2(Min(lowest.x, position.x), Min(lowest.y, position.y));
        highest = Vec2(Max(highest.x, position.x), Max(highest.y, position.y));
    }

    const Vec2 viewSize = g_theWindow->GetDimensions() / ZOOM;
    const Vec2 boxHalfSize(viewSize.x * FOLLOW_BOX_WIDTH_FRACTION * 0.5f, viewSize.y * FOLLOW_BOX_HEIGHT_FRACTION * 0.5f);
    m_center.x += GetShiftToContain(lowest.x, highest.x, m_center.x - boxHalfSize.x, m_center.x + boxHalfSize.x);
    m_center.y += GetShiftToContain(lowest.y, highest.y, m_center.y - boxHalfSize.y, m_center.y + boxHalfSize.y);
}

//-----------------------------------------------------------------------------------------
float GameCamera::GetShiftToContain(float low, float high, float boxLow, float boxHigh)
{
    const bool isBeyondLow = low < boxLow;
    const bool isBeyondHigh = high > boxHigh;
    if (isBeyondLow && isBeyondHigh) return (low + high) * 0.5f - (boxLow + boxHigh) * 0.5f;
    if (isBeyondLow) return low - boxLow;
    if (isBeyondHigh) return high - boxHigh;
    return 0.f;
}

//-----------------------------------------------------------------------------------------
void GameCamera::BeginWorldDrawing() const
{
    g_theRenderer->SetCamera(m_center, ZOOM);
}

//-----------------------------------------------------------------------------------------
void GameCamera::EndWorldDrawing() const
{
    g_theRenderer->ResetCamera();
}

//-----------------------------------------------------------------------------------------
Vec2 GameCamera::ScreenToWorld(const Vec2& screenPosition) const
{
    const Vec2 screenCenter = g_theWindow->GetDimensions() * 0.5f;
    return m_center + (screenPosition - screenCenter) / ZOOM;
}

//-----------------------------------------------------------------------------------------
Rect GameCamera::GetVisibleWorldBounds() const
{
    return Rect::FromCenterAndSize(m_center, g_theWindow->GetDimensions() / ZOOM);
}
