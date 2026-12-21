#pragma once

#include "Game/Combat/DamageCredit.hpp"

#include <vector>

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Vec2.hpp"

class HitTally;
class ImpactEffects;
class MobSwarm;

//-----------------------------------------------------------------------------------------
// A wall of force that rolls forward in a straight line, hitting every mob its front passes
// once, until it has travelled its range. It reaches what a swing cannot, and is widest
// where the crowd is thickest: far from the player.
//-----------------------------------------------------------------------------------------
class TravellingWave
{
public:
    struct Launch
    {
        Vec2 m_origin;
        Vec2 m_direction;
        float m_startWidth = 0.f;
        float m_endWidth = 0.f;
        float m_speed = 0.f;
        float m_range = 0.f;
        float m_damage = 0.f;
        float m_knockback = 0.f;
        Rgba8 m_color;
        DamageCredit m_credit;
    };

    explicit TravellingWave(const Launch& launch);

    void Update(float seconds, MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally);
    bool IsFinished() const;
    void Render() const;

private:
    float GetTravelled() const;
    float GetWidthAt(float travelled) const;
    bool HasAlreadyHit(int mobId) const;

    static constexpr float FADE_SECONDS = 0.15f;
    static constexpr float THICKNESS = 14.f;

    Launch m_launch;
    float m_elapsedSeconds = 0.f;
    std::vector<int> m_hitMobIds;
    bool m_hasReportedCrowd = false;
};
