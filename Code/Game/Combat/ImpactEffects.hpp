#pragma once

#include <vector>

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Disc2.hpp"

//-----------------------------------------------------------------------------------------
// Short-lived visuals that have no effect on play: spell bursts and damage numbers.
//-----------------------------------------------------------------------------------------
class ImpactEffects
{
public:
    void AddBurst(const Disc2& area, const Rgba8& color);
    void AddDamageNumber(const Vec2& position, float damage, const Rgba8& color);
    void Update(float seconds);
    void Render() const;

private:
    struct Burst
    {
        Disc2 m_area;
        Rgba8 m_color;
        float m_remainingSeconds = 0.f;
    };

    struct DamageNumber
    {
        Vec2 m_position;
        int m_damage = 0;
        Rgba8 m_color;
        float m_remainingSeconds = 0.f;
    };

    void RenderBursts() const;
    void RenderDamageNumbers() const;

    static constexpr float BURST_SECONDS = 0.25f;
    static constexpr float DAMAGE_NUMBER_SECONDS = 0.7f;
    static constexpr float DAMAGE_NUMBER_RISE_PER_SECOND = 60.f;

    std::vector<Burst> m_bursts;
    std::vector<DamageNumber> m_damageNumbers;
};
