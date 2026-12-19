#include "Game/Weapons/WeaponPickup.hpp"

#include <cmath>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
WeaponPickup::WeaponPickup(WeaponKind kind, const Vec2& position)
    : m_kind(kind)
    , m_position(position)
{
}

//-----------------------------------------------------------------------------------------
WeaponKind WeaponPickup::GetKind() const
{
    return m_kind;
}

//-----------------------------------------------------------------------------------------
Disc2 WeaponPickup::GetBody() const
{
    return Disc2(m_position, RADIUS);
}

//-----------------------------------------------------------------------------------------
void WeaponPickup::Render(float elapsedSeconds) const
{
    const WeaponDefinition& weapon = WeaponDefinition::Get(m_kind);
    const float pulse = 0.5f + 0.5f * std::sin(elapsedSeconds * 5.f);
    const Vec2 bob(0.f, -4.f * pulse);
    const Vec2 center = m_position + bob;

    const Vec2 top = center + Vec2(0.f, -RADIUS);
    const Vec2 right = center + Vec2(RADIUS, 0.f);
    const Vec2 bottom = center + Vec2(0.f, RADIUS);
    const Vec2 left = center + Vec2(-RADIUS, 0.f);
    g_theRenderer->DrawTriangle(top, right, bottom, weapon.m_color.WithAlpha(200));
    g_theRenderer->DrawTriangle(top, bottom, left, weapon.m_color.WithAlpha(200));

    const char initial[2] = {weapon.m_name[0], '\0'};
    const float textScale = 2.f;
    const Vec2 textSize = BitmapFont::GetTextDimensions(initial, textScale);
    g_theRenderer->DrawText((center - textSize * 0.5f).GetRounded(), initial, Rgba8::BLACK,
                            textScale);
}
