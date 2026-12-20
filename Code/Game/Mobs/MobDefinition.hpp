#pragma once

#include "Engine/Core/Rgba8.hpp"

class RandomNumberGenerator;

enum class MobKind : int
{
    Shambler,
    Runner,
    Brute,
    Count
};

constexpr int MOB_KIND_COUNT = static_cast<int>(MobKind::Count);

struct MobDefinition
{
    static const MobDefinition& Get(MobKind kind);

    // Runners from danger 3, brutes from danger 5, more of both as it climbs.
    static MobKind RollKind(int dangerLevel, RandomNumberGenerator& rng);

    MobKind m_kind = MobKind::Shambler;
    const char* m_name = "";
    float m_maxHealth = 1.f;
    float m_speed = 0.f;
    float m_radius = 0.f;
    float m_contactDamage = 0.f;
    float m_knockbackResistance = 0.f;  // 0 takes all of it, 1 ignores it
    Rgba8 m_color;
};
