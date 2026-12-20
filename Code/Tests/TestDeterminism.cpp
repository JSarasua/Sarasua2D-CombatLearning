#include <doctest/doctest.h>

#include "Game/Simulation/DeterminismCheck.hpp"

//-----------------------------------------------------------------------------------------
// Lockstep multiplayer sends only inputs, so every machine must compute the same world
// from them. The first requirement is that one machine does: the same run played twice,
// with the same inputs, must match at every checkpoint.
//-----------------------------------------------------------------------------------------
static void CheckPlaysTheSameTwice(CombatStyle style, WeaponKind weapon)
{
    DeterminismCheck::Setup setup;
    setup.m_style = style;
    setup.m_weapon = weapon;
    setup.m_ticks = 60 * 30;
    setup.m_ticksBetweenCheckpoints = 60;

    const std::vector<DeterminismCheck::Checkpoint> first = DeterminismCheck::Play(setup);
    const std::vector<DeterminismCheck::Checkpoint> second = DeterminismCheck::Play(setup);
    REQUIRE(first.size() == second.size());
    REQUIRE(!first.empty());
    for (size_t index = 0; index < first.size(); ++index)
    {
        INFO("tick " << first[index].m_tick);
        REQUIRE(first[index].m_fingerprint == second[index].m_fingerprint);
    }
}

TEST_CASE("a run played twice with the same inputs is the same world at every checkpoint")
{
    for (int weapon = 0; weapon < WEAPON_KIND_COUNT; ++weapon)
    {
        CheckPlaysTheSameTwice(CombatStyle::LearnByUse, static_cast<WeaponKind>(weapon));
    }
    CheckPlaysTheSameTwice(CombatStyle::Rotation, WeaponKind::Bow);
}

TEST_CASE("different seeds make different worlds, so the fingerprint is not blind")
{
    DeterminismCheck::Setup setup;
    setup.m_ticks = 60 * 20;
    const std::vector<DeterminismCheck::Checkpoint> first = DeterminismCheck::Play(setup);
    setup.m_seed = 2u;
    const std::vector<DeterminismCheck::Checkpoint> second = DeterminismCheck::Play(setup);
    REQUIRE(!first.empty());
    CHECK(first.back().m_fingerprint != second.back().m_fingerprint);
}
