#include "Game/Combat/CombatSystem.hpp"

#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
void CombatSystem::PerformAttack(const WeaponDefinition& weapon, const Vec2& origin,
                                 const Vec2& aimDirection, const AttackModifiers& modifiers)
{
    if (weapon.m_attackStyle == AttackStyle::Projectile)
    {
        LaunchProjectiles(weapon, origin, aimDirection, modifiers);
        return;
    }

    m_swings.emplace_back(origin, aimDirection, weapon.m_reach * modifiers.reachMultiplier,
                          weapon.m_arcRadians, weapon.m_damage * modifiers.damageMultiplier,
                          weapon.m_knockback * modifiers.knockbackMultiplier, weapon.m_color);
}

//-----------------------------------------------------------------------------------------
void CombatSystem::Update(float seconds, MobSwarm& swarm)
{
    for (MeleeSwing& swing : m_swings)
    {
        swing.Update(seconds, swarm);
    }
    for (Projectile& projectile : m_projectiles)
    {
        projectile.Update(seconds, swarm, m_impacts);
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
    m_impacts.Render();
    for (const Projectile& projectile : m_projectiles)
    {
        projectile.Render();
    }
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LaunchProjectiles(const WeaponDefinition& weapon, const Vec2& origin,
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

        Projectile::Launch launch;
        launch.m_position = origin;
        launch.m_direction = aimDirection.GetRotatedRadians(offsetRadians);
        launch.m_speed = weapon.m_projectileSpeed;
        launch.m_range = weapon.m_reach * modifiers.reachMultiplier;
        launch.m_radius = weapon.m_projectileRadius * modifiers.reachMultiplier;
        launch.m_damage = weapon.m_damage * modifiers.damageMultiplier;
        launch.m_knockback = weapon.m_knockback * modifiers.knockbackMultiplier;
        launch.m_pierceCount = weapon.m_projectilePierceCount;
        launch.m_explosionRadius = weapon.m_explosionRadius * modifiers.reachMultiplier;
        launch.m_color = weapon.m_color;
        m_projectiles.emplace_back(launch);
    }
}
