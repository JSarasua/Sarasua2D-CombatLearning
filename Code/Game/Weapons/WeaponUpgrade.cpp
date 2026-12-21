#include "Game/Weapons/WeaponUpgrade.hpp"

#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------
const WeaponUpgrade& WeaponUpgrade::Get(WeaponUpgradeId id)
{
    static const WeaponUpgrade UPGRADES[WEAPON_UPGRADE_COUNT] = {
        {
            .m_id = WeaponUpgradeId::RicochetBow,
            .m_weapon = WeaponKind::Bow,
            .m_name = "Ricochet Bow",
            .m_description = "Arrows bounce on to the nearest enemy they have not hit",
            .m_basicAttack = {.bounces = 2},
        },
        {
            .m_id = WeaponUpgradeId::BlastBow,
            .m_weapon = WeaponKind::Bow,
            .m_name = "Blast Bow",
            .m_description = "Arrows explode where they land, but fly a little slower",
            .m_basicAttack = {.damageMultiplier = 1.2f,
                              .cooldownMultiplier = 1.25f,
                              .projectileSpeedMultiplier = 0.8f,
                              .extraExplosionRadius = 60.f,
                              .color = Rgba8::FromHex(0xFF7A3CFF)},
        },
        {
            .m_id = WeaponUpgradeId::Lance,
            .m_weapon = WeaponKind::Greatsword,
            .m_name = "Lance",
            .m_description = "A long straight stab that runs through everything in its line",
            .m_basicAttack = {.damageMultiplier = 1.2f,
                              .reachMultiplier = 1.8f,
                              .knockbackMultiplier = 0.6f,
                              .arcRadians = ConvertDegreesToRadians(14.f)},
        },
        {
            .m_id = WeaponUpgradeId::WhirlingGreatsword,
            .m_weapon = WeaponKind::Greatsword,
            .m_name = "Whirling Greatsword",
            .m_description = "Hold attack to spin it around you for up to 3 seconds, moving slowly",
            .m_spinsWhileHeld = true,
        },
        {
            .m_id = WeaponUpgradeId::TwinDaggers,
            .m_weapon = WeaponKind::Shortsword,
            .m_name = "Twin Daggers",
            .m_description = "Cuts come much faster, each a little lighter",
            .m_basicAttack = {.damageMultiplier = 0.8f, .cooldownMultiplier = 0.55f},
        },
        {
            .m_id = WeaponUpgradeId::HookedBlade,
            .m_weapon = WeaponKind::Shortsword,
            .m_name = "Hooked Blade",
            .m_description = "Cuts catch and slow what they hit, so it can't keep up",
            .m_basicAttack = {.reachMultiplier = 1.15f, .slowFraction = 0.5f, .slowSeconds = 1.5f},
        },
        {
            .m_id = WeaponUpgradeId::StormStaff,
            .m_weapon = WeaponKind::Staff,
            .m_name = "Storm Staff",
            .m_description = "Casts three bolts in a fan",
            .m_basicAttack = {.damageMultiplier = 0.75f, .extraProjectiles = 2},
        },
        {
            .m_id = WeaponUpgradeId::FrostStaff,
            .m_weapon = WeaponKind::Staff,
            .m_name = "Frost Staff",
            .m_description = "Bolts freeze where they burst, slowing everything caught",
            .m_basicAttack = {.slowFraction = 0.6f, .slowSeconds = 2.f, .color = Rgba8::FromHex(0x7FD8FFFF)},
        },
    };
    return UPGRADES[static_cast<int>(id)];
}
