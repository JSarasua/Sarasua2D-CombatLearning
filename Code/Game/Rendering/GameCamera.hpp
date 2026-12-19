#pragma once

#include "Engine/Math/Rect.hpp"
#include "Engine/Math/Vec2.hpp"

class GameCamera
{
public:
    void Follow(const Vec2& target);

    void BeginWorldDrawing() const;
    void EndWorldDrawing() const;

    Vec2 ScreenToWorld(const Vec2& screenPosition) const;
    Rect GetVisibleWorldBounds() const;

private:
    static constexpr float ZOOM = 1.f;

    Vec2 m_center;
};
