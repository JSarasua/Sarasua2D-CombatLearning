#include <doctest/doctest.h>

#include "Game/Abilities/AbilityLoadout.hpp"
#include "Game/Abilities/WeaponLoadouts.hpp"
#include "Game/Simulation/FixedTimestep.hpp"
#include <array>
#include <string>

#include "Game/Weapons/HeldWeapon.hpp"

TEST_CASE("dash only goes on the movement slot")
{
    AbilityLoadout loadout(WeaponKind::Bow);
    CHECK_FALSE(loadout.TryEquip(SkillId::Dash, AbilitySlot::Q));
    CHECK(loadout.TryEquip(SkillId::Dash, AbilitySlot::Movement));
    CHECK(loadout.IsEquippedIn(SkillId::Dash, AbilitySlot::Movement));
}

TEST_CASE("a weapon's heavy attack only goes in that weapon's loadout")
{
    AbilityLoadout bow(WeaponKind::Bow);
    CHECK_FALSE(bow.TryEquipInOpenSlot(SkillId::GreatswordHeavy));
    CHECK(bow.TryEquipInOpenSlot(SkillId::BowHeavy));
    CHECK(bow.GetEquipped(AbilitySlot::SecondaryAttack) == SkillId::BowHeavy);
}

TEST_CASE("heavy attack lands on right click even when it is not the first open slot")
{
    AbilityLoadout loadout(WeaponKind::Greatsword);
    CHECK(loadout.TryEquipInOpenSlot(SkillId::Whirlwind));
    CHECK(loadout.TryEquipInOpenSlot(SkillId::GreatswordHeavy));
    CHECK(loadout.GetEquipped(AbilitySlot::SecondaryAttack) == SkillId::GreatswordHeavy);
    CHECK(loadout.GetEquipped(AbilitySlot::R) == SkillId::Whirlwind);
}

TEST_CASE("an ability whose preferred slot is taken goes to the next open one")
{
    AbilityLoadout loadout(WeaponKind::Staff);
    CHECK(loadout.TryEquip(SkillId::Whirlwind, AbilitySlot::Q));
    CHECK(loadout.TryEquipInOpenSlot(SkillId::Shockwave));
    CHECK(loadout.GetEquipped(AbilitySlot::SecondaryAttack) == SkillId::Shockwave);
}

TEST_CASE("combos and follow-ups are not slotted, and nothing takes the primary attack slot")
{
    AbilityLoadout loadout(WeaponKind::Greatsword);
    CHECK_FALSE(loadout.TryEquipInOpenSlot(SkillId::GreatswordCleave));
    CHECK_FALSE(loadout.TryEquipInOpenSlot(SkillId::RollStrike));
    CHECK_FALSE(loadout.TryEquip(SkillId::Dash, AbilitySlot::PrimaryAttack));
}

TEST_CASE("each weapon keeps its own buttons, but shift is shared")
{
    WeaponLoadouts loadouts;
    loadouts.EquipNewlyLearned(SkillId::Whirlwind);
    loadouts.Unequip(WeaponKind::Bow, AbilitySlot::R);
    CHECK(loadouts.Get(WeaponKind::Greatsword).GetEquipped(AbilitySlot::R) == SkillId::Whirlwind);
    CHECK_FALSE(loadouts.Get(WeaponKind::Bow).GetEquipped(AbilitySlot::R).has_value());

    CHECK(loadouts.TryEquip(WeaponKind::Bow, SkillId::Roll, AbilitySlot::Movement));
    CHECK(loadouts.Get(WeaponKind::Staff).GetEquipped(AbilitySlot::Movement) == SkillId::Roll);
}

TEST_CASE("a weapon only takes upgrades made for it, and not one it already has")
{
    HeldWeapon bow(WeaponKind::Bow);
    CHECK(bow.CanTake(WeaponUpgradeId::RicochetBow));
    CHECK_FALSE(bow.CanTake(WeaponUpgradeId::Lance));

    CHECK_FALSE(bow.Take(WeaponUpgradeId::RicochetBow).has_value());
    CHECK_FALSE(bow.CanTake(WeaponUpgradeId::RicochetBow));
    CHECK(std::string(bow.GetName()) == "Ricochet Bow");
    CHECK(bow.GetBasicAttackModifiers().bounces > 0);
}

TEST_CASE("taking a new upgrade hands back the one it replaces")
{
    HeldWeapon staff(WeaponKind::Staff);
    staff.Take(WeaponUpgradeId::StormStaff);
    const std::optional<WeaponUpgradeId> replaced = staff.Take(WeaponUpgradeId::FrostStaff);
    REQUIRE(replaced.has_value());
    CHECK(*replaced == WeaponUpgradeId::StormStaff);
    CHECK(staff.GetUpgrade() == WeaponUpgradeId::FrostStaff);
}

TEST_CASE("every weapon has two upgrades")
{
    std::array<int, WEAPON_KIND_COUNT> counts = {};
    for (int index = 0; index < WEAPON_UPGRADE_COUNT; ++index)
    {
        ++counts[static_cast<int>(WeaponUpgrade::Get(static_cast<WeaponUpgradeId>(index)).m_weapon)];
        CHECK(WeaponUpgrade::Get(static_cast<WeaponUpgradeId>(index)).m_id == static_cast<WeaponUpgradeId>(index));
    }
    for (int count : counts)
    {
        CHECK(count == 2);
    }
}

TEST_CASE("a frame of exactly one tick runs exactly one tick")
{
    FixedTimestep timestep;
    int ticks = 0;
    for (int frame = 0; frame < 600; ++frame)
    {
        ticks += timestep.ConsumeTicks(FixedTimestep::TICK_SECONDS);
    }
    CHECK(ticks == 600);
}

TEST_CASE("a long hitch is not caught up all at once")
{
    FixedTimestep timestep;
    CHECK(timestep.ConsumeTicks(5.f) < 10);
    CHECK(timestep.ConsumeTicks(FixedTimestep::TICK_SECONDS) == 1);
}
