#include "Game/World/Obstacle.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"

//-----------------------------------------------------------------------------------------
Obstacle Obstacle::MakeRound(ObstacleKind kind, const Disc2& disc)
{
    Obstacle obstacle;
    obstacle.m_kind = kind;
    obstacle.m_isRound = true;
    obstacle.m_disc = disc;
    return obstacle;
}

//-----------------------------------------------------------------------------------------
Obstacle Obstacle::MakeBox(ObstacleKind kind, const Rect& box)
{
    Obstacle obstacle;
    obstacle.m_kind = kind;
    obstacle.m_isRound = false;
    obstacle.m_box = box;
    return obstacle;
}

//-----------------------------------------------------------------------------------------
Obstacle Obstacle::MakeCrackedWall(const Rect& box, int strengthNeeded)
{
    Obstacle obstacle = MakeBox(ObstacleKind::CrackedWall, box);
    obstacle.m_strengthNeeded = strengthNeeded;
    return obstacle;
}

//-----------------------------------------------------------------------------------------
ObstacleKind Obstacle::GetKind() const
{
    return m_kind;
}

//-----------------------------------------------------------------------------------------
bool Obstacle::BlocksShots() const
{
    return m_kind != ObstacleKind::Water;
}

//-----------------------------------------------------------------------------------------
bool Obstacle::IsInteractable() const
{
    return m_kind == ObstacleKind::LockedDoor || m_kind == ObstacleKind::CrackedWall;
}

//-----------------------------------------------------------------------------------------
int Obstacle::GetStrengthNeeded() const
{
    return m_strengthNeeded;
}

//-----------------------------------------------------------------------------------------
Rect Obstacle::GetBounds() const
{
    return m_isRound ? m_disc.GetBounds() : m_box;
}

//-----------------------------------------------------------------------------------------
Vec2 Obstacle::GetCenter() const
{
    return m_isRound ? m_disc.center : m_box.GetCenter();
}

//-----------------------------------------------------------------------------------------
bool Obstacle::Overlaps(const Disc2& disc) const
{
    return m_isRound ? disc.Overlaps(m_disc) : disc.Overlaps(m_box);
}

//-----------------------------------------------------------------------------------------
bool Obstacle::PushOut(Disc2& disc) const
{
    return m_isRound ? disc.PushOutOf(m_disc) : disc.PushOutOf(m_box);
}

//-----------------------------------------------------------------------------------------
float Obstacle::GetDistanceTo(const Vec2& point) const
{
    if (m_isRound) return Max(0.f, point.GetDistanceTo(m_disc.center) - m_disc.radius);
    return point.GetDistanceTo(m_box.GetClampedPoint(point));
}

//-----------------------------------------------------------------------------------------
void Obstacle::Render() const
{
    switch (m_kind)
    {
    case ObstacleKind::Tree: RenderTree(); break;
    case ObstacleKind::Rock: RenderRock(); break;
    case ObstacleKind::Water: RenderWater(); break;
    case ObstacleKind::Wall: RenderWall(Rgba8::FromHex(0x4A4F5AFF)); break;
    case ObstacleKind::LockedDoor: RenderLockedDoor(); break;
    case ObstacleKind::CrackedWall: RenderCrackedWall(); break;
    }
}

//-----------------------------------------------------------------------------------------
bool Obstacle::IsBarred() const
{
    return m_isBarred;
}

//-----------------------------------------------------------------------------------------
void Obstacle::SetBarred(bool isBarred)
{
    m_isBarred = isBarred;
}

//-----------------------------------------------------------------------------------------
void Obstacle::RenderTree() const
{
    const Vec2 center = m_disc.center;
    const float radius = m_disc.radius;
    // Position picks the shade, so a forest is not one flat green.
    const int shade = (static_cast<int>(center.x * 0.37f) ^ static_cast<int>(center.y * 0.53f)) & 3;
    // Deep blue-greens, so trees never read as the bright green shamblers.
    const Rgba8 canopyColors[4] = {Rgba8::FromHex(0x1F4A3AFF), Rgba8::FromHex(0x1B4234FF),
                                   Rgba8::FromHex(0x235241FF), Rgba8::FromHex(0x1D4638FF)};
    const Rgba8 canopy = canopyColors[shade];

    g_theRenderer->DrawDisc(Disc2(center + Vec2(6.f, 8.f), radius * 1.15f), Rgba8(0, 0, 0, 60));
    g_theRenderer->DrawDisc(Disc2(center, radius * 1.15f + 2.f), Rgba8::FromHex(0x0F2219FF));
    g_theRenderer->DrawDisc(Disc2(center, radius * 1.15f), canopy);
    g_theRenderer->DrawDisc(Disc2(center + Vec2(-radius * 0.3f, -radius * 0.3f), radius * 0.7f),
                            Rgba8::Lerp(canopy, Rgba8::WHITE, 0.08f));
    g_theRenderer->DrawDisc(Disc2(center + Vec2(radius * 0.35f, radius * 0.1f), radius * 0.55f),
                            Rgba8::Lerp(canopy, Rgba8::BLACK, 0.12f));
}

//-----------------------------------------------------------------------------------------
void Obstacle::RenderRock() const
{
    const Vec2 center = m_disc.center;
    const float radius = m_disc.radius;
    g_theRenderer->DrawDisc(Disc2(center + Vec2(4.f, 6.f), radius), Rgba8(0, 0, 0, 60), 10);
    g_theRenderer->DrawDisc(m_disc, Rgba8::FromHex(0x77787DFF), 9);
    g_theRenderer->DrawDisc(Disc2(center + Vec2(-radius * 0.25f, -radius * 0.3f), radius * 0.55f),
                            Rgba8::FromHex(0x8D8E93FF), 8);
}

//-----------------------------------------------------------------------------------------
void Obstacle::RenderWater() const
{
    g_theRenderer->DrawDisc(Disc2(m_disc.center, m_disc.radius + 5.f), Rgba8::FromHex(0x3B5F4AFF));
    g_theRenderer->DrawDisc(m_disc, Rgba8::FromHex(0x2D5C86FF));
    g_theRenderer->DrawDisc(Disc2(m_disc.center + Vec2(-m_disc.radius * 0.2f, -m_disc.radius * 0.25f),
                                  m_disc.radius * 0.45f),
                            Rgba8::FromHex(0x3A6E98FF));
}

//-----------------------------------------------------------------------------------------
void Obstacle::RenderWall(const Rgba8& color) const
{
    g_theRenderer->DrawRect(m_box.GetTranslated(Vec2(5.f, 7.f)), Rgba8(0, 0, 0, 70));
    g_theRenderer->DrawRect(m_box, color);
    g_theRenderer->DrawRectOutline(m_box, Rgba8::Lerp(color, Rgba8::BLACK, 0.35f), 2.f);
}

//-----------------------------------------------------------------------------------------
void Obstacle::RenderLockedDoor() const
{
    RenderWall(Rgba8::FromHex(0x7A5230FF));
    const Vec2 center = m_box.GetCenter();
    g_theRenderer->DrawDisc(Disc2(center, 7.f), Rgba8::FromHex(0xE8C547FF), 12);
    g_theRenderer->DrawRect(Rect(center.x - 2.f, center.y, 4.f, 9.f), Rgba8::FromHex(0x3A2A18FF));
    if (!m_isBarred) return;

    const Rgba8 barColor = Rgba8::FromHex(0xC8463CFF);
    const bool isUpright = m_box.h > m_box.w;
    for (float fraction : {0.25f, 0.75f})
    {
        if (isUpright)
        {
            const float y = m_box.y + m_box.h * fraction;
            g_theRenderer->DrawLine(Vec2(m_box.x - 6.f, y), Vec2(m_box.GetRight() + 6.f, y), barColor, 5.f);
        }
        else
        {
            const float x = m_box.x + m_box.w * fraction;
            g_theRenderer->DrawLine(Vec2(x, m_box.y - 6.f), Vec2(x, m_box.GetBottom() + 6.f), barColor, 5.f);
        }
    }
}

//-----------------------------------------------------------------------------------------
void Obstacle::RenderCrackedWall() const
{
    RenderWall(Rgba8::FromHex(0x5C5A55FF));
    const Rgba8 crack = Rgba8::FromHex(0x2A2926FF);
    const Vec2 topLeft = m_box.GetTopLeft();
    const float w = m_box.w;
    const float h = m_box.h;
    g_theRenderer->DrawLine(topLeft + Vec2(w * 0.5f, 0.f), topLeft + Vec2(w * 0.3f, h * 0.35f), crack, 3.f);
    g_theRenderer->DrawLine(topLeft + Vec2(w * 0.3f, h * 0.35f), topLeft + Vec2(w * 0.7f, h * 0.6f), crack, 3.f);
    g_theRenderer->DrawLine(topLeft + Vec2(w * 0.7f, h * 0.6f), topLeft + Vec2(w * 0.4f, h), crack, 3.f);
}
