#include "Game/Weapons/WeaponDefinition.hpp"

#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------
const WeaponDefinition& WeaponDefinition::Get(WeaponKind kind)
{
    static const WeaponDefinition DEFINITIONS[WEAPON_KIND_COUNT] = {
        {
            .m_kind = WeaponKind::Greatsword,
            .m_name = "Greatsword",
            .m_description = "Slow, wide, crushing swings",
            .m_attackStyle = AttackStyle::MeleeArc,
            .m_damage = 34.f,
            .m_secondsBetweenAttacks = 0.95f,
            .m_reach = 120.f,
            .m_arcRadians = ConvertDegreesToRadians(150.f),
            .m_knockback = 260.f,
            .m_color = Rgba8::FromHex(0xF29B38FF),
        },
        {
            .m_kind = WeaponKind::Shortsword,
            .m_name = "Shortsword",
            .m_description = "Quick, close cuts",
            .m_attackStyle = AttackStyle::MeleeArc,
            .m_damage = 11.f,
            .m_secondsBetweenAttacks = 0.28f,
            .m_reach = 78.f,
            .m_arcRadians = ConvertDegreesToRadians(100.f),
            .m_knockback = 80.f,
            .m_color = Rgba8::FromHex(0xD8E0EEFF),
        },
        {
            .m_kind = WeaponKind::Bow,
            .m_name = "Bow",
            .m_description = "Long range arrows that pierce",
            .m_attackStyle = AttackStyle::Projectile,
            .m_damage = 16.f,
            .m_secondsBetweenAttacks = 0.55f,
            .m_reach = 700.f,
            .m_projectileSpeed = 900.f,
            .m_projectileRadius = 5.f,
            .m_projectilePierceCount = 1,
            .m_knockback = 60.f,
            .m_color = Rgba8::FromHex(0x9BD16AFF),
        },
        {
            .m_kind = WeaponKind::Staff,
            .m_name = "Staff",
            .m_description = "Spell bolts that burst on impact",
            .m_attackStyle = AttackStyle::Projectile,
            .m_damage = 22.f,
            .m_secondsBetweenAttacks = 0.8f,
            .m_reach = 520.f,
            .m_projectileSpeed = 520.f,
            .m_projectileRadius = 12.f,
            .m_explosionRadius = 55.f,
            .m_knockback = 120.f,
            .m_color = Rgba8::FromHex(0xA77BFFFF),
        },
    };
    return DEFINITIONS[static_cast<int>(kind)];
}
