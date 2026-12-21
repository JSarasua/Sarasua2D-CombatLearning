#include "Game/Simulation/DeterminismCheck.hpp"

#include <bit>
#include <cstdio>

#include "Game/Input/AutoPilot.hpp"
#include "Game/Input/PlayerCommand.hpp"
#include "Game/Run/Run.hpp"
#include "Game/Simulation/FixedTimestep.hpp"
#include "Game/Simulation/WorldFingerprint.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
std::vector<DeterminismCheck::Checkpoint> DeterminismCheck::Play(const Setup& setup)
{
    std::vector<PlayerSetup> players;
    std::vector<AutoPilot> pilots;
    for (int seat = 0; seat < setup.m_playerCount; ++seat)
    {
        // Teammates take the next weapons along, so a party mixes them.
        const WeaponKind weapon = static_cast<WeaponKind>((static_cast<int>(setup.m_weapon) + seat) % WEAPON_KIND_COUNT);
        players.push_back(PlayerSetup{weapon, setup.m_style});
        pilots.emplace_back(seat);
    }
    Run run(setup.m_mode, players, setup.m_seed);
    std::vector<PlayerCommand> commands(players.size());
    std::vector<Checkpoint> checkpoints;
    for (int tick = 1; tick <= setup.m_ticks && !run.IsOver(); ++tick)
    {
        for (int seat = 0; seat < setup.m_playerCount; ++seat)
        {
            commands[seat] = pilots[seat].TakeCommandForTick(run, FixedTimestep::TICK_SECONDS);
        }
        run.Tick(commands, FixedTimestep::TICK_SECONDS);
        run.TakeAnnouncements();
        if (tick % setup.m_ticksBetweenCheckpoints == 0)
        {
            checkpoints.push_back(Checkpoint{tick, WorldFingerprint::Of(run)});
        }
    }
    return checkpoints;
}

//-----------------------------------------------------------------------------------------
void DeterminismCheck::PrintTrace(int ticks)
{
    Run run(GameMode::Survival, CombatStyle::LearnByUse, WeaponKind::Greatsword, 1u);
    AutoPilot pilot;
    for (int tick = 1; tick <= ticks && !run.IsOver(); ++tick)
    {
        const PlayerCommand command = pilot.TakeCommandForTick(run, FixedTimestep::TICK_SECONDS);
        run.Tick(command, FixedTimestep::TICK_SECONDS);
        run.TakeAnnouncements();
        const Vec2& player = run.GetPlayer().GetPosition();
        std::printf("[trace] %d %016llx move=%08x,%08x aim=%08x,%08x player=%08x,%08x mobs=%d",
                    tick, static_cast<unsigned long long>(WorldFingerprint::Of(run)),
                    std::bit_cast<uint32_t>(command.moveDirection.x), std::bit_cast<uint32_t>(command.moveDirection.y),
                    std::bit_cast<uint32_t>(command.aimWorldPosition.x),
                    std::bit_cast<uint32_t>(command.aimWorldPosition.y), std::bit_cast<uint32_t>(player.x),
                    std::bit_cast<uint32_t>(player.y), static_cast<int>(run.GetMobs().GetMobs().size()));
        for (const Mob& mob : run.GetMobs().GetMobs())
        {
            std::printf(" %d:%08x,%08x", mob.GetId(), std::bit_cast<uint32_t>(mob.GetPosition().x),
                        std::bit_cast<uint32_t>(mob.GetPosition().y));
        }
        std::printf("\n");
    }
}

//-----------------------------------------------------------------------------------------
void DeterminismCheck::PrintAll()
{
    const GameMode modes[] = {GameMode::Survival, GameMode::Expedition};
    for (int playerCount = 1; playerCount <= 2; ++playerCount)
    {
        for (GameMode mode : modes)
        {
            for (int style = 0; style < COMBAT_STYLE_COUNT; ++style)
            {
                for (int weapon = 0; weapon < WEAPON_KIND_COUNT; ++weapon)
                {
                    Setup setup;
                    setup.m_mode = mode;
                    setup.m_style = static_cast<CombatStyle>(style);
                    setup.m_weapon = static_cast<WeaponKind>(weapon);
                    setup.m_playerCount = playerCount;
                    PrintCheckpoints(setup, Play(setup));
                }
            }
        }
    }
}

//-----------------------------------------------------------------------------------------
void DeterminismCheck::PrintCheckpoints(const Setup& setup, const std::vector<Checkpoint>& checkpoints)
{
    std::printf("[determinism] %dP %s %s %s:", setup.m_playerCount, GameModeInfo::Get(setup.m_mode).m_name,
                CombatStyleInfo::Get(setup.m_style).m_name, WeaponDefinition::Get(setup.m_weapon).m_name);
    for (const Checkpoint& checkpoint : checkpoints)
    {
        std::printf(" %d=%016llx", checkpoint.m_tick, static_cast<unsigned long long>(checkpoint.m_fingerprint));
    }
    std::printf("\n");
}
