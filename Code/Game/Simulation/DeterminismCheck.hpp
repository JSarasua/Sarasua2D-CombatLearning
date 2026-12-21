#pragma once

#include <cstdint>
#include <vector>

#include "Game/Run/CombatStyle.hpp"
#include "Game/Run/GameMode.hpp"
#include "Game/Weapons/WeaponKind.hpp"

//-----------------------------------------------------------------------------------------
// Plays a run with the AutoPilot, with no window, and records the world's fingerprint at
// regular ticks. Two machines that print the same list computed the same game, which is
// what lockstep multiplayer depends on.
//
//   CombatLearning --determinism
//
// prints the list for one and two players, both modes, both styles and every weapon.
//-----------------------------------------------------------------------------------------
class DeterminismCheck
{
public:
    struct Checkpoint
    {
        int m_tick = 0;
        uint64_t m_fingerprint = 0;
    };

    struct Setup
    {
        GameMode m_mode = GameMode::Survival;
        CombatStyle m_style = CombatStyle::LearnByUse;
        WeaponKind m_weapon = WeaponKind::Greatsword;
        unsigned int m_seed = 1u;
        // Every seat is played by an AutoPilot.
        int m_playerCount = 1;
        int m_ticks = 60 * 60 * 3;
        int m_ticksBetweenCheckpoints = 60 * 10;
    };

    static std::vector<Checkpoint> Play(const Setup& setup);
    // Every weapon in both styles, for a machine-to-machine comparison.
    static void PrintAll();
    // One run, every tick, with the pieces of the fingerprint spelled out, to find the first
    // tick where two machines disagree and what they disagree about.
    static void PrintTrace(int ticks);

private:
    static void PrintCheckpoints(const Setup& setup, const std::vector<Checkpoint>& checkpoints);
};
