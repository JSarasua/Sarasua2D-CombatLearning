#pragma once

#include <optional>

#include "Engine/Core/Rgba8.hpp"

//-----------------------------------------------------------------------------------------
// How one attack differs from the weapon's plain basic attack: what combos, heavy attacks,
// abilities and skill levels change.
//-----------------------------------------------------------------------------------------
struct AttackModifiers
{
    float damageMultiplier = 1.f;
    float reachMultiplier = 1.f;
    float knockbackMultiplier = 1.f;
    int extraProjectiles = 0;

    // A full circle of projectiles instead of a fan aimed one way.
    int ringProjectileCount = 0;

    std::optional<float> arcRadians;
    std::optional<Rgba8> color;
};
