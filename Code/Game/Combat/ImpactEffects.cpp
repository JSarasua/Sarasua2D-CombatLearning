#include "Game/Combat/ImpactEffects.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"

//-----------------------------------------------------------------------------------------
void ImpactEffects::AddBurst(const Disc2& area, const Rgba8& color)
{
    m_bursts.push_back(Burst{area, color, BURST_SECONDS});
}

//-----------------------------------------------------------------------------------------
void ImpactEffects::Update(float seconds)
{
    for (Burst& burst : m_bursts)
    {
        burst.m_remainingSeconds -= seconds;
    }
    std::erase_if(m_bursts, [](const Burst& burst) { return burst.m_remainingSeconds <= 0.f; });
}

//-----------------------------------------------------------------------------------------
void ImpactEffects::Render() const
{
    for (const Burst& burst : m_bursts)
    {
        const float fade = ClampZeroToOne(burst.m_remainingSeconds / BURST_SECONDS);
        const Rgba8 color = burst.m_color.WithAlpha(static_cast<unsigned char>(120.f * fade));
        g_theRenderer->DrawDisc(burst.m_area, color, 24);
    }
}
