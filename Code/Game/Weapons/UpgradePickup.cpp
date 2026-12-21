#include "Game/Weapons/UpgradePickup.hpp"

#include <cmath>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
UpgradePickup::UpgradePickup(WeaponUpgradeId upgrade, const Vec2& position)
    : m_upgrade(upgrade)
    , m_position(position)
{
}

//-----------------------------------------------------------------------------------------
WeaponUpgradeId UpgradePickup::GetUpgrade() const
{
    return m_upgrade;
}

//-----------------------------------------------------------------------------------------
Disc2 UpgradePickup::GetBody() const
{
    return Disc2(m_position, RADIUS);
}

//-----------------------------------------------------------------------------------------
void UpgradePickup::Render(float elapsedSeconds) const
{
    const WeaponUpgrade& upgrade = WeaponUpgrade::Get(m_upgrade);
    const Rgba8 color = WeaponDefinition::Get(upgrade.m_weapon).m_color;
    const float pulse = 0.5f + 0.5f * std::sin(elapsedSeconds * 5.f);
    const Vec2 center = m_position + Vec2(0.f, -4.f * pulse);

    const Vec2 top = center + Vec2(0.f, -RADIUS);
    const Vec2 right = center + Vec2(RADIUS, 0.f);
    const Vec2 bottom = center + Vec2(0.f, RADIUS);
    const Vec2 left = center + Vec2(-RADIUS, 0.f);
    g_theRenderer->DrawTriangle(top, right, bottom, color.WithAlpha(220));
    g_theRenderer->DrawTriangle(top, bottom, left, color.WithAlpha(220));
    g_theRenderer->DrawDiscOutline(Disc2(center, RADIUS + 4.f + 3.f * pulse), Rgba8::WHITE.WithAlpha(160), 2.f, 24);

    constexpr float PLUS_SCALE = 2.f;
    const Vec2 plusSize = BitmapFont::GetTextDimensions("+", PLUS_SCALE);
    g_theRenderer->DrawText((center - plusSize * 0.5f).GetRounded(), "+", Rgba8::BLACK, PLUS_SCALE);

    const Vec2 nameSize = BitmapFont::GetTextDimensions(upgrade.m_name, 1.f);
    g_theRenderer->DrawText((center - Vec2(nameSize.x * 0.5f, RADIUS + 14.f + nameSize.y)).GetRounded(),
                            upgrade.m_name, color, 1.f);
}
