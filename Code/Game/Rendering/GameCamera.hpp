#pragma once

#include <span>

#include "Engine/Math/Rect.hpp"
#include "Engine/Math/Vec2.hpp"

//-----------------------------------------------------------------------------------------
// Where the world is seen from. Following one player keeps them in the middle. Following a
// party uses a box in the middle of the screen: the camera stays still while everyone is
// inside it and slides only as far as it must when someone reaches its edge. If the party
// spreads wider than the box, the camera sits halfway between the furthest players.
//-----------------------------------------------------------------------------------------
class GameCamera
{
public:
    // The box's size as a fraction of the screen.
    static constexpr float FOLLOW_BOX_WIDTH_FRACTION = 0.4f;
    static constexpr float FOLLOW_BOX_HEIGHT_FRACTION = 0.4f;

    void Follow(const Vec2& target);
    void KeepInFollowBox(std::span<const Vec2> positions);

    void BeginWorldDrawing() const;
    void EndWorldDrawing() const;

    Vec2 ScreenToWorld(const Vec2& screenPosition) const;
    Rect GetVisibleWorldBounds() const;

private:
    static constexpr float ZOOM = 1.f;

    // How far the box must move along one axis so that low..high sits inside it.
    static float GetShiftToContain(float low, float high, float boxLow, float boxHigh);

    Vec2 m_center;
};
