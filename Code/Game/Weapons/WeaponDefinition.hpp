#pragma once

#include "Engine/Core/Rgba8.hpp"
#include "Game/Weapons/WeaponKind.hpp"

enum class AttackStyle
{
    MeleeArc,
    Projectile,
};

//-----------------------------------------------------------------------------------------
// The tuning for one weapon. All four live in one table in WeaponDefinition.cpp.
//-----------------------------------------------------------------------------------------
struct WeaponDefinition
{
    static const WeaponDefinition& Get(WeaponKind kind);

    WeaponKind m_kind = WeaponKind::Greatsword;
    const char* m_name = "";
    const char* m_description = "";
    AttackStyle m_attackStyle = AttackStyle::MeleeArc;
    float m_damage = 0.f;
    float m_secondsBetweenAttacks = 1.f;
    float m_reach = 0.f;  // swing radius, or how far a projectile flies
    float m_arcRadians = 0.f;
    float m_projectileSpeed = 0.f;
    float m_projectileRadius = 0.f;
    int m_projectilePierceCount = 0;
    float m_explosionRadius = 0.f;
    float m_knockback = 0.f;
    Rgba8 m_color;
};
