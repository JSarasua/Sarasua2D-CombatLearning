#include "Game/Network/LockstepInputs.hpp"

#include <algorithm>

//-----------------------------------------------------------------------------------------
LockstepInputs::LockstepInputs(int playerCount)
    : m_playerCount(playerCount)
{
    for (int tick = 0; tick < INPUT_DELAY_TICKS; ++tick)
    {
        for (int seat = 0; seat < playerCount; ++seat)
        {
            Add(seat, tick, PlayerCommand());
        }
    }
}

//-----------------------------------------------------------------------------------------
void LockstepInputs::Add(int seat, int tick, const PlayerCommand& command)
{
    if (seat < 0 || seat >= m_playerCount) return;
    std::vector<std::optional<PlayerCommand>>& commands = m_commandsByTick[tick];
    commands.resize(m_playerCount);
    if (!commands[seat]) commands[seat] = command;
}

//-----------------------------------------------------------------------------------------
bool LockstepInputs::HasAll(int tick) const
{
    const auto found = m_commandsByTick.find(tick);
    if (found == m_commandsByTick.end()) return false;
    return std::all_of(found->second.begin(), found->second.end(),
                       [](const std::optional<PlayerCommand>& command) { return command.has_value(); });
}

//-----------------------------------------------------------------------------------------
std::vector<PlayerCommand> LockstepInputs::Take(int tick)
{
    std::vector<PlayerCommand> commands;
    for (const std::optional<PlayerCommand>& command : m_commandsByTick[tick])
    {
        commands.push_back(*command);
    }
    m_commandsByTick.erase(tick);
    return commands;
}
