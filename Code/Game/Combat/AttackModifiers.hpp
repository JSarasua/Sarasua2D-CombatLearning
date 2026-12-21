#pragma once

#include <optional>

#include "Engine/Core/Rgba8.hpp"

//-----------------------------------------------------------------------------------------
// How one attack differs from the weapon's plain basic attack. Combo steps, heavy attacks,
// follow-up strikes and abilities are all described as one of these, which is what lets
// them stack: a roll strike on the last hit of a combo is the two combined.
//-----------------------------------------------------------------------------------------
struct AttackModifiers
{
    float damageMultiplier = 1.f;
    float reachMultiplier = 1.f;
    float knockbackMultiplier = 1.f;

    // Scales the wait before the next attack: below 1 is faster.
    float cooldownMultiplier = 1.f;

    float projectileSpeedMultiplier = 1.f;
    int extraProjectiles = 0;
    int extraPierce = 0;
    // After a hit, a shot can turn toward the nearest enemy it has not hit yet.
    int bounces = 0;

    // A full circle of projectiles instead of a fan aimed one way.
    int ringProjectileCount = 0;

    // Shots burst over this much more radius where they land, on top of the weapon's own.
    float extraExplosionRadius = 0.f;

    // What is hit is slowed by this fraction for slowSeconds; 1 stops it dead.
    float slowFraction = 0.f;
    float slowSeconds = 0.f;

    std::optional<float> arcRadians;
    std::optional<Rgba8> color;

    AttackModifiers CombinedWith(const AttackModifiers& other) const;
};
