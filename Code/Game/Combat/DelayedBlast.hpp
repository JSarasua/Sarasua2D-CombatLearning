#pragma once

#include "Game/Combat/DamageCredit.hpp"

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Vec2.hpp"

//-----------------------------------------------------------------------------------------
// A blast that lands on a spot after a short wait, with a marker on the ground until it
// does: a meteor called down, or the landing of a leap. Enemies can see it coming.
//-----------------------------------------------------------------------------------------
class DelayedBlast
{
public:
    struct Shape
    {
        Vec2 m_target;
        float m_radius = 0.f;
        float m_damage = 0.f;
        float m_knockback = 0.f;
        float m_delaySeconds = 0.f;
        // Hit mobs are slowed by this fraction for m_slowSeconds; 1 stops them dead.
        float m_slowFraction = 0.f;
        float m_slowSeconds = 0.f;
        bool m_isFallingFromAbove = false;
        Rgba8 m_color;
        DamageCredit m_credit;
    };

    explicit DelayedBlast(const Shape& shape);

    void Update(float seconds);
    bool HasLanded() const;
    const Shape& GetShape() const;
    void Render() const;

private:
    Shape m_shape;
    float m_elapsedSeconds = 0.f;
};
