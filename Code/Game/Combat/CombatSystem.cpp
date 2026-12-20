#include "Game/Combat/CombatSystem.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
void CombatSystem::PerformAttack(const WeaponDefinition& weapon, const Vec2& origin,
                                 const Vec2& aimDirection, const AttackModifiers& modifiers)
{
    if (weapon.m_attackStyle == AttackStyle::Projectile)
    {
        if (modifiers.ringProjectileCount > 0)
        {
            LaunchProjectileRing(weapon, origin, modifiers);
        }
        else
        {
            LaunchProjectileFan(weapon, origin, aimDirection, modifiers);
        }
        return;
    }

    m_swings.push_back(MeleeSwing::MakeBlade(origin, aimDirection, weapon.m_reach * modifiers.reachMultiplier,
                                             modifiers.arcRadians.value_or(weapon.m_arcRadians),
                                             weapon.m_damage * modifiers.damageMultiplier,
                                             weapon.m_knockback * modifiers.knockbackMultiplier,
                                             modifiers.color.value_or(weapon.m_color), m_nextSweepSign));
    m_nextSweepSign = -m_nextSweepSign;
}

//-----------------------------------------------------------------------------------------
void CombatSystem::PerformBurst(const Vec2& origin, float radius, float damage, float knockback,
                                const Rgba8& color)
{
    m_swings.push_back(MeleeSwing::MakeBurst(origin, radius, damage, knockback, color));
}

//-----------------------------------------------------------------------------------------
void CombatSystem::Update(float seconds, MobSwarm& swarm, const WorldMap& world)
{
    for (MeleeSwing& swing : m_swings)
    {
        swing.Update(seconds, swarm, m_impacts);
    }
    for (Projectile& projectile : m_projectiles)
    {
        projectile.Update(seconds, swarm, m_impacts, world);
    }
    m_impacts.Update(seconds);

    std::erase_if(m_swings, [](const MeleeSwing& swing) { return swing.IsFinished(); });
    std::erase_if(m_projectiles, [](const Projectile& projectile) { return projectile.IsSpent(); });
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
    m_impacts.Render();
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LaunchProjectileFan(const WeaponDefinition& weapon, const Vec2& origin,
                                       const Vec2& aimDirection,
                                       const AttackModifiers& modifiers)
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
        LaunchProjectile(weapon, origin, aimDirection.GetRotatedRadians(offsetRadians), modifiers);
    }
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LaunchProjectileRing(const WeaponDefinition& weapon, const Vec2& origin,
                                        const AttackModifiers& modifiers)
{
    const float stepRadians = TWO_PI / static_cast<float>(modifiers.ringProjectileCount);
    for (int index = 0; index < modifiers.ringProjectileCount; ++index)
    {
        const Vec2 direction = Vec2::MakeFromPolarRadians(stepRadians * static_cast<float>(index));
        LaunchProjectile(weapon, origin, direction, modifiers);
    }
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LaunchProjectile(const WeaponDefinition& weapon, const Vec2& origin,
                                    const Vec2& direction, const AttackModifiers& modifiers)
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
    m_projectiles.emplace_back(launch);
}
