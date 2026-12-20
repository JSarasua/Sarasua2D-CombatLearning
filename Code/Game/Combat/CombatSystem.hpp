#pragma once

#include <vector>

#include "Engine/Math/Vec2.hpp"
#include "Game/Combat/AttackModifiers.hpp"
#include "Game/Combat/ImpactEffects.hpp"
#include "Game/Combat/MeleeSwing.hpp"
#include "Game/Combat/Projectile.hpp"

struct WeaponDefinition;
class MobSwarm;
class WorldMap;

//-----------------------------------------------------------------------------------------
// Owns every attack in flight and resolves what they hit.
//-----------------------------------------------------------------------------------------
class CombatSystem
{
public:
    void PerformAttack(const WeaponDefinition& weapon, const Vec2& origin,
                       const Vec2& aimDirection, const AttackModifiers& modifiers);

    // A hit in every direction that belongs to no weapon.
    void PerformBurst(const Vec2& origin, float radius, float damage, float knockback,
                      const Rgba8& color);

    void Update(float seconds, MobSwarm& swarm, const WorldMap& world);
    void Render() const;

private:
    void LaunchProjectileFan(const WeaponDefinition& weapon, const Vec2& origin,
                             const Vec2& aimDirection, const AttackModifiers& modifiers);
    void LaunchProjectileRing(const WeaponDefinition& weapon, const Vec2& origin,
                              const AttackModifiers& modifiers);
    void LaunchProjectile(const WeaponDefinition& weapon, const Vec2& origin,
                          const Vec2& direction, const AttackModifiers& modifiers);

    static constexpr float EXTRA_PROJECTILE_SPREAD_RADIANS = 0.18f;

    std::vector<MeleeSwing> m_swings;
    float m_nextSweepSign = 1.f;
    std::vector<Projectile> m_projectiles;
    ImpactEffects m_impacts;
};
