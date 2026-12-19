#pragma once

#include <vector>

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Disc2.hpp"

//-----------------------------------------------------------------------------------------
// Short-lived visuals that have no effect on play: spell bursts and the like.
//-----------------------------------------------------------------------------------------
class ImpactEffects
{
public:
    void AddBurst(const Disc2& area, const Rgba8& color);
    void Update(float seconds);
    void Render() const;

private:
    struct Burst
    {
        Disc2 m_area;
        Rgba8 m_color;
        float m_remainingSeconds = 0.f;
    };

    static constexpr float BURST_SECONDS = 0.25f;

    std::vector<Burst> m_bursts;
};
