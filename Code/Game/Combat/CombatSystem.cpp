#include "Game/Combat/CombatSystem.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
void CombatSystem::PerformAttack(const WeaponDefinition& weapon, const Vec2& origin,
                                 const Vec2& aimDirection, const AttackModifiers& modifiers,
                                 AttackSource source)
{
    if (weapon.m_attackStyle == AttackStyle::Projectile)
    {
        if (modifiers.ringProjectileCount > 0)
        {
            LaunchProjectileRing(weapon, origin, modifiers, source);
        }
        else
        {
            LaunchProjectileFan(weapon, origin, aimDirection, modifiers, source);
        }
        return;
    }

    m_swings.push_back(MeleeSwing::MakeBlade(origin, aimDirection, weapon.m_reach * modifiers.reachMultiplier,
                                             modifiers.arcRadians.value_or(weapon.m_arcRadians),
                                             weapon.m_damage * modifiers.damageMultiplier,
                                             weapon.m_knockback * modifiers.knockbackMultiplier,
                                             modifiers.color.value_or(weapon.m_color), m_nextSweepSign,
                                             source));
    m_nextSweepSign = -m_nextSweepSign;
}

//-----------------------------------------------------------------------------------------
void CombatSystem::PerformBurst(const Vec2& origin, float radius, float damage, float knockback,
                                const Rgba8& color, float chillSeconds)
{
    m_swings.push_back(
        MeleeSwing::MakeBurst(origin, radius, damage, knockback, color, chillSeconds, AttackSource::Ability));
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LaunchWave(const TravellingWave::Launch& launch)
{
    m_waves.emplace_back(launch);
}

//-----------------------------------------------------------------------------------------
void CombatSystem::RaiseWards(const WardRing::Shape& shape, const Vec2& center)
{
    m_wards.emplace(shape, center);
}

//-----------------------------------------------------------------------------------------
void CombatSystem::MoveWardsTo(const Vec2& center)
{
    if (m_wards) m_wards->FollowTo(center);
}

//-----------------------------------------------------------------------------------------
bool CombatSystem::AreWardsUp() const
{
    return m_wards && !m_wards->IsFinished();
}

//-----------------------------------------------------------------------------------------
HitTally CombatSystem::TakeHitTally()
{
    const HitTally tally = m_hitTally;
    m_hitTally = HitTally();
    return tally;
}

//-----------------------------------------------------------------------------------------
void CombatSystem::Update(float seconds, MobSwarm& swarm, const WorldMap& world)
{
    for (MeleeSwing& swing : m_swings)
    {
        swing.Update(seconds, swarm, m_impacts, m_hitTally);
    }
    for (Projectile& projectile : m_projectiles)
    {
        projectile.Update(seconds, swarm, m_impacts, m_hitTally, world);
    }
    for (TravellingWave& wave : m_waves)
    {
        wave.Update(seconds, swarm, m_impacts, m_hitTally);
    }
    if (m_wards)
    {
        m_wards->Update(seconds, swarm, m_impacts, m_hitTally);
        if (m_wards->IsFinished()) m_wards.reset();
    }
    m_impacts.Update(seconds);

    std::erase_if(m_swings, [](const MeleeSwing& swing) { return swing.IsFinished(); });
    std::erase_if(m_projectiles, [](const Projectile& projectile) { return projectile.IsSpent(); });
    std::erase_if(m_waves, [](const TravellingWave& wave) { return wave.IsFinished(); });
}

//-----------------------------------------------------------------------------------------
void CombatSystem::Render() const
{
    for (const MeleeSwing& swing : m_swings)
    {
        swing.Render();
    }
    for (const Projectile& projectile : m_projectiles)
    {
        projectile.Render();
    }
    for (const TravellingWave& wave : m_waves)
    {
        wave.Render();
    }
    if (m_wards) m_wards->Render();
    m_impacts.Render();
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LaunchProjectileFan(const WeaponDefinition& weapon, const Vec2& origin,
                                       const Vec2& aimDirection,
                                       const AttackModifiers& modifiers, AttackSource source)
{
    const int projectileCount = 1 + modifiers.extraProjectiles;
    const float spreadRadians =
        EXTRA_PROJECTILE_SPREAD_RADIANS * static_cast<float>(projectileCount - 1);

    for (int index = 0; index < projectileCount; ++index)
    {
        const float offsetRadians =
            projectileCount == 1
                ? 0.f
                : -spreadRadians * 0.5f +
                      spreadRadians * static_cast<float>(index) /
                          static_cast<float>(projectileCount - 1);
        LaunchProjectile(weapon, origin, aimDirection.GetRotatedRadians(offsetRadians), modifiers, source);
    }
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LaunchProjectileRing(const WeaponDefinition& weapon, const Vec2& origin,
                                        const AttackModifiers& modifiers, AttackSource source)
{
    const float stepRadians = TWO_PI / static_cast<float>(modifiers.ringProjectileCount);
    for (int index = 0; index < modifiers.ringProjectileCount; ++index)
    {
        const Vec2 direction = Vec2::MakeFromPolarRadians(stepRadians * static_cast<float>(index));
        LaunchProjectile(weapon, origin, direction, modifiers, source);
    }
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LaunchProjectile(const WeaponDefinition& weapon, const Vec2& origin,
                                    const Vec2& direction, const AttackModifiers& modifiers,
                                    AttackSource source)
{
    Projectile::Launch launch;
    launch.m_position = origin;
    launch.m_direction = direction;
    launch.m_speed = weapon.m_projectileSpeed * modifiers.projectileSpeedMultiplier;
    launch.m_range = weapon.m_reach * modifiers.reachMultiplier;
    launch.m_radius = weapon.m_projectileRadius * modifiers.reachMultiplier;
    launch.m_damage = weapon.m_damage * modifiers.damageMultiplier;
    launch.m_knockback = weapon.m_knockback * modifiers.knockbackMultiplier;
    launch.m_pierceCount = weapon.m_projectilePierceCount + modifiers.extraPierce;
    launch.m_explosionRadius = weapon.m_explosionRadius * modifiers.reachMultiplier;
    launch.m_color = modifiers.color.value_or(weapon.m_color);
    launch.m_source = source;
    m_projectiles.emplace_back(launch);
}
