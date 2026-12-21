#include "Game/Combat/AttackModifiers.hpp"

#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------
AttackModifiers AttackModifiers::CombinedWith(const AttackModifiers& other) const
{
    AttackModifiers combined = *this;
    combined.damageMultiplier *= other.damageMultiplier;
    combined.reachMultiplier *= other.reachMultiplier;
    combined.knockbackMultiplier *= other.knockbackMultiplier;
    combined.cooldownMultiplier *= other.cooldownMultiplier;
    combined.projectileSpeedMultiplier *= other.projectileSpeedMultiplier;
    combined.extraProjectiles += other.extraProjectiles;
    combined.extraPierce += other.extraPierce;
    combined.bounces += other.bounces;
    combined.ringProjectileCount = Max(combined.ringProjectileCount, other.ringProjectileCount);
    combined.extraExplosionRadius += other.extraExplosionRadius;
    combined.slowFraction = Max(combined.slowFraction, other.slowFraction);
    combined.slowSeconds = Max(combined.slowSeconds, other.slowSeconds);
    if (other.arcRadians) combined.arcRadians = other.arcRadians;
    if (other.color) combined.color = other.color;
    return combined;
}
