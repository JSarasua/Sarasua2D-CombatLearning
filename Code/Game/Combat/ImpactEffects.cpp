#include "Game/Combat/ImpactEffects.hpp"

#include <cmath>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/String.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"

//-----------------------------------------------------------------------------------------
void ImpactEffects::AddBurst(const Disc2& area, const Rgba8& color)
{
    m_bursts.push_back(Burst{area, color, BURST_SECONDS});
}

//-----------------------------------------------------------------------------------------
void ImpactEffects::AddDamageNumber(const Vec2& position, float damage, const Rgba8& color)
{
    const int roundedDamage = static_cast<int>(std::lround(damage));
    if (roundedDamage <= 0) return;
    m_damageNumbers.push_back(DamageNumber{position, roundedDamage, color, DAMAGE_NUMBER_SECONDS});
}

//-----------------------------------------------------------------------------------------
void ImpactEffects::Update(float seconds)
{
    for (Burst& burst : m_bursts)
    {
        burst.m_remainingSeconds -= seconds;
    }
    for (DamageNumber& number : m_damageNumbers)
    {
        number.m_remainingSeconds -= seconds;
        number.m_position.y -= DAMAGE_NUMBER_RISE_PER_SECOND * seconds;
    }
    std::erase_if(m_bursts, [](const Burst& burst) { return burst.m_remainingSeconds <= 0.f; });
    std::erase_if(m_damageNumbers,
                  [](const DamageNumber& number) { return number.m_remainingSeconds <= 0.f; });
}

//-----------------------------------------------------------------------------------------
void ImpactEffects::Render() const
{
    RenderBursts();
    RenderDamageNumbers();
}

//-----------------------------------------------------------------------------------------
void ImpactEffects::RenderBursts() const
{
    for (const Burst& burst : m_bursts)
    {
        const float fade = ClampZeroToOne(burst.m_remainingSeconds / BURST_SECONDS);
        const Rgba8 color = burst.m_color.WithAlpha(static_cast<unsigned char>(120.f * fade));
        g_theRenderer->DrawDisc(burst.m_area, color, 24);
    }
}

//-----------------------------------------------------------------------------------------
void ImpactEffects::RenderDamageNumbers() const
{
    constexpr float TEXT_SCALE = 2.f;
    for (const DamageNumber& number : m_damageNumbers)
    {
        const float fade = ClampZeroToOne(number.m_remainingSeconds / (DAMAGE_NUMBER_SECONDS * 0.5f));
        const unsigned char alpha = static_cast<unsigned char>(255.f * fade);
        const String text = String::FromInt(number.m_damage);
        const Vec2 size = BitmapFont::GetTextDimensions(text, TEXT_SCALE);
        const Vec2 topLeft = (number.m_position - size * 0.5f).GetRounded();
        g_theRenderer->DrawText(topLeft + Vec2(2.f, 2.f), text, Rgba8::BLACK.WithAlpha(alpha),
                                TEXT_SCALE);
        g_theRenderer->DrawText(topLeft, text, number.m_color.WithAlpha(alpha), TEXT_SCALE);
    }
}
