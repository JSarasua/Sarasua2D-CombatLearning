#pragma once

#include "Game/Combat/DamageCredit.hpp"

#include <vector>

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Disc2.hpp"

class HitTally;
class ImpactEffects;
class MobSwarm;

//-----------------------------------------------------------------------------------------
// Orbs that circle the player for a while, striking whatever they touch. Each mob can only
// be struck by the ring once every REHIT_SECONDS, so standing in it hurts steadily rather
// than all at once.
//-----------------------------------------------------------------------------------------
class WardRing
{
public:
    struct Shape
    {
        int m_orbCount = 0;
        float m_orbitRadius = 0.f;
        float m_orbRadius = 0.f;
        float m_radiansPerSecond = 0.f;
        float m_damage = 0.f;
        float m_knockback = 0.f;
        float m_seconds = 0.f;
        Rgba8 m_color;
        DamageCredit m_credit;
    };

    WardRing(const Shape& shape, const Vec2& center);

    void FollowTo(const Vec2& center);
    void Update(float seconds, MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally);
    bool IsFinished() const;
    void Render() const;

private:
    struct RecentHit
    {
        int m_mobId = 0;
        float m_secondsLeft = 0.f;
    };

    Disc2 GetOrb(int index) const;
    bool WasHitRecently(int mobId) const;

    static constexpr float REHIT_SECONDS = 0.5f;
    static constexpr float FADE_SECONDS = 0.6f;

    Shape m_shape;
    Vec2 m_center;
    float m_angleRadians = 0.f;
    float m_secondsLeft = 0.f;
    std::vector<RecentHit> m_recentHits;
};
