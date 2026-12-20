#include <doctest/doctest.h>

#include "Game/Abilities/AbilityLoadout.hpp"
#include "Game/Simulation/FixedTimestep.hpp"
#include "Game/Weapons/WeaponInventory.hpp"

TEST_CASE("sprint only goes on the movement slot")
{
    AbilityLoadout loadout;
    CHECK_FALSE(loadout.TryEquip(SkillId::Sprint, AbilitySlot::Q));
    CHECK(loadout.TryEquip(SkillId::Sprint, AbilitySlot::Movement));
    CHECK(loadout.IsEquippedIn(SkillId::Sprint, AbilitySlot::Movement));
}

TEST_CASE("a newly learned movement ability finds the movement slot on its own")
{
    AbilityLoadout loadout;
    CHECK(loadout.TryEquipInOpenSlot(SkillId::Sprint));
    CHECK(loadout.GetEquipped(AbilitySlot::Movement) == SkillId::Sprint);
}

TEST_CASE("heavy attack lands on right click even when it is not the first open slot")
{
    AbilityLoadout loadout;
    CHECK(loadout.TryEquipInOpenSlot(SkillId::Whirlwind));
    CHECK(loadout.TryEquipInOpenSlot(SkillId::HeavyAttack));
    CHECK(loadout.GetEquipped(AbilitySlot::SecondaryAttack) == SkillId::HeavyAttack);
    CHECK(loadout.GetEquipped(AbilitySlot::Q) == SkillId::Whirlwind);
}

TEST_CASE("an ability whose preferred slot is taken goes to the next open one")
{
    AbilityLoadout loadout;
    CHECK(loadout.TryEquip(SkillId::Whirlwind, AbilitySlot::E));
    CHECK(loadout.TryEquipInOpenSlot(SkillId::Shockwave));
    CHECK(loadout.GetEquipped(AbilitySlot::SecondaryAttack) == SkillId::Shockwave);
}

TEST_CASE("combos are not slotted, and nothing takes the primary attack slot")
{
    AbilityLoadout loadout;
    CHECK_FALSE(loadout.TryEquipInOpenSlot(SkillId::TwoHitCombo));
    CHECK_FALSE(loadout.TryEquip(SkillId::Sprint, AbilitySlot::PrimaryAttack));
}

TEST_CASE("weapon cycling wraps in both directions")
{
    WeaponInventory weapons(WeaponKind::Bow);
    weapons.Add(WeaponKind::Staff);
    weapons.Add(WeaponKind::Greatsword);

    weapons.CycleBy(-1);
    CHECK(weapons.GetHeld() == WeaponKind::Greatsword);
    weapons.CycleBy(1);
    CHECK(weapons.GetHeld() == WeaponKind::Bow);
    weapons.CycleBy(4);
    CHECK(weapons.GetHeld() == WeaponKind::Staff);
}

TEST_CASE("finding a weapon you already have does not add a second one")
{
    WeaponInventory weapons(WeaponKind::Bow);
    weapons.Add(WeaponKind::Bow);
    CHECK(weapons.GetCount() == 1);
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
