#include "Game/World/GroundDecor.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/Disc2.hpp"
#include "Engine/Renderer/Renderer.hpp"

//-----------------------------------------------------------------------------------------
void GroundDecor::Render() const
{
    switch (m_kind)
    {
    case GroundDecorKind::GrassTuft:
        g_theRenderer->DrawLine(m_position, m_position + Vec2(-4.f, -8.f) * m_size, m_color, 2.f);
        g_theRenderer->DrawLine(m_position, m_position + Vec2(0.f, -10.f) * m_size, m_color, 2.f);
        g_theRenderer->DrawLine(m_position, m_position + Vec2(4.f, -8.f) * m_size, m_color, 2.f);
        break;
    case GroundDecorKind::Flower:
        g_theRenderer->DrawDisc(Disc2(m_position, 3.f * m_size), m_color, 8);
        g_theRenderer->DrawDisc(Disc2(m_position, 1.2f * m_size), Rgba8::FromHex(0xF5E27AFF), 6);
        break;
    case GroundDecorKind::DirtPatch:
        g_theRenderer->DrawDisc(Disc2(m_position, 30.f * m_size), m_color, 14);
        g_theRenderer->DrawDisc(Disc2(m_position + Vec2(18.f, 6.f) * m_size, 20.f * m_size), m_color, 12);
        break;
    }
}
