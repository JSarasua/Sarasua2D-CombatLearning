#include "Game/Mobs/MobDefinition.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"

//-----------------------------------------------------------------------------------------
const MobDefinition& MobDefinition::Get(MobKind kind)
{
    static const MobDefinition DEFINITIONS[MOB_KIND_COUNT] = {
        {
            .m_kind = MobKind::Shambler,
            .m_name = "Shambler",
            .m_maxHealth = 70.f,
            .m_speed = 70.f,
            .m_radius = 14.f,
            .m_contactDamage = 10.f,
            .m_color = Rgba8::FromHex(0x5E9E5AFF),
        },
        {
            .m_kind = MobKind::Runner,
            .m_name = "Runner",
            .m_maxHealth = 30.f,
            .m_speed = 140.f,
            .m_radius = 10.f,
            .m_contactDamage = 6.f,
            .m_color = Rgba8::FromHex(0xC9C255FF),
        },
        {
            .m_kind = MobKind::Brute,
            .m_name = "Brute",
            .m_maxHealth = 380.f,
            .m_speed = 50.f,
            .m_radius = 26.f,
            .m_contactDamage = 24.f,
            .m_knockbackResistance = 0.7f,
            .m_color = Rgba8::FromHex(0x9E3B3BFF),
        },
    };
    return DEFINITIONS[static_cast<int>(kind)];
}

//-----------------------------------------------------------------------------------------
MobKind MobDefinition::RollKind(int dangerLevel, RandomNumberGenerator& rng)
{
    const float bruteChance = dangerLevel >= 4 ? Min(0.05f * (dangerLevel - 3), 0.3f) : 0.f;
    const float runnerChance = dangerLevel >= 2 ? Min(0.1f * (dangerLevel - 1), 0.4f) : 0.f;

    const float roll = rng.RollZeroToOne();
    if (roll < bruteChance) return MobKind::Brute;
    if (roll < bruteChance + runnerChance) return MobKind::Runner;
    return MobKind::Shambler;
}
