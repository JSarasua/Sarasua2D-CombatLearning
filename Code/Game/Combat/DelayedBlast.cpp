#include "Game/Combat/DelayedBlast.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/Disc2.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"

//-----------------------------------------------------------------------------------------
DelayedBlast::DelayedBlast(const Shape& shape)
    : m_shape(shape)
{
}

//-----------------------------------------------------------------------------------------
void DelayedBlast::Update(float seconds)
{
    m_elapsedSeconds += seconds;
}

//-----------------------------------------------------------------------------------------
bool DelayedBlast::HasLanded() const
{
    return m_elapsedSeconds >= m_shape.m_delaySeconds;
}

//-----------------------------------------------------------------------------------------
const DelayedBlast::Shape& DelayedBlast::GetShape() const
{
    return m_shape;
}

//-----------------------------------------------------------------------------------------
void DelayedBlast::Render() const
{
    constexpr float FALL_HEIGHT = 420.f;
    const float progress = ClampZeroToOne(m_elapsedSeconds / m_shape.m_delaySeconds);
    const Disc2 area(m_shape.m_target, m_shape.m_radius);

    g_theRenderer->DrawDisc(area, m_shape.m_color.WithAlpha(static_cast<unsigned char>(20.f + 50.f * progress)), 40);
    g_theRenderer->DrawDiscOutline(area, m_shape.m_color.WithAlpha(200), 2.f, 40);
    g_theRenderer->DrawDiscOutline(Disc2(m_shape.m_target, m_shape.m_radius * progress),
                                   m_shape.m_color.WithAlpha(230), 3.f, 40);

    if (!m_shape.m_isFallingFromAbove) return;
    const float height = FALL_HEIGHT * (1.f - progress);
    const Vec2 orbCenter = m_shape.m_target + Vec2(height * 0.35f, -height);
    g_theRenderer->DrawLine(orbCenter + Vec2(14.f, -40.f), orbCenter, m_shape.m_color.WithAlpha(110), 14.f);
    g_theRenderer->DrawDisc(Disc2(orbCenter, 18.f), m_shape.m_color, 20);
}
