#include <doctest/doctest.h>

#include "Game/Abilities/AbilityLoadout.hpp"
#include "Game/Abilities/WeaponLoadouts.hpp"
#include "Game/Simulation/FixedTimestep.hpp"
#include "Game/Weapons/WeaponInventory.hpp"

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
