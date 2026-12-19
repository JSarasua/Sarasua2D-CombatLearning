#pragma once

//-----------------------------------------------------------------------------------------
// How one attack differs from the weapon's plain basic attack: what combos, heavy attacks
// and skill levels change.
//-----------------------------------------------------------------------------------------
struct AttackModifiers
{
    float damageMultiplier = 1.f;
    float reachMultiplier = 1.f;
    float knockbackMultiplier = 1.f;
    int extraProjectiles = 0;
};
