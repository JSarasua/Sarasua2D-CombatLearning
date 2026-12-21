#include "Game/Combat/Projectile.hpp"

#include <algorithm>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Combat/HitTally.hpp"
#include "Game/Combat/ImpactEffects.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/World/WorldMap.hpp"

//-----------------------------------------------------------------------------------------
Projectile::Projectile(const Launch& launch)
    : m_launch(launch)
    , m_position(launch.m_position)
    , m_remainingRange(launch.m_range)
    , m_remainingPierces(launch.m_pierceCount)
    , m_remainingBounces(launch.m_bounceCount)
{
}

//-----------------------------------------------------------------------------------------
void Projectile::Update(float seconds, MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally,
                        const WorldMap& world)
{
    if (m_isSpent) return;

    const float travel = m_launch.m_speed * seconds;
    m_position += m_launch.m_direction * travel;
    m_remainingRange -= travel;

    const Disc2 body(m_position, m_launch.m_radius);
    if (world.BlocksShot(body))
    {
        if (m_launch.m_explosionRadius > 0.f) Explode(swarm, impacts, tally);
        m_isSpent = true;
        return;
    }

    for (Mob& mob : swarm.GetMobs())
    {
        if (mob.IsDead() || HasAlreadyHit(mob.GetId())) continue;
        if (!body.Overlaps(mob.GetBody())) continue;

        if (m_launch.m_explosionRadius > 0.f)
        {
            Explode(swarm, impacts, tally);
            return;
        }

        const DamageDealt dealt = mob.TakeDamage(m_launch.m_damage, m_launch.m_direction, m_launch.m_knockback);
        impacts.AddDamageNumber(mob.GetPosition() - Vec2(0.f, mob.GetBody().radius),
                                m_launch.m_damage, m_launch.m_color);
        if (m_launch.m_slowSeconds > 0.f) mob.Slow(m_launch.m_slowFraction, m_launch.m_slowSeconds);
        tally.CountHit(m_launch.m_source, m_launch.m_credit, dealt);
        m_hitMobIds.push_back(mob.GetId());
        if (m_remainingBounces > 0 && TryBounce(swarm)) return;
        if (m_remainingPierces-- <= 0)
        {
            m_isSpent = true;
            return;
        }
    }

    if (m_remainingRange <= 0.f)
    {
        if (m_launch.m_explosionRadius > 0.f)
        {
            Explode(swarm, impacts, tally);
        }
        m_isSpent = true;
    }
}

//-----------------------------------------------------------------------------------------
bool Projectile::IsSpent() const
{
    return m_isSpent;
}

//-----------------------------------------------------------------------------------------
void Projectile::Render() const
{
    const Disc2 body(m_position, m_launch.m_radius);
    const Vec2 tail = m_position - m_launch.m_direction * (m_launch.m_radius * 3.f);
    g_theRenderer->DrawLine(tail, m_position, m_launch.m_color.WithAlpha(140),
                            m_launch.m_radius);
    g_theRenderer->DrawDisc(body, m_launch.m_color, 12);
}

//-----------------------------------------------------------------------------------------
bool Projectile::HasAlreadyHit(int mobId) const
{
    return std::find(m_hitMobIds.begin(), m_hitMobIds.end(), mobId) != m_hitMobIds.end();
}

//-----------------------------------------------------------------------------------------
bool Projectile::TryBounce(const MobSwarm& swarm)
{
    const Mob* nearest = nullptr;
    float nearestDistance = BOUNCE_RANGE;
    for (const Mob& mob : swarm.GetMobs())
    {
        if (mob.IsDead() || HasAlreadyHit(mob.GetId())) continue;
        const float distance = mob.GetPosition().GetDistanceTo(m_position);
        if (distance >= nearestDistance) continue;
        nearest = &mob;
        nearestDistance = distance;
    }
    if (!nearest) return false;

    --m_remainingBounces;
    m_launch.m_direction = (nearest->GetPosition() - m_position).GetNormalized();
    m_launch.m_damage *= DAMAGE_GAIN_PER_BOUNCE;
    m_remainingRange = BOUNCE_RANGE;
    return true;
}

//-----------------------------------------------------------------------------------------
void Projectile::Explode(MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally)
{
    const Disc2 blast(m_position, m_launch.m_explosionRadius);
    for (Mob& mob : swarm.GetMobs())
    {
        if (mob.IsDead() || !blast.Overlaps(mob.GetBody())) continue;
        const DamageDealt dealt = mob.TakeDamage(m_launch.m_damage, mob.GetPosition() - m_position, m_launch.m_knockback);
        impacts.AddDamageNumber(mob.GetPosition() - Vec2(0.f, mob.GetBody().radius),
                                m_launch.m_damage, m_launch.m_color);
        if (m_launch.m_slowSeconds > 0.f) mob.Slow(m_launch.m_slowFraction, m_launch.m_slowSeconds);
        tally.CountHit(m_launch.m_source, m_launch.m_credit, dealt);
    }
    impacts.AddBurst(blast, m_launch.m_color);
    m_isSpent = true;
}
