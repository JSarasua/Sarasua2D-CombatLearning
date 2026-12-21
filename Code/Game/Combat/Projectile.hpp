#pragma once

#include <vector>

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Disc2.hpp"
#include "Game/Combat/AttackSource.hpp"
#include "Game/Combat/DamageCredit.hpp"

class HitTally;
class MobSwarm;
class ImpactEffects;
class WorldMap;

class Projectile
{
public:
    struct Launch
    {
        Vec2 m_position;
        Vec2 m_direction;
        float m_speed = 0.f;
        float m_range = 0.f;
        float m_radius = 0.f;
        float m_damage = 0.f;
        float m_knockback = 0.f;
        int m_pierceCount = 0;
        int m_bounceCount = 0;
        float m_explosionRadius = 0.f;
        float m_slowFraction = 0.f;
        float m_slowSeconds = 0.f;
        Rgba8 m_color;
        AttackSource m_source = AttackSource::BasicAttack;
        DamageCredit m_credit;
    };

    explicit Projectile(const Launch& launch);

    void Update(float seconds, MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally,
                const WorldMap& world);
    bool IsSpent() const;
    void Render() const;

private:
    bool HasAlreadyHit(int mobId) const;
    // Turns toward the nearest enemy not hit yet; false when there is none in reach.
    bool TryBounce(const MobSwarm& swarm);

    static constexpr float BOUNCE_RANGE = 320.f;
    static constexpr float DAMAGE_GAIN_PER_BOUNCE = 1.2f;
    void Explode(MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally);

    Launch m_launch;
    Vec2 m_position;
    float m_remainingRange = 0.f;
    int m_remainingPierces = 0;
    int m_remainingBounces = 0;
    std::vector<int> m_hitMobIds;
    bool m_isSpent = false;
};
