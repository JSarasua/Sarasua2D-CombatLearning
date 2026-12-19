#include "Game/Mobs/MobDefinition.hpp"

//-----------------------------------------------------------------------------------------
const MobDefinition& MobDefinition::Get(MobKind kind)
{
    static const MobDefinition DEFINITIONS[MOB_KIND_COUNT] = {
        {
            .m_kind = MobKind::Shambler,
            .m_name = "Shambler",
            .m_maxHealth = 30.f,
            .m_speed = 70.f,
            .m_radius = 14.f,
            .m_contactDamage = 8.f,
            .m_color = Rgba8::FromHex(0x5E9E5AFF),
        },
        {
            .m_kind = MobKind::Runner,
            .m_name = "Runner",
            .m_maxHealth = 14.f,
            .m_speed = 140.f,
            .m_radius = 10.f,
            .m_contactDamage = 5.f,
            .m_color = Rgba8::FromHex(0xC9C255FF),
        },
        {
            .m_kind = MobKind::Brute,
            .m_name = "Brute",
            .m_maxHealth = 160.f,
            .m_speed = 50.f,
            .m_radius = 26.f,
            .m_contactDamage = 20.f,
            .m_knockbackResistance = 0.7f,
            .m_color = Rgba8::FromHex(0x9E3B3BFF),
        },
    };
    return DEFINITIONS[static_cast<int>(kind)];
}
