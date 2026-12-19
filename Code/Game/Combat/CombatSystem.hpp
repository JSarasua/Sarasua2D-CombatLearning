#pragma once

#include <vector>

#include "Engine/Math/Vec2.hpp"
#include "Game/Combat/AttackModifiers.hpp"
#include "Game/Combat/ImpactEffects.hpp"
#include "Game/Combat/MeleeSwing.hpp"
#include "Game/Combat/Projectile.hpp"

struct WeaponDefinition;
class MobSwarm;

//-----------------------------------------------------------------------------------------
// Owns every attack in flight and resolves what they hit.
//-----------------------------------------------------------------------------------------
class CombatSystem
{
public:
    void PerformAttack(const WeaponDefinition& weapon, const Vec2& origin,
                       const Vec2& aimDirection, const AttackModifiers& modifiers);
    void Update(float seconds, MobSwarm& swarm);
    void Render() const;

private:
    void LaunchProjectiles(const WeaponDefinition& weapon, const Vec2& origin,
                           const Vec2& aimDirection, const AttackModifiers& modifiers);

    static constexpr float EXTRA_PROJECTILE_SPREAD_RADIANS = 0.18f;

    std::vector<MeleeSwing> m_swings;
    std::vector<Projectile> m_projectiles;
    ImpactEffects m_impacts;
};
